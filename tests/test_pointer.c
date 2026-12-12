#include "memory/pointer.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "Test failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                              \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

static void test_pointer_create_destroy(void) {
    edb_pointer_t *pointer = NULL;

    CHECK(edb_pointer_create(sizeof(int), 1, &pointer) == EDB_OK);

    CHECK(pointer != NULL);
    CHECK(edb_pointer_validate(pointer) == EDB_OK);
    CHECK(edb_pointer_destroy(pointer) == EDB_OK);
}

static void test_pointer_all_depths(void) {
    for (uint8_t depth = 1; depth <= EDB_POINTER_MAX_DEPTH; ++depth) {

        edb_pointer_t *pointer = NULL;

        CHECK(edb_pointer_create(sizeof(int), depth, &pointer) == EDB_OK);

        CHECK(edb_pointer_depth(pointer) == depth);
        CHECK(edb_pointer_size(pointer) == sizeof(int));
        CHECK(edb_pointer_validate(pointer) == EDB_OK);

        int *data = edb_pointer_data(pointer);

        CHECK(data != NULL);

        *data = 490;

        void *current = edb_pointer_root(pointer);

        for (uint8_t level = depth; level > 1; --level) {
            CHECK(current != NULL);
            current = *(void **)current;
        }

        CHECK(current == data);
        CHECK(*(int *)current == 490);

        CHECK(edb_pointer_destroy(pointer) == EDB_OK);
    }
}

static void test_pointer_level_access(void) {
    edb_pointer_t *pointer = NULL;

    CHECK(edb_pointer_create(sizeof(int), 10, &pointer) == EDB_OK);

    CHECK(edb_pointer_at(pointer, 1) == edb_pointer_data(pointer));

    CHECK(edb_pointer_at(pointer, 10) == edb_pointer_root(pointer));

    for (uint8_t level = 2; level <= 10; ++level) {
        void **current = edb_pointer_at(pointer, level);

        CHECK(current != NULL);

        CHECK(*current == edb_pointer_at(pointer, level - 1));
    }

    CHECK(edb_pointer_at(pointer, 0) == NULL);
    CHECK(edb_pointer_at(pointer, 11) == NULL);

    CHECK(edb_pointer_destroy(pointer) == EDB_OK);
}

static void test_pointer_macros(void) {
    int value = 490;

    EDB_PTR(int, 1) p1 = &value;
    EDB_PTR(int, 2) p2 = &p1;
    EDB_PTR(int, 3) p3 = &p2;
    EDB_PTR(int, 4) p4 = &p3;
    EDB_PTR(int, 5) p5 = &p4;
    EDB_PTR(int, 6) p6 = &p5;
    EDB_PTR(int, 7) p7 = &p6;
    EDB_PTR(int, 8) p8 = &p7;
    EDB_PTR(int, 9) p9 = &p8;
    EDB_PTR(int, 10) p10 = &p9;

    CHECK(**********p10 == 490);

    **********p10 = 999;

    CHECK(value == 999);
}

static void test_invalid_arguments(void) {
    edb_pointer_t *pointer = NULL;

    CHECK(edb_pointer_create(0, 1, &pointer) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_pointer_create(sizeof(int), 0, &pointer) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_pointer_create(sizeof(int), 11, &pointer) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_pointer_create(sizeof(int), 1, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_pointer_destroy(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_pointer_validate(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_pointer_root(NULL) == NULL);
    CHECK(edb_pointer_data(NULL) == NULL);
    CHECK(edb_pointer_at(NULL, 1) == NULL);
    CHECK(edb_pointer_depth(NULL) == 0);
    CHECK(edb_pointer_size(NULL) == 0);
}

int main(void) {
    test_pointer_create_destroy();
    test_pointer_all_depths();
    test_pointer_level_access();
    test_pointer_macros();
    test_invalid_arguments();

    printf("All pointer tests passed.\n");

    return EXIT_SUCCESS;
}