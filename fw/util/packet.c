#include "packet.h"

bool pkt_push(packet_t *pkt, uint8_t val) {
    if (pkt->len >= PACKET_SIZE) {
        return false;
    }
    pkt->data[pkt->len++] = val;
    return true;
}

bool pkt_append(packet_t *pkt, const packet_t *data) {
    if (pkt->len + data->len >= PACKET_SIZE) {
        return false;
    }
    for (size_t i = 0; i < data->len; i++) {
        pkt->data[pkt->len + i] = data->data[i];
    }
    pkt->len += data->len;
    return true;
}
