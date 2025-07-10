#include "usb.h"
#include "peripheral/systick.h"
#include "descriptors.h"
#include "regs.h"
#include "stm32h5xx.h"
#include "util/util.h"
#include "util/assert.h"
#include <stddef.h>

#define USB USB_DRD_FS

typedef struct {
    uint8_t *transmit;
    size_t transmit_remaining;
    size_t tx_buffer_size;
} endpoint_status_t;

typedef struct {
    uint8_t address;
    uint32_t pma_next_buff;
    endpoint_status_t endpoints[8];
} usb_status_t;
usb_status_t usb_status = {0};

bool usb_init(void) {
    PWR->USBSCR |= PWR_USBSCR_USB33SV; // power up usb 3.3V core
    USB->CNTR &= ~USB_CNTR_PDWN; // power up the USB regulator
    delay_ms(1); // wait for USB regulator power up

    // enable interrupts
    NVIC_SetPriority(USB_DRD_FS_IRQn, 8);
    NVIC_EnableIRQ(USB_DRD_FS_IRQn);
    USB->CNTR |= USB_CNTR_CTRM;
    USB->CNTR |= USB_CNTR_PMAOVRM;
    USB->CNTR |= USB_CNTR_ERRM;
    //USB->CNTR |= USB_CNTR_SUSPM;
    USB->CNTR |= USB_CNTR_RESETM;
    USB->ISTR = 0; // Clear any pending interrupts

    USB->BCDR |= USB_BCDR_DPPU; // turn on D+ pullup
    USB->CNTR &= ~USB_CNTR_USBRST; // de-assert reset signal
    return true;
}

void usb_configure_endpoint(uint32_t endpoint, uint32_t type, uint32_t tx_size, uint32_t rx_size) {
    if (tx_size) {
        tx_size = ((tx_size + 31) / 32) * 32; // round up to nearest multiple of 32
        USB_DRD_PMA_BUFF[endpoint].TXBD = usb_status.pma_next_buff;
        usb_status.pma_next_buff += tx_size;
    } else {
        USB_DRD_PMA_BUFF[endpoint].TXBD = 0x00000000; // unused
    }
    usb_status.endpoints[endpoint].tx_buffer_size = tx_size;

    if (rx_size) {
        rx_size = ((rx_size + 31) / 32) * 32; // round up to nearest multiple of 32
        uint32_t rxbd = USB_PMA_RXBD_BLSIZE; // use big block size
        set_field(&rxbd, USB_PMA_RXBD_NUM_BLOCK, rx_size / 32 - 1);
        set_field(&rxbd, USB_PMA_RXBD_ADDR, usb_status.pma_next_buff);
        USB_DRD_PMA_BUFF[endpoint].RXBD = rxbd;
        usb_status.pma_next_buff += rx_size;
    } else {
        USB_DRD_PMA_BUFF[endpoint].RXBD = 0x00000000; // unused
    }

    set_chepnr(endpoint, USB_CHEP_ADDR, endpoint); // Set endpoint address
    set_chepnr(endpoint, USB_CHEP_TX_STTX, tx_size ? 0x2 : 0x0); // STATTX = NAK or DISABLED
    set_chepnr(endpoint, USB_CHEP_RX_STRX, rx_size ? 0x3 : 0x0); // STATRX = VALID or DISABLED
    set_chepnr(endpoint, USB_CHEP_UTYPE, type); // UTYPE = type
}

void handle_setup() {
    packet_setup_t packet = {0};
    size_t packet_size = read_pma(0, sizeof(packet), (uint8_t *)&packet);
    if (packet_size != sizeof(packet_setup_t)) {
        // Invalid setup packet size, ignore
        return;
    }
    if ((packet.requestType & 0x7F) != 0) {
        // Setup packet is not intended for a standard device, pass to app
        usb_app_setup(&packet);
        return;
    }
    if (packet.request == 0x6) { // get descriptor
        uint32_t descriptor_type = packet.value >> 8;
        if (descriptor_type == 0x01) { // device descriptor request
            usb_transmit(0, sizeof(DESCRIPTOR_DEVICE), (uint8_t *)&DESCRIPTOR_DEVICE);
        } else if (descriptor_type == 0x06) { // device qualifier request
            // device qualifier indicates highspeed, so send a STALL
            set_chepnr(0, USB_CHEP_TX_STTX, 0x1); // STATTX = STALL
        } else if (descriptor_type == 0x02) { // config descriptor request
            size_t size = MIN(packet.length, sizeof(DESCRIPTOR_BUFFER));
            usb_transmit(0, size, (uint8_t *)&DESCRIPTOR_BUFFER);
        } else { // unknown descriptor request
            __BKPT();
        }
    } else if (packet.request == 0x5) { // set address
        usb_status.address = packet.value & 0xFF;
        usb_transmit(0, 0, (uint8_t *)4); // send empty status stage, non-zero data to flag tx in progress
    } else if (packet.request == 0x9) { // set configuration
        usb_transmit(0, 0, (uint8_t *)4); // send empty status stage, non-zero data to flag tx in progress
        // reset data toggles
        for (uint32_t endpoint = 1; endpoint < 8; endpoint++) {
            set_chepnr(endpoint, USB_CHEP_DTOG_RX | USB_CHEP_DTOG_TX, 0);
        }
        usb_app_init();
    } else { // unknown request type
        __BKPT();
    }
}

void handle_out(uint32_t endpoint) {
    size_t packet_size = get_field(USB_DRD_PMA_BUFF[endpoint].RXBD, USB_PMA_RXBD_COUNT);
    if (endpoint == 0 && packet_size == 0) {
        return; // Discard empty status stage packets
    }
    // pass onto the USB app
    usb_app_out(endpoint);
}

void handle_in(uint32_t endpoint) {
    // We just sent some data successfully
    // Change our address if once was just assigned
    if (endpoint == 0 && usb_status.address != 0) {
        USB->DADDR = (usb_status.address & USB_DADDR_ADD) | USB_DADDR_EF;
    }
    // enqueue any remaining data
    if (usb_status.endpoints[endpoint].transmit_remaining) {
        endpoint_status_t *endpoint_status = &usb_status.endpoints[endpoint];
        uint32_t length = MIN(endpoint_status->transmit_remaining, endpoint_status->tx_buffer_size);
        start_transmit(endpoint, length, endpoint_status->transmit);
        endpoint_status->transmit += length;
        endpoint_status->transmit_remaining -= length;
    } else {
        usb_status.endpoints[endpoint].transmit = NULL;
        usb_app_tx_complete(endpoint);
    }
}

bool usb_transmit_busy(uint32_t endpoint) {
    return usb_status.endpoints[endpoint].transmit != NULL;
}

void usb_transmit(uint32_t endpoint, uint32_t length, uint8_t *data) {
    endpoint_status_t *endpoint_status = &usb_status.endpoints[endpoint];
    uint32_t send_now = MIN(length, endpoint_status->tx_buffer_size);
    endpoint_status->transmit = data + send_now;
    endpoint_status->transmit_remaining = length - send_now;
    start_transmit(endpoint, send_now, data);
}

void USB_DRD_FS_IRQHandler(void) {
    if (USB->ISTR & USB_ISTR_RESET) {
        USB->ISTR &= ~USB_ISTR_RESET;
        usb_status.address = 0;
        usb_status.pma_next_buff = 0x40;
        usb_configure_endpoint(0, 0x1, 64, 64); // Initialize CONTROL endpoint 0
        USB->DADDR = USB_DADDR_EF; // enable USB with address 0
        return;
    }
    if (USB->ISTR & USB_ISTR_CTR) { // transaction completed
        USB->ISTR &= ~USB_ISTR_CTR;
        uint32_t endpoint = USB->ISTR & USB_ISTR_IDN;
        if (get_chepnr(endpoint, USB_CHEP_VTRX)) { // OUT/SETUP transaction
            bool setup = get_chepnr(endpoint, USB_CHEP_SETUP);
            set_chepnr(endpoint, USB_CHEP_VTRX, 0);
            if (setup) { // SETUP transaction
                handle_setup();
            } else {
                handle_out(endpoint);
            }
            set_chepnr(endpoint, USB_CHEP_RX_STRX, 0x3); // STATRX = VALID
            return;
        }
        if (get_chepnr(endpoint, USB_CHEP_VTTX)) { // IN transaction
            set_chepnr(endpoint, USB_CHEP_VTTX, 0);
            handle_in(endpoint);
            return;
        }
    }
    // unexpected interrupt
    __BKPT();
}
