#pragma once
#include "peripheral/usb/descriptors.h"
#include "util/packet.h"
#include <stdbool.h>
#include <stdint.h>

bool usb_init(void);

void usb_configure_endpoint(uint32_t endpoint, uint32_t type, uint32_t tx_size, uint32_t rx_size);
bool usb_transmit_busy(uint32_t endpoint);
void usb_transmit(uint32_t endpoint, const packet_t *pkt);

// to be implemented by app
void usb_app_init(void);
void usb_app_tx_complete(uint32_t endpoint);
void usb_app_out(uint32_t endpoint);
void usb_app_setup(packet_setup_t *setup);
