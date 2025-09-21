#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void set_field(volatile uint32_t *reg, uint32_t mask, uint32_t val);
uint32_t get_field(uint32_t val, uint32_t mask);

typedef void (*printer_t)(size_t, uint8_t *);
void print(printer_t printer, char *msg);
void print_u32(printer_t printer, uint32_t val);
void print_hex(printer_t printer, size_t len, uint8_t *buf);

bool str_eq(const char *a, const char *b);
size_t strlen(const char *str);

#define MIN(X, Y) (((X) < (Y)) ? (X) : (Y))
#define MAX(X, Y) (((X) < (Y)) ? (Y) : (X))
