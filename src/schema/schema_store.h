#ifndef EDB_SCHEMA_STORE_H
#define EDB_SCHEMA_STORE_H

#include <edb/error.h>

#include "memory/pointer_types.h"
#include "pager/pager.h"
#include "schema/schema.h"

typedef struct edb_schema_store edb_schema_store_t;

/* Lifecycle */

edb_result_t edb_schema_store_open(EDB_PTR(edb_pager_t, 1) pager, EDB_PTR(edb_schema_store_t, 2) store);

edb_result_t edb_schema_store_close(EDB_PTR(edb_schema_store_t, 1) store);

/* Schema operations */

edb_result_t edb_schema_store_save(EDB_PTR(edb_schema_store_t, 1) store, EDB_PTR(const edb_schema_t, 1) schema,
                                   EDB_PTR(edb_page_id_t, 1) root_page_id);

edb_result_t edb_schema_store_load(EDB_PTR(edb_schema_store_t, 1) store, edb_page_id_t root_page_id,
                                   EDB_PTR(edb_schema_t, 2) schema);

/* Synchronization */

edb_result_t edb_schema_store_flush(EDB_PTR(edb_schema_store_t, 1) store);

/* Persistent root operations */

edb_result_t edb_schema_store_save_root(EDB_PTR(edb_schema_store_t, 1) store, EDB_PTR(const edb_schema_t, 1) schema);

edb_result_t edb_schema_store_load_root(EDB_PTR(edb_schema_store_t, 1) store, EDB_PTR(edb_schema_t, 2) schema);
#endif /* EDB_SCHEMA_STORE_H */