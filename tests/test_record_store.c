#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/value.h"
#include "pager/page_type.h"
#include "pager/pager.h"
#include "record/record.h"
#include "record/record_store.h"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

#define TEST_PATH "test_record_store.edb"

typedef struct test_context {
    EDB_PTR(edb_storage_t, 1) storage;
    EDB_PTR(edb_pager_t, 1) pager;
    EDB_PTR(edb_record_store_t, 1) store;

    edb_file_header_t header;
} test_context_t;

/* Test fixtures */

static void setup(EDB_PTR(test_context_t, 1) context) {
    remove(TEST_PATH);

    memset(context, 0, sizeof(*context));

    CHECK(edb_storage_open(TEST_PATH, &context->storage) == EDB_OK);

    CHECK(edb_file_header_init(&context->header) == EDB_OK);

    uint8_t page[EDB_PAGE_SIZE] = {0};

    CHECK(edb_file_header_encode(&context->header, page, sizeof(page)) == EDB_OK);

    CHECK(edb_storage_write(context->storage, 0, page, sizeof(page)) == EDB_OK);

    CHECK(edb_storage_flush(context->storage) == EDB_OK);

    CHECK(edb_pager_open(context->storage, &context->header, &context->pager) == EDB_OK);

    CHECK(edb_record_store_open(context->pager, &context->store) == EDB_OK);
}

static void close_context(EDB_PTR(test_context_t, 1) context) {
    CHECK(edb_record_store_close(context->store) == EDB_OK);

    CHECK(edb_pager_close(context->pager) == EDB_OK);

    CHECK(edb_storage_close(context->storage) == EDB_OK);

    context->store = NULL;
    context->pager = NULL;
    context->storage = NULL;
}

static void reopen_context(EDB_PTR(test_context_t, 1) context) {
    memset(context, 0, sizeof(*context));

    CHECK(edb_storage_open(TEST_PATH, &context->storage) == EDB_OK);

    CHECK(edb_file_header_read(context->storage, &context->header) == EDB_OK);

    CHECK(edb_pager_open(context->storage, &context->header, &context->pager) == EDB_OK);

    CHECK(edb_record_store_open(context->pager, &context->store) == EDB_OK);
}

static void teardown(EDB_PTR(test_context_t, 1) context) {
    close_context(context);

    CHECK(remove(TEST_PATH) == 0);
}

/* Record helpers */

static EDB_PTR(edb_record_t, 1) create_record(int64_t integer, EDB_PTR(const char, 1) text) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    edb_value_t value;

    CHECK(edb_record_create(3, &record) == EDB_OK);

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_set_integer(&value, integer) == EDB_OK);

    CHECK(edb_record_set(record, 0, &value) == EDB_OK);

    CHECK(edb_value_set_text(&value, text, strlen(text)) == EDB_OK);

    CHECK(edb_record_set(record, 1, &value) == EDB_OK);

    CHECK(edb_record_set_null(record, 2) == EDB_OK);

    CHECK(edb_value_destroy(&value) == EDB_OK);

    return record;
}

static EDB_PTR(edb_record_t, 1) create_blob_record(size_t size) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    uint8_t buffer[EDB_PAGE_SIZE];

    edb_value_t value;

    CHECK(size <= sizeof(buffer));

    memset(buffer, 0xAB, size);

    CHECK(edb_record_create(1, &record) == EDB_OK);

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_set_blob(&value, buffer, size) == EDB_OK);

    CHECK(edb_record_set_move(record, 0, &value) == EDB_OK);

    CHECK(edb_value_destroy(&value) == EDB_OK);

    return record;
}

static void verify_record(EDB_PTR(const edb_record_t, 1) record, int64_t expected_integer,
                          EDB_PTR(const char, 1) expected_text) {
    EDB_PTR(const edb_value_t, 1) value = NULL;

    int64_t integer = 0;

    EDB_PTR(const char, 1) text = NULL;

    size_t text_size = 0;

    CHECK(edb_record_column_count(record) == 3);

    /* INTEGER */

    CHECK(edb_record_get(record, 0, &value) == EDB_OK);

    CHECK(edb_value_get_integer(value, &integer) == EDB_OK);

    CHECK(integer == expected_integer);

    /* TEXT */

    CHECK(edb_record_get(record, 1, &value) == EDB_OK);

    CHECK(edb_value_get_text(value, &text, &text_size) == EDB_OK);

    CHECK(text_size == strlen(expected_text));

    CHECK(memcmp(text, expected_text, text_size) == 0);

    /* NULL */

    CHECK(edb_record_get(record, 2, &value) == EDB_OK);

    CHECK(edb_value_is_null(value));
}

static void verify_blob_record(EDB_PTR(const edb_record_t, 1) record, size_t expected_size) {
    EDB_PTR(const edb_value_t, 1) value = NULL;
    EDB_PTR(const void, 1) data = NULL;

    size_t size = 0;

    CHECK(edb_record_column_count(record) == 1);

    CHECK(edb_record_get(record, 0, &value) == EDB_OK);

    CHECK(edb_value_get_blob(value, &data, &size) == EDB_OK);

    CHECK(size == expected_size);

    EDB_PTR(const uint8_t, 1) bytes = data;

    for (size_t i = 0; i < size; ++i) {
        CHECK(bytes[i] == 0xAB);
    }
}

/* Tests */

static void test_open_close(void) {
    test_context_t context;

    setup(&context);

    CHECK(context.store != NULL);

    teardown(&context);
}

static void test_empty_store(void) {
    test_context_t context;

    uint64_t count = 0;

    setup(&context);

    CHECK(edb_record_store_count(context.store, &count) == EDB_OK);

    CHECK(count == 0);

    CHECK(edb_pager_page_count(context.pager) == 1);

    teardown(&context);
}

static void test_insert_get(void) {
    test_context_t context;

    edb_record_id_t record_id = {0};

    EDB_PTR(edb_record_t, 1) loaded = NULL;

    setup(&context);

    EDB_PTR(edb_record_t, 1) original = create_record(42, "EunomiaDB");

    CHECK(edb_record_store_insert(context.store, original, &record_id) == EDB_OK);

    CHECK(record_id.page_id == 1);
    CHECK(record_id.slot_id == 0);

    /* Verify that the store does not borrow the record. */

    CHECK(edb_record_destroy(original) == EDB_OK);

    CHECK(edb_record_store_get(context.store, record_id, &loaded) == EDB_OK);

    verify_record(loaded, 42, "EunomiaDB");

    CHECK(edb_record_destroy(loaded) == EDB_OK);

    teardown(&context);
}

static void test_multiple_records(void) {
    test_context_t context;

    edb_record_id_t ids[10];

    setup(&context);

    for (size_t i = 0; i < 10; ++i) {
        EDB_PTR(edb_record_t, 1) record = create_record((int64_t)i, "Record");

        CHECK(edb_record_store_insert(context.store, record, &ids[i]) == EDB_OK);

        CHECK(edb_record_destroy(record) == EDB_OK);
    }

    for (size_t i = 0; i < 10; ++i) {
        EDB_PTR(edb_record_t, 1) record = NULL;

        CHECK(edb_record_store_get(context.store, ids[i], &record) == EDB_OK);

        verify_record(record, (int64_t)i, "Record");

        CHECK(edb_record_destroy(record) == EDB_OK);
    }

    uint64_t count = 0;

    CHECK(edb_record_store_count(context.store, &count) == EDB_OK);

    CHECK(count == 10);

    teardown(&context);
}

static void test_page_reuse(void) {
    test_context_t context;

    edb_record_id_t first = {0};
    edb_record_id_t second = {0};

    setup(&context);

    EDB_PTR(edb_record_t, 1) record = create_record(100, "Page reuse");

    CHECK(edb_record_store_insert(context.store, record, &first) == EDB_OK);

    CHECK(edb_record_store_insert(context.store, record, &second) == EDB_OK);

    CHECK(first.page_id == second.page_id);

    CHECK(first.slot_id == 0);
    CHECK(second.slot_id == 1);

    CHECK(edb_pager_page_count(context.pager) == 2);

    CHECK(edb_record_destroy(record) == EDB_OK);

    teardown(&context);
}

static void test_page_allocation(void) {
    test_context_t context;

    edb_record_id_t ids[3];

    setup(&context);

    EDB_PTR(edb_record_t, 1) record = create_blob_record(3000);

    for (size_t i = 0; i < 3; ++i) {
        CHECK(edb_record_store_insert(context.store, record, &ids[i]) == EDB_OK);

        CHECK(ids[i].page_id == (uint64_t)i + 1);
        CHECK(ids[i].slot_id == 0);
    }

    CHECK(edb_record_destroy(record) == EDB_OK);

    CHECK(edb_pager_page_count(context.pager) == 4);

    for (size_t i = 0; i < 3; ++i) {
        EDB_PTR(edb_record_t, 1) loaded = NULL;

        CHECK(edb_record_store_get(context.store, ids[i], &loaded) == EDB_OK);

        verify_blob_record(loaded, 3000);

        CHECK(edb_record_destroy(loaded) == EDB_OK);
    }

    uint64_t count = 0;

    CHECK(edb_record_store_count(context.store, &count) == EDB_OK);

    CHECK(count == 3);

    teardown(&context);
}

static void test_persistence(void) {
    test_context_t context;

    edb_record_id_t ids[3];
    edb_record_id_t new_id = {0};

    setup(&context);

    /* Insert records across multiple pages. */

    EDB_PTR(edb_record_t, 1) record = create_blob_record(3000);

    for (size_t i = 0; i < 3; ++i) {
        CHECK(edb_record_store_insert(context.store, record, &ids[i]) == EDB_OK);
    }

    CHECK(edb_record_destroy(record) == EDB_OK);

    CHECK(edb_record_store_flush(context.store) == EDB_OK);

    /* Close all resources. */

    close_context(&context);

    /* Reload the database from persistent storage. */

    reopen_context(&context);

    CHECK(context.header.page_count == 4);

    uint64_t count = 0;

    CHECK(edb_record_store_count(context.store, &count) == EDB_OK);

    CHECK(count == 3);

    /* Verify all previously inserted records. */

    for (size_t i = 0; i < 3; ++i) {
        EDB_PTR(edb_record_t, 1) loaded = NULL;

        CHECK(edb_record_store_get(context.store, ids[i], &loaded) == EDB_OK);

        verify_blob_record(loaded, 3000);

        CHECK(edb_record_destroy(loaded) == EDB_OK);
    }

    /* Verify insertion after reopening. */

    record = create_blob_record(3000);

    CHECK(edb_record_store_insert(context.store, record, &new_id) == EDB_OK);

    CHECK(edb_record_destroy(record) == EDB_OK);

    CHECK(new_id.page_id == 4);
    CHECK(new_id.slot_id == 0);

    CHECK(edb_pager_page_count(context.pager) == 5);

    CHECK(edb_record_store_count(context.store, &count) == EDB_OK);

    CHECK(count == 4);

    CHECK(edb_record_store_flush(context.store) == EDB_OK);

    /* Verify persistence of the additional record. */

    close_context(&context);

    reopen_context(&context);

    CHECK(context.header.page_count == 5);

    EDB_PTR(edb_record_t, 1) loaded = NULL;

    CHECK(edb_record_store_get(context.store, new_id, &loaded) == EDB_OK);

    verify_blob_record(loaded, 3000);

    CHECK(edb_record_destroy(loaded) == EDB_OK);

    CHECK(edb_record_store_count(context.store, &count) == EDB_OK);

    CHECK(count == 4);

    teardown(&context);
}

static void test_oversized_record(void) {
    test_context_t context;

    edb_record_id_t record_id = {0};

    setup(&context);

    EDB_PTR(edb_record_t, 1) record = create_blob_record(EDB_PAGE_SIZE);

    CHECK(edb_record_store_insert(context.store, record, &record_id) == EDB_ERROR_INVALID_ARG);

    /* No page should be allocated on rejection. */

    CHECK(edb_pager_page_count(context.pager) == 1);

    uint64_t count = 0;

    CHECK(edb_record_store_count(context.store, &count) == EDB_OK);

    CHECK(count == 0);

    CHECK(edb_record_destroy(record) == EDB_OK);

    teardown(&context);
}

static void test_invalid_record_id(void) {
    test_context_t context;

    EDB_PTR(edb_record_t, 1) loaded = NULL;

    edb_record_id_t valid_id = {0};

    edb_record_id_t invalid_id = {0};

    setup(&context);

    EDB_PTR(edb_record_t, 1) record = create_record(1, "Invalid ID");

    CHECK(edb_record_store_insert(context.store, record, &valid_id) == EDB_OK);

    /* Metadata page */

    invalid_id.page_id = EDB_METADATA_PAGE_ID;
    invalid_id.slot_id = 0;

    CHECK(edb_record_store_get(context.store, invalid_id, &loaded) == EDB_ERROR_INVALID_ARG);

    CHECK(loaded == NULL);

    /* Nonexistent page */

    invalid_id.page_id = 999;
    invalid_id.slot_id = 0;

    CHECK(edb_record_store_get(context.store, invalid_id, &loaded) == EDB_ERROR_NOT_FOUND);

    CHECK(loaded == NULL);

    /* Nonexistent slot */

    invalid_id.page_id = valid_id.page_id;
    invalid_id.slot_id = UINT16_MAX;

    CHECK(edb_record_store_get(context.store, invalid_id, &loaded) == EDB_ERROR_NOT_FOUND);

    CHECK(loaded == NULL);

    CHECK(edb_record_destroy(record) == EDB_OK);

    teardown(&context);
}

static void test_invalid_arguments(void) {
    test_context_t context;

    EDB_PTR(edb_record_store_t, 1) store = NULL;

    EDB_PTR(edb_record_t, 1) loaded = NULL;

    edb_record_id_t record_id = {0};

    uint64_t count = 0;

    setup(&context);

    EDB_PTR(edb_record_t, 1) record = create_record(1, "Invalid arguments");

    CHECK(edb_record_store_open(NULL, &store) == EDB_ERROR_INVALID_ARG);

    CHECK(store == NULL);

    CHECK(edb_record_store_open(context.pager, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_store_close(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_store_insert(NULL, record, &record_id) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_store_insert(context.store, NULL, &record_id) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_store_insert(context.store, record, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_store_get(NULL, record_id, &loaded) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_store_get(context.store, record_id, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_store_count(NULL, &count) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_store_count(context.store, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_store_flush(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_destroy(record) == EDB_OK);

    teardown(&context);
}

static void test_mixed_page_types(void) {
    test_context_t context;

    setup(&context);

    /* Allocate a synthetic schema page. */

    edb_page_t schema_page = {0};

    CHECK(edb_pager_allocate(context.pager, &schema_page) == EDB_OK);

    CHECK(schema_page.id == 1);

    memcpy(schema_page.data, EDB_PAGE_MAGIC_SCHEMA, EDB_PAGE_MAGIC_SIZE);

    CHECK(edb_pager_write(context.pager, &schema_page) == EDB_OK);

    /* Insert a record after the schema page. */

    EDB_PTR(edb_record_t, 1) record = create_record(42, "Mixed pages");

    edb_record_id_t record_id = {0};

    CHECK(edb_record_store_insert(context.store, record, &record_id) == EDB_OK);

    CHECK(record_id.page_id == 2);
    CHECK(record_id.slot_id == 0);

    CHECK(edb_record_destroy(record) == EDB_OK);

    /* Count only records. */

    uint64_t count = 0;

    CHECK(edb_record_store_count(context.store, &count) == EDB_OK);

    CHECK(count == 1);

    /* Read the record. */

    EDB_PTR(edb_record_t, 1) loaded = NULL;

    CHECK(edb_record_store_get(context.store, record_id, &loaded) == EDB_OK);

    verify_record(loaded, 42, "Mixed pages");

    CHECK(edb_record_destroy(loaded) == EDB_OK);

    loaded = NULL;

    /* Reject a schema page as a record location. */

    edb_record_id_t invalid_id = {0};

    invalid_id.page_id = schema_page.id;
    invalid_id.slot_id = 0;

    CHECK(edb_record_store_get(context.store, invalid_id, &loaded) == EDB_ERROR_TYPE_MISMATCH);

    CHECK(loaded == NULL);

    /* Ensure the schema page was not modified. */

    edb_page_t actual = {0};

    CHECK(edb_pager_read(context.pager, schema_page.id, &actual) == EDB_OK);

    CHECK(memcmp(schema_page.data, actual.data, EDB_PAGE_SIZE) == 0);

    /* Verify persistence. */

    CHECK(edb_record_store_flush(context.store) == EDB_OK);

    close_context(&context);
    reopen_context(&context);

    CHECK(edb_record_store_count(context.store, &count) == EDB_OK);

    CHECK(count == 1);

    CHECK(edb_record_store_get(context.store, record_id, &loaded) == EDB_OK);

    verify_record(loaded, 42, "Mixed pages");

    CHECK(edb_record_destroy(loaded) == EDB_OK);

    teardown(&context);
}

static void test_unknown_page_type(void) {
    test_context_t context;

    setup(&context);

    edb_page_t page = {0};

    CHECK(edb_pager_allocate(context.pager, &page) == EDB_OK);

    memcpy(page.data, "XXXX", 4);

    CHECK(edb_pager_write(context.pager, &page) == EDB_OK);

    uint64_t count = 999;

    CHECK(edb_record_store_count(context.store, &count) == EDB_ERROR_CORRUPTED);

    CHECK(count == 0);

    EDB_PTR(edb_record_t, 1) record = create_record(42, "Unknown page");

    edb_record_id_t record_id = {0};

    CHECK(edb_record_store_insert(context.store, record, &record_id) == EDB_ERROR_CORRUPTED);

    CHECK(record_id.page_id == EDB_METADATA_PAGE_ID);

    CHECK(edb_pager_page_count(context.pager) == 2);

    CHECK(edb_record_destroy(record) == EDB_OK);

    teardown(&context);
}
int main(void) {
    test_open_close();
    test_empty_store();
    test_insert_get();
    test_multiple_records();
    test_page_reuse();
    test_page_allocation();
    test_persistence();
    test_oversized_record();
    test_invalid_record_id();
    test_invalid_arguments();
    test_mixed_page_types();
    test_unknown_page_type();

    printf("All record store tests passed.\n");

    return EXIT_SUCCESS;
}