#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MSG_TYPE_TELEM = 1,
    MSG_TYPE_META_TELEM,
} msg_type_t;

typedef enum {
    CHANNEL_UINT8,
    CHANNEL_UINT16,
    CHANNEL_UINT32,
    CHANNEL_BOOL,
    CHANNEL_BUF,
} channel_type_t;

void telem_service(void);
bool telem_uint8(const char *channel, uint8_t val);
bool telem_uint16(const char *channel, uint16_t val);
bool telem_uint32(const char *channel, uint32_t val);
bool telem_buf(const char *channel, uint8_t len, uint8_t *buf);
