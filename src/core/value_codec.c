#include "value_codec.h"

#include <float.h>
#include <limits.h>
#include <string.h>

#include "core/serialize.h"

/* Platform compatibility */

int edb_value_codec_real_supported(void) {
    if (CHAR_BIT != 8 || sizeof(double) != sizeof(uint64_t) || FLT_RADIX != 2 || DBL_MANT_DIG != 53 ||
        DBL_MAX_EXP != 1024 || DBL_MIN_EXP != -1021) {
        return 0;
    }

    const double positive = 1.0;
    const double negative = -1.0;
    const double fraction = 0.5;

    uint64_t positive_bits = 0;
    uint64_t negative_bits = 0;
    uint64_t fraction_bits = 0;

    memcpy(&positive_bits, &positive, sizeof(positive_bits));
    memcpy(&negative_bits, &negative, sizeof(negative_bits));
    memcpy(&fraction_bits, &fraction, sizeof(fraction_bits));

    return positive_bits == UINT64_C(0x3FF0000000000000) && negative_bits == UINT64_C(0xBFF0000000000000) &&
           fraction_bits == UINT64_C(0x3FE0000000000000);
}

/* Internal helpers */

static int64_t edb_value_decode_integer(uint64_t bits) {
    if (bits <= (uint64_t)INT64_MAX) {
        return (int64_t)bits;
    }

    return -INT64_C(1) - (int64_t)(UINT64_MAX - bits);
}

/* Size calculation */

edb_result_t edb_value_encoded_size(EDB_PTR(const edb_value_t, 1) value, EDB_PTR(size_t, 1) size) {
    if (size == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *size = 0;

    edb_result_t result = edb_value_validate(value);

    if (result != EDB_OK) {
        return result;
    }

    switch (value->type) {
    case EDB_TYPE_NULL:
        *size = EDB_VALUE_TAG_SIZE;

        return EDB_OK;

    case EDB_TYPE_REAL:
        if (!edb_value_codec_real_supported()) {
            return EDB_ERROR;
        }

        /* Fall through. */

    case EDB_TYPE_INTEGER:
        *size = EDB_VALUE_TAG_SIZE + EDB_VALUE_NUMERIC_SIZE;

        return EDB_OK;

    case EDB_TYPE_TEXT:
    case EDB_TYPE_BLOB:
        break;

    default:
        return EDB_ERROR_CORRUPTED;
    }

    const size_t payload_size = value->as.bytes.size;

    if (payload_size > EDB_VALUE_MAX_PAYLOAD) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (payload_size > SIZE_MAX - EDB_VALUE_VARIABLE_HEADER_SIZE) {
        return EDB_ERROR_INVALID_ARG;
    }

    *size = EDB_VALUE_VARIABLE_HEADER_SIZE + payload_size;

    return EDB_OK;
}

/* Encoding */

edb_result_t edb_value_encode(EDB_PTR(const edb_value_t, 1) value, EDB_PTR(uint8_t, 1) buffer, size_t buffer_size,
                              EDB_PTR(size_t, 1) written) {
    if (written == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *written = 0;

    if (value == NULL || buffer == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    size_t required_size = 0;

    edb_result_t result = edb_value_encoded_size(value, &required_size);

    if (result != EDB_OK) {
        return result;
    }

    if (buffer_size < required_size) {
        return EDB_ERROR_INVALID_ARG;
    }

    buffer[0] = (uint8_t)value->type;

    switch (value->type) {
    case EDB_TYPE_NULL:
        break;

    case EDB_TYPE_INTEGER:
        edb_write_u64_le(buffer + EDB_VALUE_TAG_SIZE, (uint64_t)value->as.integer);

        break;

    case EDB_TYPE_REAL: {
        uint64_t bits = 0;

        memcpy(&bits, &value->as.real, sizeof(bits));

        edb_write_u64_le(buffer + EDB_VALUE_TAG_SIZE, bits);

        break;
    }

    case EDB_TYPE_TEXT:
    case EDB_TYPE_BLOB: {
        const size_t payload_size = value->as.bytes.size;

        EDB_PTR(const void, 1) data = edb_pointer_data(value->as.bytes.owner);

        edb_write_u32_le(buffer + EDB_VALUE_TAG_SIZE, (uint32_t)payload_size);

        if (payload_size != 0) {
            memcpy(buffer + EDB_VALUE_VARIABLE_HEADER_SIZE, data, payload_size);
        }

        break;
    }

    default:
        return EDB_ERROR_CORRUPTED;
    }

    *written = required_size;

    return EDB_OK;
}

/* Decoding */

edb_result_t edb_value_decode(EDB_PTR(const uint8_t, 1) buffer, size_t buffer_size, EDB_PTR(edb_value_t, 1) value,
                              EDB_PTR(size_t, 1) consumed) {
    if (consumed == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *consumed = 0;

    if (buffer == NULL || value == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_value_validate(value);

    if (result != EDB_OK) {
        return result;
    }

    if (buffer_size < EDB_VALUE_TAG_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    edb_value_t decoded;

    result = edb_value_init(&decoded);

    if (result != EDB_OK) {
        return result;
    }

    size_t decoded_size = EDB_VALUE_TAG_SIZE;

    switch (buffer[0]) {
    case EDB_TYPE_NULL:
        break;

    case EDB_TYPE_INTEGER: {
        if (buffer_size < EDB_VALUE_TAG_SIZE + EDB_VALUE_NUMERIC_SIZE) {
            return EDB_ERROR_CORRUPTED;
        }

        const uint64_t bits = edb_read_u64_le(buffer + EDB_VALUE_TAG_SIZE);

        result = edb_value_set_integer(&decoded, edb_value_decode_integer(bits));

        decoded_size += EDB_VALUE_NUMERIC_SIZE;

        break;
    }

    case EDB_TYPE_REAL: {
        if (!edb_value_codec_real_supported()) {
            return EDB_ERROR;
        }

        if (buffer_size < EDB_VALUE_TAG_SIZE + EDB_VALUE_NUMERIC_SIZE) {
            return EDB_ERROR_CORRUPTED;
        }

        const uint64_t bits = edb_read_u64_le(buffer + EDB_VALUE_TAG_SIZE);

        double real = 0.0;

        memcpy(&real, &bits, sizeof(bits));

        result = edb_value_set_real(&decoded, real);

        decoded_size += EDB_VALUE_NUMERIC_SIZE;

        break;
    }

    case EDB_TYPE_TEXT:
    case EDB_TYPE_BLOB: {
        if (buffer_size < EDB_VALUE_VARIABLE_HEADER_SIZE) {
            return EDB_ERROR_CORRUPTED;
        }

        const uint32_t encoded_length = edb_read_u32_le(buffer + EDB_VALUE_TAG_SIZE);

#if SIZE_MAX < UINT32_MAX
        if (encoded_length > SIZE_MAX) {
            return EDB_ERROR_CORRUPTED;
        }
#endif
        const size_t payload_size = (size_t)encoded_length;

        if (payload_size > buffer_size - EDB_VALUE_VARIABLE_HEADER_SIZE) {
            return EDB_ERROR_CORRUPTED;
        }

        EDB_PTR(const uint8_t, 1) payload = buffer + EDB_VALUE_VARIABLE_HEADER_SIZE;

        if (buffer[0] == EDB_TYPE_TEXT) {
            result = edb_value_set_text(&decoded, (const char *)payload, payload_size);
        } else {
            result = edb_value_set_blob(&decoded, payload, payload_size);
        }

        decoded_size = EDB_VALUE_VARIABLE_HEADER_SIZE + payload_size;

        break;
    }

    default:
        return EDB_ERROR_CORRUPTED;
    }

    if (result != EDB_OK) {
        edb_value_destroy(&decoded);

        return result;
    }

    result = edb_value_move(value, &decoded);

    if (result != EDB_OK) {
        edb_value_destroy(&decoded);

        return result;
    }

    *consumed = decoded_size;

    return EDB_OK;
}