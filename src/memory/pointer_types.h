#ifndef EDB_POINTER_TYPES_H
#define EDB_POINTER_TYPES_H

#define EDB_POINTER_MIN_DEPTH 1
#define EDB_POINTER_MAX_DEPTH 10

#define EDB_PTR_1(T) T *
#define EDB_PTR_2(T) T **
#define EDB_PTR_3(T) T ***
#define EDB_PTR_4(T) T ****
#define EDB_PTR_5(T) T *****
#define EDB_PTR_6(T) T ******
#define EDB_PTR_7(T) T *******
#define EDB_PTR_8(T) T ********
#define EDB_PTR_9(T) T *********
#define EDB_PTR_10(T) T **********

#define EDB_PTR_EXPAND(T, N) EDB_PTR_##N(T)
#define EDB_PTR(T, N) EDB_PTR_EXPAND(T, N)

#endif /* EDB_POINTER_TYPES_H */