#include <edb/database.h>

#include <stdlib.h>

#include "memory/pointer_types.h"
#include "pager/pager.h"
#include "record/record_store.h"
#include "schema/schema_store.h"
#include "storage/file_header.h"
#include "storage/storage.h"

struct edb_database {
    EDB_PTR(edb_storage_t, 1) storage;
    EDB_PTR(edb_pager_t, 1) pager;
    EDB_PTR(edb_record_store_t, 1) record_store;
    EDB_PTR(edb_schema_store_t, 1) schema_store;

    edb_file_header_t header;
};
/* Database initialization */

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

/* Existing database loading */

static edb_result_t edb_database_load(EDB_PTR(edb_database_t, 1) db, uint64_t file_size) {
    if (file_size < EDB_DEFAULT_PAGE_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    edb_result_t result = edb_file_header_read(db->storage, &db->header);

    if (result != EDB_OK) {
        return result;
    }

    if (db->header.page_size != EDB_DEFAULT_PAGE_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    if (file_size % db->header.page_size != 0) {
        return EDB_ERROR_CORRUPTED;
    }

    if (file_size / db->header.page_size != db->header.page_count) {
        return EDB_ERROR_CORRUPTED;
    }

    return EDB_OK;
}
/* Persistent schema validation */

static edb_result_t edb_database_validate_schema_root(EDB_PTR(edb_database_t, 1) db) {
    EDB_PTR(edb_schema_t, 1) schema = NULL;

    edb_result_t result = edb_schema_store_load_root(db->schema_store, &schema);

    if (result == EDB_ERROR_NOT_FOUND) {
        return EDB_OK;
    }

    if (result != EDB_OK) {
        return result;
    }

    return edb_schema_destroy(schema);
}
/* Internal resource cleanup */

static void edb_database_cleanup(EDB_PTR(edb_database_t, 1) db) {
    if (db == NULL) {
        return;
    }

    if (db->schema_store != NULL) {
        edb_schema_store_close(db->schema_store);
    }

    if (db->record_store != NULL) {
        edb_record_store_close(db->record_store);
    }

    if (db->pager != NULL) {
        edb_pager_close(db->pager);
    }

    if (db->storage != NULL) {
        edb_storage_close(db->storage);
    }

    free(db);
}

/* Database lifecycle */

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

    /* Open storage */

    edb_result_t result = edb_storage_open(path, &instance->storage);

    if (result != EDB_OK) {
        edb_database_cleanup(instance);
        return result;
    }

    /* Read database file size */

    uint64_t file_size = 0;

    result = edb_storage_size(instance->storage, &file_size);

    if (result != EDB_OK) {
        edb_database_cleanup(instance);
        return result;
    }

    /* Initialize or load database metadata */

    if (file_size == 0) {
        result = edb_database_initialize(instance);
    } else {
        result = edb_database_load(instance, file_size);
    }

    if (result != EDB_OK) {
        edb_database_cleanup(instance);
        return result;
    }

    /* Open pager */

    result = edb_pager_open(instance->storage, &instance->header, &instance->pager);

    if (result != EDB_OK) {
        edb_database_cleanup(instance);
        return result;
    }

    /* Open record store */

    result = edb_record_store_open(instance->pager, &instance->record_store);

    if (result != EDB_OK) {
        edb_database_cleanup(instance);
        return result;
    }
    /* Open schema store */

    result = edb_schema_store_open(instance->pager, &instance->schema_store);

    if (result != EDB_OK) {
        edb_database_cleanup(instance);

        return result;
    }

    /* Validate persistent schema root */

    result = edb_database_validate_schema_root(instance);

    if (result != EDB_OK) {
        edb_database_cleanup(instance);

        return result;
    }

    *db = instance;

    return EDB_OK;
}

edb_result_t edb_close(EDB_PTR(edb_database_t, 1) db) {
    if (db == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t schema_store_result = edb_schema_store_close(db->schema_store);

    edb_result_t record_store_result = edb_record_store_close(db->record_store);

    edb_result_t pager_result = edb_pager_close(db->pager);

    edb_result_t storage_result = edb_storage_close(db->storage);

    free(db);

    if (schema_store_result != EDB_OK) {
        return schema_store_result;
    }

    if (record_store_result != EDB_OK) {
        return record_store_result;
    }

    if (pager_result != EDB_OK) {
        return pager_result;
    }

    return storage_result;
}