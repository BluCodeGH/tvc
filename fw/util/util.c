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
