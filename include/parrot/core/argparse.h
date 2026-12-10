#ifndef PARROT_CORE_INCLUDE_PARROT_CORE_ARGPARSE_H_
#define PARROT_CORE_INCLUDE_PARROT_CORE_ARGPARSE_H_

#include "parrot/core/scope.h"
#include "parrot/core/string_builder.h"
#include "parrot/core/util.h"
#include <stdbool.h>

typedef struct ParrotArgContext ParrotArgContext;

typedef enum {
    ParrotArgType_END = 0,

    ParrotArgType_USAGE,
    ParrotArgType_GROUP,

    ParrotArgType_FLAG = 0x100,
    ParrotArgType_NFLAG,
    ParrotArgType_COUNT,
    ParrotArgType_INTEGER,
    ParrotArgType_STRING,
    ParrotArgType_MULTI_STRING,
} ParrotArgType;

typedef enum {
    ParrotArgFlags_NONE = 0,
} ParrotArgFlags;

/// Will make positional if long and short is zero
typedef struct ParrotArg {
    ParrotArgType type;
    ParrotArgFlags flags;

    char short_name_or_zero;
    const char *long_name_or_null;

    void *value_or_null;

    const char *help;
    /// Optional if no parameter
    const char *help_param;

    void (*callback)(const struct ParrotArg *arg, ParrotArgContext *ctx);
    void *callback_ctx;
} ParrotArg;

struct ParrotArgContext {
    const char **arg;
    ParrotScope *scope;

    /// Argument pointing to what was parsed
    const char **pre_arg;

    bool ignore_flags;

    char *error_or_null;
};

#define PARROT_ARG_END() {ParrotArgType_END, 0, '\0', NULL, NULL, NULL, NULL, NULL, NULL}

#define PARROT_ARG_USAGE(usage) {ParrotArgType_USAGE, 0, '\0', NULL, NULL, usage, NULL, NULL, NULL}
#define PARROT_ARG_GROUP(name) {ParrotArgType_GROUP, 0, '\0', NULL, NULL, name, NULL, NULL, NULL}

#define PARROT_ARG_FLAG(...) {ParrotArgType_FLAG, __VA_ARGS__}
#define PARROT_ARG_NFLAG(...) {ParrotArgType_NFLAG, __VA_ARGS__}
#define PARROT_ARG_COUNT(...) {ParrotArgType_COUNT, __VA_ARGS__}
#define PARROT_ARG_INTEGER(...) {ParrotArgType_INTEGER, __VA_ARGS__}
#define PARROT_ARG_STRING(...) {ParrotArgType_STRING, __VA_ARGS__}
#define PARROT_ARG_MULTI_STRING(...) {ParrotArgType_MULTI_STRING, __VA_ARGS__}

PARROT_API void Parrot_parse_args(ParrotArgContext *ctx, const ParrotArg *options);
PARROT_API void Parrot_parse_args_help(ParrotStringBuilder *builder, const ParrotArg *options);

#endif // PARROT_CORE_INCLUDE_PARROT_CORE_ARGPARSE_H_
