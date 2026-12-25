#include "schema_store.h"

#include <stdlib.h>
#include <string.h>

#include "schema/schema_codec.h"
#include "schema/schema_page.h"

struct edb_schema_store {
    EDB_PTR(edb_pager_t, 1) pager;
};

/* Lifecycle */

edb_result_t edb_schema_store_open(EDB_PTR(edb_pager_t, 1) pager, EDB_PTR(edb_schema_store_t, 2) store) {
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

    EDB_PTR(edb_schema_store_t, 1) instance = calloc(1, sizeof(*instance));

    if (instance == NULL) {
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    instance->pager = pager;

    *store = instance;

    return EDB_OK;
}

edb_result_t edb_schema_store_close(EDB_PTR(edb_schema_store_t, 1) store) {
    if (store == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    free(store);

    return EDB_OK;
}

/* Internal helpers */

static size_t edb_schema_store_chain_length(size_t encoded_size) {
    return encoded_size / EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE + (encoded_size % EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE != 0);
}

static edb_result_t edb_schema_store_write_chain(EDB_PTR(edb_schema_store_t, 1) store, EDB_PTR(const uint8_t, 1) buffer,
                                                 size_t encoded_size, EDB_PTR(edb_page_id_t, 1) root_page_id) {
    const size_t page_count = edb_schema_store_chain_length(encoded_size);

    if (page_count == 0 || page_count > EDB_SCHEMA_PAGE_MAX_CHAIN_LENGTH) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_page_id_t next_page_id = EDB_INVALID_PAGE_ID;

    /*
     * Allocate pages in reverse logical order.
     *
     * LAST -> ... -> FIRST
     */

    for (size_t remaining_pages = page_count; remaining_pages > 0; --remaining_pages) {
        const size_t sequence = remaining_pages - 1u;

        const size_t offset = sequence * EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE;

        const size_t remaining_size = encoded_size - offset;

        const size_t payload_size =
            remaining_size > EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE ? EDB_SCHEMA_PAGE_MAX_PAYLOAD_SIZE : remaining_size;

        edb_schema_page_header_t header = {0};

        header.flags = EDB_SCHEMA_PAGE_FLAG_NONE;

        if (sequence == 0) {
            header.flags |= EDB_SCHEMA_PAGE_FLAG_FIRST;
        }

        if (sequence == page_count - 1u) {
            header.flags |= EDB_SCHEMA_PAGE_FLAG_LAST;
        }

        header.next_page_id = next_page_id;
        header.payload_size = (uint32_t)payload_size;
        header.sequence = (uint32_t)sequence;
        header.total_size = (uint32_t)encoded_size;

        edb_page_t page = {0};

        edb_result_t result = edb_pager_allocate(store->pager, &page);

        if (result != EDB_OK) {
            return result;
        }

        result = edb_schema_page_init(&page, &header, buffer + offset);

        if (result != EDB_OK) {
            return result;
        }

        result = edb_pager_write(store->pager, &page);

        if (result != EDB_OK) {
            return result;
        }

        next_page_id = page.id;
    }

    edb_result_t result = edb_pager_flush(store->pager);

    if (result != EDB_OK) {
        return result;
    }

    /*
     * Publish the root only after all pages
     * have been successfully written and flushed.
     */

    *root_page_id = next_page_id;

    return EDB_OK;
}

/* Schema operations */

edb_result_t edb_schema_store_save(EDB_PTR(edb_schema_store_t, 1) store, EDB_PTR(const edb_schema_t, 1) schema,
                                   EDB_PTR(edb_page_id_t, 1) root_page_id) {
    if (root_page_id == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *root_page_id = EDB_INVALID_PAGE_ID;

    if (store == NULL || schema == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    size_t encoded_size = 0;

    edb_result_t result = edb_schema_encoded_size(schema, &encoded_size);

    if (result != EDB_OK) {
        return result;
    }

    if (encoded_size < EDB_SCHEMA_HEADER_SIZE || encoded_size > EDB_SCHEMA_MAX_ENCODED_SIZE) {
        return EDB_ERROR_CORRUPTED;
    }

    EDB_PTR(uint8_t, 1) buffer = malloc(encoded_size);

    if (buffer == NULL) {
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    size_t written = 0;

    result = edb_schema_encode(schema, buffer, encoded_size, &written);

    if (result != EDB_OK) {
        free(buffer);

        return result;
    }

    if (written != encoded_size) {
        free(buffer);

        return EDB_ERROR_CORRUPTED;
    }

    result = edb_schema_store_write_chain(store, buffer, encoded_size, root_page_id);

    free(buffer);

    return result;
}

edb_result_t edb_schema_store_load(EDB_PTR(edb_schema_store_t, 1) store, edb_page_id_t root_page_id,
                                   EDB_PTR(edb_schema_t, 2) schema) {
    if (schema == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *schema = NULL;

    if (store == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (root_page_id == EDB_METADATA_PAGE_ID || root_page_id == EDB_INVALID_PAGE_ID) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_page_t page = {0};

    edb_result_t result = edb_pager_read(store->pager, root_page_id, &page);

    if (result != EDB_OK) {
        return result;
    }

    edb_schema_page_header_t header = {0};

    result = edb_schema_page_get_header(&page, &header);

    if (result != EDB_OK) {
        return result;
    }

    if ((header.flags & EDB_SCHEMA_PAGE_FLAG_FIRST) == 0 || header.sequence != 0) {
        return EDB_ERROR_CORRUPTED;
    }

    const size_t total_size = header.total_size;

    const size_t expected_pages = edb_schema_store_chain_length(total_size);

    if (total_size < EDB_SCHEMA_HEADER_SIZE || total_size > EDB_SCHEMA_MAX_ENCODED_SIZE || expected_pages == 0 ||
        expected_pages > EDB_SCHEMA_PAGE_MAX_CHAIN_LENGTH) {
        return EDB_ERROR_CORRUPTED;
    }

    EDB_PTR(uint8_t, 1) buffer = malloc(total_size);

    if (buffer == NULL) {
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    edb_page_id_t visited[EDB_SCHEMA_PAGE_MAX_CHAIN_LENGTH];

    edb_page_id_t current_page_id = root_page_id;

    size_t offset = 0;

    for (size_t sequence = 0; sequence < expected_pages; ++sequence) {
        /* Detect repeated page references. */

        for (size_t i = 0; i < sequence; ++i) {
            if (visited[i] == current_page_id) {
                result = EDB_ERROR_CORRUPTED;

                goto failure;
            }
        }

        visited[sequence] = current_page_id;

        /* The root page has already been loaded. */

        if (sequence != 0) {
            result = edb_pager_read(store->pager, current_page_id, &page);

            if (result != EDB_OK) {
                if (result == EDB_ERROR_NOT_FOUND || result == EDB_ERROR_INVALID_ARG) {
                    result = EDB_ERROR_CORRUPTED;
                }

                goto failure;
            }

            result = edb_schema_page_get_header(&page, &header);

            if (result != EDB_OK) {
                if (result == EDB_ERROR_TYPE_MISMATCH) {
                    result = EDB_ERROR_CORRUPTED;
                }

                goto failure;
            }
        }

        /* Validate chain-wide metadata. */

        if (header.sequence != sequence || header.total_size != total_size) {
            result = EDB_ERROR_CORRUPTED;

            goto failure;
        }

        EDB_PTR(const uint8_t, 1) payload = NULL;

        size_t payload_size = 0;

        result = edb_schema_page_get_payload(&page, &payload, &payload_size);

        if (result != EDB_OK) {
            goto failure;
        }

        if (offset > total_size || payload_size > total_size - offset) {
            result = EDB_ERROR_CORRUPTED;

            goto failure;
        }

        memcpy(buffer + offset, payload, payload_size);

        offset += payload_size;

        const int is_last = (header.flags & EDB_SCHEMA_PAGE_FLAG_LAST) != 0;

        if (sequence == expected_pages - 1u) {
            if (!is_last || header.next_page_id != EDB_INVALID_PAGE_ID) {
                result = EDB_ERROR_CORRUPTED;

                goto failure;
            }
        } else {
            if (is_last || header.next_page_id == EDB_INVALID_PAGE_ID || header.next_page_id == EDB_METADATA_PAGE_ID) {
                result = EDB_ERROR_CORRUPTED;

                goto failure;
            }
        }

        current_page_id = header.next_page_id;
    }

    if (offset != total_size || current_page_id != EDB_INVALID_PAGE_ID) {
        result = EDB_ERROR_CORRUPTED;

        goto failure;
    }

    size_t consumed = 0;

    EDB_PTR(edb_schema_t, 1) decoded = NULL;

    result = edb_schema_decode(buffer, total_size, &decoded, &consumed);

    if (result != EDB_OK) {
        goto failure;
    }

    if (consumed != total_size) {
        edb_schema_destroy(decoded);

        result = EDB_ERROR_CORRUPTED;

        goto failure;
    }

    free(buffer);

    *schema = decoded;

    return EDB_OK;

failure:

    free(buffer);

    return result;
}

/* Synchronization */

edb_result_t edb_schema_store_flush(EDB_PTR(edb_schema_store_t, 1) store) {
    if (store == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    return edb_pager_flush(store->pager);
}

/* Persistent root operations */

edb_result_t edb_schema_store_save_root(EDB_PTR(edb_schema_store_t, 1) store, EDB_PTR(const edb_schema_t, 1) schema) {
    if (store == NULL || schema == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_page_id_t root_page_id = EDB_INVALID_PAGE_ID;

    edb_result_t result = edb_schema_store_save(store, schema, &root_page_id);

    if (result != EDB_OK) {
        return result;
    }

    return edb_pager_set_schema_root(store->pager, root_page_id);
}

edb_result_t edb_schema_store_load_root(EDB_PTR(edb_schema_store_t, 1) store, EDB_PTR(edb_schema_t, 2) schema) {
    if (schema == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *schema = NULL;

    if (store == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_page_id_t root_page_id = EDB_INVALID_PAGE_ID;

    edb_result_t result = edb_pager_get_schema_root(store->pager, &root_page_id);

    if (result != EDB_OK) {
        return result;
    }

    if (root_page_id == EDB_INVALID_PAGE_ID) {
        return EDB_ERROR_NOT_FOUND;
    }

    result = edb_schema_store_load(store, root_page_id, schema);

    if (result == EDB_ERROR_NOT_FOUND || result == EDB_ERROR_INVALID_ARG || result == EDB_ERROR_TYPE_MISMATCH) {
        return EDB_ERROR_CORRUPTED;
    }

    return result;
}