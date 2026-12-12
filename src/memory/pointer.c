#include "pointer.h"

#include <stdlib.h>

struct edb_pointer {
    uint8_t depth;
    size_t element_size;

    void *data;
    void *levels[EDB_POINTER_MAX_DEPTH];
};

edb_result_t edb_pointer_create(size_t element_size, uint8_t depth, edb_pointer_t **pointer) {
    if (pointer == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *pointer = NULL;

    if (element_size == 0 || depth < EDB_POINTER_MIN_DEPTH || depth > EDB_POINTER_MAX_DEPTH) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_pointer_t *instance = calloc(1, sizeof(*instance));

    if (instance == NULL) {
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    instance->data = calloc(1, element_size);

    if (instance->data == NULL) {
        free(instance);
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    instance->depth = depth;
    instance->element_size = element_size;

    instance->levels[0] = instance->data;

    for (uint8_t i = 1; i < depth; ++i) {
        instance->levels[i] = &instance->levels[i - 1];
    }

    *pointer = instance;

    return EDB_OK;
}

edb_result_t edb_pointer_destroy(edb_pointer_t *pointer) {
    if (pointer == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    free(pointer->data);
    free(pointer);

    return EDB_OK;
}

void *edb_pointer_root(edb_pointer_t *pointer) {
    if (pointer == NULL) {
        return NULL;
    }

    return pointer->levels[pointer->depth - 1];
}

void *edb_pointer_data(edb_pointer_t *pointer) {
    if (pointer == NULL) {
        return NULL;
    }

    return pointer->data;
}

void *edb_pointer_at(edb_pointer_t *pointer, uint8_t level) {
    if (pointer == NULL || level == 0 || level > pointer->depth) {
        return NULL;
    }

    return pointer->levels[level - 1];
}

uint8_t edb_pointer_depth(const edb_pointer_t *pointer) {
    return pointer == NULL ? 0 : pointer->depth;
}

size_t edb_pointer_size(const edb_pointer_t *pointer) {
    return pointer == NULL ? 0 : pointer->element_size;
}

edb_result_t edb_pointer_validate(const edb_pointer_t *pointer) {
    if (pointer == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (pointer->depth < EDB_POINTER_MIN_DEPTH || pointer->depth > EDB_POINTER_MAX_DEPTH ||
        pointer->element_size == 0 || pointer->data == NULL) {
        return EDB_ERROR_CORRUPTED;
    }

    if (pointer->levels[0] != pointer->data) {
        return EDB_ERROR_CORRUPTED;
    }

    for (uint8_t i = 1; i < pointer->depth; ++i) {
        if (pointer->levels[i] != &pointer->levels[i - 1]) {
            return EDB_ERROR_CORRUPTED;
        }
    }

    return EDB_OK;
}