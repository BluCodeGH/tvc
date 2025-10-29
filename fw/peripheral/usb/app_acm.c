#include "app_acm.h"
#include "peripheral/usb/regs.h"
#include "usb.h"
#include "stm32h5xx.h"

struct {
    bool setup;
    packet_t tx_buffer;
    volatile bool rx_pending;
    packet_t lineCoding;
} acm_state = {0};

void acm_service(void) {
    if (acm_state.setup && acm_state.tx_buffer.len && !usb_transmit_busy(2)) {
        usb_transmit(2, &acm_state.tx_buffer);
        acm_state.tx_buffer.len = 0;
    }
    if (acm_state.rx_pending) {
        packet_t pkt;
        read_pma(2, &pkt);
        acm_app_rx(&pkt);
        acm_state.rx_pending = false;
    }
}

void acm_tx(const packet_t *pkt) {
    pkt_append(&acm_state.tx_buffer, pkt);
}

void usb_app_init(void) {
    usb_configure_endpoint(1, 0x3, 64, 0); // Setup endpoint 1 as INTERRUPT, TX only
    usb_configure_endpoint(2, 0x0, 64, 64); // Setup endpoint 2 as BULK
    acm_state.setup = true;
}

void usb_app_tx_complete(uint32_t endpoint) {
    if (endpoint == 0) { // ignore setup endpoint
        return;
    }
    if (endpoint == 2) { // just sent some user data
        return;
    }
    __BKPT();
}

void usb_app_out(uint32_t endpoint) {
    if (endpoint == 2) { // we got some serial data
        acm_state.rx_pending = true;
        return;
    }
    if (endpoint == 0) {
        // Assume this was a set line coding call
        read_pma(endpoint, &acm_state.lineCoding);
        usb_transmit(endpoint, 0, (uint8_t*)4); // send empty status transaction
        return;
    }
    __BKPT();
}

void usb_app_setup(packet_setup_t *setup) {
    if (setup->request == 0x20) { // Set line coding
        // Ignore, handled in usb_app_out
    } else if (setup->request == 0x21) { // Get line coding
        usb_transmit(0, &acm_state.lineCoding);
    } else if (setup->request == 0x22) { // Set control line state
        usb_transmit(0, 0, (uint8_t*)4); // send empty status transaction
    } else {
        __BKPT();
    }
}
