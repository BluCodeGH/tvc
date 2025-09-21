#include "cobs.h"
#include "assert.h"

size_t cobs_encode_inplace(size_t len, uint8_t *data) {
    assert(len < 254);
    uint8_t shuf = data[0];
    uint8_t counter = 0;
    for (size_t i = 1; i < len + 1; i++) {
        uint8_t tmp = data[i];
        data[i] = shuf;
        if (shuf == 0) {
            data[counter] = i - counter;
            counter = i;
        }
        shuf = tmp;
    }
    data[len + 1] = 0;
    data[counter] = len + 1 - counter;
    return len + 2;
}
