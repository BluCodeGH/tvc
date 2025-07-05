#include "util/assert.h"
#include "peripheral/spi.h"
#include "driver/cc1200.h"

void main(void) {
    assert(spi_init());
    assert(cc1200_init());
    while (1);
}
