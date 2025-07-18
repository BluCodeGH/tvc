#include "assert.h"
#include "stm32h5xx.h"

void _assert(const char *file, uint32_t line) {
    (void)file;
    (void)line;
    __BKPT();
}
