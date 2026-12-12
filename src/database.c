#include <edb/database.h>

#include <stdlib.h>

#include "storage/storage.h"

struct edb_database {
    edb_storage_t *storage;
};

edb_result_t edb_open(const char *path, edb_database_t **db) {
    if (db == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *db = NULL;

    if (path == NULL || path[0] == '\0') {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_database_t *instance = calloc(1, sizeof(*instance));

    if (instance == NULL) {
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    edb_result_t result = edb_storage_open(path, &instance->storage);

    if (result != EDB_OK) {
        free(instance);
        return result;
    }

    *db = instance;

    return EDB_OK;
}

edb_result_t edb_close(edb_database_t *db) {
    if (db == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_storage_close(db->storage);

    free(db);

    return result;
}