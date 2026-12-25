#include "pager.h"

#include <stdlib.h>
#include <string.h>

struct edb_pager {
    EDB_PTR(edb_storage_t, 1) storage;
    EDB_PTR(edb_file_header_t, 1) header;

    int failed;
};

/* Internal validation */

static edb_result_t edb_pager_validate(EDB_PTR(const edb_pager_t, 1) pager) {
    if (pager == NULL || pager->storage == NULL || pager->header == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (pager->failed) {
        return EDB_ERROR_IO;
    }

    return edb_file_header_validate(pager->header);
}

static edb_result_t edb_pager_get_offset(EDB_PTR(const edb_pager_t, 1) pager, edb_page_id_t page_id,
                                         EDB_PTR(uint64_t, 1) offset) {
    if (offset == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_pager_validate(pager);

    if (result != EDB_OK) {
        return result;
    }

    const uint64_t page_size = pager->header->page_size;

    if (page_id > ((uint64_t)INT64_MAX - page_size) / page_size) {
        return EDB_ERROR_INVALID_ARG;
    }

    *offset = page_id * page_size;

    return EDB_OK;
}

/* Lifecycle */

edb_result_t edb_pager_open(EDB_PTR(edb_storage_t, 1) storage, EDB_PTR(edb_file_header_t, 1) header,
                            EDB_PTR(edb_pager_t, 2) pager) {
    if (pager == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *pager = NULL;

    if (storage == NULL || header == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_file_header_validate(header);

    if (result != EDB_OK) {
        return result;
    }

    uint64_t file_size = 0;

    result = edb_storage_size(storage, &file_size);

    if (result != EDB_OK) {
        return result;
    }

    if (file_size % header->page_size != 0 || file_size / header->page_size != header->page_count) {
        return EDB_ERROR_CORRUPTED;
    }

    EDB_PTR(edb_pager_t, 1) instance = calloc(1, sizeof(*instance));

    if (instance == NULL) {
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    instance->storage = storage;
    instance->header = header;
    instance->failed = 0;

    *pager = instance;

    return EDB_OK;
}

edb_result_t edb_pager_close(EDB_PTR(edb_pager_t, 1) pager) {
    if (pager == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_pager_flush(pager);

    free(pager);

    return result;
}

/* Page operations */

edb_result_t edb_pager_read(EDB_PTR(edb_pager_t, 1) pager, edb_page_id_t page_id, EDB_PTR(edb_page_t, 1) page) {
    if (page == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_pager_validate(pager);

    if (result != EDB_OK) {
        return result;
    }

    if (page_id == EDB_METADATA_PAGE_ID) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (page_id >= pager->header->page_count) {
        return EDB_ERROR_NOT_FOUND;
    }

    uint64_t offset = 0;

    result = edb_pager_get_offset(pager, page_id, &offset);

    if (result != EDB_OK) {
        return result;
    }

    edb_page_t loaded = {0};

    result = edb_storage_read(pager->storage, offset, loaded.data, EDB_PAGE_SIZE);

    if (result != EDB_OK) {
        return result;
    }

    loaded.id = page_id;

    *page = loaded;

    return EDB_OK;
}

edb_result_t edb_pager_write(EDB_PTR(edb_pager_t, 1) pager, EDB_PTR(const edb_page_t, 1) page) {
    if (page == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_pager_validate(pager);

    if (result != EDB_OK) {
        return result;
    }

    if (page->id == EDB_METADATA_PAGE_ID) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (page->id >= pager->header->page_count) {
        return EDB_ERROR_NOT_FOUND;
    }

    uint64_t offset = 0;

    result = edb_pager_get_offset(pager, page->id, &offset);

    if (result != EDB_OK) {
        return result;
    }

    result = edb_storage_write(pager->storage, offset, page->data, EDB_PAGE_SIZE);

    if (result != EDB_OK) {
        pager->failed = 1;
    }

    return result;
}

edb_result_t edb_pager_allocate(EDB_PTR(edb_pager_t, 1) pager, EDB_PTR(edb_page_t, 1) page) {
    if (page == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_result_t result = edb_pager_validate(pager);

    if (result != EDB_OK) {
        return result;
    }

    const edb_page_id_t page_id = pager->header->page_count;

    uint64_t offset = 0;

    result = edb_pager_get_offset(pager, page_id, &offset);

    if (result != EDB_OK) {
        return result;
    }

    edb_page_t allocated = {0};

    allocated.id = page_id;

    edb_file_header_t updated = *pager->header;

    updated.page_count++;

    result = edb_file_header_validate(&updated);

    if (result != EDB_OK) {
        return result;
    }

    result = edb_storage_write(pager->storage, offset, allocated.data, EDB_PAGE_SIZE);

    if (result != EDB_OK) {
        pager->failed = 1;

        return result;
    }

    result = edb_storage_flush(pager->storage);

    if (result != EDB_OK) {
        pager->failed = 1;

        return result;
    }

    result = edb_file_header_write(pager->storage, &updated);

    if (result != EDB_OK) {
        pager->failed = 1;

        return result;
    }

    result = edb_storage_flush(pager->storage);

    if (result != EDB_OK) {
        pager->failed = 1;

        return result;
    }

    *pager->header = updated;
    *page = allocated;

    return EDB_OK;
}

/* Metadata */

uint64_t edb_pager_page_count(EDB_PTR(const edb_pager_t, 1) pager) {
    if (edb_pager_validate(pager) != EDB_OK) {
        return 0;
    }

    return pager->header->page_count;
}

uint32_t edb_pager_page_size(EDB_PTR(const edb_pager_t, 1) pager) {
    if (edb_pager_validate(pager) != EDB_OK) {
        return 0;
    }

    return pager->header->page_size;
}

/* Synchronization */

edb_result_t edb_pager_flush(EDB_PTR(edb_pager_t, 1) pager) {
    edb_result_t result = edb_pager_validate(pager);

    if (result != EDB_OK) {
        return result;
    }

    result = edb_storage_flush(pager->storage);

    if (result != EDB_OK) {
        pager->failed = 1;
    }

    return result;
}

/* Schema root metadata */

edb_result_t edb_pager_get_schema_root(EDB_PTR(const edb_pager_t, 1) pager, EDB_PTR(edb_page_id_t, 1) root_page_id) {
    if (root_page_id == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *root_page_id = EDB_INVALID_PAGE_ID;

    edb_result_t result = edb_pager_validate(pager);

    if (result != EDB_OK) {
        return result;
    }

    *root_page_id = pager->header->schema_page;

    return EDB_OK;
}

edb_result_t edb_pager_set_schema_root(EDB_PTR(edb_pager_t, 1) pager, edb_page_id_t root_page_id) {
    edb_result_t result = edb_pager_validate(pager);

    if (result != EDB_OK) {
        return result;
    }

    if (root_page_id != EDB_INVALID_PAGE_ID) {
        if (root_page_id == EDB_METADATA_PAGE_ID) {
            return EDB_ERROR_INVALID_ARG;
        }

        if (root_page_id >= pager->header->page_count) {
            return EDB_ERROR_NOT_FOUND;
        }
    }

    if (pager->header->schema_page == root_page_id) {
        return EDB_OK;
    }

    edb_file_header_t updated = *pager->header;

    updated.schema_page = root_page_id;

    result = edb_file_header_validate(&updated);

    if (result != EDB_OK) {
        return result;
    }

    /* Flush data pages before publishing metadata. */

    result = edb_pager_flush(pager);

    if (result != EDB_OK) {
        return result;
    }

    /* Persist updated metadata. */

    result = edb_file_header_write(pager->storage, &updated);

    if (result != EDB_OK) {
        pager->failed = 1;

        return result;
    }

    result = edb_storage_flush(pager->storage);

    if (result != EDB_OK) {
        pager->failed = 1;

        return result;
    }

    /* Update in-memory metadata after successful persistence. */

    *pager->header = updated;

    return EDB_OK;
}