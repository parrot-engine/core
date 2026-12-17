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

        if (self->unique.array.data) {
            for (size_t i = 0; i < self->unique.array.len; i++) {
                if (i != 0) {
                    ParrotStringBuilder_append(builder, ", ");
                }

                ParrotJSON_to_string(&self->unique.array.data[i], builder);
            }
        }

        ParrotStringBuilder_append(builder, "]");
    } break;
    case ParrotJSONType_OBJECT: {
        ParrotStringBuilder_append(builder, "{");
        for (size_t i = 0; self->unique.object[i].name; i++) {
            if (i != 0) {
                ParrotStringBuilder_append(builder, ", ");
            }

            ParrotStringBuilder_append(builder, "\"");
            ParrotStringBuilder_escape(builder, self->unique.object[i].name, strlen(self->unique.object[i].name), false);
            ParrotStringBuilder_append(builder, "\": ");
            ParrotJSON_to_string(&self->unique.object[i].value, builder);
        }
        ParrotStringBuilder_append(builder, "}");
    } break;
    }
}

bool ParrotJSON_serialize(ParrotJSON *json,
                          ParrotScope *scope,
                          ParrotReflect *reflect,
                          const char *typename,
                          const void *data,
                          size_t count,
                          ParrotJSONSerialized **p_arr_serialized_or_null) {
    PARROT_FAIL_NULL(reflect);
    PARROT_FAIL_NULL(typename);
    PARROT_FAIL_NULL(data);

    memset(json, 0, sizeof(ParrotJSON));

    scope = ParrotScope_new(scope);
    ParrotScope *work_scope = ParrotScope_new(scope);

    size_t typename_ptr_level;
    char *parsed_typename;

    ptrdiff_t type =
        ParrotReflect_resolve_type_or_neg_ex(reflect, typename, &parsed_typename, &typename_ptr_level, NULL);
    ParrotScope_push_free(work_scope, parsed_typename);
    if (type < 0) {
        goto end;
    }

    while (typename_ptr_level > 0) {
        void **ptr = *(void **)data;
        if (!(*ptr)) {
            json->type = ParrotJSONType_NULL;
            goto end;
        }
        data = *ptr;

        typename_ptr_level--;
    }

#define arr_serialized_or_null (*p_arr_serialized_or_null)
    if (count != 1) {
        json->type = ParrotJSONType_ARRAY;

        json->unique.array.len = count;
        json->unique.array.data = calloc(count, sizeof(ParrotJSON));
        ParrotScope_push_free(scope, json->unique.array.data);

        for (size_t i = 0; i < count; i++) {
            if (!ParrotJSON_serialize(&json->unique.array.data[i],
                                      scope,
                                      reflect,
                                      typename,
                                      (uint8_t *)data + i * ParrotReflect_get_type_size(reflect, type),
                                      1,
                                      p_arr_serialized_or_null)) {
                ParrotScope_delete(scope);
                return false;
            }
        }

        goto end;
    }

#define X(p_type, p_signed)                                                                                             \
    do {                                                                                                                \
        if (strcmp(parsed_typename, #p_type) == 0) {                                                                    \
            json->type = !(p_signed) ? ParrotJSONType_UINT : ParrotJSONType_INT;                                        \
            if (p_signed) {                                                                                             \
                json->unique.int_ = *(p_type *)data;                                                                    \
            } else {                                                                                                    \
                json->unique.uint = *(p_type *)data;                                                                    \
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
        json->type = ParrotJSONType_DOUBLE;
        json->unique.double_ = *(float *)data;
        goto end;
    }

    if (strcmp(parsed_typename, "double") == 0) {
        json->type = ParrotJSONType_DOUBLE;
        json->unique.double_ = *(double *)data;
        goto end;
    }

    json->type = ParrotJSONType_OBJECT;

    if (p_arr_serialized_or_null) {
        for (size_t i = 0; i < ParrotArray_size(arr_serialized_or_null); i++) {
            if (arr_serialized_or_null[i].data != data) {
                continue;
            }

            // HACK: GCC's static analyzer flagged it without this other variable
            void *object = calloc(2, sizeof(ParrotJSONObjectField));
            PARROT_FAIL_NULL(object);
            ParrotScope_push_free(scope, object);

            json->unique.object = object;

            json->unique.object[0].name = "$ref";
            json->unique.object[0].value.type = ParrotJSONType_UINT;
            json->unique.object[0].value.unique.uint = arr_serialized_or_null[i].id;

            goto end;
        }
    } else {
        p_arr_serialized_or_null = PARROT_ALLOC(ParrotJSONSerialized *);
        ParrotScope_push_free(work_scope, p_arr_serialized_or_null);
        *p_arr_serialized_or_null = NULL;
        ParrotScope_push_arrfree(work_scope, arr_serialized_or_null);
    }

    uint64_t id = ParrotArray_size(arr_serialized_or_null);
    ParrotArray_push(arr_serialized_or_null,
                     ((ParrotJSONSerialized){
                         .data = data,
                         .id = id,
                     }));

    ParrotArray_push(json->unique.object,
                     ((ParrotJSONObjectField){
                         .name = "$id",
                         .value =
                             (ParrotJSON){
                                 .type = ParrotJSONType_UINT,
                                 .unique.uint = id,
                             },
                     }));

    for (size_t i = 0; i < ParrotReflect_get_type_field_count(reflect, type); i++) {
        char *field_name = ParrotReflect_get_type_field_basename_malloc(reflect, type, i);
        ParrotScope_push_free(scope, field_name);

        char *field_typename = ParrotReflect_get_type_field_typename_malloc(reflect, type, i);
        ParrotScope_push_free(work_scope, field_typename);

        size_t field_count = ParrotReflect_get_type_field_array_size_or_zero(reflect, type, i);
        if (field_count < 1) {
            field_count = 1;
        }

        size_t offset = ParrotReflect_get_type_field_offset(reflect, type, i);

        ParrotJSON field_json;
        if (!ParrotJSON_serialize(&field_json,
                                  scope,
                                  reflect,
                                  field_typename,
                                  (uint8_t *)data + offset,
                                  field_count,
                                  p_arr_serialized_or_null)) {
            if (field_count > 1) {
                i += field_count - 1;
            }
            continue;
        }

        ParrotArray_push(json->unique.object,
                         ((ParrotJSONObjectField){
                             .name = field_name,
                             .value = field_json,
                         }));

        if (field_count > 1) {
            i += field_count - 1;
        }
    }

    {
        ParrotJSONObjectField *data = calloc(ParrotArray_size(json->unique.object) + 1, sizeof(ParrotJSONObjectField));
        ParrotScope_push_free(scope, data);
        PARROT_FAIL_NULL(data);

        for (size_t i = 0; i < ParrotArray_size(json->unique.object); i++) {
            data[i] = json->unique.object[i];
        }

        ParrotArray_free(json->unique.object);
        json->unique.object = data;
    }
#undef arr_serialized_or_null

end:
    ParrotScope_delete(work_scope);
    return true;
}
