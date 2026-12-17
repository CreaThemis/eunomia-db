#ifndef EDB_SCHEMA_CODEC_H
#define EDB_SCHEMA_CODEC_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

#include "memory/pointer_types.h"
#include "schema/schema.h"

/* Binary format */

#define EDB_SCHEMA_FORMAT_VERSION 1u

#define EDB_SCHEMA_HEADER_SIZE 16u
#define EDB_SCHEMA_COLUMN_HEADER_SIZE 8u

#define EDB_SCHEMA_MAGIC_OFFSET 0u
#define EDB_SCHEMA_VERSION_OFFSET 4u
#define EDB_SCHEMA_FLAGS_OFFSET 6u
#define EDB_SCHEMA_SIZE_OFFSET 8u
#define EDB_SCHEMA_COUNT_OFFSET 12u
#define EDB_SCHEMA_NAME_LENGTH_OFFSET 14u

#define EDB_SCHEMA_COLUMN_NAME_LENGTH_OFFSET 0u
#define EDB_SCHEMA_COLUMN_TYPE_OFFSET 2u
#define EDB_SCHEMA_COLUMN_RESERVED_OFFSET 3u
#define EDB_SCHEMA_COLUMN_FLAGS_OFFSET 4u

#define EDB_SCHEMA_FORMAT_FLAGS_NONE 0u

#define EDB_SCHEMA_MAX_ENCODED_SIZE \
    (EDB_SCHEMA_HEADER_SIZE + EDB_SCHEMA_MAX_NAME_LENGTH + \
    EDB_SCHEMA_MAX_COLUMNS * \
    (EDB_SCHEMA_COLUMN_HEADER_SIZE + EDB_SCHEMA_MAX_NAME_LENGTH))

/* Size calculation */

edb_result_t edb_schema_encoded_size(
    EDB_PTR(const edb_schema_t, 1) schema,
    EDB_PTR(size_t, 1) size
);

/* Encoding */

edb_result_t edb_schema_encode(
    EDB_PTR(const edb_schema_t, 1) schema,
    EDB_PTR(uint8_t, 1) buffer,
    size_t buffer_size,
    EDB_PTR(size_t, 1) written
);

/* Decoding */

edb_result_t edb_schema_decode(
    EDB_PTR(const uint8_t, 1) buffer,
    size_t buffer_size,
    EDB_PTR(edb_schema_t, 2) schema,
    EDB_PTR(size_t, 1) consumed
);

#endif /* EDB_SCHEMA_CODEC_H */