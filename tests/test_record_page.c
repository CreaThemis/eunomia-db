#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/serialize.h"
#include "record/record_codec.h"
#include "record/record_page.h"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

/* Initialization */

static void test_initialize(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    CHECK(edb_record_page_init(&page) == EDB_OK);
    CHECK(edb_record_page_validate(&page) == EDB_OK);

    CHECK(memcmp(page.data, "EDRP", 4) == 0);

    uint16_t count = 100;
    size_t free_space = 0;

    CHECK(edb_record_page_count(&page, &count) == EDB_OK);

    CHECK(count == 0);

    CHECK(edb_record_page_free_space(&page, &free_space) == EDB_OK);

    CHECK(free_space == EDB_PAGE_SIZE - EDB_RECORD_PAGE_HEADER_SIZE);
}

/* Multiple records */

static void test_multiple_records(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    CHECK(edb_record_page_init(&page) == EDB_OK);

    EDB_PTR(edb_record_t, 1) record = NULL;

    CHECK(edb_record_create(0, &record) == EDB_OK);

    for (uint16_t i = 0; i < 10; ++i) {
        edb_slot_id_t slot_id = 0;

        CHECK(edb_record_page_insert(&page, record, &slot_id) == EDB_OK);

        CHECK(slot_id == i);
    }

    uint16_t count = 0;

    CHECK(edb_record_page_count(&page, &count) == EDB_OK);

    CHECK(count == 10);

    for (uint16_t i = 0; i < count; ++i) {
        EDB_PTR(edb_record_t, 1) decoded = NULL;

        CHECK(edb_record_page_get(&page, i, &decoded) == EDB_OK);

        CHECK(decoded != NULL);
        CHECK(edb_record_column_count(decoded) == 0);
        CHECK(edb_record_destroy(decoded) == EDB_OK);
    }

    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* Variable-length records */

static void test_variable_records(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    CHECK(edb_record_page_init(&page) == EDB_OK);

    for (size_t i = 1; i <= 16; ++i) {
        EDB_PTR(edb_record_t, 1) record = NULL;

        CHECK(edb_record_create(i, &record) == EDB_OK);

        edb_slot_id_t slot_id = 0;

        CHECK(edb_record_page_insert(&page, record, &slot_id) == EDB_OK);

        CHECK(slot_id == i - 1);

        CHECK(edb_record_destroy(record) == EDB_OK);
    }

    for (uint16_t i = 0; i < 16; ++i) {
        EDB_PTR(edb_record_t, 1) decoded = NULL;

        CHECK(edb_record_page_get(&page, i, &decoded) == EDB_OK);

        CHECK(edb_record_column_count(decoded) == (size_t)i + 1);

        CHECK(edb_record_destroy(decoded) == EDB_OK);
    }

    CHECK(edb_record_page_validate(&page) == EDB_OK);
}

/* Capacity */

static void test_page_full(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    CHECK(edb_record_page_init(&page) == EDB_OK);

    EDB_PTR(edb_record_t, 1) record = NULL;

    CHECK(edb_record_create(0, &record) == EDB_OK);

    size_t encoded_size = 0;

    CHECK(edb_record_encoded_size(record, &encoded_size) == EDB_OK);

    size_t capacity = (EDB_PAGE_SIZE - EDB_RECORD_PAGE_HEADER_SIZE) / (encoded_size + EDB_RECORD_PAGE_SLOT_SIZE);

    for (size_t i = 0; i < capacity; ++i) {
        edb_slot_id_t slot_id = 0;

        CHECK(edb_record_page_insert(&page, record, &slot_id) == EDB_OK);
    }

    edb_page_t snapshot = page;
    edb_slot_id_t slot_id = 0;

    CHECK(edb_record_page_insert(&page, record, &slot_id) == EDB_ERROR);

    CHECK(memcmp(page.data, snapshot.data, EDB_PAGE_SIZE) == 0);

    CHECK(edb_record_page_validate(&page) == EDB_OK);

    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* Corruption detection */

static void test_corrupted_page(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    CHECK(edb_record_page_init(&page) == EDB_OK);

    page.data[0] = 'X';

    CHECK(edb_record_page_validate(&page) == EDB_ERROR_CORRUPTED);

    CHECK(edb_record_page_init(&page) == EDB_OK);

    edb_write_u16_le(page.data + EDB_RECORD_PAGE_COUNT_OFFSET, UINT16_MAX);

    CHECK(edb_record_page_validate(&page) == EDB_ERROR_CORRUPTED);

    CHECK(edb_record_page_init(&page) == EDB_OK);

    edb_write_u16_le(page.data + EDB_RECORD_PAGE_FREE_END_OFFSET, 0);

    CHECK(edb_record_page_validate(&page) == EDB_ERROR_CORRUPTED);
}

/* Invalid arguments */

static void test_invalid_arguments(void) {
    edb_page_t page = {0};

    CHECK(edb_record_page_init(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_page_init(&page) == EDB_ERROR_INVALID_ARG);

    page.id = EDB_FIRST_DATA_PAGE_ID;

    CHECK(edb_record_page_init(&page) == EDB_OK);

    EDB_PTR(edb_record_t, 1) record = NULL;

    CHECK(edb_record_page_get(&page, 0, &record) == EDB_ERROR_NOT_FOUND);

    CHECK(record == NULL);

    CHECK(edb_record_page_get(&page, 0, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_page_count(&page, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_page_free_space(&page, NULL) == EDB_ERROR_INVALID_ARG);
}

int main(void) {
    test_initialize();
    test_multiple_records();
    test_variable_records();
    test_page_full();
    test_corrupted_page();
    test_invalid_arguments();

    printf("All record page tests passed.\n");

    return EXIT_SUCCESS;
}