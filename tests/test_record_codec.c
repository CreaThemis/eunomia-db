#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/serialize.h"
#include "record/record_codec.h"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

/* Test helpers */

static void create_sample_record(EDB_PTR(edb_record_t, 2) record) {
    edb_value_t value = {0};

    CHECK(edb_value_init(&value) == EDB_OK);
    CHECK(edb_record_create(4, record) == EDB_OK);

    CHECK(edb_value_set_integer(&value, 490) == EDB_OK);
    CHECK(edb_record_set(*record, 0, &value) == EDB_OK);

    CHECK(edb_value_set_text(&value, "EunomiaDB", 9) == EDB_OK);

    CHECK(edb_record_set(*record, 1, &value) == EDB_OK);

    CHECK(edb_value_set_real(&value, 3.5) == EDB_OK);
    CHECK(edb_record_set(*record, 2, &value) == EDB_OK);

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

/* Empty record */

static void test_empty_record(void) {
    EDB_PTR(edb_record_t, 1) source = NULL;
    EDB_PTR(edb_record_t, 1) decoded = NULL;

    uint8_t buffer[EDB_RECORD_HEADER_SIZE] = {0};

    size_t size = 0;
    size_t written = 0;
    size_t consumed = 0;

    CHECK(edb_record_create(0, &source) == EDB_OK);

    CHECK(edb_record_encoded_size(source, &size) == EDB_OK);

    CHECK(size == EDB_RECORD_HEADER_SIZE);

    CHECK(edb_record_encode(source, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(written == EDB_RECORD_HEADER_SIZE);

    CHECK(edb_record_decode(buffer, written, &decoded, &consumed) == EDB_OK);

    CHECK(consumed == written);
    CHECK(edb_record_column_count(decoded) == 0);

    CHECK(edb_record_destroy(source) == EDB_OK);
    CHECK(edb_record_destroy(decoded) == EDB_OK);
}

/* Header verification */

static void test_binary_header(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    uint8_t buffer[128] = {0};
    size_t written = 0;

    create_sample_record(&record);

    CHECK(edb_record_encode(record, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(edb_read_u32_le(buffer) == written);
    CHECK(edb_read_u16_le(buffer + 4) == 4);
    CHECK(edb_read_u16_le(buffer + 6) == 0);

    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* Round-trip encoding and decoding */

static void test_round_trip(void) {
    EDB_PTR(edb_record_t, 1) source = NULL;
    EDB_PTR(edb_record_t, 1) decoded = NULL;

    EDB_PTR(const edb_value_t, 1) value = NULL;

    uint8_t buffer[256] = {0};

    size_t size = 0;
    size_t written = 0;
    size_t consumed = 0;

    create_sample_record(&source);

    CHECK(edb_record_encoded_size(source, &size) == EDB_OK);

    CHECK(edb_record_encode(source, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(written == size);

    CHECK(edb_record_decode(buffer, written, &decoded, &consumed) == EDB_OK);

    CHECK(consumed == written);

    CHECK(edb_record_destroy(source) == EDB_OK);

    CHECK(edb_record_column_count(decoded) == 4);

    /* INTEGER */

    int64_t integer = 0;

    CHECK(edb_record_get(decoded, 0, &value) == EDB_OK);
    CHECK(edb_value_get_integer(value, &integer) == EDB_OK);
    CHECK(integer == 490);

    /* TEXT */

    const char *text = NULL;
    size_t text_size = 0;

    CHECK(edb_record_get(decoded, 1, &value) == EDB_OK);

    CHECK(edb_value_get_text(value, &text, &text_size) == EDB_OK);

    CHECK(text_size == 9);
    CHECK(memcmp(text, "EunomiaDB", 9) == 0);

    /* REAL */

    double real = 0.0;

    CHECK(edb_record_get(decoded, 2, &value) == EDB_OK);
    CHECK(edb_value_get_real(value, &real) == EDB_OK);
    CHECK(real == 3.5);

    /* NULL */

    CHECK(edb_record_get(decoded, 3, &value) == EDB_OK);
    CHECK(edb_value_is_null(value));

    CHECK(edb_record_validate(decoded) == EDB_OK);
    CHECK(edb_record_destroy(decoded) == EDB_OK);
}

/* Insufficient output buffer */

static void test_small_buffer(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    uint8_t buffer[4] = {0};

    size_t written = 100;

    create_sample_record(&record);

    CHECK(edb_record_encode(record, buffer, sizeof(buffer), &written) == EDB_ERROR_INVALID_ARG);

    CHECK(written == 0);

    CHECK(edb_record_destroy(record) == EDB_OK);
}

/* Truncated input */

static void test_truncated_record(void) {
    EDB_PTR(edb_record_t, 1) source = NULL;
    EDB_PTR(edb_record_t, 1) decoded = NULL;

    uint8_t buffer[256] = {0};

    size_t written = 0;

    create_sample_record(&source);

    CHECK(edb_record_encode(source, buffer, sizeof(buffer), &written) == EDB_OK);

    for (size_t i = 0; i < written; ++i) {
        size_t consumed = 100;

        CHECK(edb_record_decode(buffer, i, &decoded, &consumed) == EDB_ERROR_CORRUPTED);

        CHECK(decoded == NULL);
        CHECK(consumed == 0);
    }

    CHECK(edb_record_destroy(source) == EDB_OK);
}

/* Corrupted record size */

static void test_invalid_record_size(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    uint8_t buffer[8] = {0};

    size_t consumed = 0;

    edb_write_u32_le(buffer, 4);

    CHECK(edb_record_decode(buffer, sizeof(buffer), &record, &consumed) == EDB_ERROR_CORRUPTED);

    CHECK(record == NULL);

    edb_write_u32_le(buffer, UINT32_MAX);

    CHECK(edb_record_decode(buffer, sizeof(buffer), &record, &consumed) == EDB_ERROR_CORRUPTED);

    CHECK(record == NULL);
}

/* Invalid column count */

static void test_invalid_column_count(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    uint8_t buffer[8] = {0};

    size_t consumed = 0;

    edb_write_u32_le(buffer, sizeof(buffer));
    edb_write_u16_le(buffer + 4, EDB_RECORD_MAX_COLUMNS + 1);

    CHECK(edb_record_decode(buffer, sizeof(buffer), &record, &consumed) == EDB_ERROR_CORRUPTED);

    CHECK(record == NULL);
}

/* Unsupported flags */

static void test_unsupported_flags(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    uint8_t buffer[8] = {0};

    size_t consumed = 0;

    edb_write_u32_le(buffer, sizeof(buffer));
    edb_write_u16_le(buffer + 6, 1);

    CHECK(edb_record_decode(buffer, sizeof(buffer), &record, &consumed) == EDB_ERROR_VERSION);

    CHECK(record == NULL);
}

/* Sequential records */

static void test_sequential_records(void) {
    EDB_PTR(edb_record_t, 1) source = NULL;
    EDB_PTR(edb_record_t, 1) first = NULL;
    EDB_PTR(edb_record_t, 1) second = NULL;

    uint8_t buffer[512] = {0};

    size_t written_first = 0;
    size_t written_second = 0;

    size_t consumed_first = 0;
    size_t consumed_second = 0;

    create_sample_record(&source);

    CHECK(edb_record_encode(source, buffer, sizeof(buffer), &written_first) == EDB_OK);

    CHECK(edb_record_encode(source, buffer + written_first, sizeof(buffer) - written_first, &written_second) == EDB_OK);

    CHECK(edb_record_decode(buffer, written_first + written_second, &first, &consumed_first) == EDB_OK);

    CHECK(consumed_first == written_first);

    CHECK(edb_record_decode(buffer + consumed_first, written_second, &second, &consumed_second) == EDB_OK);

    CHECK(consumed_second == written_second);

    CHECK(edb_record_validate(first) == EDB_OK);
    CHECK(edb_record_validate(second) == EDB_OK);

    CHECK(edb_record_destroy(source) == EDB_OK);
    CHECK(edb_record_destroy(first) == EDB_OK);
    CHECK(edb_record_destroy(second) == EDB_OK);
}

/* Invalid arguments */

static void test_invalid_arguments(void) {
    EDB_PTR(edb_record_t, 1) record = NULL;

    uint8_t buffer[8] = {0};

    size_t size = 0;

    CHECK(edb_record_encoded_size(NULL, &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_encode(NULL, buffer, sizeof(buffer), &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_decode(NULL, 0, &record, &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_decode(buffer, sizeof(buffer), NULL, &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_record_decode(buffer, sizeof(buffer), &record, NULL) == EDB_ERROR_INVALID_ARG);
}

int main(void) {
    test_empty_record();
    test_binary_header();
    test_round_trip();
    test_small_buffer();
    test_truncated_record();
    test_invalid_record_size();
    test_invalid_column_count();
    test_unsupported_flags();
    test_sequential_records();
    test_invalid_arguments();

    printf("All record codec tests passed.\n");

    return EXIT_SUCCESS;
}