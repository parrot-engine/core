#include <stdarg.h>
#include <stdio.h>

#include "parrot/core/string_builder.h"
#include "parrot/core/util.h"

static void Parrot_crash_handler_impl(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);

    abort();
}

char *Parrot_escape_string_malloc(const char *str, size_t len, bool single) {
    PARROT_FAIL_NULL(str);

    ParrotStringBuilder *builder = ParrotStringBuilder_new();

    const char *allowed_chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ012"
                                "3456789!#%&()*+,-./:;<=>?[]^_{|}~ ";

    for (size_t i = 0; i < len; i++) {
        unsigned char c = str[i];
        switch (*str) {
        case '\n':
            ParrotStringBuilder_append(builder, "\\n");
            break;
        case '\r':
            ParrotStringBuilder_append(builder, "\\r");
            break;
        case '\t':
            ParrotStringBuilder_append(builder, "\\t");
            break;
        case '\\':
        case '"':
            ParrotStringBuilder_append(builder, !single ? "\\\"" : "\"");
            break;
        case '\'':
            ParrotStringBuilder_append(builder, single ? "\\'" : "'");
            break;
        default: {
            for (size_t i = 0; allowed_chars[i]; i++) {
                if (allowed_chars[i] == c) {
                    ParrotStringBuilder_printf(builder, "%c", c);
                    goto next_char;
                }
            }

            ParrotStringBuilder_printf(builder, "\\x%02X", c);
        } break;
        }
    next_char: {}
    }

    char *ret = ParrotStringBuilder_build_malloc(builder);
    ParrotStringBuilder_delete(builder);
    return ret;
}

char *Parrot_vsprintf_malloc(const char *fmt, va_list ap) {
    PARROT_FAIL_NULL(fmt);

    if (!fmt) {
        return NULL;
    }

    char test = 0;
    va_list test_ap;
    va_copy(test_ap, ap);

    char *str = calloc(vsnprintf(&test, 1, fmt, test_ap) + 1, sizeof(char));
    PARROT_RET_COND_V(!str, NULL);
    vsprintf(str, fmt, ap);

    return str;
}

char *Parrot_sprintf_malloc(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char *ret = Parrot_vsprintf_malloc(fmt, ap);
    va_end(ap);
    return ret;
}

char *Parrot_strdup_malloc(const char *str) {
    PARROT_FAIL_NULL(str);

    char *dup = calloc(strlen(str) + 1, sizeof(char));
    PARROT_RET_COND_V(!dup, NULL);

    strcpy(dup, str);
    return dup;
}

char *Parrot_strndup_malloc(const char *str, size_t len) {
    PARROT_FAIL_NULL(str);

    char *dup = calloc(len + 1, sizeof(char));
    PARROT_RET_COND_V(!dup, NULL);

    strncpy(dup, str, len);
    return dup;
}

ParrotCrashHandlerFunc Parrot_crash_handler = Parrot_crash_handler_impl;
