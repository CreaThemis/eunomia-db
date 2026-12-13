#ifndef EDB_VALUE_H
#define EDB_VALUE_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

#include "memory/pointer_types.h"
#include "memory/pointer.h"

typedef enum edb_value_type {
    EDB_TYPE_NULL = 0,
    EDB_TYPE_INTEGER = 1,
    EDB_TYPE_REAL = 2,
    EDB_TYPE_TEXT = 3,
    EDB_TYPE_BLOB = 4
} edb_value_type_t;

typedef struct edb_value_bytes {
    EDB_PTR(edb_pointer_t, 1) owner;
    size_t size;
} edb_value_bytes_t;

typedef struct edb_value {
    edb_value_type_t type;

    union {
        int64_t integer;
        double real;
        edb_value_bytes_t bytes;
    } as;
} edb_value_t;

/* Lifecycle */

edb_result_t edb_value_init(
    EDB_PTR(edb_value_t, 1) value
);

edb_result_t edb_value_destroy(
    EDB_PTR(edb_value_t, 1) value
);

/* Setters */

edb_result_t edb_value_set_null(
    EDB_PTR(edb_value_t, 1) value
);

edb_result_t edb_value_set_integer(
    EDB_PTR(edb_value_t, 1) value,
    int64_t integer
);

edb_result_t edb_value_set_real(
    EDB_PTR(edb_value_t, 1) value,
    double real
);

edb_result_t edb_value_set_text(
    EDB_PTR(edb_value_t, 1) value,
    EDB_PTR(const char, 1) text,
    size_t size
);

edb_result_t edb_value_set_blob(
    EDB_PTR(edb_value_t, 1) value,
    EDB_PTR(const void, 1) data,
    size_t size
);

/* Getters */

edb_result_t edb_value_get_integer(
    EDB_PTR(const edb_value_t, 1) value,
    EDB_PTR(int64_t, 1) integer
);

edb_result_t edb_value_get_real(
    EDB_PTR(const edb_value_t, 1) value,
    EDB_PTR(double, 1) real
);

edb_result_t edb_value_get_text(
    EDB_PTR(const edb_value_t, 1) value,
    EDB_PTR(const char, 2) text,
    EDB_PTR(size_t, 1) size
);

edb_result_t edb_value_get_blob(
    EDB_PTR(const edb_value_t, 1) value,
    EDB_PTR(const void, 2) data,
    EDB_PTR(size_t, 1) size
);

/* Metadata */

edb_value_type_t edb_value_type(
    EDB_PTR(const edb_value_t, 1) value
);

const char *edb_value_type_name(
    edb_value_type_t type
);

int edb_value_is_null(
    EDB_PTR(const edb_value_t, 1) value
);

/* Ownership */

edb_result_t edb_value_copy(
    EDB_PTR(edb_value_t, 1) destination,
    EDB_PTR(const edb_value_t, 1) source
);

edb_result_t edb_value_move(
    EDB_PTR(edb_value_t, 1) destination,
    EDB_PTR(edb_value_t, 1) source
);

/* Validation */

edb_result_t edb_value_validate(
    EDB_PTR(const edb_value_t, 1) value
);

#endif /* EDB_VALUE_H */