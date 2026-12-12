#ifndef EDB_STORAGE_H
#define EDB_STORAGE_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

#include "memory/pointer_types.h"

typedef struct edb_storage edb_storage_t;

edb_result_t edb_storage_open(EDB_PTR(const char, 1) path, EDB_PTR(edb_storage_t, 2) storage);

edb_result_t edb_storage_close(EDB_PTR(edb_storage_t, 1) storage);

edb_result_t edb_storage_read(EDB_PTR(edb_storage_t, 1) storage, uint64_t offset, EDB_PTR(void, 1) buffer, size_t size);

edb_result_t edb_storage_write(EDB_PTR(edb_storage_t, 1) storage, uint64_t offset, EDB_PTR(const void, 1) buffer,
                               size_t size);

edb_result_t edb_storage_size(EDB_PTR(edb_storage_t, 1) storage, EDB_PTR(uint64_t, 1) size);

edb_result_t edb_storage_flush(EDB_PTR(edb_storage_t, 1) storage);

#endif /* EDB_STORAGE_H */