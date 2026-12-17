#ifndef EDB_RECORD_STORE_H
#define EDB_RECORD_STORE_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

#include "memory/pointer_types.h"
#include "pager/pager.h"
#include "record/record.h"
#include "record/record_page.h"

/* Record identifier */

typedef struct edb_record_id {
    edb_page_id_t page_id;
    edb_slot_id_t slot_id;
} edb_record_id_t;

/* Record store */

typedef struct edb_record_store edb_record_store_t;

/* Lifecycle */

edb_result_t edb_record_store_open(
    EDB_PTR(edb_pager_t, 1) pager,
    EDB_PTR(edb_record_store_t, 2) store
);

edb_result_t edb_record_store_close(
    EDB_PTR(edb_record_store_t, 1) store
);

/* Record operations */

edb_result_t edb_record_store_insert(
    EDB_PTR(edb_record_store_t, 1) store,
    EDB_PTR(const edb_record_t, 1) record,
    EDB_PTR(edb_record_id_t, 1) record_id
);

edb_result_t edb_record_store_get(
    EDB_PTR(edb_record_store_t, 1) store,
    edb_record_id_t record_id,
    EDB_PTR(edb_record_t, 2) record
);

/* Metadata */

edb_result_t edb_record_store_count(
    EDB_PTR(edb_record_store_t, 1) store,
    EDB_PTR(uint64_t, 1) count
);

/* Synchronization */

edb_result_t edb_record_store_flush(
    EDB_PTR(edb_record_store_t, 1) store
);

#endif /* EDB_RECORD_STORE_H */