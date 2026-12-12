#include "serialize.h"

void edb_write_u16_le(uint8_t *buf, uint16_t value) {
    buf[0] = (uint8_t)(value);
    buf[1] = (uint8_t)(value >> 8);
}