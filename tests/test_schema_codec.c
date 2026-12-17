#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/serialize.h"
#include "schema/schema_codec.h"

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

    CHECK(edb_schema_add_column(schema, "data", EDB_TYPE_BLOB, EDB_COLUMN_FLAG_NONE) == EDB_OK);

    return schema;
}

static void verify_schema(EDB_PTR(const edb_schema_t, 1) expected, EDB_PTR(const edb_schema_t, 1) actual) {
    CHECK(strcmp(edb_schema_name(expected), edb_schema_name(actual)) == 0);

    const size_t count = edb_schema_column_count(expected);

    CHECK(edb_schema_column_count(actual) == count);

    for (size_t i = 0; i < count; ++i) {
        EDB_PTR(const edb_column_t, 1) first = NULL;
        EDB_PTR(const edb_column_t, 1) second = NULL;

        CHECK(edb_schema_get_column(expected, i, &first) == EDB_OK);

        CHECK(edb_schema_get_column(actual, i, &second) == EDB_OK);

        CHECK(strcmp(first->name, second->name) == 0);
        CHECK(first->type == second->type);
        CHECK(first->flags == second->flags);
    }
}

static void expect_decode_error(EDB_PTR(const uint8_t, 1) buffer, size_t size, edb_result_t expected) {
    EDB_PTR(edb_schema_t, 1) schema = NULL;

    size_t consumed = 999;

    CHECK(edb_schema_decode(buffer, size, &schema, &consumed) == expected);

    CHECK(schema == NULL);
    CHECK(consumed == 0);
}

/* Tests */

static void test_encoded_size(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    size_t size = 0;

    CHECK(edb_schema_encoded_size(schema, &size) == EDB_OK);

    /*
     * Header:      16
     * Schema name:  5
     * Columns:     32
     * Column names:15
     * Total:       68
     */

    CHECK(size == 68);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_binary_format(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    uint8_t buffer[128] = {0};

    size_t written = 0;

    CHECK(edb_schema_encode(schema, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(written == 68);

    CHECK(memcmp(buffer, "EDSC", 4) == 0);

    CHECK(edb_read_u16_le(buffer + EDB_SCHEMA_VERSION_OFFSET) == EDB_SCHEMA_FORMAT_VERSION);

    CHECK(edb_read_u16_le(buffer + EDB_SCHEMA_FLAGS_OFFSET) == 0);

    CHECK(edb_read_u32_le(buffer + EDB_SCHEMA_SIZE_OFFSET) == written);

    CHECK(edb_read_u16_le(buffer + EDB_SCHEMA_COUNT_OFFSET) == 4);

    CHECK(edb_read_u16_le(buffer + EDB_SCHEMA_NAME_LENGTH_OFFSET) == 5);

    CHECK(memcmp(buffer + EDB_SCHEMA_HEADER_SIZE, "users", 5) == 0);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_round_trip(void) {
    EDB_PTR(edb_schema_t, 1) original = create_schema();
    EDB_PTR(edb_schema_t, 1) decoded = NULL;

    uint8_t buffer[128] = {0};

    size_t written = 0;
    size_t consumed = 0;

    CHECK(edb_schema_encode(original, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(edb_schema_decode(buffer, written, &decoded, &consumed) == EDB_OK);

    CHECK(consumed == written);

    verify_schema(original, decoded);

    CHECK(edb_schema_destroy(original) == EDB_OK);
    CHECK(edb_schema_destroy(decoded) == EDB_OK);
}

static void test_truncated_buffer(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    uint8_t buffer[128] = {0};

    size_t written = 0;

    CHECK(edb_schema_encode(schema, buffer, sizeof(buffer), &written) == EDB_OK);

    for (size_t i = 0; i < written; ++i) {
        expect_decode_error(buffer, i, EDB_ERROR_CORRUPTED);
    }

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_insufficient_buffer(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    uint8_t buffer[16];

    memset(buffer, 0xAB, sizeof(buffer));

    size_t written = 999;

    CHECK(edb_schema_encode(schema, buffer, sizeof(buffer), &written) == EDB_ERROR_INVALID_ARG);

    CHECK(written == 0);

    for (size_t i = 0; i < sizeof(buffer); ++i) {
        CHECK(buffer[i] == 0xAB);
    }

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_corrupted_header(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    uint8_t original[128] = {0};
    uint8_t buffer[128];

    size_t written = 0;

    CHECK(edb_schema_encode(schema, original, sizeof(original), &written) == EDB_OK);

    /* Invalid magic */

    memcpy(buffer, original, written);

    buffer[0] = 'X';

    expect_decode_error(buffer, written, EDB_ERROR_CORRUPTED);

    /* Unsupported version */

    memcpy(buffer, original, written);

    edb_write_u16_le(buffer + EDB_SCHEMA_VERSION_OFFSET, 999);

    expect_decode_error(buffer, written, EDB_ERROR_VERSION);

    /* Unsupported flags */

    memcpy(buffer, original, written);

    edb_write_u16_le(buffer + EDB_SCHEMA_FLAGS_OFFSET, 1);

    expect_decode_error(buffer, written, EDB_ERROR_CORRUPTED);

    /* Invalid encoded size */

    memcpy(buffer, original, written);

    edb_write_u32_le(buffer + EDB_SCHEMA_SIZE_OFFSET, UINT32_MAX);

    expect_decode_error(buffer, written, EDB_ERROR_CORRUPTED);

    /* Invalid column count */

    memcpy(buffer, original, written);

    edb_write_u16_le(buffer + EDB_SCHEMA_COUNT_OFFSET, 0);

    expect_decode_error(buffer, written, EDB_ERROR_CORRUPTED);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_corrupted_column(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();

    uint8_t original[128] = {0};
    uint8_t buffer[128];

    size_t written = 0;

    CHECK(edb_schema_encode(schema, original, sizeof(original), &written) == EDB_OK);

    const size_t offset = EDB_SCHEMA_HEADER_SIZE + strlen(edb_schema_name(schema));

    /* Invalid data type */

    memcpy(buffer, original, written);

    buffer[offset + EDB_SCHEMA_COLUMN_TYPE_OFFSET] = 255;

    expect_decode_error(buffer, written, EDB_ERROR_CORRUPTED);

    /* Invalid reserved field */

    memcpy(buffer, original, written);

    buffer[offset + EDB_SCHEMA_COLUMN_RESERVED_OFFSET] = 1;

    expect_decode_error(buffer, written, EDB_ERROR_CORRUPTED);

    /* Invalid column flags */

    memcpy(buffer, original, written);

    edb_write_u32_le(buffer + offset + EDB_SCHEMA_COLUMN_FLAGS_OFFSET, UINT32_MAX);

    expect_decode_error(buffer, written, EDB_ERROR_CORRUPTED);

    /* Invalid column name length */

    memcpy(buffer, original, written);

    edb_write_u16_le(buffer + offset + EDB_SCHEMA_COLUMN_NAME_LENGTH_OFFSET, UINT16_MAX);

    expect_decode_error(buffer, written, EDB_ERROR_CORRUPTED);

    /* Embedded null character */

    memcpy(buffer, original, written);

    buffer[offset + EDB_SCHEMA_COLUMN_HEADER_SIZE] = '\0';

    expect_decode_error(buffer, written, EDB_ERROR_CORRUPTED);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

static void test_maximum_schema(void) {
    EDB_PTR(edb_schema_t, 1) original = NULL;
    EDB_PTR(edb_schema_t, 1) decoded = NULL;

    char name[EDB_SCHEMA_MAX_NAME_LENGTH + 1u];

    memset(name, 'S', EDB_SCHEMA_MAX_NAME_LENGTH);

    name[EDB_SCHEMA_MAX_NAME_LENGTH] = '\0';

    CHECK(edb_schema_create(name, &original) == EDB_OK);

    for (size_t i = 0; i < EDB_SCHEMA_MAX_COLUMNS; ++i) {
        memset(name, 'C', EDB_SCHEMA_MAX_NAME_LENGTH);

        name[EDB_SCHEMA_MAX_NAME_LENGTH] = '\0';

        char suffix[16];

        const int length = snprintf(suffix, sizeof(suffix), "%zu", i);

        CHECK(length > 0);
        CHECK((size_t)length < sizeof(suffix));

        memcpy(name + EDB_SCHEMA_MAX_NAME_LENGTH - (size_t)length, suffix, (size_t)length);

        CHECK(edb_schema_add_column(original, name, EDB_TYPE_INTEGER, EDB_COLUMN_FLAG_NONE) == EDB_OK);
    }

    size_t size = 0;
    size_t written = 0;
    size_t consumed = 0;

    CHECK(edb_schema_encoded_size(original, &size) == EDB_OK);

    CHECK(size == EDB_SCHEMA_MAX_ENCODED_SIZE);

    EDB_PTR(uint8_t, 1) buffer = malloc(size);

    CHECK(buffer != NULL);

    CHECK(edb_schema_encode(original, buffer, size, &written) == EDB_OK);

    CHECK(written == size);

    CHECK(edb_schema_decode(buffer, written, &decoded, &consumed) == EDB_OK);

    CHECK(consumed == written);

    verify_schema(original, decoded);

    free(buffer);

    CHECK(edb_schema_destroy(original) == EDB_OK);
    CHECK(edb_schema_destroy(decoded) == EDB_OK);
}

static void test_trailing_data(void) {
    EDB_PTR(edb_schema_t, 1) original = create_schema();
    EDB_PTR(edb_schema_t, 1) decoded = NULL;

    uint8_t buffer[128];

    memset(buffer, 0xAB, sizeof(buffer));

    size_t written = 0;
    size_t consumed = 0;

    CHECK(edb_schema_encode(original, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(edb_schema_decode(buffer, sizeof(buffer), &decoded, &consumed) == EDB_OK);

    CHECK(consumed == written);

    verify_schema(original, decoded);

    CHECK(edb_schema_destroy(original) == EDB_OK);
    CHECK(edb_schema_destroy(decoded) == EDB_OK);
}

static void test_invalid_arguments(void) {
    EDB_PTR(edb_schema_t, 1) schema = create_schema();
    EDB_PTR(edb_schema_t, 1) decoded = NULL;

    uint8_t buffer[128] = {0};

    size_t size = 0;

    CHECK(edb_schema_encoded_size(NULL, &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_encoded_size(schema, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_encode(NULL, buffer, sizeof(buffer), &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_encode(schema, NULL, sizeof(buffer), &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_encode(schema, buffer, sizeof(buffer), NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_decode(NULL, sizeof(buffer), &decoded, &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_decode(buffer, sizeof(buffer), NULL, &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_decode(buffer, sizeof(buffer), &decoded, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_destroy(schema) == EDB_OK);
}

int main(void) {
    test_encoded_size();
    test_binary_format();
    test_round_trip();
    test_truncated_buffer();
    test_insufficient_buffer();
    test_corrupted_header();
    test_corrupted_column();
    test_maximum_schema();
    test_trailing_data();
    test_invalid_arguments();

    printf("All schema codec tests passed.\n");

    return EXIT_SUCCESS;
}