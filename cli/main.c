#include <edb/version.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("EunomiaDB %s\n", EDB_VERSION_STRING);

    return EXIT_SUCCESS;
}