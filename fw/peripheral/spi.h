#pragma once

#include <stdint.h>
#include <memory.h>
#include <stdbool.h>

bool spi_init(void);

bool spi_rf_transact(size_t len, uint8_t *send, uint8_t *recv);
bool spi_flash_transact(size_t len, uint8_t *send, uint8_t *recv);
