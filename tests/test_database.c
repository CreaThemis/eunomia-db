
#include <edb/database.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "memory/pointer_types.h"
#include "pager/pager.h"
#include "schema/schema_store.h"
#include "storage/file_header.h"
#include "storage/storage.h"

#define TEST_DB_PATH "test_database.edb"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

typedef struct test_context {
    EDB_PTR(edb_storage_t, 1) storage;
    EDB_PTR(edb_pager_t, 1) pager;
    EDB_PTR(edb_schema_store_t, 1) store;

    edb_file_header_t header;
} test_context_t;

/* Test fixtures */

static void create_database(void) {
    remove(TEST_DB_PATH);

    EDB_PTR(edb_database_t, 1) db = NULL;

    CHECK(edb_open(TEST_DB_PATH, &db) == EDB_OK);
    CHECK(db != NULL);
    CHECK(edb_close(db) == EDB_OK);
}

static void open_context(EDB_PTR(test_context_t, 1) context) {
    memset(context, 0, sizeof(*context));

    CHECK(edb_storage_open(TEST_DB_PATH, &context->storage) == EDB_OK);

    CHECK(edb_file_header_read(context->storage, &context->header) == EDB_OK);

    CHECK(edb_pager_open(context->storage, &context->header, &context->pager) == EDB_OK);

    CHECK(edb_schema_store_open(context->pager, &context->store) == EDB_OK);
}

static void close_context(EDB_PTR(test_context_t, 1) context) {
    CHECK(edb_schema_store_close(context->store) == EDB_OK);
    CHECK(edb_pager_close(context->pager) == EDB_OK);
    CHECK(edb_storage_close(context->storage) == EDB_OK);

    context->store = NULL;
    context->pager = NULL;
    context->storage = NULL;
}

static EDB_PTR(edb_schema_t, 1) create_schema(void) {
    EDB_PTR(edb_schema_t, 1) schema = NULL;

    CHECK(edb_schema_create("users", &schema) == EDB_OK);

    CHECK(edb_schema_add_column(schema, "id", EDB_TYPE_INTEGER, EDB_COLUMN_FLAG_NOT_NULL) == EDB_OK);

    CHECK(edb_schema_add_column(schema, "name", EDB_TYPE_TEXT, EDB_COLUMN_FLAG_NONE) == EDB_OK);

    return schema;
}

/* Database lifecycle tests */

static void test_database_open_close(void) {
    create_database();

    CHECK(remove(TEST_DB_PATH) == 0);
}

static void test_database_reopen(void) {
    create_database();

    EDB_PTR(edb_database_t, 1) db = NULL;

    CHECK(edb_open(TEST_DB_PATH, &db) == EDB_OK);
    CHECK(db != NULL);
    CHECK(edb_close(db) == EDB_OK);

    CHECK(remove(TEST_DB_PATH) == 0);
}

static void test_invalid_arguments(void) {
    EDB_PTR(edb_database_t, 1) db = NULL;

    CHECK(edb_open(NULL, &db) == EDB_ERROR_INVALID_ARG);
    CHECK(db == NULL);

    CHECK(edb_open("", &db) == EDB_ERROR_INVALID_ARG);
    CHECK(db == NULL);

    CHECK(edb_open(TEST_DB_PATH, NULL) == EDB_ERROR_INVALID_ARG);
    CHECK(edb_close(NULL) == EDB_ERROR_INVALID_ARG);
}

/* Schema integration tests */

static void test_database_schema_root(void) {
    create_database();

    test_context_t context;

    open_context(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    CHECK(edb_schema_store_save_root(context.store, schema) == EDB_OK);

    const edb_page_id_t expected = context.header.schema_page;

    CHECK(expected != EDB_INVALID_PAGE_ID);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    close_context(&context);

    EDB_PTR(edb_database_t, 1) db = NULL;

    CHECK(edb_open(TEST_DB_PATH, &db) == EDB_OK);
    CHECK(db != NULL);
    CHECK(edb_close(db) == EDB_OK);

    /* Verify that opening the database preserves its root. */

    open_context(&context);

    CHECK(context.header.schema_page == expected);

    EDB_PTR(edb_schema_t, 1) loaded = NULL;

    CHECK(edb_schema_store_load_root(context.store, &loaded) == EDB_OK);

    CHECK(strcmp(edb_schema_name(loaded), "users") == 0);
    CHECK(edb_schema_column_count(loaded) == 2);

    CHECK(edb_schema_destroy(loaded) == EDB_OK);

    close_context(&context);

    CHECK(remove(TEST_DB_PATH) == 0);
}

static void test_database_invalid_schema_root(void) {
    create_database();

    test_context_t context;
    edb_page_t page;

    open_context(&context);

    CHECK(edb_pager_allocate(context.pager, &page) == EDB_OK);

    CHECK(edb_pager_set_schema_root(context.pager, page.id) == EDB_OK);

    close_context(&context);

    EDB_PTR(edb_database_t, 1) db = NULL;

    CHECK(edb_open(TEST_DB_PATH, &db) == EDB_ERROR_CORRUPTED);

    CHECK(db == NULL);

    CHECK(remove(TEST_DB_PATH) == 0);
}

static void test_database_corrupted_schema(void) {
    create_database();

    test_context_t context;

    open_context(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    CHECK(edb_schema_store_save_root(context.store, schema) == EDB_OK);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    edb_page_t page;

    CHECK(edb_pager_read(context.pager, context.header.schema_page, &page) == EDB_OK);

    /* Corrupt the schema page magic. */

    page.data[0] = 'X';

    CHECK(edb_pager_write(context.pager, &page) == EDB_OK);

    close_context(&context);

    EDB_PTR(edb_database_t, 1) db = NULL;

    CHECK(edb_open(TEST_DB_PATH, &db) == EDB_ERROR_CORRUPTED);

    CHECK(db == NULL);

    CHECK(remove(TEST_DB_PATH) == 0);
}

int main(void) {
    test_database_open_close();
    test_database_reopen();
    test_invalid_arguments();

    test_database_schema_root();
    test_database_invalid_schema_root();
    test_database_corrupted_schema();

    printf("All database tests passed.\n");

    return EXIT_SUCCESS;
}
