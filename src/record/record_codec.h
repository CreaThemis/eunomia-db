#ifndef EDB_RECORD_CODEC_H
#define EDB_RECORD_CODEC_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

#include "memory/pointer_types.h"
#include "record/record.h"

/* Binary format */

#define EDB_RECORD_HEADER_SIZE 8u

#define EDB_RECORD_SIZE_OFFSET 0u
#define EDB_RECORD_COUNT_OFFSET 4u
#define EDB_RECORD_FLAGS_OFFSET 6u

#define EDB_RECORD_MAX_ENCODED_SIZE UINT32_MAX

#define EDB_RECORD_FLAGS_NONE 0u

/* Size calculation */

edb_result_t edb_record_encoded_size(EDB_PTR(const edb_record_t, 1) record, EDB_PTR(size_t, 1) size);

/* Encoding */

edb_result_t edb_record_encode(EDB_PTR(const edb_record_t, 1) record, EDB_PTR(uint8_t, 1) buffer, size_t buffer_size,
                               EDB_PTR(size_t, 1) written);

/* Decoding */

edb_result_t edb_record_decode(EDB_PTR(const uint8_t, 1) buffer, size_t buffer_size, EDB_PTR(edb_record_t, 2) record,
                               EDB_PTR(size_t, 1) consumed);

#endif /* EDB_RECORD_CODEC_H */