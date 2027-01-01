#ifndef PARROT_CORE_UTIL_H_
#define PARROT_CORE_UTIL_H_

#ifdef __cplusplus
#define PARROT_CPP(...) __VA_ARGS__
#define PARROT_C_CPP(c, cpp) cpp
#define PARROT_C(...)
#else
#define PARROT_CPP(...)
#define PARROT_C_CPP(c, cpp) c
#define PARROT_C(...) __VA_ARGS__
#endif

// Windows is weird
#if defined(WIN32) || defined(_WIN32)
#define PARROT_IMPORT __declspec(dllimport)
#define PARROT_EXPORT __declspec(dllexport)
#else
#define PARROT_IMPORT
#define PARROT_EXPORT
#endif

#define PARROT_API PARROT_CPP(extern "C")

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h> // IWYU pragma: keep
#include <stdlib.h> // IWYU pragma: keep
#include <string.h> // IWYU pragma: keep

/// Handles crashing the program and sometimes collecting extra info
typedef void (*ParrotCrashHandlerFunc)(const char *msg);

extern ParrotCrashHandlerFunc Parrot_crash_handler;

#define PARROT_CALL_CRASH_HANDLER(...)

#define PARROT_DEPEND(...) __asm__ volatile("" ::__VA_ARGS__)

#define PARROT_STRING(...) #__VA_ARGS__
#define PARROT_TYPE_STRING(type) ((type *)1 ? #type : #type)

#define PARROT_ALLOC(type_) (type_ *)memset(malloc(sizeof(type_)), 0, sizeof(type_))

#define PARROT_ALIGN_UP(n, align) (((n) + (align) - 1) & ~((align) - 1))
#define PARROT_ALIGN_DOWN(n, align) ((n) & ~((align) - 1))

#define PARROT_ARRAY_LEN(arr) (sizeof(arr) / sizeof(*(arr)))

#define PARROT_META_SIZE(size, user_size) (PARROT_ALIGN_UP(size, 16) + (user_size))
#define PARROT_META(size, data) ((void *)((uint8_t *)(data) - PARROT_META_SIZE(size, 0)))
#define PARROT_META_USER(size, meta) ((void *)((uint8_t *)(meta) + PARROT_META_SIZE(size, 0)))

#define PARROT_FAIL_FMT(fmt, ...)                                                                                       \
    do {                                                                                                                \
        Parrot_crash_handler(                                                                                           \
            Parrot_sprintf_malloc("(%s:%d in \"%s\") ERROR: " fmt, __FILE__, __LINE__, __func__, ##__VA_ARGS__));       \
        abort();                                                                                                        \
    } while (0)
#define PARROT_FAIL_MSG(msg) PARROT_FAIL_FMT("%s", msg)

#define PARROT_FAIL_COND_FMT(cond, fmt, ...)                                                                            \
    do {                                                                                                                \
        if (cond) {                                                                                                     \
            PARROT_FAIL_FMT(fmt, ##__VA_ARGS__);                                                                        \
        }                                                                                                               \
    } while (0)
#define PARROT_FAIL_COND_MSG(cond, msg) PARROT_FAIL_COND_FMT(cond, "%s", msg)
#define PARROT_FAIL_COND(cond) PARROT_FAIL_COND_FMT(cond, "Condition \"%s\" succeeded", #cond)

#define PARROT_FAIL_NULL_FMT(value, fmt, ...) PARROT_FAIL_COND_FMT((value) == NULL, fmt, ##__VA_ARGS__)
#define PARROT_FAIL_NULL_MSG(value, msg) PARROT_FAIL_NULL_FMT(value, "%s", msg)
#define PARROT_FAIL_NULL(value) PARROT_FAIL_COND_FMT((value) == NULL, "\"%s\" is NULL", #value)

#define PARROT_RET_COND_V(cond, value)                                                                                  \
    do {                                                                                                                \
        if (cond) {                                                                                                     \
            return value;                                                                                               \
        }                                                                                                               \
    } while (0)
#define PARROT_RET_V PARROT_RET_COND_V
#define PARROT_RET_COND(cond) PARROT_RET_COND_V(cond, )
#define PARROT_RET PARROT_RET_COND

#define PARROT_SRET_COND_V(cond, scope, value)                                                                          \
    do {                                                                                                                \
        if (cond) {                                                                                                     \
            ParrotScope_delete(scope);                                                                                  \
            return value;                                                                                               \
        }                                                                                                               \
    } while (0)
#define PARROT_SRET_V PARROT_SRET_COND_V
#define PARROT_SRET_COND(cond, scope) PARROT_SRET_COND_V(cond, scope, )
#define PARROT_SRET PARROT_SRET_COND

#define PARROT_UNREACHABLE() PARROT_FAIL_MSG("Unreachable")

PARROT_API char *Parrot_vsprintf_malloc(const char *fmt, va_list ap);
PARROT_API char *Parrot_sprintf_malloc(const char *fmt, ...);

PARROT_API char *Parrot_strdup_malloc(const char *str);
PARROT_API char *Parrot_strndup_malloc(const char *str, size_t len);

PARROT_API bool Parrot_strstartswith(const char *str, const char *prefix);
PARROT_API bool Parrot_strendswith(const char *str, const char *suffix);

#endif // PARROT_CORE_UTIL_H_
