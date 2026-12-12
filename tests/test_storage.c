#include "storage/storage.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_STORAGE_PATH "test_storage.edb"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "Test failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                              \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

static void test_storage_write_read(void) {
    edb_storage_t *storage = NULL;

    const char data[] = "EunomiaDB";
    char buffer[sizeof(data)] = {0};

    CHECK(edb_storage_open(TEST_STORAGE_PATH, &storage) == EDB_OK);

    CHECK(edb_storage_write(storage, 0, data, sizeof(data)) == EDB_OK);

    CHECK(edb_storage_flush(storage) == EDB_OK);

    CHECK(edb_storage_read(storage, 0, buffer, sizeof(buffer)) == EDB_OK);

    CHECK(memcmp(data, buffer, sizeof(data)) == 0);

    CHECK(edb_storage_close(storage) == EDB_OK);
}

static void test_storage_persistence(void) {
    edb_storage_t *storage = NULL;

    char buffer[sizeof("EunomiaDB")] = {0};

    CHECK(edb_storage_open(TEST_STORAGE_PATH, &storage) == EDB_OK);

    CHECK(edb_storage_read(storage, 0, buffer, sizeof(buffer)) == EDB_OK);

    CHECK(strcmp(buffer, "EunomiaDB") == 0);

    CHECK(edb_storage_close(storage) == EDB_OK);
}

static void test_storage_size(void) {
    edb_storage_t *storage = NULL;

    uint64_t size = 0;

    CHECK(edb_storage_open(TEST_STORAGE_PATH, &storage) == EDB_OK);

    CHECK(edb_storage_size(storage, &size) == EDB_OK);

    CHECK(size == sizeof("EunomiaDB"));

    CHECK(edb_storage_close(storage) == EDB_OK);
}

static void test_storage_random_access(void) {
    edb_storage_t *storage = NULL;

    const char value = 'X';
    char buffer = 0;

    CHECK(edb_storage_open(TEST_STORAGE_PATH, &storage) == EDB_OK);

    CHECK(edb_storage_write(storage, 4096, &value, 1) == EDB_OK);

    CHECK(edb_storage_read(storage, 4096, &buffer, 1) == EDB_OK);

    CHECK(buffer == value);

    uint64_t size = 0;

    CHECK(edb_storage_size(storage, &size) == EDB_OK);

    CHECK(size == 4097);

    CHECK(edb_storage_close(storage) == EDB_OK);
}

static void test_storage_invalid_arguments(void) {
    edb_storage_t *storage = NULL;

    CHECK(edb_storage_open(NULL, &storage) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_storage_open("", &storage) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_storage_close(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_storage_flush(NULL) == EDB_ERROR_INVALID_ARG);
}

int main(void) {
    remove(TEST_STORAGE_PATH);

    test_storage_write_read();
    test_storage_persistence();
    test_storage_size();
    test_storage_random_access();
    test_storage_invalid_arguments();

    remove(TEST_STORAGE_PATH);

    printf("All storage tests passed.\n");

    return EXIT_SUCCESS;
}