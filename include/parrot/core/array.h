#ifndef PARROT_CORE_INCLUDE_PARROT_CORE_CONTAINERS_H_
#define PARROT_CORE_INCLUDE_PARROT_CORE_CONTAINERS_H_

#include "parrot/core/util.h"
#include <stdbool.h>
#include <stddef.h>

PARROT_API void *ParrotArray_initx(size_t element_size, size_t initial_capacity);
#define ParrotArray_init(arr) ((arr) = ParrotArray_initx(sizeof(*(arr)), 16))
#define ParrotArray_init_capacity(arr, capacity) ((arr) = ParrotArray_initx(sizeof(*(arr)), capacity))
PARROT_API void ParrotArray_freex(void *arr);
#define ParrotArray_free(arr) ((arr) ? ParrotArray_freex(arr) : (void)0, (arr) = PARROT_C_CPP((void *)0, nullptr))

#define ParrotArray_force_init(arr) (!(arr) ? ParrotArray_initx(sizeof(*(arr)), 16) : (arr))

#define ParrotArray_push(arr, value)                                                                                    \
    do {                                                                                                                \
        size_t _idx = ParrotArray_size(arr);                                                                            \
        ParrotArray_alloc(arr, 1);                                                                                      \
        *((arr) + (_idx)) = (value);                                                                                    \
    } while (0)
#define ParrotArray_deln(arr, index, count) ((arr) ? ParrotArray_delx(arr, index, count) : (void)0)
#define ParrotArray_del(arr, index) ParrotArray_deln(arr, index, 1)

PARROT_API size_t ParrotArray_sizex(const void *arr);
#define ParrotArray_size(arr) ((arr) ? ParrotArray_sizex(arr) : 0)
PARROT_API size_t ParrotArray_capacityx(const void *arr);
#define ParrotArray_capacity(arr) ((arr) ? ParrotArray_capacityx(arr) : 0)

PARROT_API void *ParrotArray_reservex(void *arr, size_t new);
#define ParrotArray_reserve(arr, new) ((arr) = ParrotArray_reservex(ParrotArray_force_init(arr), new))
/// Returns new array. Allocated data is guarnteed to be zeroed
PARROT_API void *ParrotArray_allocx(void *arr, size_t index, size_t count);
/// Allocated data is guarnteed to be zeroed
#define ParrotArray_alloc_at(arr, index, count) ((arr) = ParrotArray_allocx(ParrotArray_force_init(arr), index, count))
/**
 * Allocates elements at end
 */
#define ParrotArray_alloc(arr, count) ParrotArray_alloc_at(arr, ParrotArray_size(arr), count)
PARROT_API void ParrotArray_delx(void *arr, size_t index, size_t count);

PARROT_API void ParrotArray_mapx(void *arr, size_t index, const void *key, size_t key_size);
#define ParrotArray_put_key(arr, value, key, key_size)                                                                  \
    do {                                                                                                                \
        size_t _idx = ParrotArray_size(arr);                                                                            \
        ParrotArray_alloc(arr, 1);                                                                                      \
        *((arr) + (_idx)) = (value);                                                                                    \
                                                                                                                        \
        ptrdiff_t _old_idx = ParrotArray_find_or_negx(arr, key, key_size);                                              \
        ParrotArray_mapx(arr, _idx, key, key_size);                                                                     \
                                                                                                                        \
        if (_old_idx >= 0) {                                                                                            \
            ParrotArray_del(arr, _old_idx);                                                                             \
        }                                                                                                               \
    } while (0)
#define ParrotArray_put(arr, value) ParrotArray_put_key(arr, value, &(value).key, sizeof((value).key));
#define ParrotArray_puts(arr, value) ParrotArray_put_key(arr, value, (value).key, strlen((value).key));
PARROT_API ptrdiff_t ParrotArray_find_or_negx(void *arr, const void *key, size_t key_size);
#define ParrotArray_find_or_neg(arr, key) ((arr) ? ParrotArray_find_or_negx(arr, &(key), sizeof(key)) : -1)
#define ParrotArray_finds_or_neg(arr, key) ((arr) ? ParrotArray_find_or_negx(arr, key, strlen(key)) : -1)
PARROT_API void *ParrotArray_findp_or_nullx(void *arr, const void *key, size_t key_size);
#define ParrotArray_findp_or_null(arr, key) ((arr) ? ParrotArray_findp_or_nullx(arr, &(key), sizeof(key)) : NULL)
#define ParrotArray_findsp_or_null(arr, key) ((arr) ? ParrotArray_findp_or_nullx(arr, key, strlen(key)) : NULL)
PARROT_API void ParrotArray_delkx(void *arr, const void *key, size_t key_size);
#define ParrotArray_delk(arr, key) ((arr) ? ParrotArray_delkx(arr, &(key), sizeof(key)) : (void)0)
#define ParrotArray_delks(arr, key) ((arr) ? ParrotArray_delkx(arr, key, strlen(key)) : (void)0)

PARROT_API void *ParrotArrayBox_new(void);
PARROT_API void ParrotArrayBox_delete(void *self);

#define ParrotArrayBox_unwrap(self) (*(self))

#endif // PARROT_CORE_INCLUDE_PARROT_CORE_CONTAINERS_H_
