#ifndef EDB_PAGE_H
#define EDB_PAGE_H

#include <stdint.h>

#include "storage/file_header.h"

#define EDB_PAGE_SIZE EDB_DEFAULT_PAGE_SIZE
#define EDB_METADATA_PAGE_ID UINT64_C(0)
#define EDB_FIRST_DATA_PAGE_ID UINT64_C(1)

typedef uint64_t edb_page_id_t;

typedef struct edb_page {
    edb_page_id_t id;
    uint8_t data[EDB_PAGE_SIZE];
} edb_page_t;

#endif /* EDB_PAGE_H */