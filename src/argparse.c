#include "parrot/core/argparse.h"
#include "parrot/core/array.h"
#include "parrot/core/scope.h"
#include "parrot/core/util.h"
#include <stdbool.h>

ParrotArgParseResult *Parrot_parse_args(ParrotScope *scope,
                                        ParrotArgParseFlags flags,
                                        const ParrotArgParseOption *options,
                                        const char *argv[]) {
    PARROT_FAIL_NULL(scope);
    PARROT_FAIL_NULL(options);
    PARROT_FAIL_NULL(argv);

    ParrotArgParseResult *result = PARROT_ALLOC(ParrotArgParseResult);
    ParrotScope_push_free(scope, result);

    ParrotScope_push_arrfree(scope, result->arr_other_args);

    bool ended = false;

    const char *end_argument = "--";
    const char *long_prefix = "--";
    const char *short_prefix = "-";

    while (*argv) {
        const char *original_arg = *argv;
        const char *arg = original_arg;

        if (!ended && strcmp(arg, end_argument) == 0) {
            ended = true;
            argv++;
            continue;
        }

        if (!ended && strncmp(arg, long_prefix, strlen(long_prefix)) == 0) {
            arg += strlen(long_prefix);
        } else if (!ended && strncmp(arg, short_prefix, strlen(short_prefix)) == 0 && strcmp(arg, "-") != 0) {
            arg += strlen(short_prefix);
        } else {
            if (!ended) {
                for (const ParrotArgParseOption *option = options; option->type != ParrotArgParseOptionType_END;
                     option++) {
                    if (option->type != ParrotArgParseOptionType_SUBCOMMAND) {
                        continue;
                    }

                    if (strcmp(arg, option->unique.subcommand.subcommand) != 0) {
                        continue;
                    }

                    ParrotArgParseResult *sub_result = Parrot_parse_args(
                        scope, option->unique.subcommand.flags, option->unique.subcommand.options, ++argv);

                    if (sub_result->error_or_null) {
                        result->error_or_null = sub_result->error_or_null;
                    }

                    if (option->unique.subcommand.callback_or_null) {
                        option->unique.subcommand.callback_or_null(option->unique.subcommand.ctx, sub_result);
                    }

                    return result;
                }
            }

            if (flags & ParrotArgParseFlags_ALLOW_OTHER) {
                ParrotArray_push(result->arr_other_args, arg);
                argv++;
                continue;
            } else {
                result->error_or_null = Parrot_sprintf_malloc("Unknown argument '%s'", original_arg);
                goto end;
            }
        }

        ParrotArgParseContext ctx = {0};

        ctx.arg = argv;

        const ParrotArgParseOption *option;
        for (option = options; option->type != ParrotArgParseOptionType_END; option++) {
            if (option->type != ParrotArgParseOptionType_OPTION) {
                continue;
            }

            for (size_t i = 0; option->unique.option.names[i]; i++) {
                const char *name = option->unique.option.names[i];
                ctx.match_name = name;

                if (strlen(name) <= 1 && strlen(arg) <= 1) {
                    if (strncmp(arg, name, strlen(name)) == 0) {
                        goto find_option_finish;
                    }
                } else {
                    if (strcmp(arg, name) == 0) {
                        goto find_option_finish;
                    }
                }
            }
        }

        result->error_or_null = Parrot_sprintf_malloc("Unknown argument '%s'", original_arg);
        goto end;

    find_option_finish: {}
        ctx.ctx = option->unique.option.ctx;
        ctx.match = option;

        option->unique.option.func(&ctx);

        if (ctx.error_malloc_or_null) {
            result->error_or_null = ctx.error_malloc_or_null;
            goto end;
        }

        argv = ctx.arg;
    }

end:
    if (result->error_or_null) {
        ParrotScope_push_free(scope, result->error_or_null);
    }
    return result;
}

void ParrotArgParseOption_string(ParrotArgParseContext *ctx) {
    const char *name = NULL;
    if (strlen(ctx->match_name) <= 1 && strlen(ctx->match_name) < strlen(*ctx->arg) - 1) {
        name = *ctx->arg++;
        name++; // "-"
        name++;
    } else {
        ctx->arg++;
        name = *ctx->arg++;
    }

    if (ctx->match->unique.option.flags & ParrotArgParseOptionFlags_MULTI) {
        ParrotArray_push(*(const char ***)ctx->ctx, name);
    } else {
        *(const char **)ctx->ctx = name;
    }
}

void ParrotArgParseOption_flag(ParrotArgParseContext *ctx) {
    ctx->arg++;
    *(bool *)ctx->ctx = true;
}

void ParrotArgParseOption_clear_flag(ParrotArgParseContext *ctx) {
    ctx->arg++;
    *(bool *)ctx->ctx = false;
}
