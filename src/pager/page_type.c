#include "page_type.h"

#include <stddef.h>
#include <string.h>

/* Internal helpers */

static int edb_page_is_zero(EDB_PTR(const edb_page_t, 1) page) {
    for (size_t i = 0; i < EDB_PAGE_SIZE; ++i) {
        if (page->data[i] != 0) {
            return 0;
        }
    }

    return 1;
}

/* Page identification */

edb_result_t edb_page_get_type(EDB_PTR(const edb_page_t, 1) page, EDB_PTR(edb_page_type_t, 1) type) {
    if (type == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *type = EDB_PAGE_TYPE_UNKNOWN;

    if (page == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (page->id == EDB_INVALID_PAGE_ID) {
        return EDB_ERROR_INVALID_ARG;
    }

    /* Metadata page is identified by its reserved ID. */

    if (page->id == EDB_METADATA_PAGE_ID) {
        *type = EDB_PAGE_TYPE_METADATA;

        return EDB_OK;
    }

    /* Record page */

    if (memcmp(page->data, EDB_PAGE_MAGIC_RECORD, EDB_PAGE_MAGIC_SIZE) == 0) {
        *type = EDB_PAGE_TYPE_RECORD;

        return EDB_OK;
    }

    /* Schema page */

    if (memcmp(page->data, EDB_PAGE_MAGIC_SCHEMA, EDB_PAGE_MAGIC_SIZE) == 0) {
        *type = EDB_PAGE_TYPE_SCHEMA;

        return EDB_OK;
    }

    /* Newly allocated page */

    if (edb_page_is_zero(page)) {
        *type = EDB_PAGE_TYPE_UNINITIALIZED;

        return EDB_OK;
    }

    return EDB_ERROR_CORRUPTED;
}

/* Type validation */

edb_result_t edb_page_expect_type(EDB_PTR(const edb_page_t, 1) page, edb_page_type_t expected) {
    switch (expected) {
    case EDB_PAGE_TYPE_UNINITIALIZED:
    case EDB_PAGE_TYPE_METADATA:
    case EDB_PAGE_TYPE_RECORD:
    case EDB_PAGE_TYPE_SCHEMA:
        break;

    default:
        return EDB_ERROR_INVALID_ARG;
    }

    edb_page_type_t actual = EDB_PAGE_TYPE_UNKNOWN;

    edb_result_t result = edb_page_get_type(page, &actual);

    if (result != EDB_OK) {
        return result;
    }

    if (actual != expected) {
        return EDB_ERROR_TYPE_MISMATCH;
    }

    return EDB_OK;
}

/* Type information */

EDB_PTR(const char, 1) edb_page_type_name(edb_page_type_t type) {
    switch (type) {
    case EDB_PAGE_TYPE_UNINITIALIZED:
        return "UNINITIALIZED";

    case EDB_PAGE_TYPE_METADATA:
        return "METADATA";

    case EDB_PAGE_TYPE_RECORD:
        return "RECORD";

    case EDB_PAGE_TYPE_SCHEMA:
        return "SCHEMA";

    case EDB_PAGE_TYPE_UNKNOWN:
    default:
        return "UNKNOWN";
    }
}