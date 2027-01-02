#include "parrot/core/json.h"
#include "parrot/core/array.h"
#include "parrot/core/binary.h"
#include "parrot/core/reflect.h"
#include "parrot/core/scope.h"
#include "parrot/core/string_builder.h"
#include "parrot/core/util.h"
#include <inttypes.h>
#include <limits.h>
#include <string.h>

ParrotJSON ParrotJSON_clone(const ParrotJSON *self, ParrotScope *scope) {
    PARROT_FAIL_NULL(self);
    PARROT_FAIL_NULL(scope);

    ParrotJSON json = {0};
    json.type = self->type;

    switch (self->type) {
    case ParrotJSONType_NULL:
    case ParrotJSONType_INT:
    case ParrotJSONType_UINT:
    case ParrotJSONType_DOUBLE:
    case ParrotJSONType_BOOL:
        memcpy(&json, self, sizeof(ParrotJSON));
        break;
    case ParrotJSONType_PTR:
        json = ParrotJSON_clone(self->unique.ptr, scope);
        break;
    case ParrotJSONType_STRING: {
        char *string = Parrot_strdup_malloc(self->unique.string);
        ParrotScope_push_free(scope, string);
        json.unique.string = string;
    } break;
    case ParrotJSONType_ARRAY:
    case ParrotJSONType_BYTEARRAY: {
        ParrotJSON *out = ParrotJSON_new_wrapped(&json);

        ParrotScope_push_free(scope, out);

        ParrotScope_push_arrfree(scope, out->unique.arr_array);

        out->type = self->type;

        for (size_t i = 0; i < ParrotArray_size(self->unique.arr_array); i++) {
            if (self->type == ParrotJSONType_ARRAY) {
                ParrotJSON cloned = ParrotJSON_clone(&self->unique.arr_array[i], scope);
                ParrotArray_push(out->unique.arr_array, cloned);
            } else {
                ParrotArray_push(out->unique.arr_bytearray, self->unique.arr_bytearray[i]);
            }
        }
    } break;
    case ParrotJSONType_OBJECT: {
        ParrotJSON *out = ParrotJSON_new_wrapped(&json);

        ParrotScope_push_free(scope, out);

        ParrotScope_push_arrfree(scope, out->unique.sh_object);

        out->type = self->type;

        for (size_t i = 0; i < ParrotArray_size(self->unique.sh_object); i++) {
            char *key = Parrot_strdup_malloc(self->unique.sh_object[i].key);
            ParrotScope_push_free(scope, key);

            ParrotJSONObjectField field = {
                .key = key,
                .value = ParrotJSON_clone(&self->unique.sh_object[i].value, scope),
            };

            ParrotArray_puts(out->unique.sh_object, field);
        }
    } break;
    }

    return json;
}

ParrotJSON *ParrotJSON_new_wrapped(ParrotJSON *out) {
    PARROT_FAIL_NULL(out);

    out->type = ParrotJSONType_PTR;
    out->unique.ptr = PARROT_ALLOC(ParrotJSON);

    return out->unique.ptr;
}

ParrotJSON ParrotJSON_wrap(ParrotJSON *self) {
    PARROT_FAIL_NULL(self);

    return (ParrotJSON){
        .type = ParrotJSONType_PTR,
        .unique.ptr = self,
    };
}

ParrotJSON *ParrotJSON_unwrap(ParrotJSON *self) {
    PARROT_FAIL_NULL(self);

    while (self->type == ParrotJSONType_PTR) {
        self = self->unique.ptr;
    }
    return self;
}

void ParrotJSON_to_json(const ParrotJSON *self, ParrotStringBuilder *builder) {
    PARROT_FAIL_NULL(self);
    PARROT_FAIL_NULL(builder);

    switch (self->type) {
    case ParrotJSONType_NULL:
        ParrotStringBuilder_append(builder, "null");
        break;
    case ParrotJSONType_PTR:
        ParrotJSON_to_json(self->unique.ptr, builder);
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

            ParrotJSON_to_json(&self->unique.arr_array[i], builder);
        }

        ParrotStringBuilder_append(builder, "]");
    } break;
    case ParrotJSONType_BYTEARRAY: {
        ParrotStringBuilder_append(builder, "[");

        for (size_t i = 0; i < ParrotArray_size(self->unique.arr_bytearray); i++) {
            if (i != 0) {
                ParrotStringBuilder_append(builder, ", ");
            }

            ParrotStringBuilder_printf(builder, "%d", (int)self->unique.arr_bytearray[i]);
        }

        ParrotStringBuilder_append(builder, "]");
    } break;
    case ParrotJSONType_OBJECT: {
        ParrotStringBuilder_append(builder, "{");
        for (size_t i = 0; i < ParrotArray_size(self->unique.sh_object); i++) {
            if (i != 0) {
                ParrotStringBuilder_append(builder, ", ");
            }

            ParrotStringBuilder_append(builder, "\"");
            ParrotStringBuilder_escape(
                builder, self->unique.sh_object[i].key, strlen(self->unique.sh_object[i].key), false);
            ParrotStringBuilder_append(builder, "\": ");
            ParrotJSON_to_json(&self->unique.sh_object[i].value, builder);
        }
        ParrotStringBuilder_append(builder, "}");
    } break;
    }
}

void ParrotJSON_to_msgpack(const ParrotJSON *self, ParrotBuffer *writer) {
    PARROT_FAIL_NULL(self);
    PARROT_FAIL_NULL(writer);

    switch (self->type) {
    case ParrotJSONType_NULL:
        ParrotBuffer_write8(writer, 0xC0);
        break;
    case ParrotJSONType_PTR:
        ParrotJSON_to_msgpack(self->unique.ptr, writer);
        break;
    case ParrotJSONType_STRING: {
        size_t len = strlen(self->unique.string);
        if (len <= 31) {
            ParrotBuffer_write8(writer, 0xA0 | (uint8_t)len);
        } else if (len <= UINT8_MAX) {
            ParrotBuffer_write8(writer, 0xD9);
            ParrotBuffer_write8(writer, len);
        } else if (len <= UINT16_MAX) {
            ParrotBuffer_write8(writer, 0xDA);
            ParrotBuffer_write16(writer, ParrotBufferEndian_BIG, len);
        } else {
            ParrotBuffer_write8(writer, 0xDB);
            ParrotBuffer_write32(writer, ParrotBufferEndian_BIG, len);
        }
        ParrotBuffer_write_ascii(writer, self->unique.string);
    } break;
    case ParrotJSONType_INT: {
        if (self->unique.int_ >= -32 && self->unique.int_ <= 127) {
            ParrotBuffer_write8(writer, (uint8_t)self->unique.int_);
        } else if (self->unique.int_ >= INT8_MIN && self->unique.int_ <= INT8_MAX) {
            ParrotBuffer_write8(writer, 0xD0);
            ParrotBuffer_write8s(writer, self->unique.int_);
        } else if (self->unique.int_ >= INT16_MIN && self->unique.int_ <= INT16_MAX) {
            ParrotBuffer_write8(writer, 0xD1);
            ParrotBuffer_write16s(writer, ParrotBufferEndian_BIG, self->unique.int_);
        } else if (self->unique.int_ >= INT32_MIN && self->unique.int_ <= INT32_MAX) {
            ParrotBuffer_write8(writer, 0xD2);
            ParrotBuffer_write32s(writer, ParrotBufferEndian_BIG, self->unique.int_);
        } else {
            ParrotBuffer_write8(writer, 0xD3);
            ParrotBuffer_write64s(writer, ParrotBufferEndian_BIG, self->unique.int_);
        }
    } break;
    case ParrotJSONType_UINT: {
        if (self->unique.uint <= 127) {
            ParrotBuffer_write8(writer, (uint8_t)self->unique.uint);
        } else if (self->unique.uint <= UINT8_MAX) {
            ParrotBuffer_write8(writer, 0xCC);
            ParrotBuffer_write8(writer, self->unique.uint);
        } else if (self->unique.uint <= UINT16_MAX) {
            ParrotBuffer_write8(writer, 0xCD);
            ParrotBuffer_write16(writer, ParrotBufferEndian_BIG, self->unique.uint);
        } else if (self->unique.uint <= UINT32_MAX) {
            ParrotBuffer_write8(writer, 0xCE);
            ParrotBuffer_write32(writer, ParrotBufferEndian_BIG, self->unique.uint);
        } else {
            ParrotBuffer_write8(writer, 0xCF);
            ParrotBuffer_write64(writer, ParrotBufferEndian_BIG, self->unique.uint);
        }
    } break;
    case ParrotJSONType_DOUBLE: {
        // OPTIMIZE: In practice, this condition will pass EXTREMELY rarely
        if ((double)(float)self->unique.double_ == self->unique.double_) {
            ParrotBuffer_write8(writer, 0xCA);
            ParrotBuffer_write_float(writer, ParrotBufferEndian_BIG, self->unique.double_);
        } else {
            ParrotBuffer_write8(writer, 0xCB);
            ParrotBuffer_write_double(writer, ParrotBufferEndian_BIG, self->unique.double_);
        }
    } break;
    case ParrotJSONType_BOOL:
        ParrotBuffer_write8(writer, self->unique.bool_ ? 0xC2 : 0xC3);
        break;
    case ParrotJSONType_ARRAY: {
        size_t len = ParrotArray_size(self->unique.arr_array);
        if (len <= 15) {
            ParrotBuffer_write8(writer, 0x90 | (uint8_t)len);
        } else if (len <= UINT16_MAX) {
            ParrotBuffer_write8(writer, 0xDC);
            ParrotBuffer_write16(writer, ParrotBufferEndian_BIG, len);
        } else {
            ParrotBuffer_write8(writer, 0xDD);
            ParrotBuffer_write32(writer, ParrotBufferEndian_BIG, len);
        }

        for (size_t i = 0; i < len; i++) {
            ParrotJSON_to_msgpack(&self->unique.arr_array[i], writer);
        }
    } break;
    case ParrotJSONType_BYTEARRAY: {
        size_t len = ParrotArray_size(self->unique.arr_bytearray);
        if (len <= UINT8_MAX) {
            ParrotBuffer_write8(writer, 0xC4);
            ParrotBuffer_write8(writer, len);
        } else if (len <= UINT16_MAX) {
            ParrotBuffer_write8(writer, 0xC5);
            ParrotBuffer_write16(writer, ParrotBufferEndian_BIG, len);
        } else {
            ParrotBuffer_write8(writer, 0xC6);
            ParrotBuffer_write32(writer, ParrotBufferEndian_BIG, len);
        }
        ParrotBuffer_write(writer, ParrotBufferEndian_HOST, self->unique.arr_bytearray, len);
    } break;
    case ParrotJSONType_OBJECT: {
        size_t len = ParrotArray_size(self->unique.sh_object);
        if (len <= 15) {
            ParrotBuffer_write8(writer, 0x80 | (uint8_t)len);
        } else if (len <= UINT16_MAX) {
            ParrotBuffer_write8(writer, 0xDE);
            ParrotBuffer_write16(writer, ParrotBufferEndian_BIG, len);
        } else {
            ParrotBuffer_write8(writer, 0xDF);
            ParrotBuffer_write32(writer, ParrotBufferEndian_BIG, len);
        }

        for (size_t i = 0; i < len; i++) {
            ParrotJSON key = (ParrotJSON){
                .type = ParrotJSONType_STRING,
                .unique.string = self->unique.sh_object[i].key,
            };

            ParrotJSON_to_msgpack(&key, writer);
            ParrotJSON_to_msgpack(&self->unique.sh_object[i].value, writer);
        }
    } break;
    }
}

static bool decode_uint_power(ParrotBuffer *reader, ParrotBufferEndian endian, int power, uint64_t *out) {
    switch (power) {
    case 0: {
        uint8_t n = 0;
        if (!ParrotBuffer_read8(reader, &n)) {
            return false;
        }
        *out = n;
        return true;
    }
    case 1: {
        uint16_t n = 0;
        if (!ParrotBuffer_read16(reader, endian, &n)) {
            return false;
        }
        *out = n;
        return true;
    }
    case 2: {
        uint32_t n = 0;
        if (!ParrotBuffer_read32(reader, endian, &n)) {
            return false;
        }
        *out = n;
        return true;
    }
    case 3:
        return ParrotBuffer_read64(reader, endian, out);
    default:
        return false;
    }
}

static int64_t decode_sint_power(ParrotBuffer *reader, ParrotBufferEndian endian, int power, int64_t *out) {
    switch (power) {
    case 0: {
        int8_t n = 0;
        if (!ParrotBuffer_read8s(reader, &n)) {
            return false;
        }
        *out = n;
        return true;
    }
    case 1: {
        int16_t n = 0;
        if (!ParrotBuffer_read16s(reader, endian, &n)) {
            return false;
        }
        *out = n;
        return true;
    }
    case 2: {
        int32_t n = 0;
        if (!ParrotBuffer_read32s(reader, endian, &n)) {
            return false;
        }
        *out = n;
        return true;
    }
    case 3:
        return ParrotBuffer_read64s(reader, endian, out);
    default:
        return false;
    }
}

bool ParrotJSON_from_msgpack(ParrotScope *scope, ParrotBuffer *reader, ParrotJSON *out) {
    PARROT_FAIL_NULL(scope);
    PARROT_FAIL_NULL(reader);
    PARROT_FAIL_NULL(out);

    ParrotScope *work_scope = ParrotScope_new(scope);

    uint8_t type;
    PARROT_SRET_V(!ParrotBuffer_read8(reader, &type), work_scope, false);

    memset(out, 0, sizeof(ParrotJSON));

    if (type <= 0x7F) {
        out->type = ParrotJSONType_INT;
        out->unique.int_ = type & 0x7F;
    } else if (type >= 0xE0) {
        out->type = ParrotJSONType_UINT;
        out->unique.int_ = -(type & 0x1F);
    } else if (type == 0xC0) {
        out->type = ParrotJSONType_NULL;
    } else if (type == 0xC2) {
        out->type = ParrotJSONType_BOOL;
        out->unique.bool_ = false;
    } else if (type == 0xC3) {
        out->type = ParrotJSONType_BOOL;
        out->unique.bool_ = true;
    } else if (type >= 0xC4 && type <= 0xC6) {
        out->type = ParrotJSONType_BYTEARRAY;
        ParrotScope_push_free(work_scope, out->unique.arr_bytearray);

        uint64_t size;
        PARROT_SRET_V(!decode_uint_power(reader, ParrotBufferEndian_BIG, type - 0xC4, &size), work_scope, false);

        ParrotArray_alloc(out->unique.arr_bytearray, size);
        PARROT_SRET_V(
            !ParrotBuffer_read(reader, ParrotBufferEndian_HOST, out->unique.arr_bytearray, size), work_scope, false);
    } else if (type == 0xCA) {
        out->type = ParrotJSONType_DOUBLE;

        float n;
        PARROT_SRET_V(!ParrotBuffer_read_float(reader, ParrotBufferEndian_BIG, &n), work_scope, false);

        out->unique.double_ = n;
    } else if (type == 0xCB) {
        out->type = ParrotJSONType_DOUBLE;
        PARROT_SRET_V(
            !ParrotBuffer_read_double(reader, ParrotBufferEndian_BIG, &out->unique.double_), work_scope, false);
    } else if (type >= 0xCC && type <= 0xCF) {
        out->type = ParrotJSONType_UINT;
        PARROT_SRET_V(
            !decode_uint_power(reader, ParrotBufferEndian_BIG, type - 0xCC, &out->unique.uint), work_scope, false);
    } else if (type >= 0xD0 && type <= 0xD3) {
        out->type = ParrotJSONType_INT;
        PARROT_SRET_V(
            !decode_sint_power(reader, ParrotBufferEndian_BIG, type - 0xD0, &out->unique.int_), work_scope, false);
    } else if ((type >= 0xD9 && type <= 0xDB) || (type >= 0xA0 && type <= 0xBF)) {
        out->type = ParrotJSONType_STRING;

        uint64_t size;
        if (type >= 0xA0 && type <= 0xBF) {
            size = type & 0x1F;
        } else {
            PARROT_SRET_V(!decode_uint_power(reader, ParrotBufferEndian_BIG, type - 0xD9, &size), work_scope, false);
        }

        char *str = ParrotScope_allocx(work_scope, sizeof(char) * (size + 1));
        PARROT_SRET_V(!ParrotBuffer_read_ascii(reader, str, size, false), work_scope, false);
        out->unique.string = str;
    } else if ((type >= 0xDC && type <= 0xDD) || (type >= 0x90 && type <= 0x9F)) {
        {
            ParrotJSON *json = ParrotScope_alloc(work_scope, ParrotJSON);
            out->type = ParrotJSONType_PTR;
            out->unique.ptr = json;

            out = json;
        }
        out->type = ParrotJSONType_ARRAY;

        ParrotScope_push_arrfree(work_scope, out->unique.arr_array);

        uint64_t size;
        if (type >= 0x90 && type <= 0x9F) {
            size = type & 0x0F;
        } else {
            PARROT_SRET_V(!decode_uint_power(reader, ParrotBufferEndian_BIG, type - 0xDC + 1, &size), work_scope, false);
        }

        for (size_t i = 0; i < size; i++) {
            ParrotJSON json;
            PARROT_SRET_V(!ParrotJSON_from_msgpack(work_scope, reader, &json), work_scope, false);
            ParrotArray_push(out->unique.arr_array, json);
        }
    } else if ((type >= 0xDE && type <= 0xDF) || (type >= 0x80 && type <= 0x8F)) {
        {
            ParrotJSON *json = ParrotScope_alloc(work_scope, ParrotJSON);
            out->type = ParrotJSONType_PTR;
            out->unique.ptr = json;

            out = json;
        }
        out->type = ParrotJSONType_OBJECT;

        ParrotScope_push_arrfree(work_scope, out->unique.sh_object);

        uint64_t size;
        if (type >= 0x80 && type <= 0x8F) {
            size = type & 0x0F;
        } else {
            PARROT_SRET_V(!decode_uint_power(reader, ParrotBufferEndian_BIG, type - 0xDE + 1, &size), work_scope, false);
        }

        for (size_t i = 0; i < size; i++) {
            ParrotJSON key_json;
            PARROT_SRET_V(!ParrotJSON_from_msgpack(work_scope, reader, &key_json), work_scope, false);
            PARROT_SRET_V(key_json.type != ParrotJSONType_STRING, work_scope, false);

            ParrotJSON value_json;
            PARROT_SRET_V(!ParrotJSON_from_msgpack(work_scope, reader, &value_json), work_scope, false);

            ParrotArray_puts(out->unique.sh_object,
                             ((ParrotJSONObjectField){
                                 .key = key_json.unique.string,
                                 .value = value_json,
                             }));
        }
    } else {
        ParrotScope_delete(work_scope);
        return false;
    }

    return true;
}

static ParrotJSON id_to_json(ParrotScope *scope, ParrotJSONSerializeDuplicateMode mode, uint64_t id) {
    if (mode == ParrotJSONSerializeDuplicateMode_NET) {
        char *n = Parrot_sprintf_malloc("%" PRIu64, id);
        ParrotScope_push_free(scope, n);

        return (ParrotJSON){.type = ParrotJSONType_STRING, .unique.string = n};
    }

    return (ParrotJSON){.type = ParrotJSONType_UINT, .unique.uint = id};
}

bool ParrotJSON_serialize(
    ParrotJSON *out, const char *typename, const void *data_or_null, size_t count, ParrotJSONSerializeOptions options) {
    PARROT_FAIL_NULL(out);

    PARROT_FAIL_NULL(typename);

    PARROT_FAIL_NULL(options.scope);
    PARROT_FAIL_NULL(options.reflect);

    if (!data_or_null) {
        out->type = ParrotJSONType_NULL;
        return true;
    }

    if (!options.state_or_null) {
        ParrotJSONSerializeState state = {0};

        options.state_or_null = &state;
        bool success = ParrotJSON_serialize(out, typename, data_or_null, count, options);

        ParrotArray_free(state.arr_serialized_or_null);
        return success;
    }

    ParrotJSONSerializeState *state = options.state_or_null;

    ParrotJSON *const root = out;
    bool success = true;

    ParrotScope *scope = ParrotScope_new(options.scope);
    ParrotScope *work_scope = ParrotScope_new(scope);

    char *typename_derefed = Parrot_strdup_malloc(typename);
    ParrotScope_push_free(work_scope, typename_derefed);

    memset(out, 0, sizeof(ParrotJSON));

    size_t typename_ptr_level;
    char *parsed_typename;

    ptrdiff_t type =
        ParrotReflect_resolve_type_or_neg_ex(options.reflect, typename, &parsed_typename, &typename_ptr_level, NULL);
    ParrotScope_push_free(work_scope, parsed_typename);

    bool custom_serializer = false;
    bool is_ParrotArray = false;

    const ParrotJSONSerializeTag *tag_or_null = options.default_tag_or_null;
    if (type >= 0) {
        ParrotReflectDescriptionTag reflect_description_tag;
        if (ParrotReflect_get_type_tag(
                options.reflect, type, PARROT_TYPE_STRING(ParrotJSONSerializeTag), &reflect_description_tag)) {
            tag_or_null = reflect_description_tag.value;
        }
    }
    options.default_tag_or_null = NULL;

    if (tag_or_null) {
        if (!options.ignore_custom_serializers) {
            if (tag_or_null->serialize_or_null) {
                custom_serializer = true;
            }
        }

        is_ParrotArray = tag_or_null->array_level_or_zero > 0;
    }

    bool force_array = false;
    for (size_t derefs = 0; typename_ptr_level > 0; derefs++) {
        const void *ptr = *(void *const *)data_or_null;
        if (!ptr) {
            out->type = is_ParrotArray ? ParrotJSONType_ARRAY : ParrotJSONType_NULL;
            goto end;
        }

        if (!custom_serializer) {
            if (is_ParrotArray && derefs == tag_or_null->array_level_or_zero - 1) {
                count = ParrotArray_sizex(ptr);
                force_array = true;

                data_or_null = ptr;
                typename_ptr_level--;
                *strrchr(typename_derefed, '*') = '\0';
                break;
            }

            if (typename_ptr_level == 1) {
                if (strcmp(parsed_typename, PARROT_TYPE_STRING(char)) == 0) {
                    char *str = Parrot_strdup_malloc(*(const char **)data_or_null);
                    ParrotScope_push_free(scope, str);

                    out->type = ParrotJSONType_STRING;
                    out->unique.string = str;

                    goto end;
                }
            }
        }

        data_or_null = ptr;

        typename_ptr_level--;
        *strrchr(typename_derefed, '*') = '\0';
    }

    if (force_array || count != 1) {
        size_t element_size;
        if (typename_ptr_level == 0) {
            if (type < 0) {
                success = false;
                goto end;
            }

            element_size = ParrotReflect_get_type_size(options.reflect, type);
        } else {
            element_size = sizeof(void *);
        }

        out = ParrotJSON_new_wrapped(out);
        ParrotScope_push_free(scope, out);
        out->type = ParrotJSONType_ARRAY;

        ParrotScope_push_arrfree(scope, out->unique.arr_array);

        for (size_t i = 0; i < count; i++) {
            ParrotJSON json;
            if (!ParrotJSON_serialize(
                    &json, typename_derefed, (const uint8_t *)data_or_null + i * element_size, 1, options)) {
                success = false;
                goto end;
            }

            ParrotArray_push(out->unique.arr_array, json);
        }

        goto end;
    }

    if (custom_serializer) {
        success = tag_or_null->serialize_or_null(tag_or_null->ctx, out, data_or_null, options);
        goto end;
    }

#define X(p_type, p_signed)                                                                                             \
    do {                                                                                                                \
        if (strcmp(parsed_typename, #p_type) == 0) {                                                                    \
            if (p_signed) {                                                                                             \
                out->type = ParrotJSONType_INT;                                                                         \
                out->unique.int_ = *(const p_type *)data_or_null;                                                       \
            } else {                                                                                                    \
                out->type = ParrotJSONType_UINT;                                                                        \
                out->unique.uint = *(const p_type *)data_or_null;                                                       \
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
#undef X

    if (strcmp(parsed_typename, PARROT_TYPE_STRING(bool)) == 0 ||
        strcmp(parsed_typename, PARROT_TYPE_STRING(_Bool)) == 0) {
        out->type = ParrotJSONType_BOOL;
        out->unique.bool_ = *(const bool *)data_or_null != 0;
        goto end;
    }

    if (strcmp(parsed_typename, PARROT_TYPE_STRING(float)) == 0) {
        out->type = ParrotJSONType_DOUBLE;
        out->unique.double_ = *(const float *)data_or_null;
        goto end;
    }

    if (strcmp(parsed_typename, PARROT_TYPE_STRING(double)) == 0) {
        out->type = ParrotJSONType_DOUBLE;
        out->unique.double_ = *(const double *)data_or_null;
        goto end;
    }

    if (strcmp(parsed_typename, PARROT_TYPE_STRING(ParrotJSON)) == 0) {
        ParrotJSON cloned = ParrotJSON_clone(data_or_null, scope);
        memcpy(out, &cloned, sizeof(ParrotJSON));
        goto end;
    }

    if (type < 0) {
        success = false;
        goto end;
    }

    out = ParrotJSON_new_wrapped(out);
    ParrotScope_push_free(scope, out);
    out->type = ParrotJSONType_OBJECT;

    ParrotScope_push_arrfree(scope, out->unique.sh_object);

    if (options.serialize_types) {
        char *json_typename = Parrot_strdup_malloc(parsed_typename);
        ParrotScope_push_free(scope, json_typename);

        ParrotArray_push(out->unique.sh_object,
                         ((ParrotJSONObjectField){
                             .key = "$type",
                             .value =
                                 (ParrotJSON){
                                     .type = ParrotJSONType_STRING,
                                     .unique.string = json_typename,
                                 },
                         }));
    }

    if (options.duplicate_mode) {
        uint64_t id = ParrotArray_size(state->arr_serialized_or_null);

        for (size_t i = 0; i < ParrotArray_size(state->arr_serialized_or_null); i++) {
            if (state->arr_serialized_or_null[i].data != data_or_null) {
                continue;
            }

            ParrotArray_push(out->unique.sh_object,
                             ((ParrotJSONObjectField){
                                 .key = "$ref",
                                 .value = id_to_json(scope, options.duplicate_mode, state->arr_serialized_or_null[i].id),
                             }));

            goto end;
        }

        ParrotArray_push(out->unique.sh_object,
                         ((ParrotJSONObjectField){
                             .key = "$id",
                             .value = id_to_json(scope, options.duplicate_mode, id),
                         }));

        ParrotArray_push(state->arr_serialized_or_null,
                         ((ParrotJSONSerializeDuplicate){
                             .data = data_or_null,
                             .id = id,
                         }));
    }

    for (size_t i = 0; i < ParrotReflect_get_type_field_count(options.reflect, type); i++) {
        char *field_name = ParrotReflect_get_type_field_basename_malloc(options.reflect, type, i);
        ParrotScope_push_free(scope, field_name);

        char *field_typename = ParrotReflect_get_type_field_typename_malloc(options.reflect, type, i);
        ParrotScope_push_free(work_scope, field_typename);

        size_t field_count = ParrotReflect_get_type_field_array_size_or_zero(options.reflect, type, i);
        if (field_count < 1) {
            field_count = 1;
        }

        size_t offset = ParrotReflect_get_type_field_offset(options.reflect, type, i);

        ParrotJSONSerializeOptions field_options = options;

        ParrotReflectDescriptionTag field_reflect_tag;
        ParrotJSONSerializeTag *field_tag = ParrotScope_alloc(work_scope, ParrotJSONSerializeTag);
        if (ParrotReflect_get_type_field_tag(
                options.reflect, type, i, PARROT_TYPE_STRING(ParrotJSONSerializeTag), &field_reflect_tag)) {
            memcpy(field_tag, field_reflect_tag.value, sizeof(ParrotJSONSerializeTag));
        }

        if (field_tag->array_level_or_zero == 0 && strncmp(field_name, "arr_", strlen("arr_")) == 0) {
            field_tag->array_level_or_zero = 1;
        }
        field_options.default_tag_or_null = field_tag;

        ParrotJSON field_json;
        if (ParrotJSON_serialize(
                &field_json, field_typename, (const uint8_t *)data_or_null + offset, field_count, field_options)) {
            ParrotArray_push(out->unique.sh_object,
                             ((ParrotJSONObjectField){
                                 .key = field_name,
                                 .value = field_json,
                             }));
        }

        if (field_count > 1) {
            i += field_count - 1;
        }
    }

end:
    ParrotScope_delete(work_scope);
    if (!success) {
        ParrotScope_delete(scope);
        memset(root, 0, sizeof(ParrotJSON));
    }
    return success;
}
