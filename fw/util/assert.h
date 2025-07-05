#pragma once
#include <stdbool.h>
#include <stdint.h>

void _assert(const char *file, uint32_t line);

#define assert(val) do { \
                    if (!(val)) { \
                        _assert(__FILE__, __LINE__); \
                    } \
                    } while (0)
