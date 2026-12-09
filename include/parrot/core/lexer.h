#ifndef PARROT_CORE_INCLUDE_PARROT_CORE_LEXER_H_
#define PARROT_CORE_INCLUDE_PARROT_CORE_LEXER_H_

#include "parrot/core/regex.h"
#include "parrot/core/util.h"
#include <stdbool.h>
#include <stddef.h>

typedef enum {
    ParrotLexerRuleType_END = 0,

    ParrotLexerRuleType_REGEX_OBJECT,
    ParrotLexerRuleType_REGEX,
    ParrotLexerRuleType_FUNC,
} ParrotLexerRuleType;

typedef struct {
    ParrotLexerRuleType type;

    /// <0 = do not push anything
    int token;
    /// Higher = more priority
    uint64_t priority;

    union {
        const char *regex;
        ParrotRegex *regex_object;

        struct {
            size_t (*match_count_or_zero)(void *ctx, const char *str);
            void *ctx;
        } func;
    } data;
} ParrotLexerRule;

#define PARROT_LEXER_RULE_END(p_other_token)                                                                            \
    {                                                                                                                   \
        .type = ParrotLexerRuleType_END,                                                                                \
        .token = p_other_token,                                                                                         \
    }

#define PARROT_LEXER_RULE_REGEX_TOKEN(p_priority, p_token, p_regex)                                                     \
    {                                                                                                                   \
        .type = ParrotLexerRuleType_REGEX,                                                                              \
        .token = p_token,                                                                                               \
        .priority = p_priority,                                                                                         \
        .data =                                                                                                         \
            {                                                                                                           \
                .regex = p_regex,                                                                                       \
            },                                                                                                          \
    }

#define PARROT_LEXER_RULE_REGEX_OBJECT_TOKEN(p_priority, p_token, p_regex)                                              \
    {                                                                                                                   \
        .type = ParrotLexerRuleType_REGEX_OBJECT,                                                                       \
        .token = p_token,                                                                                               \
        .priority = p_priority,                                                                                         \
        .data =                                                                                                         \
            {                                                                                                           \
                .regex_object = p_regex,                                                                                \
            },                                                                                                          \
    }

#define PARROT_LEXER_RULE_FUNC_TOKEN(p_priority, p_token, p_match_count_or_zero, p_ctx)                                 \
    {                                                                                                                   \
        .type = ParrotLexerRuleType_FUNC,                                                                               \
        .token = p_token,                                                                                               \
        .priority = p_priority,                                                                                         \
        .data =                                                                                                         \
            {                                                                                                           \
                .func =                                                                                                 \
                    {                                                                                                   \
                        .match_count_or_zero = p_match_count_or_zero,                                                   \
                        .ctx = p_ctx,                                                                                   \
                    },                                                                                                  \
            },                                                                                                          \
    }

typedef struct ParrotLexer ParrotLexer;

typedef struct {
    int token;

    const char *position;
    size_t size;

    int line;
    int column;

    void *user;
} ParrotLexerToken;

PARROT_API ParrotLexer *ParrotLexer_new(int eof_token);
PARROT_API void ParrotLexer_delete(ParrotLexer *self);
PARROT_API void ParrotLexer_vdelete(void *self);

#define ParrotLexer_lex(self, ruleset, str) ParrotLexer_lex_ex(self, ruleset, str, 1, 1, 0)
PARROT_API void ParrotLexer_lex_ex(ParrotLexer *self,
                                   /* First rule wins */ const ParrotLexerRule *ruleset,
                                   const char *str,
                                   int line,
                                   int column,
                                   int base_column);

PARROT_API void ParrotLexer_push(ParrotLexer *self, ParrotLexerToken token);
PARROT_API void ParrotLexer_insert(ParrotLexer *self, size_t position, ParrotLexerToken token);
PARROT_API void ParrotLexer_remove(ParrotLexer *self, size_t position);

PARROT_API size_t ParrotLexer_get_position(ParrotLexer *self);
PARROT_API void ParrotLexer_set_position(ParrotLexer *self, size_t position);

PARROT_API ParrotLexerToken ParrotLexer_pop_or_eof(ParrotLexer *self);
PARROT_API ParrotLexerToken ParrotLexer_peek_or_eof(ParrotLexer *self, size_t ahead_n);

#endif // PARROT_CORE_INCLUDE_PARROT_CORE_LEXER_H_
