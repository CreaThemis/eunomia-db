#ifndef EDB_SCHEMA_PAGE_H
#define EDB_SCHEMA_PAGE_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

#include "memory/pointer_types.h"
#include "pager/page.h"
#include "schema/schema_codec.h"

/* Binary format */

#define EDB_SCHEMA_PAGE_VERSION 1u

#define EDB_SCHEMA_PAGE_HEADER_SIZE 32u

#define EDB_SCHEMA_PAGE_MAGIC_OFFSET 0u
#define EDB_SCHEMA_PAGE_VERSION_OFFSET 4u
#define EDB_SCHEMA_PAGE_FLAGS_OFFSET 6u
#define EDB_SCHEMA_PAGE_NEXT_OFFSET 8u
#define EDB_SCHEMA_PAGE_PAYLOAD_SIZE_OFFSET 16u
#define EDB_SCHEMA_PAGE_SEQUENCE_OFFSET 20u
#define EDB_SCHEMA_PAGE_TOTAL_SIZE_OFFSET 24u
#define EDB_SCHEMA_PAGE_RESERVED_OFFSET 28u

#define EDB_SCHEMA_PAGE_PAYLOAD_OFFSET EDB_SCHEMA_PAGE_HEADER_SIZE

#define EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE (EDB_PAGE_SIZE - EDB_SCHEMA_PAGE_HEADER_SIZE)

#define EDB_SCHEMA_PAGE_MAX_CHAIN_LENGTH                                                                               \
    ((EDB_SCHEMA_MAX_ENCODED_SIZE + EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE - 1u) / EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE)

/* Page flags */

#define EDB_SCHEMA_PAGE_FLAG_NONE UINT16_C(0)
#define EDB_SCHEMA_PAGE_FLAG_FIRST UINT16_C(1)
#define EDB_SCHEMA_PAGE_FLAG_LAST UINT16_C(2)

#define EDB_SCHEMA_PAGE_FLAGS_SUPPORTED (EDB_SCHEMA_PAGE_FLAG_FIRST | EDB_SCHEMA_PAGE_FLAG_LAST)

/* Logical page header */

typedef struct edb_schema_page_header {
    uint16_t flags;

    edb_page_id_t next_page_id;

    uint32_t payload_size;
    uint32_t sequence;
    uint32_t total_size;
} edb_schema_page_header_t;

/* Initialization */

edb_result_t edb_schema_page_init(EDB_PTR(edb_page_t, 1) page, EDB_PTR(const edb_schema_page_header_t, 1) header,
                                  EDB_PTR(const uint8_t, 1) payload);

/* Validation */

edb_result_t edb_schema_page_validate(EDB_PTR(const edb_page_t, 1) page);

/* Metadata */

edb_result_t edb_schema_page_get_header(EDB_PTR(const edb_page_t, 1) page, EDB_PTR(edb_schema_page_header_t, 1) header);

/* Payload */

edb_result_t edb_schema_page_get_payload(EDB_PTR(const edb_page_t, 1) page, EDB_PTR(const uint8_t, 2) payload,
                                         EDB_PTR(size_t, 1) size);

#endif /* EDB_SCHEMA_PAGE_H */