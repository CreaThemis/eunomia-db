#ifndef EDB_ERROR_H
#define EDB_ERROR_H

typedef enum edb_result {
    EDB_OK = 0,
    EDB_ERROR = -1,
    EDB_ERROR_INVALID_ARG = -2,
    EDB_ERROR_OUT_OF_MEMORY = -3,
    EDB_ERROR_IO = -4,
    EDB_ERROR_CORRUPTED = -5,
    EDB_ERROR_VERSION = -6,
    EDB_ERROR_NOT_FOUND = -7,
    EDB_ERROR_ALREADY_EXISTS = -8,
    EDB_ERROR_TYPE_MISMATCH = -9,
    EDB_ERROR_CONSTRAINT = -10
} edb_result_t;

#endif /* EDB_ERROR_H */