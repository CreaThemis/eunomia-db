#ifndef EDB_DATABASE_H
#define EDB_DATABASE_H

#include "error.h"
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

edb_result_t edb_open(const char *path, edb_database_t **db);

edb_result_t edb_close(edb_database_t *db);

#ifdef __cplusplus
}
#endif

#endif /* EDB_DATABASE_H */