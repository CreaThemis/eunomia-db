#include "value.h"

#include <string.h>

/* Internal helpers */

static int edb_value_is_bytes_type(edb_value_type_t type) {
    return type == EDB_TYPE_TEXT || type == EDB_TYPE_BLOB;
}

static edb_result_t edb_value_release(EDB_PTR(edb_value_t, 1) value) {
    if (value == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (edb_value_is_bytes_type(value->type)) {
        if (value->as.bytes.owner != NULL) {
            edb_result_t result = edb_pointer_destroy(value->as.bytes.owner);

            if (result != EDB_OK) {
                return result;
            }
        }
    }

    *value = (edb_value_t){0};

    return EDB_OK;
}

static edb_result_t edb_value_set_bytes(EDB_PTR(edb_value_t, 1) value, edb_value_type_t type,
                                        EDB_PTR(const void, 1) data, size_t size) {
    if (value == NULL || !edb_value_is_bytes_type(type)) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (data == NULL && size != 0) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_value_validate(value);

    if (result != EDB_OK) {
        return result;
    }

    size_t allocation_size = size;

    if (type == EDB_TYPE_TEXT) {
        if (size == SIZE_MAX) {
            return EDB_ERROR_INVALID_ARG;
        }

        allocation_size++;
    }

    if (allocation_size == 0) {
        allocation_size = 1;
    }

    EDB_PTR(edb_pointer_t, 1) owner = NULL;

    result = edb_pointer_create(allocation_size, EDB_POINTER_MIN_DEPTH, &owner);

    if (result != EDB_OK) {
        return result;
    }

    EDB_PTR(uint8_t, 1) buffer = edb_pointer_data(owner);

    if (buffer == NULL) {
        edb_pointer_destroy(owner);

        return EDB_ERROR_CORRUPTED;
    }

    if (size != 0) {
        memcpy(buffer, data, size);
    }

    if (type == EDB_TYPE_TEXT) {
        buffer[size] = '\0';
    }

    result = edb_value_release(value);

    if (result != EDB_OK) {
        edb_pointer_destroy(owner);

        return result;
    }

    value->type = type;
    value->as.bytes.owner = owner;
    value->as.bytes.size = size;

    return EDB_OK;
}

/* Lifecycle */

edb_result_t edb_value_init(EDB_PTR(edb_value_t, 1) value) {
    if (value == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *value = (edb_value_t){0};

    return EDB_OK;
}

edb_result_t edb_value_destroy(EDB_PTR(edb_value_t, 1) value) {
    return edb_value_release(value);
}

/* Setters */

edb_result_t edb_value_set_null(EDB_PTR(edb_value_t, 1) value) {
    return edb_value_release(value);
}

edb_result_t edb_value_set_integer(EDB_PTR(edb_value_t, 1) value, int64_t integer) {
    edb_result_t result = edb_value_release(value);

    if (result != EDB_OK) {
        return result;
    }

    value->type = EDB_TYPE_INTEGER;
    value->as.integer = integer;

    return EDB_OK;
}

edb_result_t edb_value_set_real(EDB_PTR(edb_value_t, 1) value, double real) {
    edb_result_t result = edb_value_release(value);

    if (result != EDB_OK) {
        return result;
    }

    value->type = EDB_TYPE_REAL;
    value->as.real = real;

    return EDB_OK;
}

edb_result_t edb_value_set_text(EDB_PTR(edb_value_t, 1) value, EDB_PTR(const char, 1) text, size_t size) {
    return edb_value_set_bytes(value, EDB_TYPE_TEXT, text, size);
}

edb_result_t edb_value_set_blob(EDB_PTR(edb_value_t, 1) value, EDB_PTR(const void, 1) data, size_t size) {
    return edb_value_set_bytes(value, EDB_TYPE_BLOB, data, size);
}

/* Getters */

edb_result_t edb_value_get_integer(EDB_PTR(const edb_value_t, 1) value, EDB_PTR(int64_t, 1) integer) {
    if (value == NULL || integer == NULL || value->type != EDB_TYPE_INTEGER) {
        return EDB_ERROR_INVALID_ARG;
    }

    *integer = value->as.integer;

    return EDB_OK;
}

edb_result_t edb_value_get_real(EDB_PTR(const edb_value_t, 1) value, EDB_PTR(double, 1) real) {
    if (value == NULL || real == NULL || value->type != EDB_TYPE_REAL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *real = value->as.real;

    return EDB_OK;
}

edb_result_t edb_value_get_text(EDB_PTR(const edb_value_t, 1) value, EDB_PTR(const char, 2) text,
                                EDB_PTR(size_t, 1) size) {
    if (value == NULL || text == NULL || size == NULL || value->type != EDB_TYPE_TEXT) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_value_validate(value);

    if (result != EDB_OK) {
        return result;
    }

    *text = edb_pointer_data(value->as.bytes.owner);
    *size = value->as.bytes.size;

    return EDB_OK;
}

edb_result_t edb_value_get_blob(EDB_PTR(const edb_value_t, 1) value, EDB_PTR(const void, 2) data,
                                EDB_PTR(size_t, 1) size) {
    if (value == NULL || data == NULL || size == NULL || value->type != EDB_TYPE_BLOB) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_value_validate(value);

    if (result != EDB_OK) {
        return result;
    }

    *data = edb_pointer_data(value->as.bytes.owner);
    *size = value->as.bytes.size;

    return EDB_OK;
}

/* Metadata */

edb_value_type_t edb_value_type(EDB_PTR(const edb_value_t, 1) value) {
    if (value == NULL) {
        return EDB_TYPE_NULL;
    }

    return value->type;
}

const char *edb_value_type_name(edb_value_type_t type) {
    switch (type) {
    case EDB_TYPE_NULL:
        return "NULL";

    case EDB_TYPE_INTEGER:
        return "INTEGER";

    case EDB_TYPE_REAL:
        return "REAL";

    case EDB_TYPE_TEXT:
        return "TEXT";

    case EDB_TYPE_BLOB:
        return "BLOB";

    default:
        return "UNKNOWN";
    }
}

int edb_value_is_null(EDB_PTR(const edb_value_t, 1) value) {
    return value != NULL && value->type == EDB_TYPE_NULL;
}

/* Ownership */

edb_result_t edb_value_copy(EDB_PTR(edb_value_t, 1) destination, EDB_PTR(const edb_value_t, 1) source) {
    if (destination == NULL || source == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_value_validate(source);

    if (result != EDB_OK) {
        return result;
    }

    if (destination == source) {
        return EDB_OK;
    }

    switch (source->type) {
    case EDB_TYPE_NULL:
        return edb_value_set_null(destination);

    case EDB_TYPE_INTEGER:
        return edb_value_set_integer(destination, source->as.integer);

    case EDB_TYPE_REAL:
        return edb_value_set_real(destination, source->as.real);

    case EDB_TYPE_TEXT:
    case EDB_TYPE_BLOB:
        return edb_value_set_bytes(destination, source->type, edb_pointer_data(source->as.bytes.owner),
                                   source->as.bytes.size);

    default:
        return EDB_ERROR_CORRUPTED;
    }
}

edb_result_t edb_value_move(EDB_PTR(edb_value_t, 1) destination, EDB_PTR(edb_value_t, 1) source) {
    if (destination == NULL || source == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_value_validate(source);

    if (result != EDB_OK) {
        return result;
    }

    if (destination == source) {
        return EDB_OK;
    }

    result = edb_value_release(destination);

    if (result != EDB_OK) {
        return result;
    }

    *destination = *source;
    *source = (edb_value_t){0};

    return EDB_OK;
}

/* Validation */

edb_result_t edb_value_validate(EDB_PTR(const edb_value_t, 1) value) {
    if (value == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    switch (value->type) {
    case EDB_TYPE_NULL:
    case EDB_TYPE_INTEGER:
    case EDB_TYPE_REAL:
        return EDB_OK;

    case EDB_TYPE_TEXT:
    case EDB_TYPE_BLOB:
        break;

    default:
        return EDB_ERROR_CORRUPTED;
    }

    if (value->as.bytes.owner == NULL) {
        return EDB_ERROR_CORRUPTED;
    }

    edb_result_t result = edb_pointer_validate(value->as.bytes.owner);

    if (result != EDB_OK) {
        return result;
    }

    size_t capacity = edb_pointer_size(value->as.bytes.owner);

    if (value->as.bytes.size > capacity) {
        return EDB_ERROR_CORRUPTED;
    }

    if (value->type == EDB_TYPE_TEXT) {
        if (value->as.bytes.size >= capacity) {
            return EDB_ERROR_CORRUPTED;
        }

        EDB_PTR(const uint8_t, 1) buffer = edb_pointer_data(value->as.bytes.owner);

        if (buffer == NULL || buffer[value->as.bytes.size] != '\0') {
            return EDB_ERROR_CORRUPTED;
        }
    }

    return EDB_OK;
}