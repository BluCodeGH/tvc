#include "flash.h"
#include "peripheral/spi.h"
#include "util/assert.h"

bool flash_init(void) {
    uint8_t tx[4] = {0x9F, 0, 0, 0};
    uint8_t rx[4];
    spi_flash_transact(4, tx, rx);
    assert(rx[1] == 0xEF);
    assert(rx[2] == 0x40);
    assert(rx[3] == 0x18);
    return true;
}
