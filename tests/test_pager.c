#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/serialize.h"
#include "pager/pager.h"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

#define TEST_PATH "test_pager.edb"

typedef struct test_context {
    EDB_PTR(edb_storage_t, 1) storage;
    EDB_PTR(edb_pager_t, 1) pager;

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
}

static void close_context(EDB_PTR(test_context_t, 1) context) {
    CHECK(edb_pager_close(context->pager) == EDB_OK);

    CHECK(edb_storage_close(context->storage) == EDB_OK);

    context->pager = NULL;
    context->storage = NULL;
}

static void teardown(EDB_PTR(test_context_t, 1) context) {
    close_context(context);

    CHECK(remove(TEST_PATH) == 0);
}

/* Tests */

static void test_initialize(void) {
    test_context_t context;

    setup(&context);

    CHECK(edb_pager_page_count(context.pager) == 1);

    CHECK(edb_pager_page_size(context.pager) == 4096);

    teardown(&context);
}

static void test_allocate(void) {
    test_context_t context;
    edb_page_t page;

    setup(&context);

    CHECK(edb_pager_allocate(context.pager, &page) == EDB_OK);

    CHECK(page.id == 1);

    CHECK(edb_pager_page_count(context.pager) == 2);

    CHECK(context.header.page_count == 2);

    for (size_t i = 0; i < EDB_PAGE_SIZE; ++i) {
        CHECK(page.data[i] == 0);
    }

    uint64_t file_size = 0;

    CHECK(edb_storage_size(context.storage, &file_size) == EDB_OK);

    CHECK(file_size == UINT64_C(8192));

    teardown(&context);
}

static void test_multiple_pages(void) {
    test_context_t context;
    edb_page_t page;

    setup(&context);

    for (uint64_t i = 1; i <= 10; ++i) {
        CHECK(edb_pager_allocate(context.pager, &page) == EDB_OK);

        CHECK(page.id == i);
    }

    CHECK(edb_pager_page_count(context.pager) == 11);

    uint64_t file_size = 0;

    CHECK(edb_storage_size(context.storage, &file_size) == EDB_OK);

    CHECK(file_size == UINT64_C(45056));

    teardown(&context);
}

static void test_read_write(void) {
    test_context_t context;

    edb_page_t original;
    edb_page_t loaded;

    setup(&context);

    CHECK(edb_pager_allocate(context.pager, &original) == EDB_OK);

    const char message[] = "EunomiaDB Pager";

    memcpy(original.data, message, sizeof(message));

    CHECK(edb_pager_write(context.pager, &original) == EDB_OK);

    CHECK(edb_pager_read(context.pager, original.id, &loaded) == EDB_OK);

    CHECK(loaded.id == original.id);

    CHECK(memcmp(original.data, loaded.data, EDB_PAGE_SIZE) == 0);

    teardown(&context);
}

static void test_serialization(void) {
    test_context_t context;

    edb_page_t original;
    edb_page_t loaded;

    setup(&context);

    CHECK(edb_pager_allocate(context.pager, &original) == EDB_OK);

    const uint64_t expected = UINT64_C(0x0123456789ABCDEF);

    edb_write_u64_le(original.data, expected);

    CHECK(edb_pager_write(context.pager, &original) == EDB_OK);

    CHECK(edb_pager_read(context.pager, original.id, &loaded) == EDB_OK);

    CHECK(edb_read_u64_le(loaded.data) == expected);

    teardown(&context);
}

static void test_page_isolation(void) {
    test_context_t context;

    edb_page_t first;
    edb_page_t second;
    edb_page_t loaded;

    setup(&context);

    CHECK(edb_pager_allocate(context.pager, &first) == EDB_OK);

    CHECK(edb_pager_allocate(context.pager, &second) == EDB_OK);

    memset(first.data, 0xAA, EDB_PAGE_SIZE);
    memset(second.data, 0x55, EDB_PAGE_SIZE);

    CHECK(edb_pager_write(context.pager, &first) == EDB_OK);

    CHECK(edb_pager_write(context.pager, &second) == EDB_OK);

    CHECK(edb_pager_read(context.pager, first.id, &loaded) == EDB_OK);

    CHECK(memcmp(first.data, loaded.data, EDB_PAGE_SIZE) == 0);

    CHECK(edb_pager_read(context.pager, second.id, &loaded) == EDB_OK);

    CHECK(memcmp(second.data, loaded.data, EDB_PAGE_SIZE) == 0);

    teardown(&context);
}

static void test_persistence(void) {
    test_context_t context;

    edb_page_t original;
    edb_page_t loaded;

    setup(&context);

    CHECK(edb_pager_allocate(context.pager, &original) == EDB_OK);

    memset(original.data, 0xAB, EDB_PAGE_SIZE);

    CHECK(edb_pager_write(context.pager, &original) == EDB_OK);

    close_context(&context);

    CHECK(edb_storage_open(TEST_PATH, &context.storage) == EDB_OK);

    CHECK(edb_file_header_read(context.storage, &context.header) == EDB_OK);

    CHECK(edb_pager_open(context.storage, &context.header, &context.pager) == EDB_OK);

    CHECK(context.header.page_count == 2);

    CHECK(edb_pager_read(context.pager, original.id, &loaded) == EDB_OK);

    CHECK(memcmp(original.data, loaded.data, EDB_PAGE_SIZE) == 0);

    teardown(&context);
}

static void test_metadata_protection(void) {
    test_context_t context;
    edb_page_t page = {0};

    setup(&context);

    CHECK(edb_pager_read(context.pager, EDB_METADATA_PAGE_ID, &page) == EDB_ERROR_INVALID_ARG);

    page.id = EDB_METADATA_PAGE_ID;

    CHECK(edb_pager_write(context.pager, &page) == EDB_ERROR_INVALID_ARG);

    teardown(&context);
}

static void test_invalid_page(void) {
    test_context_t context;
    edb_page_t page = {0};

    setup(&context);

    CHECK(edb_pager_read(context.pager, 999, &page) == EDB_ERROR_NOT_FOUND);

    page.id = 999;

    CHECK(edb_pager_write(context.pager, &page) == EDB_ERROR_NOT_FOUND);

    teardown(&context);
}

static void test_invalid_arguments(void) {
    test_context_t context;

    setup(&context);

    CHECK(edb_pager_allocate(context.pager, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_pager_read(context.pager, 1, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_pager_write(context.pager, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_pager_close(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_pager_flush(NULL) == EDB_ERROR_INVALID_ARG);

    teardown(&context);
}
static void test_metadata_persistence(void) {
    test_context_t context;
    edb_page_t page;

    setup(&context);

    /* Allocate multiple pages. */

    for (uint64_t i = 1; i <= 10; ++i) {
        CHECK(edb_pager_allocate(context.pager, &page) == EDB_OK);

        CHECK(page.id == i);
    }

    CHECK(context.header.page_count == 11);

    /* Close all resources. */

    close_context(&context);

    /* Reopen the storage. */

    CHECK(edb_storage_open(TEST_PATH, &context.storage) == EDB_OK);

    /* Reload persistent metadata. */

    CHECK(edb_file_header_read(context.storage, &context.header) == EDB_OK);

    CHECK(context.header.format_version == EDB_FILE_FORMAT_VERSION);
    CHECK(context.header.page_size == EDB_PAGE_SIZE);
    CHECK(context.header.page_count == 11);
    CHECK(context.header.schema_page == EDB_INVALID_PAGE_ID);
    CHECK(context.header.free_page == EDB_INVALID_PAGE_ID);
    CHECK(context.header.flags == 0);

    /* Verify the physical file size. */

    uint64_t file_size = 0;

    CHECK(edb_storage_size(context.storage, &file_size) == EDB_OK);

    CHECK(file_size == UINT64_C(45056));

    /* Reinitialize the pager. */

    CHECK(edb_pager_open(context.storage, &context.header, &context.pager) == EDB_OK);

    CHECK(edb_pager_page_count(context.pager) == 11);

    /* Verify allocation continuity after reopening. */

    CHECK(edb_pager_allocate(context.pager, &page) == EDB_OK);

    CHECK(page.id == 11);
    CHECK(context.header.page_count == 12);
    CHECK(edb_pager_page_count(context.pager) == 12);

    teardown(&context);
}

static void test_schema_root_initialize(void) {
    test_context_t context;

    setup(&context);

    edb_page_id_t root_page_id = 0;

    CHECK(edb_pager_get_schema_root(context.pager, &root_page_id) == EDB_OK);

    CHECK(root_page_id == EDB_INVALID_PAGE_ID);

    teardown(&context);
}

static void test_schema_root_update(void) {
    test_context_t context;
    edb_page_t first;
    edb_page_t second;

    setup(&context);

    CHECK(edb_pager_allocate(context.pager, &first) == EDB_OK);
    CHECK(edb_pager_allocate(context.pager, &second) == EDB_OK);

    CHECK(edb_pager_set_schema_root(context.pager, first.id) == EDB_OK);

    CHECK(context.header.schema_page == first.id);

    edb_page_id_t root_page_id = EDB_INVALID_PAGE_ID;

    CHECK(edb_pager_get_schema_root(context.pager, &root_page_id) == EDB_OK);

    CHECK(root_page_id == first.id);

    CHECK(edb_pager_set_schema_root(context.pager, second.id) == EDB_OK);

    CHECK(context.header.schema_page == second.id);

    CHECK(edb_pager_get_schema_root(context.pager, &root_page_id) == EDB_OK);

    CHECK(root_page_id == second.id);

    teardown(&context);
}

static void test_schema_root_persistence(void) {
    test_context_t context;
    edb_page_t page;

    setup(&context);

    CHECK(edb_pager_allocate(context.pager, &page) == EDB_OK);

    const edb_page_id_t expected = page.id;

    CHECK(edb_pager_set_schema_root(context.pager, expected) == EDB_OK);

    close_context(&context);

    CHECK(edb_storage_open(TEST_PATH, &context.storage) == EDB_OK);

    CHECK(edb_file_header_read(context.storage, &context.header) == EDB_OK);

    CHECK(context.header.schema_page == expected);

    CHECK(edb_pager_open(context.storage, &context.header, &context.pager) == EDB_OK);

    edb_page_id_t root_page_id = EDB_INVALID_PAGE_ID;

    CHECK(edb_pager_get_schema_root(context.pager, &root_page_id) == EDB_OK);

    CHECK(root_page_id == expected);

    teardown(&context);
}
static void test_schema_root_clear(void) {
    test_context_t context;
    edb_page_t page;

    setup(&context);

    CHECK(edb_pager_allocate(context.pager, &page) == EDB_OK);

    CHECK(edb_pager_set_schema_root(context.pager, page.id) == EDB_OK);

    CHECK(edb_pager_set_schema_root(context.pager, EDB_INVALID_PAGE_ID) == EDB_OK);

    CHECK(context.header.schema_page == EDB_INVALID_PAGE_ID);

    close_context(&context);

    CHECK(edb_storage_open(TEST_PATH, &context.storage) == EDB_OK);

    CHECK(edb_file_header_read(context.storage, &context.header) == EDB_OK);

    CHECK(context.header.schema_page == EDB_INVALID_PAGE_ID);

    CHECK(edb_pager_open(context.storage, &context.header, &context.pager) == EDB_OK);

    teardown(&context);
}

static void test_schema_root_invalid_page(void) {
    test_context_t context;
    edb_page_t page;

    setup(&context);

    CHECK(edb_pager_allocate(context.pager, &page) == EDB_OK);

    CHECK(edb_pager_set_schema_root(context.pager, page.id) == EDB_OK);

    const edb_page_id_t expected = page.id;

    CHECK(edb_pager_set_schema_root(context.pager, EDB_METADATA_PAGE_ID) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_pager_set_schema_root(context.pager, 999) == EDB_ERROR_NOT_FOUND);

    CHECK(edb_pager_set_schema_root(context.pager, edb_pager_page_count(context.pager)) == EDB_ERROR_NOT_FOUND);

    CHECK(context.header.schema_page == expected);

    edb_file_header_t persisted;

    CHECK(edb_file_header_read(context.storage, &persisted) == EDB_OK);

    CHECK(persisted.schema_page == expected);

    teardown(&context);
}
static void test_schema_root_allocation_preservation(void) {
    test_context_t context;
    edb_page_t root;
    edb_page_t page;

    setup(&context);

    CHECK(edb_pager_allocate(context.pager, &root) == EDB_OK);

    CHECK(edb_pager_set_schema_root(context.pager, root.id) == EDB_OK);

    for (size_t i = 0; i < 10; ++i) {
        CHECK(edb_pager_allocate(context.pager, &page) == EDB_OK);

        CHECK(context.header.schema_page == root.id);
    }

    CHECK(edb_pager_page_count(context.pager) == 12);

    edb_file_header_t persisted;

    CHECK(edb_file_header_read(context.storage, &persisted) == EDB_OK);

    CHECK(persisted.page_count == 12);
    CHECK(persisted.schema_page == root.id);

    teardown(&context);
}
static void test_schema_root_invalid_arguments(void) {
    test_context_t context;

    setup(&context);

    edb_page_id_t root_page_id = 0;

    CHECK(edb_pager_get_schema_root(NULL, &root_page_id) == EDB_ERROR_INVALID_ARG);

    CHECK(root_page_id == EDB_INVALID_PAGE_ID);

    CHECK(edb_pager_get_schema_root(context.pager, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_pager_set_schema_root(NULL, EDB_INVALID_PAGE_ID) == EDB_ERROR_INVALID_ARG);

    teardown(&context);
}

int main(void) {
    test_initialize();
    test_allocate();
    test_multiple_pages();
    test_read_write();
    test_serialization();
    test_page_isolation();
    test_persistence();
    test_metadata_protection();
    test_metadata_persistence();
    test_invalid_page();
    test_invalid_arguments();
    test_schema_root_initialize();
    test_schema_root_update();
    test_schema_root_persistence();
    test_schema_root_clear();
    test_schema_root_invalid_page();
    test_schema_root_allocation_preservation();
    test_schema_root_invalid_arguments();

    printf("All pager tests passed.\n");

    return EXIT_SUCCESS;
}