#include "file_header.h"

#include <string.h>

#include "core/serialize.h"

#define EDB_OFFSET_MAGIC 0
#define EDB_OFFSET_VERSION 8
#define EDB_OFFSET_PAGE_SIZE 12
#define EDB_OFFSET_PAGE_COUNT 16
#define EDB_OFFSET_SCHEMA_PAGE 24
#define EDB_OFFSET_FREE_PAGE 32
#define EDB_OFFSET_FLAGS 40
#define EDB_OFFSET_RESERVED 48

static const uint8_t EDB_FILE_MAGIC[EDB_FILE_MAGIC_SIZE] = {'E', 'U', 'N', 'O', 'M', 'I', 'A', 'D'};

edb_result_t edb_file_header_init(EDB_PTR(edb_file_header_t, 1) header) {
    if (header == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    memset(header, 0, sizeof(*header));

    header->format_version = EDB_FILE_FORMAT_VERSION;
    header->page_size = EDB_DEFAULT_PAGE_SIZE;
    header->page_count = 1;
    header->schema_page = EDB_INVALID_PAGE_ID;
    header->free_page = EDB_INVALID_PAGE_ID;
    header->flags = 0;

    return EDB_OK;
}

edb_result_t edb_file_header_validate(EDB_PTR(const edb_file_header_t, 1) header) {
    if (header == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (header->format_version != EDB_FILE_FORMAT_VERSION) {
        return EDB_ERROR_VERSION;
    }

    if (header->page_size != EDB_DEFAULT_PAGE_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    if (header->page_count == 0 || header->page_count > UINT64_MAX / header->page_size) {
        return EDB_ERROR_CORRUPTED;
    }

    if (header->schema_page != EDB_INVALID_PAGE_ID &&
        (header->schema_page == 0 || header->schema_page >= header->page_count)) {
        return EDB_ERROR_CORRUPTED;
    }

    if (header->free_page != EDB_INVALID_PAGE_ID &&
        (header->free_page == 0 || header->free_page >= header->page_count)) {
        return EDB_ERROR_CORRUPTED;
    }

    if (header->flags != 0) {
        return EDB_ERROR_VERSION;
    }

    return EDB_OK;
}

edb_result_t edb_file_header_encode(EDB_PTR(const edb_file_header_t, 1) header, EDB_PTR(uint8_t, 1) buffer,
                                    size_t buffer_size) {
    if (header == NULL || buffer == NULL || buffer_size < EDB_FILE_HEADER_SIZE) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_file_header_validate(header);

    if (result != EDB_OK) {
        return result;
    }

    memset(buffer, 0, EDB_FILE_HEADER_SIZE);

    memcpy(buffer + EDB_OFFSET_MAGIC, EDB_FILE_MAGIC, EDB_FILE_MAGIC_SIZE);

    edb_write_u32_le(buffer + EDB_OFFSET_VERSION, header->format_version);

    edb_write_u32_le(buffer + EDB_OFFSET_PAGE_SIZE, header->page_size);

    edb_write_u64_le(buffer + EDB_OFFSET_PAGE_COUNT, header->page_count);

    edb_write_u64_le(buffer + EDB_OFFSET_SCHEMA_PAGE, header->schema_page);

    edb_write_u64_le(buffer + EDB_OFFSET_FREE_PAGE, header->free_page);

    edb_write_u64_le(buffer + EDB_OFFSET_FLAGS, header->flags);

    return EDB_OK;
}

edb_result_t edb_file_header_decode(EDB_PTR(const uint8_t, 1) buffer, size_t buffer_size,
                                    EDB_PTR(edb_file_header_t, 1) header) {
    if (buffer == NULL || header == NULL || buffer_size < EDB_FILE_HEADER_SIZE) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (memcmp(buffer + EDB_OFFSET_MAGIC, EDB_FILE_MAGIC, EDB_FILE_MAGIC_SIZE) != 0) {
        return EDB_ERROR_CORRUPTED;
    }

    edb_file_header_t decoded = {0};

    decoded.format_version = edb_read_u32_le(buffer + EDB_OFFSET_VERSION);

    decoded.page_size = edb_read_u32_le(buffer + EDB_OFFSET_PAGE_SIZE);

    decoded.page_count = edb_read_u64_le(buffer + EDB_OFFSET_PAGE_COUNT);

    decoded.schema_page = edb_read_u64_le(buffer + EDB_OFFSET_SCHEMA_PAGE);

    decoded.free_page = edb_read_u64_le(buffer + EDB_OFFSET_FREE_PAGE);

    decoded.flags = edb_read_u64_le(buffer + EDB_OFFSET_FLAGS);

    edb_result_t result = edb_file_header_validate(&decoded);

    if (result != EDB_OK) {
        return result;
    }

    for (size_t i = EDB_OFFSET_RESERVED; i < EDB_FILE_HEADER_SIZE; ++i) {
        if (buffer[i] != 0) {
            return EDB_ERROR_CORRUPTED;
        }
    }

    *header = decoded;

    return EDB_OK;
}

edb_result_t edb_file_header_read(EDB_PTR(edb_storage_t, 1) storage, EDB_PTR(edb_file_header_t, 1) header) {
    if (storage == NULL || header == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    uint8_t buffer[EDB_FILE_HEADER_SIZE];

    edb_result_t result = edb_storage_read(storage, 0, buffer, sizeof(buffer));

    if (result != EDB_OK) {
        return result;
    }

    return edb_file_header_decode(buffer, sizeof(buffer), header);
}

edb_result_t edb_file_header_write(EDB_PTR(edb_storage_t, 1) storage, EDB_PTR(const edb_file_header_t, 1) header) {
    if (storage == NULL || header == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    uint8_t buffer[EDB_FILE_HEADER_SIZE];

    edb_result_t result = edb_file_header_encode(header, buffer, sizeof(buffer));

    if (result != EDB_OK) {
        return result;
    }

    return edb_storage_write(storage, 0, buffer, sizeof(buffer));
}