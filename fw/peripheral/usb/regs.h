#pragma once
#include "util/packet.h"
#include <stddef.h>
#include <stdint.h>

#define USB_PMA_TXBD_COUNT 0x03FF0000
#define USB_PMA_TXBD_ADDR 0x0000FFFF

#define USB_PMA_RXBD_BLSIZE 0x80000000
#define USB_PMA_RXBD_NUM_BLOCK 0x7C000000
#define USB_PMA_RXBD_COUNT 0x03FF0000
#define USB_PMA_RXBD_ADDR 0x0000FFFF

void set_chepnr(uint32_t endpoint, uint32_t mask, uint32_t val);
uint32_t get_chepnr(uint32_t endpoint, uint32_t mask);
void read_pma(uint32_t endpoint, packet_t *dest);
void write_pma(uint32_t endpoint, const packet_t *source);

void start_transmit(uint32_t endpoint, const packet_t *data);
