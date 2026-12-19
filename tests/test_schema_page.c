#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/serialize.h"
#include "pager/page_type.h"
#include "schema/schema_page.h"

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition, __FILE__, __LINE__);                             \
            exit(EXIT_FAILURE);                                                                                        \
        }                                                                                                              \
    } while (0)

/* Fixtures */

static edb_schema_page_header_t create_header(uint16_t flags, edb_page_id_t next, uint32_t payload_size,
                                              uint32_t sequence, uint32_t total_size) {
    edb_schema_page_header_t header = {0};

    header.flags = flags;
    header.next_page_id = next;
    header.payload_size = payload_size;
    header.sequence = sequence;
    header.total_size = total_size;

    return header;
}

static edb_page_t create_single_page(void) {
    edb_page_t page = {0};

    page.id = 1;

    uint8_t payload[128];

    memset(payload, 0xAB, sizeof(payload));

    edb_schema_page_header_t header = create_header(EDB_SCHEMA_PAGE_FLAG_FIRST | EDB_SCHEMA_PAGE_FLAG_LAST,
                                                    EDB_INVALID_PAGE_ID, sizeof(payload), 0, sizeof(payload));

    CHECK(edb_schema_page_init(&page, &header, payload) == EDB_OK);

    return page;
}

/* Tests */

static void test_single_page(void) {
    edb_page_t page = create_single_page();

    CHECK(edb_schema_page_validate(&page) == EDB_OK);

    CHECK(edb_page_expect_type(&page, EDB_PAGE_TYPE_SCHEMA) == EDB_OK);

    edb_schema_page_header_t header = {0};

    CHECK(edb_schema_page_get_header(&page, &header) == EDB_OK);

    CHECK(header.flags == (EDB_SCHEMA_PAGE_FLAG_FIRST | EDB_SCHEMA_PAGE_FLAG_LAST));

    CHECK(header.next_page_id == EDB_INVALID_PAGE_ID);
    CHECK(header.sequence == 0);
    CHECK(header.payload_size == 128);
    CHECK(header.total_size == 128);
}

static void test_payload(void) {
    edb_page_t page = create_single_page();

    EDB_PTR(const uint8_t, 1) payload = NULL;

    size_t size = 0;

    CHECK(edb_schema_page_get_payload(&page, &payload, &size) == EDB_OK);

    CHECK(size == 128);

    CHECK(payload == page.data + EDB_SCHEMA_PAGE_PAYLOAD_OFFSET);

    for (size_t i = 0; i < size; ++i) {
        CHECK(payload[i] == 0xAB);
    }
}

static void test_binary_format(void) {
    edb_page_t page = create_single_page();

    CHECK(memcmp(page.data, "EDSP", 4) == 0);

    CHECK(edb_read_u16_le(page.data + EDB_SCHEMA_PAGE_VERSION_OFFSET) == EDB_SCHEMA_PAGE_VERSION);

    CHECK(edb_read_u64_le(page.data + EDB_SCHEMA_PAGE_NEXT_OFFSET) == EDB_INVALID_PAGE_ID);

    CHECK(edb_read_u32_le(page.data + EDB_SCHEMA_PAGE_RESERVED_OFFSET) == 0);

    for (size_t i = EDB_SCHEMA_PAGE_PAYLOAD_OFFSET + 128; i < EDB_PAGE_SIZE; ++i) {
        CHECK(page.data[i] == 0);
    }
}

static void test_multi_page_headers(void) {
    const uint32_t capacity = EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE;

    const uint32_t total = capacity * 2u + 100u;

    uint8_t payload[EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE];

    memset(payload, 0xCD, sizeof(payload));

    edb_page_t first = {0};
    edb_page_t middle = {0};
    edb_page_t last = {0};

    first.id = 1;
    middle.id = 2;
    last.id = 3;

    edb_schema_page_header_t header = create_header(EDB_SCHEMA_PAGE_FLAG_FIRST, 2, capacity, 0, total);

    CHECK(edb_schema_page_init(&first, &header, payload) == EDB_OK);

    header = create_header(EDB_SCHEMA_PAGE_FLAG_NONE, 3, capacity, 1, total);

    CHECK(edb_schema_page_init(&middle, &header, payload) == EDB_OK);

    header = create_header(EDB_SCHEMA_PAGE_FLAG_LAST, EDB_INVALID_PAGE_ID, 100, 2, total);

    CHECK(edb_schema_page_init(&last, &header, payload) == EDB_OK);

    CHECK(edb_schema_page_validate(&first) == EDB_OK);
    CHECK(edb_schema_page_validate(&middle) == EDB_OK);
    CHECK(edb_schema_page_validate(&last) == EDB_OK);
}

static void test_exact_page_capacity(void) {
    edb_page_t page = {0};

    page.id = 1;

    uint8_t payload[EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE];

    memset(payload, 0xAA, sizeof(payload));

    edb_schema_page_header_t header = create_header(EDB_SCHEMA_PAGE_FLAG_FIRST | EDB_SCHEMA_PAGE_FLAG_LAST,
                                                    EDB_INVALID_PAGE_ID, sizeof(payload), 0, sizeof(payload));

    CHECK(edb_schema_page_init(&page, &header, payload) == EDB_OK);

    CHECK(edb_schema_page_validate(&page) == EDB_OK);

    CHECK(page.data[EDB_PAGE_SIZE - 1u] == 0xAA);
}

static void test_maximum_chain(void) {
    const uint32_t total = EDB_SCHEMA_MAX_ENCODED_SIZE;

    const uint32_t capacity = EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE;

    const uint32_t count = EDB_SCHEMA_PAGE_MAX_CHAIN_LENGTH;

    uint8_t payload[EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE];

    memset(payload, 0xEF, sizeof(payload));

    CHECK(count == 67);

    uint32_t accumulated = 0;

    for (uint32_t i = 0; i < count; ++i) {
        edb_page_t page = {0};

        page.id = (edb_page_id_t)i + 1u;

        const uint32_t remaining = total - accumulated;

        const uint32_t size = remaining > capacity ? capacity : remaining;

        uint16_t flags = EDB_SCHEMA_PAGE_FLAG_NONE;

        if (i == 0) {
            flags |= EDB_SCHEMA_PAGE_FLAG_FIRST;
        }

        if (i == count - 1u) {
            flags |= EDB_SCHEMA_PAGE_FLAG_LAST;
        }

        const edb_page_id_t next = i == count - 1u ? EDB_INVALID_PAGE_ID : page.id + 1u;

        edb_schema_page_header_t header = create_header(flags, next, size, i, total);

        CHECK(edb_schema_page_init(&page, &header, payload) == EDB_OK);

        CHECK(edb_schema_page_validate(&page) == EDB_OK);

        accumulated += size;
    }

    CHECK(accumulated == total);
}

static void test_corrupted_header(void) {
    edb_page_t original = create_single_page();

    edb_page_t page = original;

    /* Invalid magic */

    page.data[0] = 'X';

    CHECK(edb_schema_page_validate(&page) == EDB_ERROR_CORRUPTED);

    /* Unsupported version */

    page = original;

    edb_write_u16_le(page.data + EDB_SCHEMA_PAGE_VERSION_OFFSET, 999);

    CHECK(edb_schema_page_validate(&page) == EDB_ERROR_VERSION);

    /* Unknown flags */

    page = original;

    edb_write_u16_le(page.data + EDB_SCHEMA_PAGE_FLAGS_OFFSET, UINT16_MAX);

    CHECK(edb_schema_page_validate(&page) == EDB_ERROR_CORRUPTED);

    /* Reserved field */

    page = original;

    edb_write_u32_le(page.data + EDB_SCHEMA_PAGE_RESERVED_OFFSET, 1);

    CHECK(edb_schema_page_validate(&page) == EDB_ERROR_CORRUPTED);

    /* Invalid payload size */

    page = original;

    edb_write_u32_le(page.data + EDB_SCHEMA_PAGE_PAYLOAD_SIZE_OFFSET, UINT32_MAX);

    CHECK(edb_schema_page_validate(&page) == EDB_ERROR_CORRUPTED);

    /* Invalid sequence */

    page = original;

    edb_write_u32_le(page.data + EDB_SCHEMA_PAGE_SEQUENCE_OFFSET, UINT32_MAX);

    CHECK(edb_schema_page_validate(&page) == EDB_ERROR_CORRUPTED);

    /* Invalid total size */

    page = original;

    edb_write_u32_le(page.data + EDB_SCHEMA_PAGE_TOTAL_SIZE_OFFSET, UINT32_MAX);

    CHECK(edb_schema_page_validate(&page) == EDB_ERROR_CORRUPTED);
}

static void test_invalid_next_page(void) {
    edb_page_t page = {0};

    page.id = 1;

    uint8_t payload[EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE];

    memset(payload, 0, sizeof(payload));

    edb_schema_page_header_t header =
        create_header(EDB_SCHEMA_PAGE_FLAG_FIRST, page.id, sizeof(payload), 0, sizeof(payload) + 100u);

    /* Self-reference */

    CHECK(edb_schema_page_init(&page, &header, payload) == EDB_ERROR_INVALID_ARG);

    /* Metadata page reference */

    header.next_page_id = EDB_METADATA_PAGE_ID;

    CHECK(edb_schema_page_init(&page, &header, payload) == EDB_ERROR_INVALID_ARG);

    /* Missing continuation page */

    header.next_page_id = EDB_INVALID_PAGE_ID;

    CHECK(edb_schema_page_init(&page, &header, payload) == EDB_ERROR_INVALID_ARG);

    /* LAST page must not reference another page */

    header.flags = EDB_SCHEMA_PAGE_FLAG_FIRST | EDB_SCHEMA_PAGE_FLAG_LAST;

    header.total_size = sizeof(payload);
    header.next_page_id = 2;

    CHECK(edb_schema_page_init(&page, &header, payload) == EDB_ERROR_INVALID_ARG);
}

static void test_invalid_initialization_preserves_page(void) {
    edb_page_t page = create_single_page();

    const edb_page_t original = page;

    uint8_t payload[128] = {0};

    edb_schema_page_header_t header =
        create_header(EDB_SCHEMA_PAGE_FLAG_NONE, EDB_INVALID_PAGE_ID, sizeof(payload), 0, sizeof(payload));

    CHECK(edb_schema_page_init(&page, &header, payload) == EDB_ERROR_INVALID_ARG);

    CHECK(page.id == original.id);

    CHECK(memcmp(page.data, original.data, EDB_PAGE_SIZE) == 0);
}

static void test_invalid_arguments(void) {
    edb_page_t page = create_single_page();

    edb_schema_page_header_t header = {0};

    EDB_PTR(const uint8_t, 1) payload = NULL;

    size_t size = 0;

    CHECK(edb_schema_page_validate(NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_page_get_header(NULL, &header) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_page_get_header(&page, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_page_get_payload(NULL, &payload, &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_page_get_payload(&page, NULL, &size) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_page_get_payload(&page, &payload, NULL) == EDB_ERROR_INVALID_ARG);

    CHECK(edb_schema_page_init(&page, &header, NULL) == EDB_ERROR_INVALID_ARG);
}

int main(void) {
    test_single_page();
    test_payload();
    test_binary_format();
    test_multi_page_headers();
    test_exact_page_capacity();
    test_maximum_chain();
    test_corrupted_header();
    test_invalid_next_page();
    test_invalid_initialization_preserves_page();
    test_invalid_arguments();

    printf("All schema page tests passed.\n");

    return EXIT_SUCCESS;
}