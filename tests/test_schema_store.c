#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/serialize.h"
#include "pager/pager.h"
#include "record/record_store.h"
#include "schema/schema.h"
#include "schema/schema_codec.h"
#include "schema/schema_page.h"
#include "schema/schema_store.h"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

#define TEST_PATH "test_schema_store.edb"

typedef struct test_context {
    EDB_PTR(edb_storage_t, 1) storage;
    EDB_PTR(edb_pager_t, 1) pager;
    EDB_PTR(edb_schema_store_t, 1) store;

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

static void reopen_context(EDB_PTR(test_context_t, 1) context) {
    memset(context, 0, sizeof(*context));

    CHECK(edb_storage_open(TEST_PATH, &context->storage) == EDB_OK);

    CHECK(edb_file_header_read(context->storage, &context->header) == EDB_OK);

    CHECK(edb_pager_open(context->storage, &context->header, &context->pager) == EDB_OK);

    CHECK(edb_schema_store_open(context->pager, &context->store) == EDB_OK);
}

static void teardown(EDB_PTR(test_context_t, 1) context) {
    close_context(context);

    CHECK(remove(TEST_PATH) == 0);
}

/* Schema helpers */

static EDB_PTR(edb_schema_t, 1) create_schema(void) {
    EDB_PTR(edb_schema_t, 1) schema = NULL;

    CHECK(edb_schema_create("users", &schema) == EDB_OK);

    CHECK(edb_schema_add_column(schema, "id", EDB_TYPE_INTEGER, EDB_COLUMN_FLAG_NOT_NULL) == EDB_OK);

    CHECK(edb_schema_add_column(schema, "name", EDB_TYPE_TEXT, EDB_COLUMN_FLAG_NOT_NULL) == EDB_OK);

    CHECK(edb_schema_add_column(schema, "score", EDB_TYPE_REAL, EDB_COLUMN_FLAG_NONE) == EDB_OK);

    CHECK(edb_schema_add_column(schema, "data", EDB_TYPE_BLOB, EDB_COLUMN_FLAG_NONE) == EDB_OK);

    return schema;
}

static EDB_PTR(edb_schema_t, 1) create_large_schema(size_t column_count) {
    EDB_PTR(edb_schema_t, 1) schema = NULL;

    char schema_name[EDB_SCHEMA_MAX_NAME_LENGTH + 1u];

    memset(schema_name, 'S', EDB_SCHEMA_MAX_NAME_LENGTH);

    schema_name[EDB_SCHEMA_MAX_NAME_LENGTH] = '\0';

    CHECK(edb_schema_create(schema_name, &schema) == EDB_OK);

    for (size_t i = 0; i < column_count; ++i) {
        char name[EDB_SCHEMA_MAX_NAME_LENGTH + 1u];

        memset(name, 'C', EDB_SCHEMA_MAX_NAME_LENGTH);

        name[EDB_SCHEMA_MAX_NAME_LENGTH] = '\0';

        char suffix[16];

        const int length = snprintf(suffix, sizeof(suffix), "%zu", i);

        CHECK(length > 0);
        CHECK((size_t)length < sizeof(suffix));

        memcpy(name + EDB_SCHEMA_MAX_NAME_LENGTH - (size_t)length, suffix, (size_t)length);

        CHECK(edb_schema_add_column(schema, name, EDB_TYPE_INTEGER, EDB_COLUMN_FLAG_NONE) == EDB_OK);
    }

    return schema;
}

static void verify_schema(EDB_PTR(const edb_schema_t, 1) expected, EDB_PTR(const edb_schema_t, 1) actual) {
    CHECK(actual != NULL);

    CHECK(strcmp(edb_schema_name(expected), edb_schema_name(actual)) == 0);

    const size_t count = edb_schema_column_count(expected);

    CHECK(edb_schema_column_count(actual) == count);

    for (size_t i = 0; i < count; ++i) {
        EDB_PTR(const edb_column_t, 1) left = NULL;
        EDB_PTR(const edb_column_t, 1) right = NULL;

        CHECK(edb_schema_get_column(expected, i, &left) == EDB_OK);

        CHECK(edb_schema_get_column(actual, i, &right) == EDB_OK);

        CHECK(strcmp(left->name, right->name) == 0);

        CHECK(left->type == right->type);
        CHECK(left->flags == right->flags);
    }
}

static edb_page_id_t save_schema(EDB_PTR(test_context_t, 1) context, EDB_PTR(const edb_schema_t, 1) schema) {
    edb_page_id_t root = EDB_INVALID_PAGE_ID;

    CHECK(edb_schema_store_save(context->store, schema, &root) == EDB_OK);

    CHECK(root != EDB_INVALID_PAGE_ID);
    CHECK(root != EDB_METADATA_PAGE_ID);

    return root;
}

static void verify_load(EDB_PTR(test_context_t, 1) context, edb_page_id_t root,
                        EDB_PTR(const edb_schema_t, 1) expected) {
    EDB_PTR(edb_schema_t, 1) loaded = NULL;

    CHECK(edb_schema_store_load(context->store, root, &loaded) == EDB_OK);

    verify_schema(expected, loaded);

    CHECK(edb_schema_destroy(loaded) == EDB_OK);
}

static void expect_load_error(EDB_PTR(test_context_t, 1) context, edb_page_id_t root, edb_result_t expected) {
    EDB_PTR(edb_schema_t, 1) loaded = NULL;

    CHECK(edb_schema_store_load(context->store, root, &loaded) == expected);

    CHECK(loaded == NULL);
}

/* Tests */

static void test_open_close(void) {
    test_context_t context;

    setup(&context);

    CHECK(context.store != NULL);

    CHECK(edb_pager_page_count(context.pager) == 1);

    teardown(&context);
}

static void test_single_page(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    const edb_page_id_t root = save_schema(&context, schema);

    CHECK(root == 1);

    CHECK(edb_pager_page_count(context.pager) == 2);

    verify_load(&context, root, schema);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

static void test_multi_page(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_large_schema(32);

    size_t encoded_size = 0;

    CHECK(edb_schema_encoded_size(schema, &encoded_size) == EDB_OK);

    const size_t expected_pages =
        (encoded_size + EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE - 1u) / EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE;

    CHECK(expected_pages == 3);

    const edb_page_id_t root = save_schema(&context, schema);

    CHECK(root == 3);

    CHECK(edb_pager_page_count(context.pager) == expected_pages + 1u);

    verify_load(&context, root, schema);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

static void test_maximum_schema(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_large_schema(EDB_SCHEMA_MAX_COLUMNS);

    size_t encoded_size = 0;

    CHECK(edb_schema_encoded_size(schema, &encoded_size) == EDB_OK);

    CHECK(encoded_size == EDB_SCHEMA_MAX_ENCODED_SIZE);

    const edb_page_id_t root = save_schema(&context, schema);

    CHECK(root == EDB_SCHEMA_PAGE_MAX_CHAIN_LENGTH);

    CHECK(edb_pager_page_count(context.pager) == EDB_SCHEMA_PAGE_MAX_CHAIN_LENGTH + 1u);

    verify_load(&context, root, schema);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

static void test_persistence(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_large_schema(32);

    const edb_page_id_t root = save_schema(&context, schema);

    CHECK(edb_schema_store_flush(context.store) == EDB_OK);

    close_context(&context);

    reopen_context(&context);

    CHECK(context.header.page_count == 4);

    verify_load(&context, root, schema);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

static void test_multiple_schemas(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) first = create_schema();

    EDB_PTR(edb_schema_t, 1) second = create_large_schema(32);

    const edb_page_id_t first_root = save_schema(&context, first);

    const edb_page_id_t second_root = save_schema(&context, second);

    CHECK(first_root != second_root);

    CHECK(edb_pager_page_count(context.pager) == 5);

    verify_load(&context, first_root, first);
    verify_load(&context, second_root, second);

    close_context(&context);
    reopen_context(&context);

    verify_load(&context, first_root, first);
    verify_load(&context, second_root, second);

    CHECK(edb_schema_destroy(first) == EDB_OK);
    CHECK(edb_schema_destroy(second) == EDB_OK);

    teardown(&context);
}

static void test_mixed_pages(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_record_store_t, 1) records = NULL;

    CHECK(edb_record_store_open(context.pager, &records) == EDB_OK);

    EDB_PTR(edb_schema_t, 1) schema = create_large_schema(32);

    const edb_page_id_t root = save_schema(&context, schema);

    EDB_PTR(edb_record_t, 1) record = NULL;

    CHECK(edb_record_create(1, &record) == EDB_OK);

    edb_record_id_t record_id = {0};

    CHECK(edb_record_store_insert(records, record, &record_id) == EDB_OK);

    CHECK(record_id.page_id == 4);

    CHECK(edb_record_destroy(record) == EDB_OK);

    uint64_t count = 0;

    CHECK(edb_record_store_count(records, &count) == EDB_OK);

    CHECK(count == 1);

    verify_load(&context, root, schema);

    expect_load_error(&context, record_id.page_id, EDB_ERROR_TYPE_MISMATCH);

    CHECK(edb_record_store_get(records, record_id, &record) == EDB_OK);

    CHECK(edb_record_column_count(record) == 1);

    CHECK(edb_record_destroy(record) == EDB_OK);

    CHECK(edb_record_store_close(records) == EDB_OK);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

static void test_invalid_root(void) {
    test_context_t context;

    setup(&context);

    expect_load_error(&context, EDB_METADATA_PAGE_ID, EDB_ERROR_INVALID_ARG);

    expect_load_error(&context, EDB_INVALID_PAGE_ID, EDB_ERROR_INVALID_ARG);

    expect_load_error(&context, 999, EDB_ERROR_NOT_FOUND);

    teardown(&context);
}

static void test_non_root_page(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_large_schema(32);

    const edb_page_id_t root = save_schema(&context, schema);

    edb_page_t page = {0};

    CHECK(edb_pager_read(context.pager, root, &page) == EDB_OK);

    edb_schema_page_header_t header = {0};

    CHECK(edb_schema_page_get_header(&page, &header) == EDB_OK);

    expect_load_error(&context, header.next_page_id, EDB_ERROR_CORRUPTED);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

static void test_circular_chain(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_large_schema(32);

    const edb_page_id_t root = save_schema(&context, schema);

    edb_page_t page = {0};

    CHECK(edb_pager_read(context.pager, root, &page) == EDB_OK);

    edb_schema_page_header_t header = {0};

    CHECK(edb_schema_page_get_header(&page, &header) == EDB_OK);

    const edb_page_id_t middle = header.next_page_id;

    CHECK(edb_pager_read(context.pager, middle, &page) == EDB_OK);

    /* FIRST -> MIDDLE -> FIRST */

    edb_write_u64_le(page.data + EDB_SCHEMA_PAGE_NEXT_OFFSET, root);

    CHECK(edb_pager_write(context.pager, &page) == EDB_OK);

    expect_load_error(&context, root, EDB_ERROR_CORRUPTED);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

static void test_broken_chain(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_large_schema(32);

    const edb_page_id_t root = save_schema(&context, schema);

    edb_page_t page = {0};

    CHECK(edb_pager_read(context.pager, root, &page) == EDB_OK);

    edb_write_u64_le(page.data + EDB_SCHEMA_PAGE_NEXT_OFFSET, 999);

    CHECK(edb_pager_write(context.pager, &page) == EDB_OK);

    expect_load_error(&context, root, EDB_ERROR_CORRUPTED);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

static void test_invalid_sequence(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_large_schema(32);

    const edb_page_id_t root = save_schema(&context, schema);

    edb_page_t page = {0};

    CHECK(edb_pager_read(context.pager, root, &page) == EDB_OK);

    edb_schema_page_header_t header = {0};

    CHECK(edb_schema_page_get_header(&page, &header) == EDB_OK);

    CHECK(edb_pager_read(context.pager, header.next_page_id, &page) == EDB_OK);

    edb_write_u32_le(page.data + EDB_SCHEMA_PAGE_SEQUENCE_OFFSET, UINT32_MAX);

    CHECK(edb_pager_write(context.pager, &page) == EDB_OK);

    expect_load_error(&context, root, EDB_ERROR_CORRUPTED);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

static void test_invalid_total_size(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_large_schema(32);

    const edb_page_id_t root = save_schema(&context, schema);

    edb_page_t page = {0};

    CHECK(edb_pager_read(context.pager, root, &page) == EDB_OK);

    edb_schema_page_header_t header = {0};

    CHECK(edb_schema_page_get_header(&page, &header) == EDB_OK);

    const uint32_t total_size = header.total_size;

    CHECK(edb_pager_read(context.pager, header.next_page_id, &page) == EDB_OK);

    /*
     * Keep the middle page locally valid,
     * but make its total size inconsistent
     * with the root page.
     */

    edb_write_u32_le(page.data + EDB_SCHEMA_PAGE_TOTAL_SIZE_OFFSET, total_size + 1u);

    CHECK(edb_schema_page_validate(&page) == EDB_OK);

    CHECK(edb_pager_write(context.pager, &page) == EDB_OK);

    expect_load_error(&context, root, EDB_ERROR_CORRUPTED);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

static void test_corrupted_payload(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    const edb_page_id_t root = save_schema(&context, schema);

    edb_page_t page = {0};

    CHECK(edb_pager_read(context.pager, root, &page) == EDB_OK);

    /* Corrupt the embedded schema codec magic. */

    page.data[EDB_SCHEMA_PAGE_PAYLOAD_OFFSET] = 'X';

    CHECK(edb_schema_page_validate(&page) == EDB_OK);

    CHECK(edb_pager_write(context.pager, &page) == EDB_OK);

    expect_load_error(&context, root, EDB_ERROR_CORRUPTED);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

static void test_invalid_schema(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = NULL;

    CHECK(edb_schema_create("empty", &schema) == EDB_OK);

    edb_page_id_t root = 999;

    CHECK(edb_schema_store_save(context.store, schema, &root) == EDB_ERROR_CONSTRAINT);

    CHECK(root == EDB_INVALID_PAGE_ID);

    CHECK(edb_pager_page_count(context.pager) == 1);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

static void test_invalid_arguments(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_store_t, 1) store = NULL;

    EDB_PTR(edb_schema_t, 1) loaded = NULL;

    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    edb_page_id_t root = EDB_INVALID_PAGE_ID;

    CHECK(edb_schema_store_open(NULL, &store) == EDB_ERROR_INVALID_ARG);

    CHECK(store == NULL);

    CHECK(edb_schema_store_open(context.pager, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_store_close(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_store_save(NULL, schema, &root) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_store_save(context.store, NULL, &root) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_store_save(context.store, schema, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_store_load(NULL, 1, &loaded) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_store_load(context.store, 1, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_store_flush(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}
static void test_root_not_found(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = NULL;

    CHECK(edb_schema_store_load_root(context.store, &schema) == EDB_ERROR_NOT_FOUND);

    CHECK(schema == NULL);

    teardown(&context);
}

static void test_save_load_root(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) original = create_schema();
    EDB_PTR(edb_schema_t, 1) loaded = NULL;

    CHECK(edb_schema_store_save_root(context.store, original) == EDB_OK);

    CHECK(context.header.schema_page != EDB_INVALID_PAGE_ID);

    CHECK(edb_schema_store_load_root(context.store, &loaded) == EDB_OK);

    CHECK(loaded != NULL);

    verify_schema(original, loaded);

    CHECK(edb_schema_destroy(loaded) == EDB_OK);
    CHECK(edb_schema_destroy(original) == EDB_OK);

    teardown(&context);
}
static void test_root_multi_page_persistence(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) original = create_large_schema(32);

    CHECK(edb_schema_store_save_root(context.store, original) == EDB_OK);

    const edb_page_id_t expected = context.header.schema_page;

    CHECK(expected != EDB_INVALID_PAGE_ID);
    CHECK(edb_pager_page_count(context.pager) > 2);

    close_context(&context);
    reopen_context(&context);

    CHECK(context.header.schema_page == expected);

    EDB_PTR(edb_schema_t, 1) loaded = NULL;

    CHECK(edb_schema_store_load_root(context.store, &loaded) == EDB_OK);

    verify_schema(original, loaded);

    CHECK(edb_schema_destroy(loaded) == EDB_OK);
    CHECK(edb_schema_destroy(original) == EDB_OK);

    teardown(&context);
}
static void test_root_replacement(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) first = create_schema();
    EDB_PTR(edb_schema_t, 1) second = create_large_schema(32);
    EDB_PTR(edb_schema_t, 1) loaded = NULL;

    CHECK(edb_schema_store_save_root(context.store, first) == EDB_OK);

    const edb_page_id_t first_root = context.header.schema_page;

    CHECK(edb_schema_store_save_root(context.store, second) == EDB_OK);

    const edb_page_id_t second_root = context.header.schema_page;

    CHECK(first_root != second_root);

    close_context(&context);
    reopen_context(&context);

    CHECK(context.header.schema_page == second_root);

    CHECK(edb_schema_store_load_root(context.store, &loaded) == EDB_OK);

    verify_schema(second, loaded);

    CHECK(edb_schema_destroy(loaded) == EDB_OK);

    loaded = NULL;

    /* Old schema pages remain readable. */

    CHECK(edb_schema_store_load(context.store, first_root, &loaded) == EDB_OK);

    verify_schema(first, loaded);

    CHECK(edb_schema_destroy(loaded) == EDB_OK);
    CHECK(edb_schema_destroy(first) == EDB_OK);
    CHECK(edb_schema_destroy(second) == EDB_OK);

    teardown(&context);
}
static void test_root_failed_save_preservation(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) original = create_schema();
    EDB_PTR(edb_schema_t, 1) invalid = NULL;
    EDB_PTR(edb_schema_t, 1) loaded = NULL;

    CHECK(edb_schema_store_save_root(context.store, original) == EDB_OK);

    const edb_page_id_t expected = context.header.schema_page;

    const uint64_t page_count = edb_pager_page_count(context.pager);

    CHECK(edb_schema_create("invalid", &invalid) == EDB_OK);

    /* A schema without columns cannot be persisted. */

    CHECK(edb_schema_store_save_root(context.store, invalid) == EDB_ERROR_CONSTRAINT);

    CHECK(context.header.schema_page == expected);

    CHECK(edb_pager_page_count(context.pager) == page_count);

    close_context(&context);
    reopen_context(&context);

    CHECK(context.header.schema_page == expected);

    CHECK(edb_schema_store_load_root(context.store, &loaded) == EDB_OK);

    verify_schema(original, loaded);

    CHECK(edb_schema_destroy(loaded) == EDB_OK);
    CHECK(edb_schema_destroy(invalid) == EDB_OK);
    CHECK(edb_schema_destroy(original) == EDB_OK);

    teardown(&context);
}
static void test_root_corrupted_reference(void) {
    test_context_t context;
    edb_page_t page;

    setup(&context);

    CHECK(edb_pager_allocate(context.pager, &page) == EDB_OK);

    /* Publish an uninitialized page as the root. */

    CHECK(edb_pager_set_schema_root(context.pager, page.id) == EDB_OK);

    EDB_PTR(edb_schema_t, 1) loaded = NULL;

    CHECK(edb_schema_store_load_root(context.store, &loaded) == EDB_ERROR_CORRUPTED);

    CHECK(loaded == NULL);

    teardown(&context);
}
static void test_root_invalid_arguments(void) {
    test_context_t context;

    setup(&context);

    EDB_PTR(edb_schema_t, 1) schema = create_schema();
    EDB_PTR(edb_schema_t, 1) loaded = NULL;

    CHECK(edb_schema_store_save_root(NULL, schema) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_store_save_root(context.store, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_store_load_root(NULL, &loaded) == EDB_ERROR_INVALID_ARG);

    CHECK(loaded == NULL);

    CHECK(edb_schema_store_load_root(context.store, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_destroy(schema) == EDB_OK);

    teardown(&context);
}

int main(void) {
    test_open_close();
    test_single_page();
    test_multi_page();
    test_maximum_schema();
    test_persistence();
    test_multiple_schemas();
    test_mixed_pages();
    test_invalid_root();
    test_non_root_page();
    test_circular_chain();
    test_broken_chain();
    test_invalid_sequence();
    test_invalid_total_size();
    test_corrupted_payload();
    test_invalid_schema();
    test_invalid_arguments();
    test_root_not_found();
    test_save_load_root();
    test_root_multi_page_persistence();
    test_root_replacement();
    test_root_failed_save_preservation();
    test_root_corrupted_reference();
    test_root_invalid_arguments();

    printf("All schema store tests passed.\n");

    return EXIT_SUCCESS;
}