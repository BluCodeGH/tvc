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
