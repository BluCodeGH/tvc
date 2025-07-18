#pragma once
#include <stddef.h>
#include <stdint.h>

void set_field(volatile uint32_t *reg, uint32_t mask, uint32_t val);
uint32_t get_field(uint32_t val, uint32_t mask);

#define MIN(X, Y) (((X) < (Y)) ? (X) : (Y))
#define MAX(X, Y) (((X) < (Y)) ? (Y) : (X))
