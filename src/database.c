#include <edb/database.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

struct edb_database {
    FILE *file;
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

    instance->file = fopen(path, "r+b");

    if (instance->file == NULL && errno == ENOENT) {
        instance->file = fopen(path, "a+b");
    }

    if (instance->file == NULL) {
        free(instance);
        return EDB_ERROR_IO;
    }

    *db = instance;

    return EDB_OK;
}

edb_result_t edb_close(edb_database_t *db) {
    if (db == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    int result = fclose(db->file);

    free(db);

    return result == 0 ? EDB_OK : EDB_ERROR_IO;
}