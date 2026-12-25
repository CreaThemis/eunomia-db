#ifndef EDB_PAGER_H
#define EDB_PAGER_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

#include "memory/pointer_types.h"
#include "pager/page.h"
#include "storage/file_header.h"
#include "storage/storage.h"

typedef struct edb_pager edb_pager_t;

/* Lifecycle */

edb_result_t edb_pager_open(EDB_PTR(edb_storage_t, 1) storage, EDB_PTR(edb_file_header_t, 1) header,
                            EDB_PTR(edb_pager_t, 2) pager);

edb_result_t edb_pager_close(EDB_PTR(edb_pager_t, 1) pager);

/* Page operations */

edb_result_t edb_pager_read(EDB_PTR(edb_pager_t, 1) pager, edb_page_id_t page_id, EDB_PTR(edb_page_t, 1) page);

edb_result_t edb_pager_write(EDB_PTR(edb_pager_t, 1) pager, EDB_PTR(const edb_page_t, 1) page);

edb_result_t edb_pager_allocate(EDB_PTR(edb_pager_t, 1) pager, EDB_PTR(edb_page_t, 1) page);

/* Metadata */

uint64_t edb_pager_page_count(EDB_PTR(const edb_pager_t, 1) pager);

uint32_t edb_pager_page_size(EDB_PTR(const edb_pager_t, 1) pager);

/* Synchronization */

edb_result_t edb_pager_flush(EDB_PTR(edb_pager_t, 1) pager);
/* Schema root metadata */

edb_result_t edb_pager_get_schema_root(EDB_PTR(const edb_pager_t, 1) pager, EDB_PTR(edb_page_id_t, 1) root_page_id);

edb_result_t edb_pager_set_schema_root(EDB_PTR(edb_pager_t, 1) pager, edb_page_id_t root_page_id);
#endif /* EDB_PAGER_H */