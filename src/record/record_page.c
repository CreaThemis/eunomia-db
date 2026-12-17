#include "record_page.h"

#include <string.h>

#include "core/serialize.h"
#include "record/record_codec.h"

static const uint8_t EDB_RECORD_PAGE_MAGIC[4] = {'E', 'D', 'R', 'P'};

/* Internal helpers */

static uint16_t edb_record_page_read_count(EDB_PTR(const edb_page_t, 1) page) {
    return edb_read_u16_le(page->data + EDB_RECORD_PAGE_COUNT_OFFSET);
}

static uint16_t edb_record_page_read_free_start(EDB_PTR(const edb_page_t, 1) page) {
    return edb_read_u16_le(page->data + EDB_RECORD_PAGE_FREE_START_OFFSET);
}

static uint16_t edb_record_page_read_free_end(EDB_PTR(const edb_page_t, 1) page) {
    return edb_read_u16_le(page->data + EDB_RECORD_PAGE_FREE_END_OFFSET);
}

static size_t edb_record_page_slot_offset(edb_slot_id_t slot_id) {
    return EDB_RECORD_PAGE_HEADER_SIZE + (size_t)slot_id * EDB_RECORD_PAGE_SLOT_SIZE;
}

/* Lifecycle */

edb_result_t edb_record_page_init(EDB_PTR(edb_page_t, 1) page) {
    if (page == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (page->id == EDB_METADATA_PAGE_ID) {
        return EDB_ERROR_INVALID_ARG;
    }

    memset(page->data, 0, sizeof(page->data));

    memcpy(page->data + EDB_RECORD_PAGE_MAGIC_OFFSET, EDB_RECORD_PAGE_MAGIC, sizeof(EDB_RECORD_PAGE_MAGIC));

    edb_write_u16_le(page->data + EDB_RECORD_PAGE_VERSION_OFFSET, EDB_RECORD_PAGE_VERSION);

    edb_write_u16_le(page->data + EDB_RECORD_PAGE_COUNT_OFFSET, 0);

    edb_write_u16_le(page->data + EDB_RECORD_PAGE_FREE_START_OFFSET, EDB_RECORD_PAGE_HEADER_SIZE);

    edb_write_u16_le(page->data + EDB_RECORD_PAGE_FREE_END_OFFSET, EDB_PAGE_SIZE);

    edb_write_u32_le(page->data + EDB_RECORD_PAGE_FLAGS_OFFSET, EDB_RECORD_PAGE_FLAGS_NONE);

    return EDB_OK;
}

/* Validation */

edb_result_t edb_record_page_validate(EDB_PTR(const edb_page_t, 1) page) {
    if (page == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (page->id == EDB_METADATA_PAGE_ID) {
        return EDB_ERROR_CORRUPTED;
    }

    if (memcmp(page->data + EDB_RECORD_PAGE_MAGIC_OFFSET, EDB_RECORD_PAGE_MAGIC, sizeof(EDB_RECORD_PAGE_MAGIC)) != 0) {
        return EDB_ERROR_CORRUPTED;
    }

    uint16_t version = edb_read_u16_le(page->data + EDB_RECORD_PAGE_VERSION_OFFSET);

    if (version != EDB_RECORD_PAGE_VERSION) {
        return EDB_ERROR_VERSION;
    }

    uint32_t flags = edb_read_u32_le(page->data + EDB_RECORD_PAGE_FLAGS_OFFSET);

    if (flags != EDB_RECORD_PAGE_FLAGS_NONE) {
        return EDB_ERROR_CORRUPTED;
    }

    uint16_t count = edb_record_page_read_count(page);
    uint16_t free_start = edb_record_page_read_free_start(page);
    uint16_t free_end = edb_record_page_read_free_end(page);

    size_t expected_start = EDB_RECORD_PAGE_HEADER_SIZE + (size_t)count * EDB_RECORD_PAGE_SLOT_SIZE;

    if (expected_start > EDB_PAGE_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    if (free_start != expected_start) {
        return EDB_ERROR_CORRUPTED;
    }

    if (free_start > free_end || free_end > EDB_PAGE_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    /*
     * Version 1 uses contiguous, append-only
     * record allocation from the end of the page.
     */

    size_t previous_end = EDB_PAGE_SIZE;

    for (uint16_t i = 0; i < count; ++i) {
        size_t slot_offset = edb_record_page_slot_offset(i);

        uint16_t offset = edb_read_u16_le(page->data + slot_offset);

        uint16_t length = edb_read_u16_le(page->data + slot_offset + 2);

        if (length < EDB_RECORD_HEADER_SIZE) {
            return EDB_ERROR_CORRUPTED;
        }

        if (offset < free_end || offset >= EDB_PAGE_SIZE) {
            return EDB_ERROR_CORRUPTED;
        }

        if ((size_t)length > EDB_PAGE_SIZE - (size_t)offset) {
            return EDB_ERROR_CORRUPTED;
        }

        if ((size_t)offset + length != previous_end) {
            return EDB_ERROR_CORRUPTED;
        }

        uint32_t encoded_size = edb_read_u32_le(page->data + offset + EDB_RECORD_SIZE_OFFSET);

        if (encoded_size != length) {
            return EDB_ERROR_CORRUPTED;
        }

        previous_end = offset;
    }

    if (previous_end != free_end) {
        return EDB_ERROR_CORRUPTED;
    }

    return EDB_OK;
}

/* Metadata */

edb_result_t edb_record_page_count(EDB_PTR(const edb_page_t, 1) page, EDB_PTR(uint16_t, 1) count) {
    if (count == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *count = 0;

    edb_result_t result = edb_record_page_validate(page);

    if (result != EDB_OK) {
        return result;
    }

    *count = edb_record_page_read_count(page);

    return EDB_OK;
}

edb_result_t edb_record_page_free_space(EDB_PTR(const edb_page_t, 1) page, EDB_PTR(size_t, 1) size) {
    if (size == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *size = 0;

    edb_result_t result = edb_record_page_validate(page);

    if (result != EDB_OK) {
        return result;
    }

    *size = edb_record_page_read_free_end(page) - edb_record_page_read_free_start(page);

    return EDB_OK;
}

/* Record operations */

edb_result_t edb_record_page_insert(EDB_PTR(edb_page_t, 1) page, EDB_PTR(const edb_record_t, 1) record,
                                    EDB_PTR(edb_slot_id_t, 1) slot_id) {
    if (page == NULL || record == NULL || slot_id == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_record_page_validate(page);

    if (result != EDB_OK) {
        return result;
    }

    size_t encoded_size = 0;

    result = edb_record_encoded_size(record, &encoded_size);

    if (result != EDB_OK) {
        return result;
    }

    uint16_t count = edb_record_page_read_count(page);

    uint16_t free_start = edb_record_page_read_free_start(page);

    uint16_t free_end = edb_record_page_read_free_end(page);

    size_t free_space = (size_t)free_end - free_start;

    if (encoded_size > EDB_RECORD_PAGE_MAX_RECORD_SIZE) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (free_space < EDB_RECORD_PAGE_SLOT_SIZE || encoded_size > free_space - EDB_RECORD_PAGE_SLOT_SIZE) {
        return EDB_ERROR;
    }

    uint8_t buffer[EDB_PAGE_SIZE];
    size_t written = 0;

    result = edb_record_encode(record, buffer, sizeof(buffer), &written);

    if (result != EDB_OK) {
        return result;
    }

    if (written != encoded_size) {
        return EDB_ERROR_CORRUPTED;
    }

    uint16_t record_offset = (uint16_t)(free_end - written);

    memcpy(page->data + record_offset, buffer, written);

    size_t slot_offset = edb_record_page_slot_offset(count);

    edb_write_u16_le(page->data + slot_offset, record_offset);

    edb_write_u16_le(page->data + slot_offset + 2, (uint16_t)written);

    edb_write_u16_le(page->data + EDB_RECORD_PAGE_COUNT_OFFSET, (uint16_t)(count + 1));

    edb_write_u16_le(page->data + EDB_RECORD_PAGE_FREE_START_OFFSET,
                     (uint16_t)(free_start + EDB_RECORD_PAGE_SLOT_SIZE));

    edb_write_u16_le(page->data + EDB_RECORD_PAGE_FREE_END_OFFSET, record_offset);

    *slot_id = count;

    return EDB_OK;
}

edb_result_t edb_record_page_get(EDB_PTR(const edb_page_t, 1) page, edb_slot_id_t slot_id,
                                 EDB_PTR(edb_record_t, 2) record) {
    if (record == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *record = NULL;

    edb_result_t result = edb_record_page_validate(page);

    if (result != EDB_OK) {
        return result;
    }

    uint16_t count = edb_record_page_read_count(page);

    if (slot_id >= count) {
        return EDB_ERROR_NOT_FOUND;
    }

    size_t slot_offset = edb_record_page_slot_offset(slot_id);

    uint16_t offset = edb_read_u16_le(page->data + slot_offset);

    uint16_t length = edb_read_u16_le(page->data + slot_offset + 2);

    size_t consumed = 0;

    result = edb_record_decode(page->data + offset, length, record, &consumed);

    if (result != EDB_OK) {
        return result;
    }

    if (consumed != length) {
        edb_record_destroy(*record);
        *record = NULL;

        return EDB_ERROR_CORRUPTED;
    }

    return EDB_OK;
}