#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pager/page_type.h"
#include "record/record_page.h"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

/* Tests */

static void test_metadata_page(void) {
    edb_page_t page = {0};

    page.id = EDB_METADATA_PAGE_ID;

    edb_page_type_t type = EDB_PAGE_TYPE_UNKNOWN;

    CHECK(edb_page_get_type(&page, &type) == EDB_OK);

    CHECK(type == EDB_PAGE_TYPE_METADATA);
}

static void test_uninitialized_page(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    edb_page_type_t type = EDB_PAGE_TYPE_UNKNOWN;

    CHECK(edb_page_get_type(&page, &type) == EDB_OK);

    CHECK(type == EDB_PAGE_TYPE_UNINITIALIZED);
}

static void test_record_page(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    CHECK(edb_record_page_init(&page) == EDB_OK);

    edb_page_type_t type = EDB_PAGE_TYPE_UNKNOWN;

    CHECK(edb_page_get_type(&page, &type) == EDB_OK);

    CHECK(type == EDB_PAGE_TYPE_RECORD);

    CHECK(edb_record_page_validate(&page) == EDB_OK);
}

static void test_schema_page(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    memcpy(page.data, EDB_PAGE_MAGIC_SCHEMA, EDB_PAGE_MAGIC_SIZE);

    edb_page_type_t type = EDB_PAGE_TYPE_UNKNOWN;

    CHECK(edb_page_get_type(&page, &type) == EDB_OK);

    CHECK(type == EDB_PAGE_TYPE_SCHEMA);
}

static void test_unknown_page(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    memcpy(page.data, "XXXX", 4);

    edb_page_type_t type = EDB_PAGE_TYPE_RECORD;

    CHECK(edb_page_get_type(&page, &type) == EDB_ERROR_CORRUPTED);

    CHECK(type == EDB_PAGE_TYPE_UNKNOWN);
}

static void test_partially_zero_page(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    page.data[EDB_PAGE_SIZE - 1u] = 1;

    edb_page_type_t type = EDB_PAGE_TYPE_UNKNOWN;

    CHECK(edb_page_get_type(&page, &type) == EDB_ERROR_CORRUPTED);

    CHECK(type == EDB_PAGE_TYPE_UNKNOWN);
}

static void test_expected_type(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    CHECK(edb_record_page_init(&page) == EDB_OK);

    CHECK(edb_page_expect_type(&page, EDB_PAGE_TYPE_RECORD) == EDB_OK);

    CHECK(edb_page_expect_type(&page, EDB_PAGE_TYPE_SCHEMA) == EDB_ERROR_TYPE_MISMATCH);

    CHECK(edb_page_expect_type(&page, EDB_PAGE_TYPE_UNKNOWN) == EDB_ERROR_INVALID_ARG);
}

static void test_type_names(void) {
    CHECK(strcmp(edb_page_type_name(EDB_PAGE_TYPE_UNKNOWN), "UNKNOWN") == 0);

    CHECK(strcmp(edb_page_type_name(EDB_PAGE_TYPE_UNINITIALIZED), "UNINITIALIZED") == 0);

    CHECK(strcmp(edb_page_type_name(EDB_PAGE_TYPE_METADATA), "METADATA") == 0);

    CHECK(strcmp(edb_page_type_name(EDB_PAGE_TYPE_RECORD), "RECORD") == 0);

    CHECK(strcmp(edb_page_type_name(EDB_PAGE_TYPE_SCHEMA), "SCHEMA") == 0);

    CHECK(strcmp(edb_page_type_name((edb_page_type_t)999), "UNKNOWN") == 0);
}

static void test_identification_is_not_validation(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    memcpy(page.data, EDB_PAGE_MAGIC_RECORD, EDB_PAGE_MAGIC_SIZE);

    edb_page_type_t type = EDB_PAGE_TYPE_UNKNOWN;

    CHECK(edb_page_get_type(&page, &type) == EDB_OK);

    CHECK(type == EDB_PAGE_TYPE_RECORD);

    CHECK(edb_record_page_validate(&page) != EDB_OK);
}

static void test_invalid_arguments(void) {
    edb_page_t page = {0};

    page.id = EDB_FIRST_DATA_PAGE_ID;

    edb_page_type_t type = EDB_PAGE_TYPE_RECORD;

    CHECK(edb_page_get_type(NULL, &type) == EDB_ERROR_INVALID_ARG);

    CHECK(type == EDB_PAGE_TYPE_UNKNOWN);

    CHECK(edb_page_get_type(&page, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_page_expect_type(NULL, EDB_PAGE_TYPE_RECORD) == EDB_ERROR_INVALID_ARG);

    page.id = EDB_INVALID_PAGE_ID;

    CHECK(edb_page_get_type(&page, &type) == EDB_ERROR_INVALID_ARG);
}

int main(void) {
    test_metadata_page();
    test_uninitialized_page();
    test_record_page();
    test_schema_page();
    test_unknown_page();
    test_partially_zero_page();
    test_expected_type();
    test_type_names();
    test_identification_is_not_validation();
    test_invalid_arguments();

    printf("All page type tests passed.\n");

    return EXIT_SUCCESS;
}