#pragma once
#include <stddef.h>
#include <stdint.h>

void set_field(volatile uint32_t *reg, uint32_t mask, uint32_t val);
uint32_t get_field(uint32_t val, uint32_t mask);

typedef void (*printer_t)(size_t, uint8_t *);
void print(printer_t printer, char *msg);
void print_u32(printer_t printer, uint32_t val);

#define MIN(X, Y) (((X) < (Y)) ? (X) : (Y))
#define MAX(X, Y) (((X) < (Y)) ? (Y) : (X))
