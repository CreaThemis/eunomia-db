#ifndef EDB_FILE_HEADER_H
#define EDB_FILE_HEADER_H

#include <stdint.h>

#include <edb/error.h>

#include "memory/pointer_types.h"
#include "storage/storage.h"

#define EDB_FILE_MAGIC_SIZE 8
#define EDB_FILE_HEADER_SIZE 64
#define EDB_FILE_FORMAT_VERSION 1
#define EDB_DEFAULT_PAGE_SIZE 4096
#define EDB_INVALID_PAGE_ID UINT64_MAX

typedef struct edb_file_header {
    uint32_t format_version;
    uint32_t page_size;

    uint64_t page_count;
    uint64_t schema_page;
    uint64_t free_page;
    uint64_t flags;
} edb_file_header_t;

/* Initialization */

edb_result_t edb_file_header_init(
    EDB_PTR(edb_file_header_t, 1) header
);

/* Serialization */

edb_result_t edb_file_header_encode(
    EDB_PTR(const edb_file_header_t, 1) header,
    EDB_PTR(uint8_t, 1) buffer,
    size_t buffer_size
);

edb_result_t edb_file_header_decode(
    EDB_PTR(const uint8_t, 1) buffer,
    size_t buffer_size,
    EDB_PTR(edb_file_header_t, 1) header
);

/* Validation */

edb_result_t edb_file_header_validate(
    EDB_PTR(const edb_file_header_t, 1) header
);

/* Storage integration */

edb_result_t edb_file_header_read(
    EDB_PTR(edb_storage_t, 1) storage,
    EDB_PTR(edb_file_header_t, 1) header
);

edb_result_t edb_file_header_write(
    EDB_PTR(edb_storage_t, 1) storage,
    EDB_PTR(const edb_file_header_t, 1) header
);

#endif /* EDB_FILE_HEADER_H */