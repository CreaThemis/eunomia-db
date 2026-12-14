#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "record/record.h"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

/* Test helpers */

static void check_integer(const edb_record_t *record, size_t index, int64_t expected) {
    const edb_value_t *value = NULL;
    int64_t actual = 0;

    CHECK(edb_record_get(record, index, &value) == EDB_OK);
    CHECK(edb_value_get_integer(value, &actual) == EDB_OK);
    CHECK(actual == expected);
}

static void check_text(const edb_record_t *record, size_t index, const char *expected) {
    const edb_value_t *value = NULL;
    const char *text = NULL;
    size_t size = 0;

    CHECK(edb_record_get(record, index, &value) == EDB_OK);
    CHECK(edb_value_get_text(value, &text, &size) == EDB_OK);
    CHECK(size == strlen(expected));
    CHECK(memcmp(text, expected, size) == 0);
}

static void check_null(const edb_record_t *record, size_t index) {
    const edb_value_t *value = NULL;

    CHECK(edb_record_get(record, index, &value) == EDB_OK);
    CHECK(edb_value_is_null(value));
}

/* Lifecycle */

static void test_create_destroy(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    CHECK(edb_record_create(4, &record) == EDB_OK);
    CHECK(record != NULL);
    CHECK(edb_record_column_count(record) == 4);
    CHECK(edb_record_validate(record) == EDB_OK);

    for (size_t i = 0; i < 4; ++i) {
        check_null(record, i);
    }

    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* Empty record */

static void test_empty_record(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    CHECK(edb_record_create(0, &record) == EDB_OK);
    CHECK(edb_record_column_count(record) == 0);
    CHECK(edb_record_validate(record) == EDB_OK);
    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* Column assignment */

static void test_set_get(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    edb_value_t value = {0};

    CHECK(edb_record_create(3, &record) == EDB_OK);

    CHECK(edb_value_set_integer(&value, 490) == EDB_OK);
    CHECK(edb_record_set(record, 0, &value) == EDB_OK);

    CHECK(edb_value_set_text(&value, "EunomiaDB", 9) == EDB_OK);
    CHECK(edb_record_set(record, 1, &value) == EDB_OK);

    CHECK(edb_value_destroy(&value) == EDB_OK);

    check_integer(record, 0, 490);
    check_text(record, 1, "EunomiaDB");
    check_null(record, 2);

    CHECK(edb_record_validate(record) == EDB_OK);
    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* Move assignment */

static void test_set_move(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    edb_value_t value = {0};

    CHECK(edb_record_create(1, &record) == EDB_OK);

    CHECK(edb_value_set_text(&value, "CreaThemis", 10) == EDB_OK);

    CHECK(edb_record_set_move(record, 0, &value) == EDB_OK);

    CHECK(edb_value_is_null(&value));

    check_text(record, 0, "CreaThemis");

    CHECK(edb_value_destroy(&value) == EDB_OK);
    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* NULL assignment */

static void test_set_null(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    edb_value_t value = {0};

    CHECK(edb_record_create(1, &record) == EDB_OK);
    CHECK(edb_value_set_integer(&value, 490) == EDB_OK);
    CHECK(edb_record_set(record, 0, &value) == EDB_OK);

    CHECK(edb_record_set_null(record, 0) == EDB_OK);

    check_null(record, 0);

    CHECK(edb_value_destroy(&value) == EDB_OK);
    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* Clear */

static void test_clear(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    edb_value_t value = {0};

    CHECK(edb_record_create(4, &record) == EDB_OK);
    CHECK(edb_value_set_text(&value, "Data", 4) == EDB_OK);

    for (size_t i = 0; i < 4; ++i) {
        CHECK(edb_record_set(record, i, &value) == EDB_OK);
    }

    CHECK(edb_record_clear(record) == EDB_OK);
    CHECK(edb_record_column_count(record) == 4);

    for (size_t i = 0; i < 4; ++i) {
        check_null(record, i);
    }

    CHECK(edb_value_destroy(&value) == EDB_OK);
    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* Deep copy */

static void test_copy(void) {
    EDB_PTR(edb_record_t, 1) source = NULL;
    EDB_PTR(edb_record_t, 1) destination = NULL;

    edb_value_t value = {0};

    CHECK(edb_record_create(2, &source) == EDB_OK);
    CHECK(edb_record_create(1, &destination) == EDB_OK);

    CHECK(edb_value_set_integer(&value, 490) == EDB_OK);
    CHECK(edb_record_set(source, 0, &value) == EDB_OK);

    CHECK(edb_value_set_text(&value, "Original", 8) == EDB_OK);
    CHECK(edb_record_set(source, 1, &value) == EDB_OK);

    CHECK(edb_record_copy(destination, source) == EDB_OK);
    CHECK(edb_record_column_count(destination) == 2);

    CHECK(edb_record_destroy(source) == EDB_OK);

    check_integer(destination, 0, 490);
    check_text(destination, 1, "Original");

    CHECK(edb_record_validate(destination) == EDB_OK);

    CHECK(edb_value_destroy(&value) == EDB_OK);
    CHECK(edb_record_destroy(destination) == EDB_OK);
}

/* Record ownership transfer */

static void test_move(void) {
    EDB_PTR(edb_record_t, 1) source = NULL;
    EDB_PTR(edb_record_t, 1) destination = NULL;

    edb_value_t value = {0};

    CHECK(edb_record_create(2, &source) == EDB_OK);
    CHECK(edb_record_create(1, &destination) == EDB_OK);

    CHECK(edb_value_set_text(&value, "Move", 4) == EDB_OK);
    CHECK(edb_record_set(source, 0, &value) == EDB_OK);
    CHECK(edb_record_set(destination, 0, &value) == EDB_OK);

    CHECK(edb_record_move(destination, source) == EDB_OK);

    CHECK(edb_record_column_count(source) == 0);
    CHECK(edb_record_column_count(destination) == 2);

    CHECK(edb_record_validate(source) == EDB_OK);
    CHECK(edb_record_validate(destination) == EDB_OK);

    CHECK(edb_record_destroy(source) == EDB_OK);

    check_text(destination, 0, "Move");
    check_null(destination, 1);

    CHECK(edb_value_destroy(&value) == EDB_OK);
    CHECK(edb_record_destroy(destination) == EDB_OK);
}

/* Self assignment */

static void test_self_assignment(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    edb_value_t value = {0};

    CHECK(edb_record_create(1, &record) == EDB_OK);

    CHECK(edb_value_set_integer(&value, 490) == EDB_OK);
    CHECK(edb_record_set(record, 0, &value) == EDB_OK);

    CHECK(edb_record_copy(record, record) == EDB_OK);
    CHECK(edb_record_move(record, record) == EDB_OK);

    check_integer(record, 0, 490);

    CHECK(edb_value_destroy(&value) == EDB_OK);
    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* Resize */

static void test_resize(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    edb_value_t value = {0};

    CHECK(edb_record_create(2, &record) == EDB_OK);

    CHECK(edb_value_set_integer(&value, 490) == EDB_OK);
    CHECK(edb_record_set(record, 0, &value) == EDB_OK);

    CHECK(edb_value_set_text(&value, "Resize", 6) == EDB_OK);
    CHECK(edb_record_set(record, 1, &value) == EDB_OK);

    CHECK(edb_record_resize(record, 5) == EDB_OK);
    CHECK(edb_record_column_count(record) == 5);

    check_integer(record, 0, 490);
    check_text(record, 1, "Resize");

    for (size_t i = 2; i < 5; ++i) {
        check_null(record, i);
    }

    CHECK(edb_record_resize(record, 1) == EDB_OK);
    CHECK(edb_record_column_count(record) == 1);

    check_integer(record, 0, 490);

    CHECK(edb_record_resize(record, 0) == EDB_OK);
    CHECK(edb_record_column_count(record) == 0);
    CHECK(edb_record_validate(record) == EDB_OK);

    CHECK(edb_record_resize(record, 3) == EDB_OK);

    for (size_t i = 0; i < 3; ++i) {
        check_null(record, i);
    }

    CHECK(edb_value_destroy(&value) == EDB_OK);
    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* Borrowed reference */

static void test_borrowed_reference(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    EDB_PTR(const edb_value_t, 1) borrowed = NULL;

    edb_value_t value = {0};

    CHECK(edb_record_create(2, &record) == EDB_OK);

    CHECK(edb_value_set_text(&value, "Borrowed", 8) == EDB_OK);
    CHECK(edb_record_set(record, 0, &value) == EDB_OK);

    CHECK(edb_record_get(record, 0, &borrowed) == EDB_OK);
    CHECK(borrowed != NULL);

    CHECK(edb_record_set(record, 1, borrowed) == EDB_OK);

    CHECK(edb_record_set_null(record, 0) == EDB_OK);

    check_null(record, 0);
    check_text(record, 1, "Borrowed");

    CHECK(edb_value_destroy(&value) == EDB_OK);
    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* Maximum column count */

static void test_maximum_columns(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    CHECK(edb_record_create(EDB_RECORD_MAX_COLUMNS, &record) == EDB_OK);

    CHECK(edb_record_column_count(record) == EDB_RECORD_MAX_COLUMNS);

    CHECK(edb_record_validate(record) == EDB_OK);

    check_null(record, EDB_RECORD_MAX_COLUMNS - 1);

    CHECK(edb_record_destroy(record) == EDB_OK);

    record = NULL;

    CHECK(edb_record_create(EDB_RECORD_MAX_COLUMNS + 1, &record) == EDB_ERROR_INVALID_ARG);

    CHECK(record == NULL);
}

/* Invalid arguments */

static void test_invalid_arguments(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;
    EDB_PTR(const edb_value_t, 1) borrowed = NULL;

    edb_value_t value = {0};

    CHECK(edb_record_create(1, NULL) == EDB_ERROR_INVALID_ARG);
    CHECK(edb_record_destroy(NULL) == EDB_ERROR_INVALID_ARG);
    CHECK(edb_record_validate(NULL) == EDB_ERROR_INVALID_ARG);
    CHECK(edb_record_clear(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_create(1, &record) == EDB_OK);

    CHECK(edb_record_get(record, 1, &borrowed) == EDB_ERROR_INVALID_ARG);
    CHECK(edb_record_get(record, 0, NULL) == EDB_ERROR_INVALID_ARG);
    CHECK(edb_record_set(record, 1, &value) == EDB_ERROR_INVALID_ARG);
    CHECK(edb_record_set(record, 0, NULL) == EDB_ERROR_INVALID_ARG);
    CHECK(edb_record_set_move(record, 1, &value) == EDB_ERROR_INVALID_ARG);
    CHECK(edb_record_set_null(record, 1) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_copy(record, NULL) == EDB_ERROR_INVALID_ARG);
    CHECK(edb_record_move(record, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_resize(record, EDB_RECORD_MAX_COLUMNS + 1) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_column_count(record) == 1);
    CHECK(edb_record_validate(record) == EDB_OK);

    CHECK(edb_value_destroy(&value) == EDB_OK);
    CHECK(edb_record_destroy(record) == EDB_OK);
}

int main(void) {
    test_create_destroy();
    test_empty_record();
    test_set_get();
    test_set_move();
    test_set_null();
    test_clear();
    test_copy();
    test_move();
    test_self_assignment();
    test_resize();
    test_borrowed_reference();
    test_maximum_columns();
    test_invalid_arguments();

    printf("All record tests passed.\n");

    return EXIT_SUCCESS;
}