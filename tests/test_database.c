#include <edb/database.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#define TEST_DB_PATH "test_database.edb"

static void test_database_open_close(void) {
    edb_database_t *db = NULL;

    edb_result_t result = edb_open(TEST_DB_PATH, &db);

    assert(result == EDB_OK);
    assert(db != NULL);

    result = edb_close(db);

    assert(result == EDB_OK);
}

static void test_database_reopen(void) {
    edb_database_t *db = NULL;

    edb_result_t result = edb_open(TEST_DB_PATH, &db);

    assert(result == EDB_OK);
    assert(db != NULL);

    result = edb_close(db);

    assert(result == EDB_OK);
}

static void test_invalid_arguments(void) {
    edb_database_t *db = NULL;

    edb_result_t result = edb_open(NULL, &db);
    assert(result == EDB_ERROR_INVALID_ARG);

    result = edb_open("", &db);
    assert(result == EDB_ERROR_INVALID_ARG);

    result = edb_open(TEST_DB_PATH, NULL);
    assert(result == EDB_ERROR_INVALID_ARG);

    result = edb_close(NULL);
    assert(result == EDB_ERROR_INVALID_ARG);
}

int main(void) {
    remove(TEST_DB_PATH);

    test_database_open_close();
    test_database_reopen();
    test_invalid_arguments();

    remove(TEST_DB_PATH);

    printf("All database tests passed.\n");

    return EXIT_SUCCESS;
}