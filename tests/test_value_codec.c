#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/serialize.h"
#include "core/value_codec.h"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

/* NULL */

static void test_null(void) {
    edb_value_t source = {0};
    edb_value_t decoded = {0};

    uint8_t buffer[16] = {0};

    size_t size = 0;
    size_t written = 0;
    size_t consumed = 0;

    CHECK(edb_value_encoded_size(&source, &size) == EDB_OK);
    CHECK(size == 1);

    CHECK(edb_value_encode(&source, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(written == 1);
    CHECK(buffer[0] == 0x00);

    CHECK(edb_value_decode(buffer, written, &decoded, &consumed) == EDB_OK);

    CHECK(consumed == 1);
    CHECK(edb_value_is_null(&decoded));

    CHECK(edb_value_destroy(&source) == EDB_OK);
    CHECK(edb_value_destroy(&decoded) == EDB_OK);
}

/* INTEGER */

static void test_integer(void) {
    edb_value_t source = {0};
    edb_value_t decoded = {0};

    const int64_t values[] = {0, 1, -1, 490, -490, INT64_MAX, INT64_MIN};

    uint8_t buffer[16] = {0};

    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        size_t written = 0;
        size_t consumed = 0;

        int64_t actual = 0;

        CHECK(edb_value_set_integer(&source, values[i]) == EDB_OK);

        CHECK(edb_value_encode(&source, buffer, sizeof(buffer), &written) == EDB_OK);

        CHECK(written == 9);
        CHECK(buffer[0] == EDB_TYPE_INTEGER);

        CHECK(edb_read_u64_le(buffer + 1) == (uint64_t)values[i]);

        CHECK(edb_value_decode(buffer, written, &decoded, &consumed) == EDB_OK);

        CHECK(consumed == written);

        CHECK(edb_value_get_integer(&decoded, &actual) == EDB_OK);

        CHECK(actual == values[i]);
    }

    CHECK(edb_value_destroy(&source) == EDB_OK);
    CHECK(edb_value_destroy(&decoded) == EDB_OK);
}

/* REAL */

static void test_real(void) {
    CHECK(edb_value_codec_real_supported());

    edb_value_t source = {0};
    edb_value_t decoded = {0};

    const double values[] = {0.0, -0.0, 1.0, -1.0, 123.5, -490.25};

    uint8_t buffer[16] = {0};

    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        size_t written = 0;
        size_t consumed = 0;

        double actual = 0.0;

        CHECK(edb_value_set_real(&source, values[i]) == EDB_OK);

        CHECK(edb_value_encode(&source, buffer, sizeof(buffer), &written) == EDB_OK);

        CHECK(written == 9);
        CHECK(buffer[0] == EDB_TYPE_REAL);

        CHECK(edb_value_decode(buffer, written, &decoded, &consumed) == EDB_OK);

        CHECK(consumed == written);

        CHECK(edb_value_get_real(&decoded, &actual) == EDB_OK);

        CHECK(memcmp(&actual, &values[i], sizeof(double)) == 0);
    }

    CHECK(edb_value_destroy(&source) == EDB_OK);
    CHECK(edb_value_destroy(&decoded) == EDB_OK);
}

/* TEXT */

static void test_text(void) {
    edb_value_t source = {0};
    edb_value_t decoded = {0};

    uint8_t buffer[64] = {0};

    size_t written = 0;
    size_t consumed = 0;
    size_t size = 0;

    const char *text = NULL;

    CHECK(edb_value_set_text(&source, "EunomiaDB", 9) == EDB_OK);

    CHECK(edb_value_encode(&source, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(written == 14);
    CHECK(buffer[0] == EDB_TYPE_TEXT);
    CHECK(edb_read_u32_le(buffer + 1) == 9);
    CHECK(memcmp(buffer + 5, "EunomiaDB", 9) == 0);

    CHECK(edb_value_decode(buffer, written, &decoded, &consumed) == EDB_OK);

    CHECK(consumed == written);

    CHECK(edb_value_get_text(&decoded, &text, &size) == EDB_OK);

    CHECK(size == 9);
    CHECK(strcmp(text, "EunomiaDB") == 0);
    CHECK(text[size] == '\0');

    CHECK(edb_value_destroy(&source) == EDB_OK);
    CHECK(edb_value_destroy(&decoded) == EDB_OK);
}

/* BLOB */

static void test_blob(void) {
    edb_value_t source = {0};
    edb_value_t decoded = {0};

    const uint8_t original[] = {0x00, 0xFF, 0x12, 0x34, 0x00};

    uint8_t buffer[64] = {0};

    size_t written = 0;
    size_t consumed = 0;
    size_t size = 0;

    const void *data = NULL;

    CHECK(edb_value_set_blob(&source, original, sizeof(original)) == EDB_OK);

    CHECK(edb_value_encode(&source, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(written == 5 + sizeof(original));
    CHECK(buffer[0] == EDB_TYPE_BLOB);

    CHECK(edb_value_decode(buffer, written, &decoded, &consumed) == EDB_OK);

    CHECK(edb_value_get_blob(&decoded, &data, &size) == EDB_OK);

    CHECK(consumed == written);
    CHECK(size == sizeof(original));
    CHECK(memcmp(data, original, size) == 0);

    CHECK(edb_value_destroy(&source) == EDB_OK);
    CHECK(edb_value_destroy(&decoded) == EDB_OK);
}

/* Empty values */

static void test_empty_values(void) {
    edb_value_t source = {0};
    edb_value_t decoded = {0};

    uint8_t buffer[16] = {0};

    size_t written = 0;
    size_t consumed = 0;
    size_t size = 0;

    const char *text = NULL;
    const void *data = NULL;

    CHECK(edb_value_set_text(&source, "", 0) == EDB_OK);

    CHECK(edb_value_encode(&source, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(written == 5);

    CHECK(edb_value_decode(buffer, written, &decoded, &consumed) == EDB_OK);

    CHECK(edb_value_get_text(&decoded, &text, &size) == EDB_OK);

    CHECK(size == 0);
    CHECK(text[0] == '\0');
    CHECK(!edb_value_is_null(&decoded));

    CHECK(edb_value_set_blob(&source, NULL, 0) == EDB_OK);

    CHECK(edb_value_encode(&source, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(written == 5);

    CHECK(edb_value_decode(buffer, written, &decoded, &consumed) == EDB_OK);

    CHECK(edb_value_get_blob(&decoded, &data, &size) == EDB_OK);

    CHECK(size == 0);
    CHECK(!edb_value_is_null(&decoded));

    CHECK(edb_value_destroy(&source) == EDB_OK);
    CHECK(edb_value_destroy(&decoded) == EDB_OK);
}

/* Embedded NUL */

static void test_embedded_null(void) {
    edb_value_t source = {0};
    edb_value_t decoded = {0};

    const char original[] = {'A', '\0', 'B'};

    uint8_t buffer[16] = {0};

    size_t written = 0;
    size_t consumed = 0;
    size_t size = 0;

    const char *text = NULL;

    CHECK(edb_value_set_text(&source, original, sizeof(original)) == EDB_OK);

    CHECK(edb_value_encode(&source, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(written == 8);

    CHECK(edb_value_decode(buffer, written, &decoded, &consumed) == EDB_OK);

    CHECK(edb_value_get_text(&decoded, &text, &size) == EDB_OK);

    CHECK(size == sizeof(original));
    CHECK(memcmp(text, original, size) == 0);
    CHECK(text[size] == '\0');

    CHECK(edb_value_destroy(&source) == EDB_OK);
    CHECK(edb_value_destroy(&decoded) == EDB_OK);
}

/* Known binary representation */

static void test_known_encoding(void) {
    edb_value_t value = {0};

    const uint8_t expected[] = {0x01, 0xEA, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    uint8_t buffer[16] = {0};

    size_t written = 0;

    CHECK(edb_value_set_integer(&value, 490) == EDB_OK);

    CHECK(edb_value_encode(&value, buffer, sizeof(buffer), &written) == EDB_OK);

    CHECK(written == sizeof(expected));
    CHECK(memcmp(buffer, expected, written) == 0);

    CHECK(edb_value_set_real(&value, 1.0) == EDB_OK);

    CHECK(edb_value_encode(&value, buffer, sizeof(buffer), &written) == EDB_OK);

    const uint8_t expected_real[] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x3F};

    CHECK(written == sizeof(expected_real));
    CHECK(memcmp(buffer, expected_real, written) == 0);

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

/* Sequential values */

static void test_sequential_values(void) {
    edb_value_t value = {0};
    edb_value_t decoded = {0};

    uint8_t buffer[128] = {0};

    size_t offset = 0;
    size_t written = 0;

    CHECK(edb_value_set_integer(&value, 490) == EDB_OK);

    CHECK(edb_value_encode(&value, buffer + offset, sizeof(buffer) - offset, &written) == EDB_OK);

    offset += written;

    CHECK(edb_value_set_text(&value, "EunomiaDB", 9) == EDB_OK);

    CHECK(edb_value_encode(&value, buffer + offset, sizeof(buffer) - offset, &written) == EDB_OK);

    offset += written;

    CHECK(edb_value_set_null(&value) == EDB_OK);

    CHECK(edb_value_encode(&value, buffer + offset, sizeof(buffer) - offset, &written) == EDB_OK);

    offset += written;

    const size_t total_size = offset;

    CHECK(total_size == 24);

    offset = 0;

    size_t consumed = 0;

    CHECK(edb_value_decode(buffer + offset, total_size - offset, &decoded, &consumed) == EDB_OK);

    CHECK(decoded.type == EDB_TYPE_INTEGER);
    CHECK(decoded.as.integer == 490);

    offset += consumed;

    CHECK(edb_value_decode(buffer + offset, total_size - offset, &decoded, &consumed) == EDB_OK);

    const char *text = NULL;
    size_t size = 0;

    CHECK(edb_value_get_text(&decoded, &text, &size) == EDB_OK);

    CHECK(size == 9);
    CHECK(strcmp(text, "EunomiaDB") == 0);

    offset += consumed;

    CHECK(edb_value_decode(buffer + offset, total_size - offset, &decoded, &consumed) == EDB_OK);

    CHECK(edb_value_is_null(&decoded));

    offset += consumed;

    CHECK(offset == total_size);

    CHECK(edb_value_destroy(&value) == EDB_OK);
    CHECK(edb_value_destroy(&decoded) == EDB_OK);
}

/* Insufficient output buffer */

static void test_small_buffer(void) {
    edb_value_t value = {0};

    uint8_t buffer[8];

    memset(buffer, 0xAA, sizeof(buffer));

    size_t written = 999;

    CHECK(edb_value_set_integer(&value, 490) == EDB_OK);

    CHECK(edb_value_encode(&value, buffer, sizeof(buffer), &written) == EDB_ERROR_INVALID_ARG);

    CHECK(written == 0);

    for (size_t i = 0; i < sizeof(buffer); ++i) {
        CHECK(buffer[i] == 0xAA);
    }

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

/* Truncated input */

static void test_truncated_input(void) {
    edb_value_t source = {0};
    edb_value_t decoded = {0};

    uint8_t buffer[64] = {0};

    size_t written = 0;

    CHECK(edb_value_set_text(&source, "EunomiaDB", 9) == EDB_OK);

    CHECK(edb_value_encode(&source, buffer, sizeof(buffer), &written) == EDB_OK);

    for (size_t i = 0; i < written; ++i) {
        size_t consumed = 999;

        CHECK(edb_value_decode(buffer, i, &decoded, &consumed) == EDB_ERROR_CORRUPTED);

        CHECK(consumed == 0);
        CHECK(edb_value_is_null(&decoded));
    }

    CHECK(edb_value_destroy(&source) == EDB_OK);
    CHECK(edb_value_destroy(&decoded) == EDB_OK);
}

/* Invalid type tag */

static void test_invalid_type(void) {
    edb_value_t value = {0};

    const uint8_t buffer[] = {0xFF};

    size_t consumed = 999;

    CHECK(edb_value_decode(buffer, sizeof(buffer), &value, &consumed) == EDB_ERROR_CORRUPTED);

    CHECK(consumed == 0);
    CHECK(edb_value_is_null(&value));

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

/* Corrupted payload length */

static void test_invalid_length(void) {
    edb_value_t value = {0};

    const uint8_t buffer[] = {EDB_TYPE_TEXT, 0xFF, 0xFF, 0xFF, 0xFF, 'A'};

    size_t consumed = 999;

    CHECK(edb_value_decode(buffer, sizeof(buffer), &value, &consumed) == EDB_ERROR_CORRUPTED);

    CHECK(consumed == 0);
    CHECK(edb_value_is_null(&value));

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

/* Preserve destination on failure */

static void test_destination_preservation(void) {
    edb_value_t value = {0};

    CHECK(edb_value_set_text(&value, "Original", 8) == EDB_OK);

    const uint8_t corrupted[] = {EDB_TYPE_INTEGER, 0x01};

    size_t consumed = 999;

    CHECK(edb_value_decode(corrupted, sizeof(corrupted), &value, &consumed) == EDB_ERROR_CORRUPTED);

    CHECK(consumed == 0);

    const char *text = NULL;
    size_t size = 0;

    CHECK(edb_value_get_text(&value, &text, &size) == EDB_OK);

    CHECK(size == 8);
    CHECK(strcmp(text, "Original") == 0);

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

/* Invalid arguments */

static void test_invalid_arguments(void) {
    edb_value_t value = {0};

    uint8_t buffer[16] = {0};

    size_t size = 0;

    CHECK(edb_value_encoded_size(NULL, &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_encoded_size(&value, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_encode(NULL, buffer, sizeof(buffer), &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_encode(&value, NULL, sizeof(buffer), &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_decode(NULL, sizeof(buffer), &value, &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_decode(buffer, sizeof(buffer), NULL, &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_value_destroy(&value) == EDB_OK);
}

int main(void) {
    test_null();
    test_integer();
    test_real();
    test_text();
    test_blob();
    test_empty_values();
    test_embedded_null();
    test_known_encoding();
    test_sequential_values();
    test_small_buffer();
    test_truncated_input();
    test_invalid_type();
    test_invalid_length();
    test_destination_preservation();
    test_invalid_arguments();

    printf("All value codec tests passed.\n");

    return EXIT_SUCCESS;
}