#include <edb/database.h>
#include <stdlib.h>

int main(void) {
    edb_database_t *db = NULL;

    if (edb_open("test.edb", &db) != EDB_OK) {
        return EXIT_FAILURE;
    }

    edb_close(db);
    return EXIT_SUCCESS;
}