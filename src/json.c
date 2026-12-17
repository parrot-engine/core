#include "parrot/core/json.h"
#include "parrot/core/array.h"
#include "parrot/core/reflect.h"
#include "parrot/core/scope.h"
#include "parrot/core/string_builder.h"
#include "parrot/core/util.h"
#include <limits.h>

ParrotJSON *ParrotJSON_unwrap(ParrotJSON *self) {
    while (self->type == ParrotJSONType_PTR) {
        self = self->unique.ptr;
    }
    return self;
}

ParrotJSON ParrotJSON_wrap(ParrotJSON *self) {
    return (ParrotJSON){
        .type = ParrotJSONType_PTR,
        .unique.ptr = self,
    };
}

void ParrotJSON_to_string(const ParrotJSON *self, ParrotStringBuilder *builder) {
    switch (self->type) {
    case ParrotJSONType_NULL:
        ParrotStringBuilder_append(builder, "null");
        break;
    case ParrotJSONType_PTR:
        ParrotJSON_to_string(self->unique.ptr, builder);
        break;
    case ParrotJSONType_STRING: {
        ParrotStringBuilder_append(builder, "\"");
        ParrotStringBuilder_escape(builder, self->unique.string, strlen(self->unique.string), false);
        ParrotStringBuilder_append(builder, "\"");
    } break;
    case ParrotJSONType_INT: {
        char buf[21];
        size_t i = 0;

        int64_t n = self->unique.int_;
        bool negative = false;

        if (n < 0) {
            negative = true;
            n = -n;
        }

        if (n != 0) {
            while (n > 0) {
                buf[i++] = '0' + n % 10;
                n /= 10;
            }
        } else {
            buf[i++] = '0';
        }

        if (negative) {
            buf[i++] = '-';
        }

        buf[i] = '\0';

        for (int l = 0, r = i - 1; l < r; l++, r--) {
            char tmp = buf[l];
            buf[l] = buf[r];
            buf[r] = tmp;
        }

        ParrotStringBuilder_append(builder, buf);
    } break;
    case ParrotJSONType_UINT: {
        char buf[21];
        size_t i = 0;

        uint64_t n = self->unique.uint;

        if (n != 0) {
            while (n > 0) {
                buf[i++] = '0' + n % 10;
                n /= 10;
            }
        } else {
            buf[i++] = '0';
        }

        buf[i] = '\0';

        for (int l = 0, r = i - 1; l < r; l++, r--) {
            char tmp = buf[l];
            buf[l] = buf[r];
            buf[r] = tmp;
        }

        ParrotStringBuilder_append(builder, buf);
    } break;
    case ParrotJSONType_DOUBLE:
        // Apparently fine because float is promoted to double?
        ParrotStringBuilder_printf(builder, "%g", self->unique.double_);
        break;
    case ParrotJSONType_BOOL:
        ParrotStringBuilder_append(builder, self->unique.bool_ ? "true" : "false");
        break;
    case ParrotJSONType_ARRAY: {
        ParrotStringBuilder_append(builder, "[");

        for (size_t i = 0; i < ParrotArray_size(self->unique.arr_array); i++) {
            if (i != 0) {
                ParrotStringBuilder_append(builder, ", ");
            }

            ParrotJSON_to_string(&self->unique.arr_array[i], builder);
        }

        ParrotStringBuilder_append(builder, "]");
    } break;
    case ParrotJSONType_OBJECT: {
        ParrotStringBuilder_append(builder, "{");
        for (size_t i = 0; i < ParrotArray_size(self->unique.arr_object); i++) {
            if (i != 0) {
                ParrotStringBuilder_append(builder, ", ");
            }

            ParrotStringBuilder_append(builder, "\"");
            ParrotStringBuilder_escape(
                builder, self->unique.arr_object[i].name, strlen(self->unique.arr_object[i].name), false);
            ParrotStringBuilder_append(builder, "\": ");
            ParrotJSON_to_string(&self->unique.arr_object[i].value, builder);
        }
        ParrotStringBuilder_append(builder, "}");
    } break;
    }
}

typedef struct {
    const void *data;
    uint16_t id;
} Serialized;

typedef struct {
    ParrotScope *scope;

    const ParrotJSONSerializeOptions *options;

    Serialized *arr_serialized_or_null;
} SerializeContext;

static bool serialize(ParrotJSON *out, const char *typename, const void *data, size_t count, SerializeContext *ctx) {
    ParrotScope *scope = ParrotScope_new(ctx->options->scope);
    ParrotScope *work_scope = ParrotScope_new(scope);

    memset(out, 0, sizeof(ParrotJSON));

    size_t typename_ptr_level;
    char *parsed_typename;

    ptrdiff_t type = ParrotReflect_resolve_type_or_neg_ex(
        ctx->options->reflect, typename, &parsed_typename, &typename_ptr_level, NULL);
    ParrotScope_push_free(work_scope, parsed_typename);
    if (type < 0) {
        goto end;
    }

    while (typename_ptr_level > 0) {
        void **ptr = *(void **)data;
        if (!ptr) {
            out->type = ParrotJSONType_NULL;
            goto end;
        }
        data = *ptr;

        typename_ptr_level--;
    }

    if (count != 1) {
        {
            ParrotJSON *new_json = PARROT_ALLOC(ParrotJSON);
            ParrotScope_push_free(scope, new_json);

            out->type = ParrotJSONType_PTR;
            out->unique.ptr = new_json;

            out = new_json;
        }

        out->type = ParrotJSONType_ARRAY;

        ParrotScope_push_arrfree(scope, out->unique.arr_array);

        for (size_t i = 0; i < count; i++) {
            ParrotJSON json;
            if (!serialize(&json,
                           typename,
                           (uint8_t *)data + i * ParrotReflect_get_type_size(ctx->options->reflect, type),
                           1,
                           ctx)) {
                ParrotScope_delete(scope);
                return false;
            }

            ParrotArray_push(out->unique.arr_array, json);
        }

        goto end;
    }

#define X(p_type, p_signed)                                                                                             \
    do {                                                                                                                \
        if (strcmp(parsed_typename, #p_type) == 0) {                                                                    \
            out->type = !(p_signed) ? ParrotJSONType_UINT : ParrotJSONType_INT;                                         \
            if (p_signed) {                                                                                             \
                out->unique.int_ = *(p_type *)data;                                                                     \
            } else {                                                                                                    \
                out->unique.uint = *(p_type *)data;                                                                     \
            }                                                                                                           \
            goto end;                                                                                                   \
        }                                                                                                               \
    } while (0)

    X(uint8_t, false);
    X(uint16_t, false);
    X(uint32_t, false);
    X(uint64_t, false);

    X(unsigned char, false);
    X(unsigned short, false);
    X(unsigned int, false);
    X(unsigned long, false);
    X(unsigned long long, false);

    X(int8_t, true);
    X(int16_t, true);
    X(int32_t, true);
    X(int64_t, true);

    X(char, CHAR_MIN < 0);
    X(short, true);
    X(int, true);
    X(long, true);
    X(long long, true);

    X(signed char, true);
    X(signed short, true);
    X(signed int, true);
    X(signed long, true);
    X(signed long long, true);
    X(signed char, true);
    X(signed short, true);
    X(signed int, true);
    X(signed long, true);
    X(signed long long, true);

    if (strcmp(parsed_typename, "float") == 0) {
        out->type = ParrotJSONType_DOUBLE;
        out->unique.double_ = *(float *)data;
        goto end;
    }

    if (strcmp(parsed_typename, "double") == 0) {
        out->type = ParrotJSONType_DOUBLE;
        out->unique.double_ = *(double *)data;
        goto end;
    }

    {
        ParrotJSON *new_json = PARROT_ALLOC(ParrotJSON);
        ParrotScope_push_free(scope, new_json);

        out->type = ParrotJSONType_PTR;
        out->unique.ptr = new_json;

        out = new_json;
    }

    out->type = ParrotJSONType_OBJECT;

    ParrotScope_push_arrfree(scope, out->unique.arr_object);

    if (ctx->options->duplicate_mode) {
        uint64_t id = ParrotArray_size(ctx->arr_serialized_or_null);
        for (size_t i = 0; i < ParrotArray_size(ctx->arr_serialized_or_null); i++) {
            if (ctx->arr_serialized_or_null[i].data != data) {
                continue;
            }

            if (ctx->options->duplicate_mode == ParrotJSONSerializeDuplicateMode_NET) {
                char *n = Parrot_sprintf_malloc("%d", ctx->arr_serialized_or_null[i].id);
                ParrotScope_push_free(scope, n);

                ParrotArray_push(out->unique.arr_object,
                                 ((ParrotJSONObjectField){.name = "$ref",
                                                          .value = (ParrotJSON){
                                                              .type = ParrotJSONType_STRING,
                                                              .unique.string = n,
                                                          }}));
            } else {
                ParrotArray_push(out->unique.arr_object,
                                 ((ParrotJSONObjectField){.name = "$ref",
                                                          .value = (ParrotJSON){
                                                              .type = ParrotJSONType_UINT,
                                                              .unique.uint = ctx->arr_serialized_or_null[i].id,
                                                          }}));
            }

            goto end;
        }

        if (ctx->options->duplicate_mode == ParrotJSONSerializeDuplicateMode_NET) {
            char *n = Parrot_sprintf_malloc("%d", id);
            ParrotScope_push_free(scope, n);

            ParrotArray_push(out->unique.arr_object,
                             ((ParrotJSONObjectField){.name = "$id",
                                                      .value = (ParrotJSON){
                                                          .type = ParrotJSONType_STRING,
                                                          .unique.string = n,
                                                      }}));
        } else {
            ParrotArray_push(out->unique.arr_object,
                             ((ParrotJSONObjectField){
                                 .name = "$id",
                                 .value =
                                     (ParrotJSON){
                                         .type = ParrotJSONType_UINT,
                                         .unique.uint = id,
                                     },
                             }));
        }

        ParrotArray_push(ctx->arr_serialized_or_null,
                         ((Serialized){
                             .data = data,
                             .id = id,
                         }));
    }

    for (size_t i = 0; i < ParrotReflect_get_type_field_count(ctx->options->reflect, type); i++) {
        char *field_name = ParrotReflect_get_type_field_basename_malloc(ctx->options->reflect, type, i);
        ParrotScope_push_free(scope, field_name);

        char *field_typename = ParrotReflect_get_type_field_typename_malloc(ctx->options->reflect, type, i);
        ParrotScope_push_free(work_scope, field_typename);

        size_t field_count = ParrotReflect_get_type_field_array_size_or_zero(ctx->options->reflect, type, i);
        if (field_count < 1) {
            field_count = 1;
        }

        size_t offset = ParrotReflect_get_type_field_offset(ctx->options->reflect, type, i);

        ParrotJSON field_json;
        if (!serialize(&field_json, field_typename, (uint8_t *)data + offset, field_count, ctx)) {
            if (field_count > 1) {
                i += field_count - 1;
            }
            continue;
        }

        ParrotArray_push(out->unique.arr_object,
                         ((ParrotJSONObjectField){
                             .name = field_name,
                             .value = field_json,
                         }));

        if (field_count > 1) {
            i += field_count - 1;
        }
    }

end:
    ParrotScope_delete(work_scope);
    return true;
}

bool ParrotJSON_serialize(
    ParrotJSON *out, const char *typename, const void *data, size_t count, const ParrotJSONSerializeOptions *options) {
    PARROT_FAIL_NULL(out);

    PARROT_FAIL_NULL(typename);
    PARROT_FAIL_NULL(data);

    PARROT_FAIL_NULL(options->scope);
    PARROT_FAIL_NULL(options->reflect);

    SerializeContext ctx = {0};

    ctx.scope = ParrotScope_new(options->scope);

    ctx.options = options;

    ParrotScope_push_arrfree(ctx.scope, ctx.arr_serialized_or_null);

    bool success = serialize(out, typename, data, count, &ctx);

    ParrotScope_delete(ctx.scope);
    return success;
}
