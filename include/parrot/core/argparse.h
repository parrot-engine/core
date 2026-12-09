#ifndef PARROT_CORE_INCLUDE_PARROT_CORE_ARGPARSE_H_
#define PARROT_CORE_INCLUDE_PARROT_CORE_ARGPARSE_H_

#include "parrot/core/scope.h"
#include "parrot/core/util.h"

typedef enum {
    ParrotArgParseOptionType_END = 0,

    ParrotArgParseOptionType_OPTION,
} ParrotArgParseOptionType;

typedef struct {
    char *error_or_null;

    const char **arr_other_args;
} ParrotArgParseResult;

typedef enum {
    ParrotArgParseOptionFlags_NONE = 0,

    ParrotArgParseOptionFlags_REQUIRED = 1 << 0,
    ParrotArgParseOptionFlags_MULTI = 1 << 1,
} ParrotArgParseOptionFlags;

typedef struct ParrotArgParseContext ParrotArgParseContext;

typedef struct {
    ParrotArgParseOptionType type;
    union {
        const char *subcommand;
        struct {
            ParrotArgParseOptionFlags flags;
            /// NULL-terminated, single character is considered short
            const char **names;

            void (*func)(ParrotArgParseContext *ctx);
            void *ctx;
        } option;
    } unique;
} ParrotArgParseOption;

struct ParrotArgParseContext {
    ParrotScope *scope;
    void *ctx;

    char *error_malloc_or_null;

    const char **arg;

    const char *match_name;
    const ParrotArgParseOption *match;
};

typedef enum {
    ParrotArgParseFlags_NONE = 0,

    ParrotArgParseFlags_ALLOW_OTHER = 1 << 0,
} ParrotArgParseFlags;

#define PARROT_ARGPARSE_END()                                                                                           \
    {                                                                                                                   \
        .type = ParrotArgParseOptionType_END,                                                                           \
    }

#define PARROT_ARGPARSE_OPTION(p_flags, p_func, p_ctx, ...)                                                             \
    {                                                                                                                   \
        .type = ParrotArgParseOptionType_OPTION,                                                                        \
        .unique =                                                                                                       \
            {                                                                                                           \
                .option =                                                                                               \
                    {                                                                                                   \
                        .flags = p_flags,                                                                               \
                        .names = (const char *[]){__VA_ARGS__, NULL},                                                   \
                                                                                                                        \
                        .func = p_func,                                                                                 \
                        .ctx = p_ctx,                                                                                   \
                    },                                                                                                  \
            },                                                                                                          \
    }

#define PARROT_ARGPARSE_STRING(flags, string, ...)                                                                      \
    PARROT_ARGPARSE_OPTION(flags, ParrotArgParseOption_string, string, __VA_ARGS__)
#define PARROT_ARGPARSE_FLAG(flags, flag, ...)                                                                          \
    PARROT_ARGPARSE_OPTION(flags, ParrotArgParseOption_flag, flag, __VA_ARGS__)
#define PARROT_ARGPARSE_CLEAR_FLAG(flags, flag, ...)                                                                    \
    PARROT_ARGPARSE_OPTION(flags, ParrotArgParseOption_clear_flag, flag, __VA_ARGS__)

PARROT_API void ParrotArgParseOption_string(ParrotArgParseContext *ctx);
PARROT_API void ParrotArgParseOption_flag(ParrotArgParseContext *ctx);
PARROT_API void ParrotArgParseOption_clear_flag(ParrotArgParseContext *ctx);

PARROT_API ParrotArgParseResult *Parrot_parse_args(ParrotScope *scope,
                                                   ParrotArgParseFlags flags,
                                                   const ParrotArgParseOption *options,
                                                   const char *argv[]);

#endif // PARROT_CORE_INCLUDE_PARROT_CORE_ARGPARSE_H_
