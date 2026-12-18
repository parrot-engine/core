#include "parrot/core/string_builder.h"
#include "parrot/core/array.h"
#include "parrot/core/scope.h"
#include "parrot/core/util.h"
#include <stdio.h>

struct ParrotStringBuilder {
    ParrotScope *scope;

    char *arr_str;
};

ParrotStringBuilder *ParrotStringBuilder_new(void) {
    ParrotStringBuilder *self = PARROT_ALLOC(ParrotStringBuilder);

    self->scope = ParrotScope_new(NULL);
    ParrotScope_push_free(self->scope, self);

    ParrotScope_push_arrfree(self->scope, self->arr_str);

    return self;
}

void ParrotStringBuilder_delete(ParrotStringBuilder *self) {
    PARROT_FAIL_NULL(self);

    ParrotScope_delete(self->scope);
}

void ParrotStringBuilder_vdelete(void *self) {
    ParrotStringBuilder_delete(self);
}

size_t ParrotStringBuilder_len(ParrotStringBuilder *self) {
    PARROT_FAIL_NULL(self);

    return ParrotArray_size(self->arr_str);
}

char *ParrotStringBuilder_build_malloc(ParrotStringBuilder *self) {
    PARROT_FAIL_NULL(self);

    char *ret = calloc(ParrotArray_size(self->arr_str) + 1, sizeof(char));
    if (self->arr_str) {
        memcpy(ret, self->arr_str, sizeof(char) * ParrotArray_size(self->arr_str));
    }

    return ret;
}

void ParrotStringBuilder_append(ParrotStringBuilder *self, const char *other) {
    PARROT_FAIL_NULL(self);
    PARROT_FAIL_NULL(other);

    size_t size = strlen(other);

    ParrotArray_alloc(self->arr_str, size);
    memcpy(&self->arr_str[ParrotArray_size(self->arr_str) - size], other, sizeof(char) * size);
}

void ParrotStringBuilder_printf(ParrotStringBuilder *self, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    ParrotStringBuilder_vprintf(self, fmt, ap);
    va_end(ap);
}

void ParrotStringBuilder_vprintf(ParrotStringBuilder *self, const char *fmt, va_list ap) {
    PARROT_FAIL_NULL(self);

    char test;
    va_list test_ap;
    va_copy(test_ap, ap);
    int size = vsnprintf(&test, 1, fmt, test_ap);

    size_t index = ParrotArray_size(self->arr_str);
    ParrotArray_alloc(self->arr_str, size + 1);

    vsprintf(&self->arr_str[index], fmt, ap);
    ParrotArray_del(self->arr_str, ParrotArray_size(self->arr_str) - 1);
}

void ParrotStringBuilder_escape(ParrotStringBuilder *self, const char *str, size_t len, bool single) {
    PARROT_FAIL_NULL(self);
    PARROT_FAIL_NULL(str);

    const char *allowed_chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ012"
                                "3456789!#%&()*+,-./:;<=>?[]^_{|}~$ ";

    for (size_t i = 0; i < len; i++) {
        unsigned char c = str[i];
        switch (*str) {
        case '\n':
            ParrotStringBuilder_append(self, "\\n");
            break;
        case '\r':
            ParrotStringBuilder_append(self, "\\r");
            break;
        case '\t':
            ParrotStringBuilder_append(self, "\\t");
            break;
        case '\\':
            ParrotStringBuilder_append(self, "\\\\");
            break;
        case '"':
            ParrotStringBuilder_append(self, !single ? "\\\"" : "\"");
            break;
        case '\'':
            ParrotStringBuilder_append(self, single ? "\\'" : "'");
            break;
        default: {
            for (size_t i = 0; allowed_chars[i]; i++) {
                if (allowed_chars[i] == c) {
                    ParrotStringBuilder_printf(self, "%c", c);
                    goto next_char;
                }
            }

            ParrotStringBuilder_printf(self, "\\x%02X", c);
        } break;
        }
    next_char: {}
    }
}
