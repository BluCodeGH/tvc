#pragma once
#include <stdint.h>

void set_field(volatile uint32_t *reg, uint32_t mask, uint32_t val);
