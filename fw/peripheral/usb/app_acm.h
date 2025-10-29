#pragma once

#include "util/packet.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void acm_service(void);
void acm_tx(const packet_t *pkt);

// To be implemented by app
void acm_app_rx(packet_t *pkt);
