#ifndef EDB_SCHEMA_H
#define EDB_SCHEMA_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

#include "core/value.h"
#include "memory/pointer_types.h"
#include "record/record.h"

/* Limits */

#define EDB_SCHEMA_MAX_COLUMNS EDB_RECORD_MAX_COLUMNS
#define EDB_SCHEMA_MAX_NAME_LENGTH 255u

/* Column flags */

#define EDB_COLUMN_FLAG_NONE UINT32_C(0)
#define EDB_COLUMN_FLAG_NOT_NULL UINT32_C(1)

#define EDB_COLUMN_FLAGS_SUPPORTED \
    EDB_COLUMN_FLAG_NOT_NULL

/* Column definition */

typedef struct edb_column {
    char name[EDB_SCHEMA_MAX_NAME_LENGTH + 1u];

    edb_value_type_t type;

    uint32_t flags;
} edb_column_t;

/* Opaque schema object */

typedef struct edb_schema edb_schema_t;

/* Lifecycle */

edb_result_t edb_schema_create(
    EDB_PTR(const char, 1) name,
    EDB_PTR(edb_schema_t, 2) schema
);

edb_result_t edb_schema_destroy(
    EDB_PTR(edb_schema_t, 1) schema
);

/* Metadata */

EDB_PTR(const char, 1) edb_schema_name(
    EDB_PTR(const edb_schema_t, 1) schema
);

size_t edb_schema_column_count(
    EDB_PTR(const edb_schema_t, 1) schema
);

/* Column management */

edb_result_t edb_schema_add_column(
    EDB_PTR(edb_schema_t, 1) schema,
    EDB_PTR(const char, 1) name,
    edb_value_type_t type,
    uint32_t flags
);

edb_result_t edb_schema_get_column(
    EDB_PTR(const edb_schema_t, 1) schema,
    size_t index,
    EDB_PTR(const edb_column_t, 2) column
);

edb_result_t edb_schema_find_column(
    EDB_PTR(const edb_schema_t, 1) schema,
    EDB_PTR(const char, 1) name,
    EDB_PTR(size_t, 1) index
);

/* Validation */

edb_result_t edb_schema_validate(
    EDB_PTR(const edb_schema_t, 1) schema
);

edb_result_t edb_schema_validate_record(
    EDB_PTR(const edb_schema_t, 1) schema,
    EDB_PTR(const edb_record_t, 1) record
);

#endif /* EDB_SCHEMA_H */