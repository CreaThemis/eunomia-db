#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/serialize.h"
#include "storage/file_header.h"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

static void test_initialize(void) {
    edb_file_header_t header;

    CHECK(edb_file_header_init(&header) == EDB_OK);

    CHECK(header.format_version == 1);
    CHECK(header.page_size == 4096);
    CHECK(header.page_count == 1);
    CHECK(header.schema_page == EDB_INVALID_PAGE_ID);
    CHECK(header.free_page == EDB_INVALID_PAGE_ID);
    CHECK(header.flags == 0);

    CHECK(edb_file_header_validate(&header) == EDB_OK);
}

static void test_encode_decode(void) {
    edb_file_header_t original;
    edb_file_header_t decoded;

    uint8_t buffer[EDB_FILE_HEADER_SIZE];

    CHECK(edb_file_header_init(&original) == EDB_OK);

    original.page_count = 10;
    original.schema_page = 1;
    original.free_page = 9;

    CHECK(edb_file_header_encode(&original, buffer, sizeof(buffer)) == EDB_OK);

    CHECK(memcmp(buffer, "EUNOMIAD", 8) == 0);
    CHECK(edb_read_u32_le(buffer + 8) == 1);
    CHECK(edb_read_u32_le(buffer + 12) == 4096);
    CHECK(edb_read_u64_le(buffer + 16) == 10);

    CHECK(edb_file_header_decode(buffer, sizeof(buffer), &decoded) == EDB_OK);

    CHECK(decoded.format_version == original.format_version);
    CHECK(decoded.page_size == original.page_size);
    CHECK(decoded.page_count == original.page_count);
    CHECK(decoded.schema_page == original.schema_page);
    CHECK(decoded.free_page == original.free_page);
    CHECK(decoded.flags == original.flags);
}

static void test_corrupted_magic(void) {
    edb_file_header_t header;
    uint8_t buffer[EDB_FILE_HEADER_SIZE];

    CHECK(edb_file_header_init(&header) == EDB_OK);

    CHECK(edb_file_header_encode(&header, buffer, sizeof(buffer)) == EDB_OK);

    buffer[0] = 'X';

    CHECK(edb_file_header_decode(buffer, sizeof(buffer), &header) == EDB_ERROR_CORRUPTED);
}

static void test_unsupported_version(void) {
    edb_file_header_t header;
    uint8_t buffer[EDB_FILE_HEADER_SIZE];

    CHECK(edb_file_header_init(&header) == EDB_OK);

    CHECK(edb_file_header_encode(&header, buffer, sizeof(buffer)) == EDB_OK);

    edb_write_u32_le(buffer + 8, 999);

    CHECK(edb_file_header_decode(buffer, sizeof(buffer), &header) == EDB_ERROR_VERSION);
}

static void test_invalid_page_size(void) {
    edb_file_header_t header;

    CHECK(edb_file_header_init(&header) == EDB_OK);

    header.page_size = 123;

    CHECK(edb_file_header_validate(&header) == EDB_ERROR_CORRUPTED);
}

static void test_invalid_page_count(void) {
    edb_file_header_t header;

    CHECK(edb_file_header_init(&header) == EDB_OK);

    header.page_count = 0;

    CHECK(edb_file_header_validate(&header) == EDB_ERROR_CORRUPTED);
}

static void test_invalid_schema_page(void) {
    edb_file_header_t header;

    CHECK(edb_file_header_init(&header) == EDB_OK);

    header.schema_page = 0;

    CHECK(edb_file_header_validate(&header) == EDB_ERROR_CORRUPTED);

    header.schema_page = 100;

    CHECK(edb_file_header_validate(&header) == EDB_ERROR_CORRUPTED);
}

static void test_invalid_arguments(void) {
    edb_file_header_t header;
    uint8_t buffer[EDB_FILE_HEADER_SIZE];

    CHECK(edb_file_header_init(&header) == EDB_OK);

    CHECK(edb_file_header_init(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_file_header_encode(&header, buffer, 1) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_file_header_decode(NULL, sizeof(buffer), &header) == EDB_ERROR_INVALID_ARG);
}

static void test_storage_integration(void) {
    const char *path = "test_file_header.edb";

    remove(path);

    EDB_PTR(edb_storage_t, 1) storage = NULL;

    edb_file_header_t original;
    edb_file_header_t decoded;

    CHECK(edb_storage_open(path, &storage) == EDB_OK);
    CHECK(edb_file_header_init(&original) == EDB_OK);

    CHECK(edb_file_header_write(storage, &original) == EDB_OK);

    CHECK(edb_storage_flush(storage) == EDB_OK);
    CHECK(edb_storage_close(storage) == EDB_OK);

    storage = NULL;

    CHECK(edb_storage_open(path, &storage) == EDB_OK);

    CHECK(edb_file_header_read(storage, &decoded) == EDB_OK);

    CHECK(decoded.format_version == original.format_version);
    CHECK(decoded.page_size == original.page_size);
    CHECK(decoded.page_count == original.page_count);
    CHECK(decoded.schema_page == original.schema_page);
    CHECK(decoded.free_page == original.free_page);
    CHECK(decoded.flags == original.flags);

    CHECK(edb_storage_close(storage) == EDB_OK);
    CHECK(remove(path) == 0);
}

int main(void) {
    test_initialize();
    test_encode_decode();
    test_corrupted_magic();
    test_unsupported_version();
    test_invalid_page_size();
    test_invalid_page_count();
    test_invalid_schema_page();
    test_invalid_arguments();
    test_storage_integration();

    printf("All file header tests passed.\n");

    return EXIT_SUCCESS;
}