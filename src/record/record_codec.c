#include "record_codec.h"

#include "core/serialize.h"
#include "core/value_codec.h"

/* Size calculation */

edb_result_t edb_record_encoded_size(EDB_PTR(const edb_record_t, 1) record, EDB_PTR(size_t, 1) size) {
    if (size == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *size = 0;

    if (record == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_record_validate(record);

    if (result != EDB_OK) {
        return result;
    }

    const size_t column_count = edb_record_column_count(record);

    size_t total = EDB_RECORD_HEADER_SIZE;

    for (size_t i = 0; i < column_count; ++i) {
        EDB_PTR(const edb_value_t, 1) value = NULL;

        result = edb_record_get(record, i, &value);

        if (result != EDB_OK) {
            return result;
        }

        size_t value_size = 0;

        result = edb_value_encoded_size(value, &value_size);

        if (result != EDB_OK) {
            return result;
        }

        if (value_size > SIZE_MAX - total) {
            return EDB_ERROR_INVALID_ARG;
        }

        if (value_size > EDB_RECORD_MAX_ENCODED_SIZE - total) {
            return EDB_ERROR_INVALID_ARG;
        }

        total += value_size;
    }

    *size = total;

    return EDB_OK;
}

/* Encoding */

edb_result_t edb_record_encode(EDB_PTR(const edb_record_t, 1) record, EDB_PTR(uint8_t, 1) buffer, size_t buffer_size,
                               EDB_PTR(size_t, 1) written) {
    if (written == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *written = 0;

    if (record == NULL || buffer == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    size_t required_size = 0;

    edb_result_t result = edb_record_encoded_size(record, &required_size);

    if (result != EDB_OK) {
        return result;
    }

    if (buffer_size < required_size) {
        return EDB_ERROR_INVALID_ARG;
    }

    const size_t column_count = edb_record_column_count(record);

    if (column_count > UINT16_MAX) {
        return EDB_ERROR_INVALID_ARG;
    }

    /* Record header */

    edb_write_u32_le(buffer + EDB_RECORD_SIZE_OFFSET, (uint32_t)required_size);

    edb_write_u16_le(buffer + EDB_RECORD_COUNT_OFFSET, (uint16_t)column_count);

    edb_write_u16_le(buffer + EDB_RECORD_FLAGS_OFFSET, EDB_RECORD_FLAGS_NONE);

    /* Value payload */

    size_t offset = EDB_RECORD_HEADER_SIZE;

    for (size_t i = 0; i < column_count; ++i) {
        EDB_PTR(const edb_value_t, 1) value = NULL;

        result = edb_record_get(record, i, &value);

        if (result != EDB_OK) {
            return result;
        }

        size_t value_written = 0;

        result = edb_value_encode(value, buffer + offset, required_size - offset, &value_written);

        if (result != EDB_OK) {
            return result;
        }

        if (value_written == 0 || value_written > required_size - offset) {
            return EDB_ERROR_CORRUPTED;
        }

        offset += value_written;
    }

    if (offset != required_size) {
        return EDB_ERROR_CORRUPTED;
    }

    *written = offset;

    return EDB_OK;
}

/* Decoding */

edb_result_t edb_record_decode(EDB_PTR(const uint8_t, 1) buffer, size_t buffer_size, EDB_PTR(edb_record_t, 2) record,
                               EDB_PTR(size_t, 1) consumed) {
    if (record == NULL || consumed == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *record = NULL;
    *consumed = 0;

    if (buffer == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (buffer_size < EDB_RECORD_HEADER_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    /* Read record header */

    const uint32_t record_size = edb_read_u32_le(buffer + EDB_RECORD_SIZE_OFFSET);

    const uint16_t column_count = edb_read_u16_le(buffer + EDB_RECORD_COUNT_OFFSET);

    const uint16_t flags = edb_read_u16_le(buffer + EDB_RECORD_FLAGS_OFFSET);

    /* Validate record header */

    if (record_size < EDB_RECORD_HEADER_SIZE || record_size > buffer_size) {
        return EDB_ERROR_CORRUPTED;
    }

    if (column_count > EDB_RECORD_MAX_COLUMNS) {
        return EDB_ERROR_CORRUPTED;
    }

    if (flags != EDB_RECORD_FLAGS_NONE) {
        return EDB_ERROR_VERSION;
    }

    /*
     * Each encoded value requires at least
     * one byte for its type tag.
     */

    if (column_count > record_size - EDB_RECORD_HEADER_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    /* Allocate record */

    EDB_PTR(edb_record_t, 1) instance = NULL;

    edb_result_t result = edb_record_create(column_count, &instance);

    if (result != EDB_OK) {
        return result;
    }

    size_t offset = EDB_RECORD_HEADER_SIZE;

    /* Decode individual values */

    for (size_t i = 0; i < column_count; ++i) {
        edb_value_t value = {0};

        result = edb_value_init(&value);

        if (result != EDB_OK) {
            goto failure;
        }

        size_t value_consumed = 0;

        result = edb_value_decode(buffer + offset, record_size - offset, &value, &value_consumed);

        if (result != EDB_OK) {
            edb_value_destroy(&value);

            goto failure;
        }

        if (value_consumed == 0 || value_consumed > record_size - offset) {
            edb_value_destroy(&value);

            result = EDB_ERROR_CORRUPTED;

            goto failure;
        }

        result = edb_record_set_move(instance, i, &value);

        edb_value_destroy(&value);

        if (result != EDB_OK) {
            goto failure;
        }

        offset += value_consumed;
    }

    if (offset != record_size) {
        result = EDB_ERROR_CORRUPTED;

        goto failure;
    }

    result = edb_record_validate(instance);

    if (result != EDB_OK) {
        goto failure;
    }

    *record = instance;
    *consumed = offset;

    return EDB_OK;

failure:

    edb_record_destroy(instance);

    return result;
}