#include "assert.h"

void _assert(const char *file, uint32_t line) {
    (void)file;
    (void)line;
    while (1);
}
