#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/value.h"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

static void test_initialize(void) {
    edb_value_t value;

    CHECK(edb_value_init(&value) == EDB_OK);
    CHECK(edb_value_is_null(&value));
    CHECK(edb_value_type(&value) == EDB_TYPE_NULL);
    CHECK(edb_value_validate(&value) == EDB_OK);
    CHECK(edb_value_destroy(&value) == EDB_OK);
}

static void test_integer(void) {
    edb_value_t value;
    int64_t integer = 0;

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_set_integer(&value, INT64_MAX) == EDB_OK);

    CHECK(edb_value_get_integer(&value, &integer) == EDB_OK);

    CHECK(integer == INT64_MAX);

    CHECK(edb_value_set_integer(&value, INT64_MIN) == EDB_OK);

    CHECK(edb_value_get_integer(&value, &integer) == EDB_OK);

    CHECK(integer == INT64_MIN);

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

static void test_real(void) {
    edb_value_t value;
    double real = 0.0;

    CHECK(edb_value_init(&value) == EDB_OK);
    CHECK(edb_value_set_real(&value, 123.5) == EDB_OK);
    CHECK(edb_value_get_real(&value, &real) == EDB_OK);
    CHECK(real == 123.5);
    CHECK(edb_value_destroy(&value) == EDB_OK);
}

static void test_text(void) {
    edb_value_t value;

    const char *text = NULL;
    size_t size = 0;

    char original[] = "EunomiaDB";

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_set_text(&value, original, strlen(original)) == EDB_OK);

    original[0] = 'X';

    CHECK(edb_value_get_text(&value, &text, &size) == EDB_OK);

    CHECK(size == 9);
    CHECK(strcmp(text, "EunomiaDB") == 0);
    CHECK(text[size] == '\0');

    CHECK(edb_value_validate(&value) == EDB_OK);
    CHECK(edb_value_destroy(&value) == EDB_OK);
}

static void test_blob(void) {
    edb_value_t value;

    const uint8_t original[] = {0x00, 0x01, 0x02, 0xFF, 0x00};

    const void *data = NULL;
    size_t size = 0;

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_set_blob(&value, original, sizeof(original)) == EDB_OK);

    CHECK(edb_value_get_blob(&value, &data, &size) == EDB_OK);

    CHECK(size == sizeof(original));
    CHECK(memcmp(data, original, size) == 0);

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

static void test_empty_values(void) {
    edb_value_t value;

    const char *text = NULL;
    const void *data = NULL;

    size_t size = 0;

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_set_text(&value, "", 0) == EDB_OK);

    CHECK(edb_value_get_text(&value, &text, &size) == EDB_OK);

    CHECK(size == 0);
    CHECK(text[0] == '\0');
    CHECK(!edb_value_is_null(&value));

    CHECK(edb_value_set_blob(&value, NULL, 0) == EDB_OK);

    CHECK(edb_value_get_blob(&value, &data, &size) == EDB_OK);

    CHECK(size == 0);
    CHECK(!edb_value_is_null(&value));

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

static void test_embedded_null(void) {
    edb_value_t value;

    const char original[] = {'A', '\0', 'B'};

    const char *text = NULL;
    size_t size = 0;

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_set_text(&value, original, sizeof(original)) == EDB_OK);

    CHECK(edb_value_get_text(&value, &text, &size) == EDB_OK);

    CHECK(size == 3);
    CHECK(memcmp(text, original, size) == 0);
    CHECK(text[size] == '\0');

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

static void test_type_replacement(void) {
    edb_value_t value;

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_set_text(&value, "Hello", 5) == EDB_OK);

    CHECK(edb_value_set_integer(&value, 490) == EDB_OK);

    CHECK(value.type == EDB_TYPE_INTEGER);
    CHECK(value.as.integer == 490);

    CHECK(edb_value_set_real(&value, 1.5) == EDB_OK);

    CHECK(edb_value_set_text(&value, "World", 5) == EDB_OK);

    CHECK(edb_value_set_null(&value) == EDB_OK);
    CHECK(edb_value_is_null(&value));

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

static void test_copy(void) {
    edb_value_t source;
    edb_value_t destination;

    CHECK(edb_value_init(&source) == EDB_OK);
    CHECK(edb_value_init(&destination) == EDB_OK);

    CHECK(edb_value_set_text(&source, "EunomiaDB", 9) == EDB_OK);

    CHECK(edb_value_copy(&destination, &source) == EDB_OK);

    CHECK(source.as.bytes.owner != destination.as.bytes.owner);

    CHECK(edb_value_destroy(&source) == EDB_OK);

    const char *text = NULL;
    size_t size = 0;

    CHECK(edb_value_get_text(&destination, &text, &size) == EDB_OK);

    CHECK(size == 9);
    CHECK(strcmp(text, "EunomiaDB") == 0);

    CHECK(edb_value_destroy(&destination) == EDB_OK);
}

static void test_move(void) {
    edb_value_t source;
    edb_value_t destination;

    CHECK(edb_value_init(&source) == EDB_OK);
    CHECK(edb_value_init(&destination) == EDB_OK);

    CHECK(edb_value_set_text(&source, "EunomiaDB", 9) == EDB_OK);

    CHECK(edb_value_set_text(&destination, "Old", 3) == EDB_OK);

    EDB_PTR(edb_pointer_t, 1) original_owner = source.as.bytes.owner;

    CHECK(edb_value_move(&destination, &source) == EDB_OK);

    CHECK(edb_value_is_null(&source));
    CHECK(destination.as.bytes.owner == original_owner);

    CHECK(edb_value_destroy(&source) == EDB_OK);

    const char *text = NULL;
    size_t size = 0;

    CHECK(edb_value_get_text(&destination, &text, &size) == EDB_OK);

    CHECK(strcmp(text, "EunomiaDB") == 0);

    CHECK(edb_value_destroy(&destination) == EDB_OK);
}

static void test_self_assignment(void) {
    edb_value_t value;

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_set_text(&value, "EunomiaDB", 9) == EDB_OK);

    CHECK(edb_value_copy(&value, &value) == EDB_OK);
    CHECK(edb_value_move(&value, &value) == EDB_OK);

    CHECK(edb_value_validate(&value) == EDB_OK);
    CHECK(edb_value_destroy(&value) == EDB_OK);
}

static void test_aliasing_input(void) {
    edb_value_t value;

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_set_text(&value, "EunomiaDB", 9) == EDB_OK);

    const char *text = NULL;
    size_t size = 0;

    CHECK(edb_value_get_text(&value, &text, &size) == EDB_OK);

    CHECK(edb_value_set_text(&value, text + 7, 2) == EDB_OK);

    CHECK(edb_value_get_text(&value, &text, &size) == EDB_OK);

    CHECK(size == 2);
    CHECK(strcmp(text, "DB") == 0);

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

static void test_type_names(void) {
    CHECK(strcmp(edb_value_type_name(EDB_TYPE_NULL), "NULL") == 0);
    CHECK(strcmp(edb_value_type_name(EDB_TYPE_INTEGER), "INTEGER") == 0);
    CHECK(strcmp(edb_value_type_name(EDB_TYPE_REAL), "REAL") == 0);
    CHECK(strcmp(edb_value_type_name(EDB_TYPE_TEXT), "TEXT") == 0);
    CHECK(strcmp(edb_value_type_name(EDB_TYPE_BLOB), "BLOB") == 0);
}

static void test_invalid_arguments(void) {
    edb_value_t value;
    int64_t integer = 0;

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_init(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_set_integer(NULL, 123) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_get_integer(&value, &integer) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_set_text(&value, NULL, 10) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_set_text(&value, "X", SIZE_MAX) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_set_blob(&value, NULL, 10) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_copy(&value, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_move(NULL, &value) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_is_null(&value));
    CHECK(edb_value_destroy(&value) == EDB_OK);
}

int main(void) {
    test_initialize();
    test_integer();
    test_real();
    test_text();
    test_blob();
    test_empty_values();
    test_embedded_null();
    test_type_replacement();
    test_copy();
    test_move();
    test_self_assignment();
    test_aliasing_input();
    test_type_names();
    test_invalid_arguments();

    printf("All value tests passed.\n");

    return EXIT_SUCCESS;
}