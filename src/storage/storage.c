#if !defined(_WIN32)
#define _FILE_OFFSET_BITS 64
#define _POSIX_C_SOURCE 200809L
#endif

#include "storage.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#if !defined(_WIN32)
#include <sys/types.h>
#endif

struct edb_storage {
    EDB_PTR(FILE, 1) file;
};

#if defined(_WIN32)

typedef int64_t edb_offset_t;

#define EDB_FSEEK _fseeki64
#define EDB_FTELL _ftelli64

#else

typedef off_t edb_offset_t;

#define EDB_FSEEK fseeko
#define EDB_FTELL ftello

#endif

static edb_result_t storage_seek(edb_storage_t *storage, uint64_t offset) {
    if (offset > INT64_MAX) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (EDB_FSEEK(storage->file, (edb_offset_t)offset, SEEK_SET) != 0) {
        return EDB_ERROR_IO;
    }

    return EDB_OK;
}

edb_result_t edb_storage_open(const char *path, edb_storage_t **storage) {
    if (storage == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    *storage = NULL;

    if (path == NULL || path[0] == '\0') {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_storage_t *instance = calloc(1, sizeof(*instance));

    if (instance == NULL) {
        return EDB_ERROR_OUT_OF_MEMORY;
    }

    instance->file = fopen(path, "r+b");

    if (instance->file == NULL && errno == ENOENT) {
        instance->file = fopen(path, "w+b");
    }

    if (instance->file == NULL) {
        free(instance);
        return EDB_ERROR_IO;
    }

    *storage = instance;

    return EDB_OK;
}

edb_result_t edb_storage_close(edb_storage_t *storage) {
    if (storage == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    int result = fclose(storage->file);

    free(storage);

    return result == 0 ? EDB_OK : EDB_ERROR_IO;
}

edb_result_t edb_storage_read(edb_storage_t *storage, uint64_t offset, void *buffer, size_t size) {
    if (storage == NULL || buffer == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (size == 0) {
        return EDB_OK;
    }

    edb_result_t result = storage_seek(storage, offset);

    if (result != EDB_OK) {
        return result;
    }

    size_t bytes_read = fread(buffer, 1, size, storage->file);

    return bytes_read == size ? EDB_OK : EDB_ERROR_IO;
}

edb_result_t edb_storage_write(edb_storage_t *storage, uint64_t offset, const void *buffer, size_t size) {
    if (storage == NULL || buffer == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    if (size == 0) {
        return EDB_OK;
    }

    edb_result_t result = storage_seek(storage, offset);

    if (result != EDB_OK) {
        return result;
    }

    size_t bytes_written = fwrite(buffer, 1, size, storage->file);

    return bytes_written == size ? EDB_OK : EDB_ERROR_IO;
}

edb_result_t edb_storage_size(edb_storage_t *storage, uint64_t *size) {
    if (storage == NULL || size == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    edb_offset_t current = EDB_FTELL(storage->file);

    if (current < 0) {
        return EDB_ERROR_IO;
    }

    if (EDB_FSEEK(storage->file, 0, SEEK_END) != 0) {
        return EDB_ERROR_IO;
    }

    edb_offset_t end = EDB_FTELL(storage->file);

    if (EDB_FSEEK(storage->file, current, SEEK_SET) != 0) {
        return EDB_ERROR_IO;
    }

    if (end < 0) {
        return EDB_ERROR_IO;
    }

    *size = (uint64_t)end;

    return EDB_OK;
}

edb_result_t edb_storage_flush(edb_storage_t *storage) {
    if (storage == NULL) {
        return EDB_ERROR_INVALID_ARG;
    }

    return fflush(storage->file) == 0 ? EDB_OK : EDB_ERROR_IO;
}