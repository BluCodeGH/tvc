#include "usb.h"
#include "peripheral/systick.h"
#include "stm32h5xx.h"
#include "util/util.h"
#include "util/assert.h"
#include <stddef.h>

#define USB USB_DRD_FS

bool usb_init(void) {
    PWR->USBSCR |= PWR_USBSCR_USB33SV;
    NVIC_SetPriority(USB_DRD_FS_IRQn, 8);
    NVIC_EnableIRQ(USB_DRD_FS_IRQn);
    USB->CNTR &= ~USB_CNTR_PDWN; // power up the USB regulator
    delay_ms(1); // wait for USB regulator power up
    // enable interrupts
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

void set_chepnr(volatile uint32_t *reg, uint32_t mask, uint32_t val) {
    assert(mask != 0);
    uint32_t wt = 0x00007070; // writing a 1 toggles this bit
    uint32_t w0 = 0x00008080; // writing a 0 clears this bit
    uint32_t rw = 0x0000070F; // normal read/write

    uint32_t offset = __builtin_ctz(mask);
    val <<= offset;
    assert((val & ~mask) == 0);

    uint32_t res = w0 | (*reg & rw); // value to write to not change reg
    res |= (*reg ^ val) & mask & wt; // set required toggles
    res &= ~(mask & ~val & w0); // clear required w0 bits
    res &= ~(mask & rw); // clear required rw bits
    res |= val & rw; // set required rw bits
    *reg = res;
}

typedef struct __attribute__((packed)) {
    uint8_t requestType;
    uint8_t request;
    uint16_t value;
    uint16_t index;
    uint16_t length;
} packet_setup_t;

void read_pma(size_t size, uint32_t pma_addr, uint8_t *dest) {
    volatile uint32_t *source = (volatile uint32_t *)(USB_DRD_PMAADDR + pma_addr);
    uint32_t i;
    for (i = 0; i + 3 < size; i += 4) {
        *(uint32_t *)dest = *source;
        dest += 4;
        source++;
    }
    for (; i < size; i += 1) {
        *dest = (*source >> (i % 4)) & 0xFF;
        dest++;
    }
}

void write_pma(size_t size, uint32_t pma_addr, uint8_t *source) {
    volatile uint32_t *dest = (volatile uint32_t *)(USB_DRD_PMAADDR + pma_addr);
    uint32_t i;
    for (i = 0; i + 3 < size; i += 4) {
        *dest = *(uint32_t *)source;
        dest++;
        source += 4;
    }
    if (i < size) {
        uint32_t mask = (1 << ((size - i) * 8)) - 1;
        uint32_t last = *(uint32_t *)source & mask;
        *dest = last;
    }
}

typedef struct __attribute__((packed)) {
    uint8_t length;
    uint8_t descriptorType;
    uint16_t bcdUSB;
    uint8_t deviceClass;
    uint8_t deviceSubClass;
    uint8_t deviceProtocol;
    uint8_t maxPacketSize;
    uint16_t vendor;
    uint16_t product;
    uint16_t device;
    uint8_t iManufacturer;
    uint8_t iProduct;
    uint8_t iSerialNumber;
    uint8_t numConfiguration;
} descriptor_device_t;

descriptor_device_t DESCRIPTOR_DEVICE = {
    .length = 18,
    .descriptorType = 1,
    .bcdUSB = 0x0200,
    .deviceClass = 0,
    .deviceSubClass = 0,
    .deviceProtocol = 0,
    .maxPacketSize = 64,
    .vendor = 1155,
    .product = 22288,
    .device = 0,
    .iManufacturer = 0,
    .iProduct = 0,
    .iSerialNumber = 0,
    .numConfiguration = 1,
};

uint8_t address;
void handle_setup() {
    size_t packet_size = (USB_DRD_PMA_BUFF[0].RXBD & 0x03FF0000) >> 16;
    uint32_t packet_addr = USB_DRD_PMA_BUFF[0].RXBD & 0xFFFF;
    if (packet_size != sizeof(packet_setup_t)) {
        __BKPT();
    }
    packet_setup_t packet = {0};
    read_pma(sizeof(packet), packet_addr, (uint8_t *)&packet);
    if ((packet.requestType & 0x7F) == 0) {
        switch (packet.request) {
            case 0x5: // set address
                address = packet.value;
                set_field(&USB_DRD_PMA_BUFF[0].TXBD, 0x3FF0000, 0); // send zero-length status stage
                set_chepnr(&USB->CHEP0R, USB_CHEP_TX_STTX, 0x3); // STATTX = VALID
                break;
            case 0x6: // get descriptor
                if ((packet.value & 0xFF00) == 0x0100) {
                    write_pma(sizeof(DESCRIPTOR_DEVICE), 0x80, (uint8_t *)&DESCRIPTOR_DEVICE);
                    set_field(&USB_DRD_PMA_BUFF[0].TXBD, 0x3FF0000, sizeof(DESCRIPTOR_DEVICE));
                    set_chepnr(&USB->CHEP0R, USB_CHEP_TX_STTX, 0x3); // STATTX = VALID
                } else if ((packet.value & 0xFF00) == 0x0600) {
                    set_chepnr(&USB->CHEP0R, USB_CHEP_TX_STTX, 0x1); // STATTX = STALL
                } else {
                    __BKPT();
                }
                break;
            default:
                __BKPT();
                break;
        }
    } else {
        __BKPT();
    }
    set_chepnr(&USB->CHEP0R, USB_CHEP_RX_STRX, 0x3); // STATRX = VALID
}

void handle_out() {
    size_t packet_size = (USB_DRD_PMA_BUFF[0].RXBD & 0x03FF0000) >> 16;
    uint32_t packet_addr = USB_DRD_PMA_BUFF[0].RXBD & 0xFFFF;
    if (packet_size != 0) {
        __BKPT();
    }
    set_chepnr(&USB->CHEP0R, USB_CHEP_RX_STRX, 0x3); // STATRX = VALID
}

void handle_in() {
    // We just sent some data successfully
    uint32_t regval = USB->ISTR;
    if (address != 0) {
        USB->DADDR = address | USB_DADDR_EF;
    }
    // __BKPT();
}

void USB_DRD_FS_IRQHandler(void) {
    if (USB->ISTR & USB_ISTR_RESET) {
        USB->ISTR &= ~USB_ISTR_RESET;
        // Initialize PMA buffers for endpoint 0
        USB_DRD_PMA_BUFF[0].RXBD = 0x84000040; // receive buffer is 64 bytes starting at 0x40
        USB_DRD_PMA_BUFF[0].TXBD = 0x00000080; // transmit buffer starts at 0x80
        set_chepnr(&USB->CHEP0R, USB_CHEP_RX_STRX, 0x3); // STATRX = VALID
        set_chepnr(&USB->CHEP0R, USB_CHEP_UTYPE, 0x1); // UTYPE = CONTROL
        USB->DADDR = USB_DADDR_EF; // enable USB with address 0
        return;
    }
    if (USB->ISTR & USB_ISTR_CTR) { // transaction completed
        USB->ISTR &= ~USB_ISTR_CTR;
        uint32_t endpoint = USB->ISTR & USB_ISTR_IDN;
        volatile uint32_t *chp = &USB->CHEP0R + endpoint;
        if (*chp & USB_CHEP_VTRX) { // OUT/SETUP transaction
            bool setup = *chp & USB_CHEP_SETUP;
            set_chepnr(chp, USB_CHEP_VTRX, 0);
            if (setup) { // SETUP transaction
                handle_setup();
            } else {
                handle_out();
            }
            return;
        }
        if (*chp & USB_CHEP_VTTX) { // IN transaction
            set_chepnr(chp, USB_CHEP_VTTX, 0);
            handle_in();
            return;
        }
    }
    uint32_t regval = USB->ISTR;
    __BKPT();
}
