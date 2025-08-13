#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void acm_service(void);
void acm_tx(size_t len, uint8_t *buf);

// To be implemented by app
void acm_app_rx(size_t len, uint8_t *buf);
