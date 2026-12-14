#include "record.h"

#include <stdlib.h>

#include "memory/pointer.h"

struct edb_record {
    size_t column_count;

    EDB_PTR(edb_pointer_t, 1) owner;
    EDB_PTR(edb_value_t, 1) values;
};

/* Internal helpers */

static edb_result_t edb_record_check_index(EDB_PTR(const edb_record_t, 1) record, size_t index) {
    if (record == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (index >= record->column_count) {
        return EDB_ERROR_INVALID_ARG;
    }

    return EDB_OK;
}

static edb_result_t edb_record_release_values(EDB_PTR(edb_record_t, 1) record) {
    edb_result_t result = EDB_OK;

    for (size_t i = 0; i < record->column_count; ++i) {
        edb_result_t current = edb_value_destroy(&record->values[i]);

        if (result == EDB_OK && current != EDB_OK) {
            result = current;
        }
    }

    if (record->owner != NULL) {
        edb_result_t current = edb_pointer_destroy(record->owner);

        if (result == EDB_OK && current != EDB_OK) {
            result = current;
        }
    }

    record->column_count = 0;
    record->owner = NULL;
    record->values = NULL;

    return result;
}

static edb_result_t edb_record_allocate_values(EDB_PTR(edb_record_t, 1) record, size_t column_count) {
    if (column_count > EDB_RECORD_MAX_COLUMNS) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (column_count == 0) {
        return EDB_OK;
    }

    if (column_count > SIZE_MAX / sizeof(edb_value_t)) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_pointer_create(column_count * sizeof(edb_value_t), 1, &record->owner);

    if (result != EDB_OK) {
        return result;
    }

    record->values = edb_pointer_data(record->owner);

    for (size_t i = 0; i < column_count; ++i) {
        result = edb_value_init(&record->values[i]);

        if (result != EDB_OK) {
            edb_record_release_values(record);

            return result;
        }

        ++record->column_count;
    }

    return EDB_OK;
}

/* Lifecycle */

edb_result_t edb_record_create(size_t column_count, EDB_PTR(edb_record_t, 2) record) {
    if (record == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *record = NULL;

    if (column_count > EDB_RECORD_MAX_COLUMNS) {
        return EDB_ERROR_INVALID_ARG;
    }

    EDB_PTR(edb_record_t, 1) instance = calloc(1, sizeof(*instance));

    if (instance == NULL) {
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    edb_result_t result = edb_record_allocate_values(instance, column_count);

    if (result != EDB_OK) {
        free(instance);

        return result;
    }

    *record = instance;

    return EDB_OK;
}

edb_result_t edb_record_destroy(EDB_PTR(edb_record_t, 1) record) {
    if (record == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_record_release_values(record);

    free(record);

    return result;
}

edb_result_t edb_record_clear(EDB_PTR(edb_record_t, 1) record) {
    if (record == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    for (size_t i = 0; i < record->column_count; ++i) {
        edb_result_t result = edb_value_set_null(&record->values[i]);

        if (result != EDB_OK) {
            return result;
        }
    }

    return EDB_OK;
}

/* Metadata */

size_t edb_record_column_count(EDB_PTR(const edb_record_t, 1) record) {
    return record != NULL ? record->column_count : 0;
}

/* Column access */

edb_result_t edb_record_get(EDB_PTR(const edb_record_t, 1) record, size_t index, EDB_PTR(const edb_value_t, 2) value) {
    if (value == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *value = NULL;

    edb_result_t result = edb_record_check_index(record, index);

    if (result != EDB_OK) {
        return result;
    }

    *value = &record->values[index];

    return EDB_OK;
}

edb_result_t edb_record_set(EDB_PTR(edb_record_t, 1) record, size_t index, EDB_PTR(const edb_value_t, 1) value) {
    if (value == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_record_check_index(record, index);

    if (result != EDB_OK) {
        return result;
    }

    return edb_value_copy(&record->values[index], value);
}

edb_result_t edb_record_set_move(EDB_PTR(edb_record_t, 1) record, size_t index, EDB_PTR(edb_value_t, 1) value) {
    if (value == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_record_check_index(record, index);

    if (result != EDB_OK) {
        return result;
    }

    return edb_value_move(&record->values[index], value);
}

edb_result_t edb_record_set_null(EDB_PTR(edb_record_t, 1) record, size_t index) {
    edb_result_t result = edb_record_check_index(record, index);

    if (result != EDB_OK) {
        return result;
    }

    return edb_value_set_null(&record->values[index]);
}

/* Capacity management */

edb_result_t edb_record_resize(EDB_PTR(edb_record_t, 1) record, size_t column_count) {
    edb_result_t result = edb_record_validate(record);

    if (result != EDB_OK) {
        return result;
    }

    if (column_count > EDB_RECORD_MAX_COLUMNS) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (column_count == record->column_count) {
        return EDB_OK;
    }

    edb_record_t temporary = {0};

    result = edb_record_allocate_values(&temporary, column_count);

    if (result != EDB_OK) {
        return result;
    }

    const size_t copy_count = column_count < record->column_count ? column_count : record->column_count;

    for (size_t i = 0; i < copy_count; ++i) {
        result = edb_value_copy(&temporary.values[i], &record->values[i]);

        if (result != EDB_OK) {
            edb_record_release_values(&temporary);

            return result;
        }
    }

    result = edb_record_move(record, &temporary);

    if (result != EDB_OK) {
        edb_record_release_values(&temporary);
    }

    return result;
}

/* Ownership */

edb_result_t edb_record_copy(EDB_PTR(edb_record_t, 1) destination, EDB_PTR(const edb_record_t, 1) source) {
    edb_result_t result = edb_record_validate(destination);

    if (result != EDB_OK) {
        return result;
    }

    result = edb_record_validate(source);

    if (result != EDB_OK) {
        return result;
    }

    if (destination == source) {
        return EDB_OK;
    }

    edb_record_t temporary = {0};

    result = edb_record_allocate_values(&temporary, source->column_count);

    if (result != EDB_OK) {
        return result;
    }

    for (size_t i = 0; i < source->column_count; ++i) {
        result = edb_value_copy(&temporary.values[i], &source->values[i]);

        if (result != EDB_OK) {
            edb_record_release_values(&temporary);

            return result;
        }
    }

    result = edb_record_move(destination, &temporary);

    if (result != EDB_OK) {
        edb_record_release_values(&temporary);
    }

    return result;
}

edb_result_t edb_record_move(EDB_PTR(edb_record_t, 1) destination, EDB_PTR(edb_record_t, 1) source) {
    edb_result_t result = edb_record_validate(destination);

    if (result != EDB_OK) {
        return result;
    }

    result = edb_record_validate(source);

    if (result != EDB_OK) {
        return result;
    }

    if (destination == source) {
        return EDB_OK;
    }

    result = edb_record_release_values(destination);

    if (result != EDB_OK) {
        return result;
    }

    destination->column_count = source->column_count;
    destination->owner = source->owner;
    destination->values = source->values;

    source->column_count = 0;
    source->owner = NULL;
    source->values = NULL;

    return EDB_OK;
}

/* Validation */

edb_result_t edb_record_validate(EDB_PTR(const edb_record_t, 1) record) {
    if (record == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (record->column_count > EDB_RECORD_MAX_COLUMNS) {
        return EDB_ERROR_CORRUPTED;
    }

    if (record->column_count == 0) {
        if (record->owner != NULL || record->values != NULL) {
            return EDB_ERROR_CORRUPTED;
        }

        return EDB_OK;
    }

    if (record->owner == NULL || record->values == NULL) {
        return EDB_ERROR_CORRUPTED;
    }

    edb_result_t result = edb_pointer_validate(record->owner);

    if (result != EDB_OK) {
        return result;
    }

    if (edb_pointer_depth(record->owner) != 1) {
        return EDB_ERROR_CORRUPTED;
    }

    if (record->column_count > SIZE_MAX / sizeof(edb_value_t)) {
        return EDB_ERROR_CORRUPTED;
    }

    if (edb_pointer_size(record->owner) != record->column_count * sizeof(edb_value_t)) {
        return EDB_ERROR_CORRUPTED;
    }

    if (edb_pointer_data(record->owner) != record->values) {
        return EDB_ERROR_CORRUPTED;
    }

    for (size_t i = 0; i < record->column_count; ++i) {
        result = edb_value_validate(&record->values[i]);

        if (result != EDB_OK) {
            return result;
        }
    }

    return EDB_OK;
}