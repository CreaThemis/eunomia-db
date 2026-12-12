#ifndef EDB_STORAGE_H
#define EDB_STORAGE_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

typedef struct edb_storage edb_storage_t;

edb_result_t edb_storage_open(
    const char *path,
    edb_storage_t **storage
);

edb_result_t edb_storage_close(
    edb_storage_t *storage
);

edb_result_t edb_storage_read(
    edb_storage_t *storage,
    uint64_t offset,
    void *buffer,
    size_t size
);

edb_result_t edb_storage_write(
    edb_storage_t *storage,
    uint64_t offset,
    const void *buffer,
    size_t size
);

edb_result_t edb_storage_size(
    edb_storage_t *storage,
    uint64_t *size
);

edb_result_t edb_storage_flush(
    edb_storage_t *storage
);

#endif /* EDB_STORAGE_H */