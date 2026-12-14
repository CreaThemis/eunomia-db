#ifndef EDB_VALUE_CODEC_H
#define EDB_VALUE_CODEC_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

#include "core/value.h"
#include "memory/pointer_types.h"

#define EDB_VALUE_TAG_SIZE 1u
#define EDB_VALUE_LENGTH_SIZE 4u
#define EDB_VALUE_NUMERIC_SIZE 8u

#define EDB_VALUE_VARIABLE_HEADER_SIZE (EDB_VALUE_TAG_SIZE + EDB_VALUE_LENGTH_SIZE)

#define EDB_VALUE_MAX_PAYLOAD UINT32_MAX

/* Platform compatibility */

int edb_value_codec_real_supported(void);

/* Size calculation */

edb_result_t edb_value_encoded_size(EDB_PTR(const edb_value_t, 1) value, EDB_PTR(size_t, 1) size);

/* Encoding */

edb_result_t edb_value_encode(EDB_PTR(const edb_value_t, 1) value, EDB_PTR(uint8_t, 1) buffer, size_t buffer_size,
                              EDB_PTR(size_t, 1) written);

/* Decoding */

edb_result_t edb_value_decode(EDB_PTR(const uint8_t, 1) buffer, size_t buffer_size, EDB_PTR(edb_value_t, 1) value,
                              EDB_PTR(size_t, 1) consumed);

#endif /* EDB_VALUE_CODEC_H */