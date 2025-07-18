#pragma once

#include <stdbool.h>
#include <stdint.h>

extern volatile bool got_data;
void print(char *msg);
void print_u32(uint32_t val);
