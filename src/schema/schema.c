#include "schema.h"

#include <stdlib.h>
#include <string.h>

#define EDB_SCHEMA_INITIAL_CAPACITY 4u

struct edb_schema {
    char name[EDB_SCHEMA_MAX_NAME_LENGTH + 1u];

    size_t column_count;
    size_t capacity;

    EDB_PTR(edb_column_t, 1) columns;
};

/* Internal validation */

static int edb_schema_name_valid(EDB_PTR(const char, 1) name) {
    if (name == NULL) {
        return 0;
    }

    const size_t length = strlen(name);

    return length > 0 && length <= EDB_SCHEMA_MAX_NAME_LENGTH;
}

static int edb_schema_type_valid(edb_value_type_t type) {
    switch (type) {
    case EDB_TYPE_INTEGER:
    case EDB_TYPE_REAL:
    case EDB_TYPE_TEXT:
    case EDB_TYPE_BLOB:
        return 1;

    default:
        return 0;
    }
}

static int edb_schema_flags_valid(uint32_t flags) {
    return (flags & ~EDB_COLUMN_FLAGS_SUPPORTED) == 0;
}

/* Capacity management */

static edb_result_t edb_schema_reserve(EDB_PTR(edb_schema_t, 1) schema, size_t required_capacity) {
    if (required_capacity > EDB_SCHEMA_MAX_COLUMNS) {
        return EDB_ERROR_CONSTRAINT;
    }

    if (required_capacity <= schema->capacity) {
        return EDB_OK;
    }

    size_t new_capacity = schema->capacity;

    if (new_capacity == 0) {
        new_capacity = EDB_SCHEMA_INITIAL_CAPACITY;
    }

    while (new_capacity < required_capacity) {
        new_capacity *= 2u;

        if (new_capacity > EDB_SCHEMA_MAX_COLUMNS) {
            new_capacity = EDB_SCHEMA_MAX_COLUMNS;
        }
    }

    EDB_PTR(edb_column_t, 1) columns = realloc(schema->columns, new_capacity * sizeof(*columns));

    if (columns == NULL) {
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    schema->columns = columns;
    schema->capacity = new_capacity;

    return EDB_OK;
}

/* Lifecycle */

edb_result_t edb_schema_create(EDB_PTR(const char, 1) name, EDB_PTR(edb_schema_t, 2) schema) {
    if (schema == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *schema = NULL;

    if (!edb_schema_name_valid(name)) {
        return EDB_ERROR_INVALID_ARG;
    }

    EDB_PTR(edb_schema_t, 1) instance = calloc(1, sizeof(*instance));

    if (instance == NULL) {
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    memcpy(instance->name, name, strlen(name) + 1u);

    *schema = instance;

    return EDB_OK;
}

edb_result_t edb_schema_destroy(EDB_PTR(edb_schema_t, 1) schema) {
    if (schema == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    free(schema->columns);
    free(schema);

    return EDB_OK;
}

/* Metadata */

EDB_PTR(const char, 1) edb_schema_name(EDB_PTR(const edb_schema_t, 1) schema) {
    if (schema == NULL) {
        return NULL;
    }

    return schema->name;
}

size_t edb_schema_column_count(EDB_PTR(const edb_schema_t, 1) schema) {
    if (schema == NULL) {
        return 0;
    }

    return schema->column_count;
}

/* Column management */

edb_result_t edb_schema_find_column(EDB_PTR(const edb_schema_t, 1) schema, EDB_PTR(const char, 1) name,
                                    EDB_PTR(size_t, 1) index) {
    if (index == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *index = SIZE_MAX;

    if (schema == NULL || !edb_schema_name_valid(name)) {
        return EDB_ERROR_INVALID_ARG;
    }

    for (size_t i = 0; i < schema->column_count; ++i) {
        if (strcmp(schema->columns[i].name, name) == 0) {
            *index = i;

            return EDB_OK;
        }
    }

    return EDB_ERROR_NOT_FOUND;
}

edb_result_t edb_schema_add_column(EDB_PTR(edb_schema_t, 1) schema, EDB_PTR(const char, 1) name, edb_value_type_t type,
                                   uint32_t flags) {
    if (schema == NULL || !edb_schema_name_valid(name) || !edb_schema_type_valid(type) ||
        !edb_schema_flags_valid(flags)) {
        return EDB_ERROR_INVALID_ARG;
    }

    size_t index = SIZE_MAX;

    edb_result_t result = edb_schema_find_column(schema, name, &index);

    if (result == EDB_OK) {
        return EDB_ERROR_ALREADY_EXISTS;
    }

    if (result != EDB_ERROR_NOT_FOUND) {
        return result;
    }

    if (schema->column_count >= EDB_SCHEMA_MAX_COLUMNS) {
        return EDB_ERROR_CONSTRAINT;
    }

    /*
     * Prepare the column before reallocating storage.
     * This also protects against aliased name arguments.
     */

    edb_column_t column = {0};

    memcpy(column.name, name, strlen(name) + 1u);

    column.type = type;
    column.flags = flags;

    result = edb_schema_reserve(schema, schema->column_count + 1u);

    if (result != EDB_OK) {
        return result;
    }

    schema->columns[schema->column_count] = column;

    ++schema->column_count;

    return EDB_OK;
}

edb_result_t edb_schema_get_column(EDB_PTR(const edb_schema_t, 1) schema, size_t index,
                                   EDB_PTR(const edb_column_t, 2) column) {
    if (column == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *column = NULL;

    if (schema == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (index >= schema->column_count) {
        return EDB_ERROR_NOT_FOUND;
    }

    *column = &schema->columns[index];

    return EDB_OK;
}

/* Validation */

edb_result_t edb_schema_validate(EDB_PTR(const edb_schema_t, 1) schema) {
    if (schema == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (!edb_schema_name_valid(schema->name)) {
        return EDB_ERROR_CORRUPTED;
    }

    if (schema->column_count > schema->capacity || schema->capacity > EDB_SCHEMA_MAX_COLUMNS) {
        return EDB_ERROR_CORRUPTED;
    }

    if (schema->capacity > 0 && schema->columns == NULL) {
        return EDB_ERROR_CORRUPTED;
    }

    if (schema->column_count == 0) {
        return EDB_ERROR_CONSTRAINT;
    }

    for (size_t i = 0; i < schema->column_count; ++i) {
        EDB_PTR(const edb_column_t, 1) column = &schema->columns[i];

        if (!edb_schema_name_valid(column->name) || !edb_schema_type_valid(column->type) ||
            !edb_schema_flags_valid(column->flags)) {
            return EDB_ERROR_CORRUPTED;
        }

        for (size_t j = 0; j < i; ++j) {
            if (strcmp(schema->columns[j].name, column->name) == 0) {
                return EDB_ERROR_CORRUPTED;
            }
        }
    }

    return EDB_OK;
}

edb_result_t edb_schema_validate_record(EDB_PTR(const edb_schema_t, 1) schema, EDB_PTR(const edb_record_t, 1) record) {
    if (schema == NULL || record == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_schema_validate(schema);

    if (result != EDB_OK) {
        return result;
    }

    result = edb_record_validate(record);

    if (result != EDB_OK) {
        return result;
    }

    if (edb_record_column_count(record) != schema->column_count) {
        return EDB_ERROR_CONSTRAINT;
    }

    for (size_t i = 0; i < schema->column_count; ++i) {
        EDB_PTR(const edb_column_t, 1) column = &schema->columns[i];

        EDB_PTR(const edb_value_t, 1) value = NULL;

        result = edb_record_get(record, i, &value);

        if (result != EDB_OK) {
            return result;
        }

        if (edb_value_is_null(value)) {
            if ((column->flags & EDB_COLUMN_FLAG_NOT_NULL) != 0) {
                return EDB_ERROR_CONSTRAINT;
            }

            continue;
        }

        if (edb_value_type(value) != column->type) {
            return EDB_ERROR_TYPE_MISMATCH;
        }
    }

    return EDB_OK;
}