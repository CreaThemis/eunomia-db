#include "record_store.h"

#include <stdlib.h>

#include "pager/page_type.h"
#include "record/record_codec.h"

struct edb_record_store {
    EDB_PTR(edb_pager_t, 1) pager;
};

/* Lifecycle */

edb_result_t edb_record_store_open(EDB_PTR(edb_pager_t, 1) pager, EDB_PTR(edb_record_store_t, 2) store) {
    if (store == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *store = NULL;

    if (pager == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (edb_pager_page_size(pager) != EDB_PAGE_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    if (edb_pager_page_count(pager) < EDB_FIRST_DATA_PAGE_ID) {
        return EDB_ERROR_CORRUPTED;
    }

    EDB_PTR(edb_record_store_t, 1) instance = calloc(1, sizeof(*instance));

    if (instance == NULL) {
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    instance->pager = pager;

    *store = instance;

    return EDB_OK;
}

edb_result_t edb_record_store_close(EDB_PTR(edb_record_store_t, 1) store) {
    if (store == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    free(store);

    return EDB_OK;
}

/* Internal helpers */

static edb_result_t edb_record_store_write_record(EDB_PTR(edb_record_store_t, 1) store, EDB_PTR(edb_page_t, 1) page,
                                                  EDB_PTR(const edb_record_t, 1) record,
                                                  EDB_PTR(edb_record_id_t, 1) record_id) {
    edb_slot_id_t slot_id = 0;

    edb_result_t result = edb_record_page_insert(page, record, &slot_id);

    if (result != EDB_OK) {
        return result;
    }

    result = edb_pager_write(store->pager, page);

    if (result != EDB_OK) {
        return result;
    }

    record_id->page_id = page->id;
    record_id->slot_id = slot_id;

    return EDB_OK;
}

static edb_result_t edb_record_store_is_record_page(EDB_PTR(const edb_page_t, 1) page, EDB_PTR(int, 1) is_record) {
    if (is_record == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *is_record = 0;

    edb_page_type_t type = EDB_PAGE_TYPE_UNKNOWN;

    edb_result_t result = edb_page_get_type(page, &type);

    if (result != EDB_OK) {
        return result;
    }

    switch (type) {
    case EDB_PAGE_TYPE_RECORD:
        *is_record = 1;

        return EDB_OK;

    case EDB_PAGE_TYPE_SCHEMA:
        return EDB_OK;

    case EDB_PAGE_TYPE_UNINITIALIZED:
    case EDB_PAGE_TYPE_METADATA:
    case EDB_PAGE_TYPE_UNKNOWN:
    default:
        return EDB_ERROR_CORRUPTED;
    }
}
/* Record operations */

edb_result_t edb_record_store_insert(EDB_PTR(edb_record_store_t, 1) store, EDB_PTR(const edb_record_t, 1) record,
                                     EDB_PTR(edb_record_id_t, 1) record_id) {
    if (record_id == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    record_id->page_id = EDB_METADATA_PAGE_ID;
    record_id->slot_id = 0;

    if (store == NULL || record == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    size_t record_size = 0;

    edb_result_t result = edb_record_encoded_size(record, &record_size);

    if (result != EDB_OK) {
        return result;
    }

    if (record_size > EDB_RECORD_PAGE_MAX_RECORD_SIZE) {
        return EDB_ERROR_INVALID_ARG;
    }

    const size_t required_size = record_size + EDB_RECORD_PAGE_SLOT_SIZE;

    const uint64_t page_count = edb_pager_page_count(store->pager);

    edb_page_t page = {0};

    /* Search existing record pages */

    for (edb_page_id_t page_id = EDB_FIRST_DATA_PAGE_ID; page_id < page_count; ++page_id) {
        result = edb_pager_read(store->pager, page_id, &page);

        if (result != EDB_OK) {
            return result;
        }

        int is_record = 0;

        result = edb_record_store_is_record_page(&page, &is_record);

        if (result != EDB_OK) {
            return result;
        }

        if (!is_record) {
            continue;
        }

        size_t free_space = 0;

        result = edb_record_page_free_space(&page, &free_space);

        if (result != EDB_OK) {
            return result;
        }

        if (free_space < required_size) {
            continue;
        }

        return edb_record_store_write_record(store, &page, record, record_id);
    }
    /* Allocate a new record page */

    result = edb_pager_allocate(store->pager, &page);

    if (result != EDB_OK) {
        return result;
    }

    result = edb_record_page_init(&page);

    if (result != EDB_OK) {
        return result;
    }

    return edb_record_store_write_record(store, &page, record, record_id);
}

edb_result_t edb_record_store_get(EDB_PTR(edb_record_store_t, 1) store, edb_record_id_t record_id,
                                  EDB_PTR(edb_record_t, 2) record) {
    if (record == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *record = NULL;

    if (store == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (record_id.page_id < EDB_FIRST_DATA_PAGE_ID) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (record_id.page_id >= edb_pager_page_count(store->pager)) {
        return EDB_ERROR_NOT_FOUND;
    }

    edb_page_t page = {0};

    edb_result_t result = edb_pager_read(store->pager, record_id.page_id, &page);

    if (result != EDB_OK) {
        return result;
    }

    int is_record = 0;

    result = edb_record_store_is_record_page(&page, &is_record);

    if (result != EDB_OK) {
        return result;
    }

    if (!is_record) {
        return EDB_ERROR_TYPE_MISMATCH;
    }

    uint16_t count = 0;

    result = edb_record_page_count(&page, &count);

    if (result != EDB_OK) {
        return result;
    }

    if (record_id.slot_id >= count) {
        return EDB_ERROR_NOT_FOUND;
    }

    return edb_record_page_get(&page, record_id.slot_id, record);
}

/* Metadata */

edb_result_t edb_record_store_count(EDB_PTR(edb_record_store_t, 1) store, EDB_PTR(uint64_t, 1) count) {
    if (count == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *count = 0;

    if (store == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    const uint64_t page_count = edb_pager_page_count(store->pager);

    uint64_t total = 0;

    edb_page_t page = {0};

    for (edb_page_id_t page_id = EDB_FIRST_DATA_PAGE_ID; page_id < page_count; ++page_id) {
        edb_result_t result = edb_pager_read(store->pager, page_id, &page);

        if (result != EDB_OK) {
            return result;
        }

        int is_record = 0;

        result = edb_record_store_is_record_page(&page, &is_record);

        if (result != EDB_OK) {
            return result;
        }

        if (!is_record) {
            continue;
        }

        uint16_t record_count = 0;

        result = edb_record_page_count(&page, &record_count);

        if (result != EDB_OK) {
            return result;
        }

        if (UINT64_MAX - total < record_count) {
            return EDB_ERROR_CORRUPTED;
        }

        total += record_count;
    }

    *count = total;

    return EDB_OK;
}

/* Synchronization */

edb_result_t edb_record_store_flush(EDB_PTR(edb_record_store_t, 1) store) {
    if (store == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    return edb_pager_flush(store->pager);
}