#pragma once

#include "stdint.h"
#include <stdbool.h>
#include <stddef.h>

#define PACKET_SIZE 126

typedef struct {
    size_t len;
    uint8_t data[PACKET_SIZE];
} packet_t;

bool pkt_push(packet_t *pkt, uint8_t val);
bool pkt_append(packet_t *pkt, const packet_t *data);
