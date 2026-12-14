#ifndef EDB_RECORD_H
#define EDB_RECORD_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

#include "core/value.h"
#include "memory/pointer_types.h"

#define EDB_RECORD_MAX_COLUMNS 1024u

/* Opaque record object */

typedef struct edb_record edb_record_t;

/* Lifecycle */

edb_result_t edb_record_create(
    size_t column_count,
    EDB_PTR(edb_record_t, 2) record
);

edb_result_t edb_record_destroy(
    EDB_PTR(edb_record_t, 1) record
);

edb_result_t edb_record_clear(
    EDB_PTR(edb_record_t, 1) record
);

/* Metadata */

size_t edb_record_column_count(
    EDB_PTR(const edb_record_t, 1) record
);

/* Column access */

edb_result_t edb_record_get(
    EDB_PTR(const edb_record_t, 1) record,
    size_t index,
    EDB_PTR(const edb_value_t, 2) value
);

edb_result_t edb_record_set(
    EDB_PTR(edb_record_t, 1) record,
    size_t index,
    EDB_PTR(const edb_value_t, 1) value
);

edb_result_t edb_record_set_move(
    EDB_PTR(edb_record_t, 1) record,
    size_t index,
    EDB_PTR(edb_value_t, 1) value
);

edb_result_t edb_record_set_null(
    EDB_PTR(edb_record_t, 1) record,
    size_t index
);

/* Capacity management */

edb_result_t edb_record_resize(
    EDB_PTR(edb_record_t, 1) record,
    size_t column_count
);

/* Ownership */

edb_result_t edb_record_copy(
    EDB_PTR(edb_record_t, 1) destination,
    EDB_PTR(const edb_record_t, 1) source
);

edb_result_t edb_record_move(
    EDB_PTR(edb_record_t, 1) destination,
    EDB_PTR(edb_record_t, 1) source
);

/* Validation */

edb_result_t edb_record_validate(
    EDB_PTR(const edb_record_t, 1) record
);

#endif /* EDB_RECORD_H */