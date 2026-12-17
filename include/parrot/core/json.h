#ifndef PARROT_CORE_INCLUDE_PARROT_CORE_JSON_H_
#define PARROT_CORE_INCLUDE_PARROT_CORE_JSON_H_

#include "parrot/core/reflect.h"
#include "parrot/core/scope.h"
#include "parrot/core/string_builder.h"
#include "parrot/core/util.h"
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    ParrotJSONType_NULL = 0,
    ParrotJSONType_PTR,

    ParrotJSONType_STRING,
    /// Interpeted as number when to string
    ParrotJSONType_INT,
    /// Interpeted as number when to string
    ParrotJSONType_UINT,
    /// Interpeted as number when to string
    ParrotJSONType_DOUBLE,
    ParrotJSONType_BOOL,
    ParrotJSONType_ARRAY,
    ParrotJSONType_OBJECT,
} ParrotJSONType;

typedef struct ParrotJSONObjectField ParrotJSONObjectField;

typedef struct ParrotJSON {
    ParrotJSONType type;
    union {
        struct ParrotJSON *ptr;

        const char *string;
        int64_t int_;
        uint64_t uint;
        double double_;
        bool bool_;
        struct {
            size_t len;
            /// NULL =  empty
            struct ParrotJSON *data;
        } array;
        /// NULL-name terminated which in C99 is represented as `{0}`
        ParrotJSONObjectField *object;
    } unique;
} ParrotJSON;

struct ParrotJSONObjectField {
    const char *name;
    ParrotJSON value;
};

/// Unwrap all pointers to JSON
PARROT_API ParrotJSON *ParrotJSON_unwrap(ParrotJSON *self);
PARROT_API ParrotJSON ParrotJSON_wrap(ParrotJSON *self);

PARROT_API void ParrotJSON_to_string(const ParrotJSON *self, ParrotStringBuilder *builder);

typedef struct {
    const void *data;
    uint64_t id;
} ParrotJSONSerialized;

PARROT_API bool ParrotJSON_serialize(ParrotJSON *out,
                                     ParrotScope *scope,
                                     ParrotReflect *reflect,
                                     const char *typename,
                                     const void *data,
                                     size_t count,
                                     ParrotJSONSerialized **p_arr_serialized_or_null);

#endif // PARROT_CORE_INCLUDE_PARROT_CORE_JSON_H_
