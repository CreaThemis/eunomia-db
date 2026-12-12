#ifndef EDB_POINTER_H
#define EDB_POINTER_H

#include <stddef.h>
#include <stdint.h>

#include <edb/error.h>

#include "pointer_types.h"

/* Opaque pointer management object */

typedef struct edb_pointer edb_pointer_t;

/* Lifecycle */

edb_result_t edb_pointer_create(size_t element_size, uint8_t depth, edb_pointer_t **pointer);

edb_result_t edb_pointer_destroy(edb_pointer_t *pointer);

/* Accessors */

void *edb_pointer_root(edb_pointer_t *pointer);

void *edb_pointer_data(edb_pointer_t *pointer);

void *edb_pointer_at(edb_pointer_t *pointer, uint8_t level);

/* Metadata */

uint8_t edb_pointer_depth(const edb_pointer_t *pointer);

size_t edb_pointer_size(const edb_pointer_t *pointer);

/* Validation */

edb_result_t edb_pointer_validate(const edb_pointer_t *pointer);

#endif /* EDB_POINTER_H */