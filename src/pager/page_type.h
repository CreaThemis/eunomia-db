#ifndef EDB_PAGE_TYPE_H
#define EDB_PAGE_TYPE_H

#include <edb/error.h>

#include "memory/pointer_types.h"
#include "pager/page.h"

/* Page magic identifiers */

#define EDB_PAGE_MAGIC_SIZE 4u

#define EDB_PAGE_MAGIC_RECORD "EDRP"
#define EDB_PAGE_MAGIC_SCHEMA "EDSP"

/* Logical page types */

typedef enum edb_page_type {
    EDB_PAGE_TYPE_UNKNOWN = 0,
    EDB_PAGE_TYPE_UNINITIALIZED = 1,
    EDB_PAGE_TYPE_METADATA = 2,
    EDB_PAGE_TYPE_RECORD = 3,
    EDB_PAGE_TYPE_SCHEMA = 4
} edb_page_type_t;

/* Page identification */

edb_result_t edb_page_get_type(
    EDB_PTR(const edb_page_t, 1) page,
    EDB_PTR(edb_page_type_t, 1) type
);

/* Type validation */

edb_result_t edb_page_expect_type(
    EDB_PTR(const edb_page_t, 1) page,
    edb_page_type_t expected
);

/* Type information */

EDB_PTR(const char, 1) edb_page_type_name(
    edb_page_type_t type
);

#endif /* EDB_PAGE_TYPE_H */