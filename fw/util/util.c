#include "util.h"
#include "assert.h"

void set_field(volatile uint32_t *reg, uint32_t mask, uint32_t val) {
    assert(mask != 0);
    uint32_t offset = __builtin_ctz(mask);
    val <<= offset;
    assert((val & ~mask) == 0);
    *reg = (*reg & ~mask) | val;
}

uint32_t get_field(uint32_t val, uint32_t mask) {
    assert(mask != 0);
    uint32_t offset = __builtin_ctz(mask);
    return (val & mask) >> offset;
}

void print(printer_t printer, char *msg) {
    size_t len = 0;
    while (msg[len] != 0) {
        len++;
    }
    printer(len, (uint8_t *)msg);
}

void print_u32(printer_t printer, uint32_t val) {
    uint8_t res[10] = "0000000000";
    uint32_t res_start = 9;
    while (val) {
        res[res_start] = val % 10 + '0';
        if (val > 9) {
            res_start -= 1;
        }
        val /= 10;
    }
    printer(sizeof(res) - res_start, res + res_start);
}

void print_hex(printer_t printer, size_t len, uint8_t *buf) {
    uint8_t res[len * 2];
    for (size_t i = 0; i < len; i++) {
        static const char* hex = "0123456789ABCDEF";
        res[i*2] = hex[buf[i] >> 4];
        res[i*2 + 1] = hex[buf[i] & 0xF];
    }
    printer(len * 2, res);
}

bool str_eq(const char *a, const char *b) {
    if (a == NULL || b == NULL) return a == b;
    while (*a && *b) {
        if (*a++ != *b++) return false;
    }
    return *a == *b;
}

size_t strlen(const char *str) {
    if (str == NULL) return 0;
    size_t len;
    for (len = 0; str[len] != 0; len++);
    return len;
}
