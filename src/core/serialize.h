#ifndef EDB_SERIALIZE_H
#define EDB_SERIALIZE_H

#include <stdint.h>

#include "memory/pointer_types.h"

void edb_write_u16_le(EDB_PTR(uint8_t, 1) buffer, uint16_t value);

void edb_write_u32_le(EDB_PTR(uint8_t, 1) buffer, uint32_t value);

void edb_write_u64_le(EDB_PTR(uint8_t, 1) buffer, uint64_t value);

uint16_t edb_read_u16_le(EDB_PTR(const uint8_t, 1) buffer);

uint32_t edb_read_u32_le(EDB_PTR(const uint8_t, 1) buffer);

uint64_t edb_read_u64_le(EDB_PTR(const uint8_t, 1) buffer);

#endif /* EDB_SERIALIZE_H */