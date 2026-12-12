#ifndef EDB_SERIALIZE_H
#define EDB_SERIALIZE_H

#include <stdint.h>

void edb_write_u16_le(uint8_t *buffer, uint16_t value);
void edb_write_u32_le(uint8_t *buffer, uint32_t value);
void edb_write_u64_le(uint8_t *buffer, uint64_t value);

uint16_t edb_read_u16_le(const uint8_t *buffer);
uint32_t edb_read_u32_le(const uint8_t *buffer);
uint64_t edb_read_u64_le(const uint8_t *buffer);

#endif /* EDB_SERIALIZE_H */