#include "serialize.h"

void edb_write_u16_le(EDB_PTR(uint8_t, 1) buffer, uint16_t value) {
    for (unsigned int i = 0; i < 2; ++i) {
        buffer[i] = (uint8_t)(value >> (i * 8));
    }
}

void edb_write_u32_le(EDB_PTR(uint8_t, 1) buffer, uint32_t value) {
    for (unsigned int i = 0; i < 4; ++i) {
        buffer[i] = (uint8_t)(value >> (i * 8));
    }
}

void edb_write_u64_le(EDB_PTR(uint8_t, 1) buffer, uint64_t value) {
    for (unsigned int i = 0; i < 8; ++i) {
        buffer[i] = (uint8_t)(value >> (i * 8));
    }
}

uint16_t edb_read_u16_le(EDB_PTR(const uint8_t, 1) buffer) {
    uint16_t value = 0;

    for (unsigned int i = 0; i < 2; ++i) {
        value |= (uint16_t)((uint16_t)buffer[i] << (i * 8));
    }

    return value;
}

uint32_t edb_read_u32_le(EDB_PTR(const uint8_t, 1) buffer) {
    uint32_t value = 0;

    for (unsigned int i = 0; i < 4; ++i) {
        value |= (uint32_t)buffer[i] << (i * 8);
    }

    return value;
}

uint64_t edb_read_u64_le(EDB_PTR(const uint8_t, 1) buffer) {
    uint64_t value = 0;

    for (unsigned int i = 0; i < 8; ++i) {
        value |= (uint64_t)buffer[i] << (i * 8);
    }

    return value;
}