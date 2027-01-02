#ifndef PARROT_CORE_INCLUDE_PARROT_CORE_JSON_H_
#define PARROT_CORE_INCLUDE_PARROT_CORE_JSON_H_

#include "parrot/core/binary.h"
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
    /// Written as number when to JSON
    ParrotJSONType_INT,
    /// Written as number when to JSON
    ParrotJSONType_UINT,
    /// Written as number when to JSON
    ParrotJSONType_DOUBLE,
    ParrotJSONType_BOOL,
    ParrotJSONType_ARRAY,
    /// Written as array when to JSON
    ParrotJSONType_BYTEARRAY,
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
        struct ParrotJSON *arr_array;
        uint8_t *arr_bytearray;
        /// Not required to be a hashmap by the conversions but is convention
        ParrotJSONObjectField *sh_object;
    } unique;
} ParrotJSON;

struct ParrotJSONObjectField {
    const char *key;
    ParrotJSON value;
};

PARROT_API ParrotJSON ParrotJSON_clone(const ParrotJSON *self, ParrotScope *scope);

/// Creates a new ParrotJSON object, then returns a pointer to it in `out`
PARROT_API ParrotJSON *ParrotJSON_new_wrapped(ParrotJSON *out);
/// Unwrap all pointers to JSON
PARROT_API ParrotJSON ParrotJSON_wrap(ParrotJSON *self);
PARROT_API ParrotJSON *ParrotJSON_unwrap(ParrotJSON *self);

PARROT_API void ParrotJSON_to_json(const ParrotJSON *self, ParrotStringBuilder *builder);
PARROT_API void ParrotJSON_to_msgpack(const ParrotJSON *self, ParrotBuffer *writer);
PARROT_API bool ParrotJSON_from_msgpack(ParrotScope *scope, ParrotBuffer *reader, ParrotJSON *out);

typedef enum {
    /// Crashes in the case of cycles
    ParrotJSONSerializeDuplicateMode_DUPLICATE = 0,

    ParrotJSONSerializeDuplicateMode_PARROT,
    /// Slightly harder to compute but can be used with `System.Text.Json` and `Newtonsoft.Json`
    ParrotJSONSerializeDuplicateMode_NET,
} ParrotJSONSerializeDuplicateMode;

typedef struct {
    const void *data;
    uint64_t id;
} ParrotJSONSerializeDuplicate;

typedef struct {
    ParrotJSONSerializeDuplicate *arr_serialized_or_null;
} ParrotJSONSerializeState;

typedef struct ParrotJSONSerializeTag ParrotJSONSerializeTag;

typedef struct {
    ParrotScope *scope;
    ParrotReflect *reflect;

    bool serialize_types;
    ParrotJSONSerializeDuplicateMode duplicate_mode;

    bool ignore_custom_serializers;

    const ParrotJSONSerializeTag *default_tag_or_null;

    /// Initialized for that function after first call if not NULL
    ParrotJSONSerializeState *state_or_null;
} ParrotJSONSerializeOptions;

struct ParrotJSONSerializeTag {
    void *ctx;

    /// Array after N-1 dereferences
    size_t array_level_or_zero;

    bool (*serialize_or_null)(void *ctx, ParrotJSON *out, const void *data, ParrotJSONSerializeOptions options);
};

PARROT_API bool ParrotJSON_serialize(
    ParrotJSON *out, const char *typename, const void *data_or_null, size_t count, ParrotJSONSerializeOptions options);

#endif // PARROT_CORE_INCLUDE_PARROT_CORE_JSON_H_
