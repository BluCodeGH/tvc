#include "peripheral/usb/regs.h"
#include "usb.h"
#include "stm32h5xx.h"
#include "util/util.h"

bool acm_setup = false;
void usb_app_init(void) {
    usb_configure_endpoint(1, 0x3, 64, 0); // Setup endpoint 1 as INTERRUPT, TX only
    usb_configure_endpoint(2, 0x0, 64, 64); // Setup endpoint 2 as BULK
    acm_setup = true;
}

uint8_t tx_buffer[64];
uint32_t tx_buffer_size = 0;
volatile bool tx_pending = false;

uint32_t tx_counter = 0;
void print(char *msg) {
    tx_pending = false;
    while (*msg && tx_buffer_size < sizeof(tx_buffer)) {
        tx_buffer[tx_buffer_size++] = *msg++;
    }
    // Send the buffer if we can (there is no ongoing transaction)
    if (acm_setup && !usb_transmit_busy(2)) {
        usb_transmit(2, tx_buffer_size, tx_buffer);
        tx_buffer_size = 0;
        tx_counter++;
    } else {
        // send the buffer from the interrupt handler when it finishes
        tx_pending = true;
    }
}

void print_u32(uint32_t val) {
    char res[11] = "0000000000";
    uint32_t res_start = 9;
    while (val) {
        res[res_start] = val % 10 + '0';
        if (val > 9) {
            res_start -= 1;
        }
        val /= 10;
    }
    print(res + res_start);
}

void usb_app_tx_complete(uint32_t endpoint) {
    if (endpoint == 0) { // ignore setup endpoint
        return;
    }
    if (endpoint == 2) {
        if (tx_pending && tx_buffer_size > 0) { // If there is more data to transmit
            usb_transmit(2, tx_buffer_size, tx_buffer);
            tx_buffer_size = 0;
            tx_pending = false;
            tx_counter++;
        }
        return;
    }
    __BKPT();
}

uint8_t lineCoding[7];
volatile bool got_data = false;
void usb_app_out(uint32_t endpoint) {
    if (endpoint == 2) { // we got some serial data
        //size_t size = read_pma(endpoint, sizeof(buffer), buffer);
        //usb_transmit(endpoint, size, buffer);
        got_data = true;
        return;
    }
    if (endpoint == 0) {
        // Assume this was a set line coding call
        read_pma(endpoint, sizeof(lineCoding), lineCoding);
        usb_transmit(endpoint, 0, (uint8_t*)4); // send empty status transaction
        return;
    }
    __BKPT();
}

void usb_app_setup(packet_setup_t *setup) {
    if (setup->request == 0x20) { // Set line coding
        // Ignore, handled in usb_app_out
    } else if (setup->request == 0x21) { // Get line coding
        usb_transmit(0, sizeof(lineCoding), lineCoding);
    } else if (setup->request == 0x22) { // Set control line state
        usb_transmit(0, 0, (uint8_t*)4); // send empty status transaction
    } else {
        __BKPT();
    }
}
