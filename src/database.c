#include <edb/database.h>

#include <stdlib.h>

#include "memory/pointer_types.h"
#include "pager/pager.h"
#include "storage/file_header.h"
#include "storage/storage.h"

struct edb_database {
    EDB_PTR(edb_storage_t, 1) storage;
    EDB_PTR(edb_pager_t, 1) pager;

    edb_file_header_t header;
};

static edb_result_t edb_database_initialize(EDB_PTR(edb_database_t, 1) db) {
    edb_result_t result = edb_file_header_init(&db->header);

    if (result != EDB_OK) {
        return result;
    }

    uint8_t page[EDB_DEFAULT_PAGE_SIZE] = {0};

    result = edb_file_header_encode(&db->header, page, sizeof(page));

    if (result != EDB_OK) {
        return result;
    }

    result = edb_storage_write(db->storage, 0, page, sizeof(page));

    if (result != EDB_OK) {
        return result;
    }

    return edb_storage_flush(db->storage);
}

static edb_result_t edb_database_load(EDB_PTR(edb_database_t, 1) db, uint64_t file_size) {
    if (file_size < EDB_DEFAULT_PAGE_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    edb_result_t result = edb_file_header_read(db->storage, &db->header);

    if (result != EDB_OK) {
        return result;
    }

    if (file_size % db->header.page_size != 0) {
        return EDB_ERROR_CORRUPTED;
    }

    if (file_size / db->header.page_size != db->header.page_count) {
        return EDB_ERROR_CORRUPTED;
    }

    return EDB_OK;
}

edb_result_t edb_open(EDB_PTR(const char, 1) path, EDB_PTR(edb_database_t, 2) db) {
    if (db == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *db = NULL;

    if (path == NULL || path[0] == '\0') {
        return EDB_ERROR_INVALID_ARG;
    }

    EDB_PTR(edb_database_t, 1) instance = calloc(1, sizeof(*instance));

    if (instance == NULL) {
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    edb_result_t result = edb_storage_open(path, &instance->storage);

    if (result != EDB_OK) {
        free(instance);
        return result;
    }

    uint64_t file_size = 0;

    result = edb_storage_size(instance->storage, &file_size);

    if (result == EDB_OK) {
        if (file_size == 0) {
            result = edb_database_initialize(instance);
        } else {
            result = edb_database_load(instance, file_size);
        }
    }

    if (result == EDB_OK) {
        result = edb_pager_open(instance->storage, &instance->header, &instance->pager);
    }

    if (result != EDB_OK) {
        edb_storage_close(instance->storage);

        free(instance);

        return result;
    }

    *db = instance;

    return EDB_OK;
}

edb_result_t edb_close(EDB_PTR(edb_database_t, 1) db) {
    if (db == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t pager_result = edb_pager_close(db->pager);

    edb_result_t storage_result = edb_storage_close(db->storage);

    free(db);

    if (pager_result != EDB_OK) {
        return pager_result;
    }

    return storage_result;
}