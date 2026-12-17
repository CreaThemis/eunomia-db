#include "schema_codec.h"

#include <string.h>

#include "core/serialize.h"

static const uint8_t EDB_SCHEMA_MAGIC[4] = {'E', 'D', 'S', 'C'};

/* Internal helpers */

static int edb_schema_codec_name_valid(EDB_PTR(const uint8_t, 1) name, size_t length) {
    if (length == 0 || length > EDB_SCHEMA_MAX_NAME_LENGTH) {
        return 0;
    }

    return memchr(name, '\0', length) == NULL;
}

/* Size calculation */

edb_result_t edb_schema_encoded_size(EDB_PTR(const edb_schema_t, 1) schema, EDB_PTR(size_t, 1) size) {
    if (size == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *size = 0;

    if (schema == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_schema_validate(schema);

    if (result != EDB_OK) {
        return result;
    }

    size_t total = EDB_SCHEMA_HEADER_SIZE + strlen(edb_schema_name(schema));

    const size_t count = edb_schema_column_count(schema);

    for (size_t i = 0; i < count; ++i) {
        EDB_PTR(const edb_column_t, 1) column = NULL;

        result = edb_schema_get_column(schema, i, &column);

        if (result != EDB_OK) {
            return result;
        }

        const size_t column_size = EDB_SCHEMA_COLUMN_HEADER_SIZE + strlen(column->name);

        if (SIZE_MAX - total < column_size) {
            return EDB_ERROR_INVALID_ARG;
        }

        total += column_size;
    }

    if (total > EDB_SCHEMA_MAX_ENCODED_SIZE) {
        return EDB_ERROR_INVALID_ARG;
    }

    *size = total;

    return EDB_OK;
}

/* Encoding */

edb_result_t edb_schema_encode(EDB_PTR(const edb_schema_t, 1) schema, EDB_PTR(uint8_t, 1) buffer, size_t buffer_size,
                               EDB_PTR(size_t, 1) written) {
    if (written == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *written = 0;

    if (schema == NULL || buffer == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    size_t required_size = 0;

    edb_result_t result = edb_schema_encoded_size(schema, &required_size);

    if (result != EDB_OK) {
        return result;
    }

    if (buffer_size < required_size) {
        return EDB_ERROR_INVALID_ARG;
    }

    EDB_PTR(const char, 1) name = edb_schema_name(schema);

    const size_t name_length = strlen(name);

    const size_t count = edb_schema_column_count(schema);

    /* Schema header */

    memcpy(buffer + EDB_SCHEMA_MAGIC_OFFSET, EDB_SCHEMA_MAGIC, sizeof(EDB_SCHEMA_MAGIC));

    edb_write_u16_le(buffer + EDB_SCHEMA_VERSION_OFFSET, EDB_SCHEMA_FORMAT_VERSION);

    edb_write_u16_le(buffer + EDB_SCHEMA_FLAGS_OFFSET, EDB_SCHEMA_FORMAT_FLAGS_NONE);

    edb_write_u32_le(buffer + EDB_SCHEMA_SIZE_OFFSET, (uint32_t)required_size);

    edb_write_u16_le(buffer + EDB_SCHEMA_COUNT_OFFSET, (uint16_t)count);

    edb_write_u16_le(buffer + EDB_SCHEMA_NAME_LENGTH_OFFSET, (uint16_t)name_length);

    size_t offset = EDB_SCHEMA_HEADER_SIZE;

    /* Schema name */

    memcpy(buffer + offset, name, name_length);

    offset += name_length;

    /* Column definitions */

    for (size_t i = 0; i < count; ++i) {
        EDB_PTR(const edb_column_t, 1) column = NULL;

        result = edb_schema_get_column(schema, i, &column);

        if (result != EDB_OK) {
            return result;
        }

        const size_t length = strlen(column->name);

        EDB_PTR(uint8_t, 1) header = buffer + offset;

        edb_write_u16_le(header + EDB_SCHEMA_COLUMN_NAME_LENGTH_OFFSET, (uint16_t)length);

        header[EDB_SCHEMA_COLUMN_TYPE_OFFSET] = (uint8_t)column->type;

        header[EDB_SCHEMA_COLUMN_RESERVED_OFFSET] = 0;

        edb_write_u32_le(header + EDB_SCHEMA_COLUMN_FLAGS_OFFSET, column->flags);

        offset += EDB_SCHEMA_COLUMN_HEADER_SIZE;

        memcpy(buffer + offset, column->name, length);

        offset += length;
    }

    *written = offset;

    return EDB_OK;
}

/* Decoding */

edb_result_t edb_schema_decode(EDB_PTR(const uint8_t, 1) buffer, size_t buffer_size, EDB_PTR(edb_schema_t, 2) schema,
                               EDB_PTR(size_t, 1) consumed) {
    if (schema != NULL) {
        *schema = NULL;
    }

    if (consumed != NULL) {
        *consumed = 0;
    }

    if (buffer == NULL || schema == NULL || consumed == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (buffer_size < EDB_SCHEMA_HEADER_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    /* Validate schema header */

    if (memcmp(buffer + EDB_SCHEMA_MAGIC_OFFSET, EDB_SCHEMA_MAGIC, sizeof(EDB_SCHEMA_MAGIC)) != 0) {
        return EDB_ERROR_CORRUPTED;
    }

    const uint16_t version = edb_read_u16_le(buffer + EDB_SCHEMA_VERSION_OFFSET);

    if (version != EDB_SCHEMA_FORMAT_VERSION) {
        return EDB_ERROR_VERSION;
    }

    const uint16_t flags = edb_read_u16_le(buffer + EDB_SCHEMA_FLAGS_OFFSET);

    if (flags != EDB_SCHEMA_FORMAT_FLAGS_NONE) {
        return EDB_ERROR_CORRUPTED;
    }

    const uint32_t encoded_size = edb_read_u32_le(buffer + EDB_SCHEMA_SIZE_OFFSET);

    if (encoded_size < EDB_SCHEMA_HEADER_SIZE || encoded_size > EDB_SCHEMA_MAX_ENCODED_SIZE ||
        encoded_size > buffer_size) {
        return EDB_ERROR_CORRUPTED;
    }

    const size_t total = (size_t)encoded_size;

    const uint16_t count = edb_read_u16_le(buffer + EDB_SCHEMA_COUNT_OFFSET);

    if (count == 0 || count > EDB_SCHEMA_MAX_COLUMNS) {
        return EDB_ERROR_CORRUPTED;
    }

    const uint16_t name_length = edb_read_u16_le(buffer + EDB_SCHEMA_NAME_LENGTH_OFFSET);

    size_t offset = EDB_SCHEMA_HEADER_SIZE;

    if (name_length > total - offset || !edb_schema_codec_name_valid(buffer + offset, name_length)) {
        return EDB_ERROR_CORRUPTED;
    }

    /* Decode schema name */

    char name[EDB_SCHEMA_MAX_NAME_LENGTH + 1u];

    memcpy(name, buffer + offset, name_length);

    name[name_length] = '\0';

    offset += name_length;

    EDB_PTR(edb_schema_t, 1) instance = NULL;

    edb_result_t result = edb_schema_create(name, &instance);

    if (result != EDB_OK) {
        return result;
    }

    /* Decode column definitions */

    for (size_t i = 0; i < count; ++i) {
        if (total - offset < EDB_SCHEMA_COLUMN_HEADER_SIZE) {
            result = EDB_ERROR_CORRUPTED;
            goto failure;
        }

        EDB_PTR(const uint8_t, 1) header = buffer + offset;

        const uint16_t length = edb_read_u16_le(header + EDB_SCHEMA_COLUMN_NAME_LENGTH_OFFSET);

        const uint8_t type = header[EDB_SCHEMA_COLUMN_TYPE_OFFSET];

        const uint8_t reserved = header[EDB_SCHEMA_COLUMN_RESERVED_OFFSET];

        const uint32_t column_flags = edb_read_u32_le(header + EDB_SCHEMA_COLUMN_FLAGS_OFFSET);

        if (reserved != 0) {
            result = EDB_ERROR_CORRUPTED;
            goto failure;
        }

        offset += EDB_SCHEMA_COLUMN_HEADER_SIZE;

        if (length > total - offset || !edb_schema_codec_name_valid(buffer + offset, length)) {
            result = EDB_ERROR_CORRUPTED;
            goto failure;
        }

        char column_name[EDB_SCHEMA_MAX_NAME_LENGTH + 1u];

        memcpy(column_name, buffer + offset, length);

        column_name[length] = '\0';

        offset += length;

        result = edb_schema_add_column(instance, column_name, (edb_value_type_t)type, column_flags);

        if (result != EDB_OK) {
            if (result != EDB_ERROR_OUT_OF_MEMORY) {
                result = EDB_ERROR_CORRUPTED;
            }

            goto failure;
        }
    }

    /* Reject unexpected bytes inside the encoded schema. */

    if (offset != total) {
        result = EDB_ERROR_CORRUPTED;
        goto failure;
    }

    result = edb_schema_validate(instance);

    if (result != EDB_OK) {
        result = EDB_ERROR_CORRUPTED;
        goto failure;
    }

    *schema = instance;
    *consumed = total;

    return EDB_OK;

failure:
    edb_schema_destroy(instance);

    return result;
}