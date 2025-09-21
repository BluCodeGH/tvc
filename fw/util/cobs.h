#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

size_t cobs_encode_inplace(size_t len, uint8_t *data);
