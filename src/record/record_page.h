#ifndef EDB_RECORD_PAGE_H
#define EDB_RECORD_PAGE_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

#include "memory/pointer_types.h"
#include "pager/page.h"
#include "record/record.h"

/* Binary format */

#define EDB_RECORD_PAGE_VERSION 1u
#define EDB_RECORD_PAGE_HEADER_SIZE 16u
#define EDB_RECORD_PAGE_SLOT_SIZE 4u

#define EDB_RECORD_PAGE_MAGIC_OFFSET 0u
#define EDB_RECORD_PAGE_VERSION_OFFSET 4u
#define EDB_RECORD_PAGE_COUNT_OFFSET 6u
#define EDB_RECORD_PAGE_FREE_START_OFFSET 8u
#define EDB_RECORD_PAGE_FREE_END_OFFSET 10u
#define EDB_RECORD_PAGE_FLAGS_OFFSET 12u

#define EDB_RECORD_PAGE_FLAGS_NONE 0u

#define EDB_RECORD_PAGE_MAX_RECORD_SIZE \
    (EDB_PAGE_SIZE - EDB_RECORD_PAGE_HEADER_SIZE \
                   - EDB_RECORD_PAGE_SLOT_SIZE)

typedef uint16_t edb_slot_id_t;

/* Lifecycle */

edb_result_t edb_record_page_init(
    EDB_PTR(edb_page_t, 1) page
);

/* Validation */

edb_result_t edb_record_page_validate(
    EDB_PTR(const edb_page_t, 1) page
);

/* Metadata */

edb_result_t edb_record_page_count(
    EDB_PTR(const edb_page_t, 1) page,
    EDB_PTR(uint16_t, 1) count
);

edb_result_t edb_record_page_free_space(
    EDB_PTR(const edb_page_t, 1) page,
    EDB_PTR(size_t, 1) size
);

/* Record operations */

edb_result_t edb_record_page_insert(
    EDB_PTR(edb_page_t, 1) page,
    EDB_PTR(const edb_record_t, 1) record,
    EDB_PTR(edb_slot_id_t, 1) slot_id
);

edb_result_t edb_record_page_get(
    EDB_PTR(const edb_page_t, 1) page,
    edb_slot_id_t slot_id,
    EDB_PTR(edb_record_t, 2) record
);

#endif /* EDB_RECORD_PAGE_H */