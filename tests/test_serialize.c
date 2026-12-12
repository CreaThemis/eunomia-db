#include "core/serialize.h"
#include "memory/pointer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "Test failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                              \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

static void test_managed_buffer(void) {
    EDB_PTR(edb_pointer_t, 1) pointer = NULL;

    CHECK(edb_pointer_create(sizeof(uint64_t), EDB_POINTER_MAX_DEPTH, &pointer) == EDB_OK);

    CHECK(edb_pointer_validate(pointer) == EDB_OK);

    EDB_PTR(uint8_t, 1) buffer = edb_pointer_data(pointer);

    CHECK(buffer != NULL);

    const uint64_t expected = UINT64_C(0x0123456789ABCDEF);

    edb_write_u64_le(buffer, expected);

    CHECK(edb_read_u64_le(buffer) == expected);

    CHECK(edb_pointer_destroy(pointer) == EDB_OK);
}

static void test_u16(void) {
    uint8_t buffer[2];

    const uint8_t expected[] = {0x34, 0x12};

    edb_write_u16_le(buffer, UINT16_C(0x1234));

    CHECK(memcmp(buffer, expected, sizeof(buffer)) == 0);
    CHECK(edb_read_u16_le(buffer) == UINT16_C(0x1234));
}

static void test_u32(void) {
    uint8_t buffer[4];

    const uint8_t expected[] = {0x78, 0x56, 0x34, 0x12};

    edb_write_u32_le(buffer, UINT32_C(0x12345678));

    CHECK(memcmp(buffer, expected, sizeof(buffer)) == 0);
    CHECK(edb_read_u32_le(buffer) == UINT32_C(0x12345678));
}

static void test_u64(void) {
    uint8_t buffer[8];

    const uint8_t expected[] = {0xEF, 0xCD, 0xAB, 0x89, 0x67, 0x45, 0x23, 0x01};

    edb_write_u64_le(buffer, UINT64_C(0x0123456789ABCDEF));

    CHECK(memcmp(buffer, expected, sizeof(buffer)) == 0);

    CHECK(edb_read_u64_le(buffer) == UINT64_C(0x0123456789ABCDEF));
}

static void test_boundary_values(void) {
    uint8_t buffer[8];

    edb_write_u16_le(buffer, 0);
    CHECK(edb_read_u16_le(buffer) == 0);

    edb_write_u16_le(buffer, UINT16_MAX);
    CHECK(edb_read_u16_le(buffer) == UINT16_MAX);

    edb_write_u32_le(buffer, 0);
    CHECK(edb_read_u32_le(buffer) == 0);

    edb_write_u32_le(buffer, UINT32_MAX);
    CHECK(edb_read_u32_le(buffer) == UINT32_MAX);

    edb_write_u64_le(buffer, 0);
    CHECK(edb_read_u64_le(buffer) == 0);

    edb_write_u64_le(buffer, UINT64_MAX);
    CHECK(edb_read_u64_le(buffer) == UINT64_MAX);
}

static void test_unaligned_access(void) {
    uint8_t buffer[10];

    memset(buffer, 0xAA, sizeof(buffer));

    edb_write_u64_le(buffer + 1, UINT64_MAX);

    CHECK(edb_read_u64_le(buffer + 1) == UINT64_MAX);
    CHECK(buffer[0] == 0xAA);
    CHECK(buffer[9] == 0xAA);
}

int main(void) {
    test_managed_buffer();
    test_u16();
    test_u32();
    test_u64();
    test_boundary_values();
    test_unaligned_access();

    printf("All serialization tests passed.\n");

    return EXIT_SUCCESS;
}