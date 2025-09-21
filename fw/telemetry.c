#include "telemetry.h"
#include "driver/cc1200.h"
#include "peripheral/systick.h"
#include "peripheral/usb/app_acm.h"
#include "util/assert.h"
#include "util/cobs.h"
#include "util/util.h"
#include <stddef.h>

#define NUM_CHANNELS 256
#define BUF_SIZE 125

struct {
    const char *channels[NUM_CHANNELS];
    uint8_t types[NUM_CHANNELS];
    uint8_t values[NUM_CHANNELS][sizeof(double)];
    uint8_t buf[BUF_SIZE];
    size_t buf_len;
    uint32_t last_telem_time;
    uint32_t last_meta_time;
    size_t meta_i;
} telem_state = {
    .buf = {MSG_TYPE_TELEM, 0},
    .buf_len = 1,
};

size_t telem_get_channel(const char *channel, channel_type_t type) {
    assert(channel);
    for (size_t i = 0; i < NUM_CHANNELS; i++) {
        if (telem_state.channels[i] == NULL) {
            telem_state.channels[i] = channel;
            telem_state.types[i] = type;
            return i;
        }
        if (str_eq(telem_state.channels[i], channel) && telem_state.types[i] == type) {
            return i;
        }
    }
    // out of channels
    assert(false);
    return -1;
}

void telem_output(size_t len, uint8_t *data) {
    assert(len < BUF_SIZE - 2);
    len = cobs_encode_inplace(len, data);
    acm_tx(len, data);
}

void telem_send(void) {
    telem_output(telem_state.buf_len, telem_state.buf);
    telem_state.buf[0] = MSG_TYPE_TELEM;
    telem_state.buf_len = 1;
}

bool telem_uint8(const char *channel, uint8_t val) {
    assert(channel);
    size_t i = telem_get_channel(channel, CHANNEL_UINT8);
    if (val == *(uint8_t*)telem_state.values[i]) {
        return true;
    }
    *(uint8_t*)telem_state.values[i] = val;
    if (telem_state.buf_len + 2 > BUF_SIZE) {
        telem_send();
    }
    telem_state.buf[telem_state.buf_len] = i;
    telem_state.buf[telem_state.buf_len + 1] = val;
    telem_state.buf_len += 2;
    return true;
}

bool telem_uint16(const char *channel, uint16_t val) {
    assert(channel);
    size_t i = telem_get_channel(channel, CHANNEL_UINT16);
    if (val == *(uint16_t*)telem_state.values[i]) {
        return true;
    }
    *(uint16_t*)telem_state.values[i] = val;
    if (telem_state.buf_len + 5 > BUF_SIZE) {
        telem_send();
    }
    telem_state.buf[telem_state.buf_len] = i;
    telem_state.buf[telem_state.buf_len + 1] = (val >>  8) & 0xFF;
    telem_state.buf[telem_state.buf_len + 2] = (val      ) & 0xFF;
    telem_state.buf_len += 3;
    return true;
}

bool telem_uint32(const char *channel, uint32_t val) {
    assert(channel);
    size_t i = telem_get_channel(channel, CHANNEL_UINT32);
    if (val == *(uint32_t*)telem_state.values[i]) {
        return true;
    }
    *(uint32_t*)telem_state.values[i] = val;
    if (telem_state.buf_len + 5 > BUF_SIZE) {
        telem_send();
    }
    telem_state.buf[telem_state.buf_len] = i;
    telem_state.buf[telem_state.buf_len + 1] = (val >> 24) & 0xFF;
    telem_state.buf[telem_state.buf_len + 2] = (val >> 16) & 0xFF;
    telem_state.buf[telem_state.buf_len + 3] = (val >>  8) & 0xFF;
    telem_state.buf[telem_state.buf_len + 4] = (val      ) & 0xFF;
    telem_state.buf_len += 5;
    return true;
}

bool telem_buf(const char *channel, uint8_t len, uint8_t *buf) {
    assert(channel);
    assert(2 + len <= BUF_SIZE);
    size_t i = telem_get_channel(channel, CHANNEL_BUF);
    if (telem_state.buf_len + 2 + len > BUF_SIZE) {
        telem_send();
    }
    telem_state.buf[telem_state.buf_len] = i;
    telem_state.buf[telem_state.buf_len + 1] = len;
    for (uint8_t j = 0; j < len; j++) {
        telem_state.buf[telem_state.buf_len + 2 + j] = buf[j];
    }
    telem_state.buf_len += 2 + len;
    return true;
}

void telem_send_meta(void) {
    uint8_t buf[BUF_SIZE];
    buf[0] = MSG_TYPE_META_TELEM;
    size_t len = 1;
    for (size_t i = telem_state.meta_i; i < NUM_CHANNELS; i++) {
        if (telem_state.channels[i] == NULL) {
            break;
        }
        uint8_t name_len = strlen(telem_state.channels[i]);
        if (len + 3 + name_len > BUF_SIZE) {
            telem_output(len, buf);
            telem_state.meta_i = i;
            return;
        }
        buf[len] = i;
        buf[len + 1] = telem_state.types[i];
        buf[len + 2] = name_len;
        len += 3;
        for (uint8_t j = 0; j < name_len; j++) {
            buf[len++] = telem_state.channels[i][j];
        }
    }
    telem_output(len, buf);
    telem_state.meta_i = 0;
}

void telem_service(void) {
    if (uptime_ms() - telem_state.last_meta_time > 500) {
        telem_state.last_meta_time = uptime_ms();
        telem_send_meta();
    }

    if (uptime_ms() - telem_state.last_telem_time > 100) {
        telem_state.last_telem_time = uptime_ms();
        telem_send();
    }
}
