#include "schema_page.h"

#include <string.h>

#include "core/serialize.h"
#include "pager/page_type.h"

/* Internal validation */

static edb_result_t edb_schema_page_validate_header(edb_page_id_t page_id,
                                                    EDB_PTR(const edb_schema_page_header_t, 1) header) {
    if (header == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (page_id == EDB_METADATA_PAGE_ID || page_id == EDB_INVALID_PAGE_ID) {
        return EDB_ERROR_INVALID_ARG;
    }

    if ((header->flags & ~EDB_SCHEMA_PAGE_FLAGS_SUPPORTED) != 0) {
        return EDB_ERROR_CORRUPTED;
    }

    if (header->payload_size == 0 || header->payload_size > EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    if (header->total_size < EDB_SCHEMA_HEADER_SIZE || header->total_size > EDB_SCHEMA_MAX_ENCODED_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    if (header->sequence >= EDB_SCHEMA_PAGE_MAX_CHAIN_LENGTH) {
        return EDB_ERROR_CORRUPTED;
    }

    const uint64_t payload_offset = (uint64_t)header->sequence * EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE;

    if (payload_offset >= header->total_size) {
        return EDB_ERROR_CORRUPTED;
    }

    const uint64_t remaining = header->total_size - payload_offset;

    const uint32_t expected_size =
        remaining > EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE ? EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE : (uint32_t)remaining;

    if (header->payload_size != expected_size) {
        return EDB_ERROR_CORRUPTED;
    }

    const int is_first = (header->flags & EDB_SCHEMA_PAGE_FLAG_FIRST) != 0;

    const int is_last = (header->flags & EDB_SCHEMA_PAGE_FLAG_LAST) != 0;

    if (is_first != (header->sequence == 0)) {
        return EDB_ERROR_CORRUPTED;
    }

    if (is_last != (remaining <= EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE)) {
        return EDB_ERROR_CORRUPTED;
    }

    if (is_last) {
        if (header->next_page_id != EDB_INVALID_PAGE_ID) {
            return EDB_ERROR_CORRUPTED;
        }
    } else {
        if (header->next_page_id == EDB_INVALID_PAGE_ID || header->next_page_id == EDB_METADATA_PAGE_ID ||
            header->next_page_id == page_id) {
            return EDB_ERROR_CORRUPTED;
        }
    }

    return EDB_OK;
}

/* Internal serialization */

static void edb_schema_page_read_header(EDB_PTR(const edb_page_t, 1) page,
                                        EDB_PTR(edb_schema_page_header_t, 1) header) {
    header->flags = edb_read_u16_le(page->data + EDB_SCHEMA_PAGE_FLAGS_OFFSET);

    header->next_page_id = edb_read_u64_le(page->data + EDB_SCHEMA_PAGE_NEXT_OFFSET);

    header->payload_size = edb_read_u32_le(page->data + EDB_SCHEMA_PAGE_PAYLOAD_SIZE_OFFSET);

    header->sequence = edb_read_u32_le(page->data + EDB_SCHEMA_PAGE_SEQUENCE_OFFSET);

    header->total_size = edb_read_u32_le(page->data + EDB_SCHEMA_PAGE_TOTAL_SIZE_OFFSET);
}

/* Initialization */

edb_result_t edb_schema_page_init(EDB_PTR(edb_page_t, 1) page, EDB_PTR(const edb_schema_page_header_t, 1) header,
                                  EDB_PTR(const uint8_t, 1) payload) {
    if (page == NULL || header == NULL || payload == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_schema_page_validate_header(page->id, header);

    if (result != EDB_OK) {
        return EDB_ERROR_INVALID_ARG;
    }

    /*
     * Construct a temporary page so that the original
     * page remains unchanged on validation failure.
     */

    edb_page_t initialized = {0};

    initialized.id = page->id;

    memcpy(initialized.data + EDB_SCHEMA_PAGE_MAGIC_OFFSET, EDB_PAGE_MAGIC_SCHEMA, EDB_PAGE_MAGIC_SIZE);

    edb_write_u16_le(initialized.data + EDB_SCHEMA_PAGE_VERSION_OFFSET, EDB_SCHEMA_PAGE_VERSION);

    edb_write_u16_le(initialized.data + EDB_SCHEMA_PAGE_FLAGS_OFFSET, header->flags);

    edb_write_u64_le(initialized.data + EDB_SCHEMA_PAGE_NEXT_OFFSET, header->next_page_id);

    edb_write_u32_le(initialized.data + EDB_SCHEMA_PAGE_PAYLOAD_SIZE_OFFSET, header->payload_size);

    edb_write_u32_le(initialized.data + EDB_SCHEMA_PAGE_SEQUENCE_OFFSET, header->sequence);

    edb_write_u32_le(initialized.data + EDB_SCHEMA_PAGE_TOTAL_SIZE_OFFSET, header->total_size);

    edb_write_u32_le(initialized.data + EDB_SCHEMA_PAGE_RESERVED_OFFSET, 0);

    memcpy(initialized.data + EDB_SCHEMA_PAGE_PAYLOAD_OFFSET, payload, header->payload_size);

    *page = initialized;

    return EDB_OK;
}

/* Validation */

edb_result_t edb_schema_page_validate(EDB_PTR(const edb_page_t, 1) page) {
    if (page == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_page_expect_type(page, EDB_PAGE_TYPE_SCHEMA);

    if (result != EDB_OK) {
        return result;
    }

    const uint16_t version = edb_read_u16_le(page->data + EDB_SCHEMA_PAGE_VERSION_OFFSET);

    if (version != EDB_SCHEMA_PAGE_VERSION) {
        return EDB_ERROR_VERSION;
    }

    const uint32_t reserved = edb_read_u32_le(page->data + EDB_SCHEMA_PAGE_RESERVED_OFFSET);

    if (reserved != 0) {
        return EDB_ERROR_CORRUPTED;
    }

    edb_schema_page_header_t header = {0};

    edb_schema_page_read_header(page, &header);

    return edb_schema_page_validate_header(page->id, &header);
}

/* Metadata */

edb_result_t edb_schema_page_get_header(EDB_PTR(const edb_page_t, 1) page,
                                        EDB_PTR(edb_schema_page_header_t, 1) header) {
    if (header == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    memset(header, 0, sizeof(*header));

    edb_result_t result = edb_schema_page_validate(page);

    if (result != EDB_OK) {
        return result;
    }

    edb_schema_page_read_header(page, header);

    return EDB_OK;
}

/* Payload */

edb_result_t edb_schema_page_get_payload(EDB_PTR(const edb_page_t, 1) page, EDB_PTR(const uint8_t, 2) payload,
                                         EDB_PTR(size_t, 1) size) {
    if (payload != NULL) {
        *payload = NULL;
    }

    if (size != NULL) {
        *size = 0;
    }

    if (page == NULL || payload == NULL || size == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_schema_page_header_t header = {0};

    edb_result_t result = edb_schema_page_get_header(page, &header);

    if (result != EDB_OK) {
        return result;
    }

    *payload = page->data + EDB_SCHEMA_PAGE_PAYLOAD_OFFSET;

    *size = header.payload_size;

    return EDB_OK;
}