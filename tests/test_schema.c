#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "schema/schema.h"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

/* Test fixtures */

static EDB_PTR(edb_schema_t, 1) create_schema(void) {
    EDB_PTR(edb_schema_t, 1) schema = NULL;

    CHECK(edb_schema_create("users", &schema) == EDB_OK);

    CHECK(edb_schema_add_column(schema, "id", EDB_TYPE_INTEGER, EDB_COLUMN_FLAG_NOT_NULL) == EDB_OK);

    CHECK(edb_schema_add_column(schema, "name", EDB_TYPE_TEXT, EDB_COLUMN_FLAG_NOT_NULL) == EDB_OK);

    CHECK(edb_schema_add_column(schema, "score", EDB_TYPE_REAL, EDB_COLUMN_FLAG_NONE) == EDB_OK);

    return schema;
}

static EDB_PTR(edb_record_t, 1) create_record(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    edb_value_t value;

    CHECK(edb_record_create(3, &record) == EDB_OK);

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_set_integer(&value, 1) == EDB_OK);

    CHECK(edb_record_set(record, 0, &value) == EDB_OK);

    CHECK(edb_value_set_text(&value, "Eunomia", 7) == EDB_OK);

    CHECK(edb_record_set(record, 1, &value) == EDB_OK);

    CHECK(edb_value_set_real(&value, 99.5) == EDB_OK);

    CHECK(edb_record_set(record, 2, &value) == EDB_OK);

    CHECK(edb_value_destroy(&value) == EDB_OK);

    return record;
}

/* Tests */

static void test_lifecycle(void) {
    EDB_PTR(edb_schema_t, 1) schema = NULL;

    CHECK(edb_schema_create("users", &schema) == EDB_OK);

    CHECK(schema != NULL);

    CHECK(strcmp(edb_schema_name(schema), "users") == 0);

    CHECK(edb_schema_column_count(schema) == 0);

    CHECK(edb_schema_validate(schema) == EDB_ERROR_CONSTRAINT);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_columns(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    EDB_PTR(const edb_column_t, 1) column = NULL;

    CHECK(edb_schema_column_count(schema) == 3);

    CHECK(edb_schema_get_column(schema, 0, &column) == EDB_OK);

    CHECK(strcmp(column->name, "id") == 0);

    CHECK(column->type == EDB_TYPE_INTEGER);

    CHECK(column->flags == EDB_COLUMN_FLAG_NOT_NULL);

    CHECK(edb_schema_validate(schema) == EDB_OK);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_column_lookup(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    size_t index = SIZE_MAX;

    CHECK(edb_schema_find_column(schema, "name", &index) == EDB_OK);

    CHECK(index == 1);

    CHECK(edb_schema_find_column(schema, "unknown", &index) == EDB_ERROR_NOT_FOUND);

    CHECK(index == SIZE_MAX);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_duplicate_column(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    CHECK(edb_schema_add_column(schema, "id", EDB_TYPE_INTEGER, EDB_COLUMN_FLAG_NONE) == EDB_ERROR_ALREADY_EXISTS);

    CHECK(edb_schema_column_count(schema) == 3);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_capacity(void) {
    EDB_PTR(edb_schema_t, 1) schema = NULL;

    CHECK(edb_schema_create("capacity_test", &schema) == EDB_OK);

    for (size_t i = 0; i < EDB_SCHEMA_MAX_COLUMNS; ++i) {
        char name[32];

        snprintf(name, sizeof(name), "column_%zu", i);

        CHECK(edb_schema_add_column(schema, name, EDB_TYPE_INTEGER, EDB_COLUMN_FLAG_NONE) == EDB_OK);
    }

    CHECK(edb_schema_column_count(schema) == EDB_SCHEMA_MAX_COLUMNS);

    CHECK(edb_schema_add_column(schema, "overflow", EDB_TYPE_INTEGER, EDB_COLUMN_FLAG_NONE) == EDB_ERROR_CONSTRAINT);

    CHECK(edb_schema_validate(schema) == EDB_OK);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_valid_record(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    EDB_PTR(edb_record_t, 1) record = create_record();

    CHECK(edb_schema_validate_record(schema, record) == EDB_OK);

    CHECK(edb_record_destroy(record) == EDB_OK);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_nullable_column(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    EDB_PTR(edb_record_t, 1) record = create_record();

    CHECK(edb_record_set_null(record, 2) == EDB_OK);

    CHECK(edb_schema_validate_record(schema, record) == EDB_OK);

    CHECK(edb_record_destroy(record) == EDB_OK);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_not_null_constraint(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    EDB_PTR(edb_record_t, 1) record = create_record();

    CHECK(edb_record_set_null(record, 0) == EDB_OK);

    CHECK(edb_schema_validate_record(schema, record) == EDB_ERROR_CONSTRAINT);

    CHECK(edb_record_destroy(record) == EDB_OK);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_type_mismatch(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    EDB_PTR(edb_record_t, 1) record = create_record();

    edb_value_t value;

    CHECK(edb_value_init(&value) == EDB_OK);

    CHECK(edb_value_set_integer(&value, 100) == EDB_OK);

    CHECK(edb_record_set(record, 1, &value) == EDB_OK);

    CHECK(edb_schema_validate_record(schema, record) == EDB_ERROR_TYPE_MISMATCH);

    CHECK(edb_value_destroy(&value) == EDB_OK);

    CHECK(edb_record_destroy(record) == EDB_OK);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_column_count_mismatch(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    EDB_PTR(edb_record_t, 1) record = NULL;

    CHECK(edb_record_create(2, &record) == EDB_OK);

    CHECK(edb_schema_validate_record(schema, record) == EDB_ERROR_CONSTRAINT);

    CHECK(edb_record_destroy(record) == EDB_OK);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_invalid_arguments(void) {
    EDB_PTR(edb_schema_t, 1) schema = NULL;

    EDB_PTR(const edb_column_t, 1) column = NULL;

    CHECK(edb_schema_create(NULL, &schema) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_create("", &schema) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_create("users", NULL) == EDB_ERROR_INVALID_ARG);

    schema = create_schema();

    CHECK(edb_schema_add_column(schema, "invalid_type", EDB_TYPE_NULL, EDB_COLUMN_FLAG_NONE) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_add_column(schema, "invalid_flags", EDB_TYPE_INTEGER, UINT32_MAX) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_get_column(schema, 999, &column) == EDB_ERROR_NOT_FOUND);

    CHECK(column == NULL);

    CHECK(edb_schema_validate_record(schema, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_destroy(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

int main(void) {
    test_lifecycle();
    test_columns();
    test_column_lookup();
    test_duplicate_column();
    test_capacity();
    test_valid_record();
    test_nullable_column();
    test_not_null_constraint();
    test_type_mismatch();
    test_column_count_mismatch();
    test_invalid_arguments();

    printf("All schema tests passed.\n");

    return EXIT_SUCCESS;
}