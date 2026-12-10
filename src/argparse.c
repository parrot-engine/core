#include "parrot/core/argparse.h"
#include "parrot/core/array.h"
#include "parrot/core/scope.h"
#include "parrot/core/string_builder.h"
#include "parrot/core/util.h"
#include <ctype.h>
#include <stdbool.h>

static void parse_option(ParrotArgContext *ctx, const ParrotArg *option, const char **p_arg) {
    ctx->pre_arg = ctx->arg;

#define arg_ptr (*p_arg)
    switch (option->type) {
    case ParrotArgType_FLAG:
    case ParrotArgType_NFLAG: {
        if (option->value_or_null) {
            *(bool *)option->value_or_null = option->type == ParrotArgType_FLAG;
        }
    } break;
    case ParrotArgType_COUNT: {
        if (option->value_or_null) {
            *(int *)option->value_or_null += 1;
        }
    } break;
    case ParrotArgType_INTEGER: {
        *(int *)option->value_or_null = 0;

        while (*arg_ptr) {
            if (!isdigit(*arg_ptr)) {
                ctx->error_or_null = Parrot_sprintf_malloc("Expected digit, got '%c'", *arg_ptr);
                ParrotScope_push_free(ctx->scope, ctx->error_or_null);
                break;
            }

            *(int *)option->value_or_null *= 10;
            *(int *)option->value_or_null += *arg_ptr++ - '0';
        }

        arg_ptr = *(++ctx->arg);
    } break;
    case ParrotArgType_STRING:
    case ParrotArgType_MULTI_STRING: {
        if (!arg_ptr) {
            ctx->error_or_null = "Expected argument";
            break;
        }

        char *string = calloc(strlen(arg_ptr) + 1, sizeof(char));
        ParrotScope_push_free(ctx->scope, string);

        if (option->value_or_null) {
            if (option->type == ParrotArgType_MULTI_STRING) {
                ParrotArray_push(*(const char ***)option->value_or_null, string);
            } else {
                *(const char **)option->value_or_null = string;
            }
        }

        while (*arg_ptr) {
            *string++ = *arg_ptr++;
        }

        arg_ptr = *(++ctx->arg);
    } break;

    case ParrotArgType_END:
    case ParrotArgType_GROUP:
    case ParrotArgType_USAGE:
        break;
    }
#undef arg_ptr

    if (option->callback) {
        option->callback(option, ctx);
    }
}

static void parse_short_arg(ParrotArgContext *ctx, const ParrotArg *options, const char *arg) {
    while (arg && *arg) {
        const ParrotArg *option;
        for (option = options; option->type != ParrotArgType_END; option++) {
            if (!option->short_name_or_zero) {
                continue;
            }

            if (*arg == option->short_name_or_zero) {
                break;
            }
        }

        if (option->type == ParrotArgType_END) {
            ctx->error_or_null = Parrot_sprintf_malloc("Unknown short argument '%c'", *arg);
            ParrotScope_push_free(ctx->scope, ctx->error_or_null);
            break;
        }

        arg++;
        const char *old_arg = arg;

        if (!(*arg)) {
            arg = *(++ctx->arg);
        }

        parse_option(ctx, option, &arg);

        if (ctx->error_or_null) {
            break;
        }

        if (arg >= old_arg + strlen(old_arg)) {
            arg = NULL;
        }
    }
}

static void parse_long_arg(ParrotArgContext *ctx, const ParrotArg *options, const char *arg) {
    const ParrotArg *option;
    for (option = options; option->type != ParrotArgType_END; option++) {
        if (!option->long_name_or_null) {
            continue;
        }

        if (strcmp(option->long_name_or_null, arg) == 0) {
            break;
        }
    }

    if (option->type == ParrotArgType_END) {
        ctx->error_or_null = Parrot_sprintf_malloc("Unknown argument '%s'", arg);
        ParrotScope_push_free(ctx->scope, ctx->error_or_null);

        arg = NULL;
        return;
    }

    arg = *(++ctx->arg);
    parse_option(ctx, option, &arg);

    if (option->callback) {
        option->callback(option, ctx);
    }
}

void Parrot_parse_args(ParrotArgContext *ctx, const ParrotArg *options) {
    PARROT_FAIL_NULL(ctx);
    PARROT_FAIL_NULL(options);

    PARROT_FAIL_NULL(ctx->arg);
    PARROT_FAIL_NULL(ctx->scope);

    const ParrotArg *positional = options;
    for (; positional->type != ParrotArgType_END; positional++) {
        if (positional->type < ParrotArgType_FLAG) {
            continue;
        }

        if (!positional->short_name_or_zero && !positional->long_name_or_null) {
            break;
        }
    }

    const char *end_argument = "--";
    const char *long_prefix = "--";
    const char *short_prefix = "-";

    ctx->error_or_null = NULL;
    while (!ctx->error_or_null && *ctx->arg) {
        const char *original_arg = *ctx->arg;
        const char *arg = original_arg;

        if (!ctx->ignore_flags) {
            if (strcmp(arg, end_argument) == 0) {
                ctx->ignore_flags = true;
                ctx->arg++;
                continue;
            } else if (strncmp(arg, long_prefix, strlen(long_prefix)) == 0) {
                arg += strlen(long_prefix);
                parse_long_arg(ctx, options, arg);
                continue;
            } else if (strncmp(arg, short_prefix, strlen(short_prefix)) == 0) {
                arg += strlen(short_prefix);
                parse_short_arg(ctx, options, arg);
                continue;
            }
        }

        if (positional->type == ParrotArgType_END) {
            ctx->error_or_null = Parrot_sprintf_malloc("Expected argument but got '%s'", arg);
            ParrotScope_push_free(ctx->scope, ctx->error_or_null);
            break;
        }

        parse_option(ctx, positional, ctx->arg);

        if (positional->type != ParrotArgType_MULTI_STRING) {
            positional++;
        }

        while (positional->type != ParrotArgType_END) {
            if (positional->type < ParrotArgType_FLAG) {
                continue;
            }

            if (!positional->short_name_or_zero && !positional->long_name_or_null) {
                break;
            }
        }
    }
}

void Parrot_parse_args_help(ParrotStringBuilder *builder, const ParrotArg *options) {
    PARROT_FAIL_NULL(builder);
    PARROT_FAIL_NULL(options);

    bool needs_space = false;

    for (const ParrotArg *option = options; option->type != ParrotArgType_END; option++) {
        if (option->type != ParrotArgType_USAGE) {
            continue;
        }

        needs_space = true;
        ParrotStringBuilder_printf(builder, "Usage: %s\n", option->help);
    }

    size_t help_column = 32;

    const char *group;

    bool has_positional = false;
    group = NULL;
    for (const ParrotArg *option = options; option->type != ParrotArgType_END; option++) {
        ParrotStringBuilder *line_builder = ParrotStringBuilder_new();

        if (option->type < ParrotArgType_FLAG) {
            if (option->type == ParrotArgType_GROUP) {
                group = option->help;
                if (group) {
                    ParrotStringBuilder_printf(line_builder, "  %s:", group);
                }
            }
            goto positional_end_line;
        }

        if (option->long_name_or_null || option->short_name_or_zero) {
            goto positional_end_line;
        }

        if (group) {
            ParrotStringBuilder_printf(line_builder, "  ");
        }
        ParrotStringBuilder_printf(line_builder, "  ");

        switch (option->type) {
        case ParrotArgType_STRING:
        case ParrotArgType_MULTI_STRING:
            PARROT_FAIL_NULL(option->help_param);
            ParrotStringBuilder_append(line_builder, option->help_param);
            break;
        case ParrotArgType_INTEGER:
            PARROT_FAIL_NULL(option->help_param);
            ParrotStringBuilder_append(line_builder, option->help_param);
            break;
        default:
            break;
        }
        if (option->type == ParrotArgType_MULTI_STRING) {
            ParrotStringBuilder_printf(line_builder, "s...");
        }

        do {
            ParrotStringBuilder_append(line_builder, " ");
        } while (ParrotStringBuilder_len(line_builder) < help_column);

        ParrotStringBuilder_printf(line_builder, "%s", option->help);

        if (!has_positional) {
            if (needs_space) {
                ParrotStringBuilder_printf(builder, "\n");
            }
            ParrotStringBuilder_printf(builder, "Positional:\n");
        }
        needs_space = true;

    positional_end_line:
        if (ParrotStringBuilder_len(line_builder) > 0) {
            char *line = ParrotStringBuilder_build_malloc(line_builder);
            ParrotStringBuilder_printf(builder, "%s\n", line);
            free(line);
        }

        ParrotStringBuilder_delete(line_builder);
    }

    bool has_options = false;
    group = NULL;
    for (const ParrotArg *option = options; option->type != ParrotArgType_END; option++) {
        ParrotStringBuilder *line_builder = ParrotStringBuilder_new();

        if (option->type < ParrotArgType_FLAG) {
            if (option->type == ParrotArgType_GROUP) {
                group = option->help;
                if (group) {
                    ParrotStringBuilder_printf(line_builder, "  %s:", group);
                }
            }
            goto options_end_line;
        }

        if (!option->long_name_or_null && !option->short_name_or_zero) {
            goto options_end_line;
        }

        if (group) {
            ParrotStringBuilder_printf(line_builder, "  ");
        }
        ParrotStringBuilder_printf(line_builder, "  ");

        if (option->long_name_or_null) {
            ParrotStringBuilder_printf(line_builder, "--%s", option->long_name_or_null);
        }
        if (option->short_name_or_zero) {
            if (option->long_name_or_null) {
                ParrotStringBuilder_printf(line_builder, ", ");
            }
            ParrotStringBuilder_printf(line_builder, "-%c", option->short_name_or_zero);
        }

        switch (option->type) {
        case ParrotArgType_COUNT:
        case ParrotArgType_MULTI_STRING:
            ParrotStringBuilder_printf(line_builder, "...");
            if (option->type != ParrotArgType_MULTI_STRING) {
                break;
            }
            /* fallthrough */
        case ParrotArgType_STRING:
            PARROT_FAIL_NULL(option->help_param);
            ParrotStringBuilder_printf(line_builder, " %s", option->help_param);
            break;
        case ParrotArgType_INTEGER:
            PARROT_FAIL_NULL(option->help_param);
            ParrotStringBuilder_printf(line_builder, " %s", option->help_param);
            break;
        default:
            break;
        }

        do {
            ParrotStringBuilder_append(line_builder, " ");
        } while (ParrotStringBuilder_len(line_builder) < help_column);

        ParrotStringBuilder_printf(line_builder, "%s", option->help);

        if (!has_options) {
            if (needs_space) {
                ParrotStringBuilder_printf(builder, "\n");
            }
            ParrotStringBuilder_printf(builder, "Options:\n");
            has_options = true;
        }
        needs_space = true;

    options_end_line:
        if (ParrotStringBuilder_len(line_builder) > 0) {
            char *line = ParrotStringBuilder_build_malloc(line_builder);
            ParrotStringBuilder_printf(builder, "%s\n", line);
            free(line);
        }

        ParrotStringBuilder_delete(line_builder);
    }
}
