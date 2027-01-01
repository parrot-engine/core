#include "parrot/core/logger.h"
#include "parrot/core/array.h"
#include "parrot/core/scope.h"
#include "parrot/core/string_builder.h"
#include "parrot/core/util.h"
#include <stdarg.h>
#include <string.h>

typedef struct {
    ParrotLoggerCallback callback;
    void *ctx;
} ParrotLoggerCallbackEntry;

struct ParrotLogger {
    ParrotScope *scope;

    ParrotLoggerConfig config;
    ParrotLogLevel level;

    ParrotLoggerCallbackEntry *arr_callbacks;
};

static ParrotLogger *crash_handler_logger = NULL;
static ParrotCrashHandlerFunc crash_handler_logger_old = NULL;

ParrotLogger *ParrotLogger_new(ParrotLoggerConfig config) {
    ParrotLogger *self = PARROT_ALLOC(ParrotLogger);

    self->scope = ParrotScope_new(NULL);
    ParrotScope_push_free(self->scope, self);

    ParrotScope_push_arrfree(self->scope, self->arr_callbacks);

    self->config = config;

    return self;
}

void ParrotLogger_delete(ParrotLogger *self) {
    PARROT_FAIL_NULL(self);

    ParrotScope_delete(self->scope);
}

void ParrotLogger_vdelete(ParrotLogger *self) {
    ParrotLogger_delete(self);
}

static void crash_handler(const char *msg) {
    if (crash_handler_logger) {
        ParrotLogger_logf(crash_handler_logger, ParrotLogLevel_FATAL, "%s\n", msg);
    }

    crash_handler_logger_old(msg);
}

void ParrotLogger_hook_crash_handler(ParrotLogger *self) {
    PARROT_FAIL_NULL(self);

    crash_handler_logger = self;
    crash_handler_logger_old = Parrot_crash_handler;
    Parrot_crash_handler = crash_handler;
}

void ParrotLogger_set_log_level(ParrotLogger *self, ParrotLogLevel level) {
    PARROT_FAIL_NULL(self);

    self->level = level;
}

static void file_callback(void *filex, const ParrotLog *log, const char *formatted) {
    FILE *file = filex;
    (void)log;

    fprintf(file, "%s\n", formatted);
    fflush(file);
}

void ParrotLogger_add(ParrotLogger *self, ParrotLoggerCallback callback, void *ctx) {
    PARROT_FAIL_NULL(self);
    PARROT_FAIL_NULL(callback);

    ParrotArray_push(self->arr_callbacks,
                     ((ParrotLoggerCallbackEntry){
                         .callback = callback,
                         .ctx = ctx,
                     }));
}

void ParrotLogger_add_file(ParrotLogger *self, FILE *file) {
    PARROT_FAIL_NULL(self);
    PARROT_FAIL_NULL(file);

    ParrotLogger_add(self, file_callback, file);
}

void ParrotLogger_vlogf(ParrotLogger *self, ParrotLogLevel level, const char *fmt, va_list args) {
    char *message = Parrot_vsprintf_malloc(fmt, args);
    ParrotLog log = {
        .level = level,
        .time = time(NULL),
        .message = message,
    };

    ParrotLogger_log(self, &log);
    free(message);
}

void ParrotLogger_logf(ParrotLogger *self, ParrotLogLevel level, const char *fmt, ...) {
    PARROT_FAIL_NULL(self);
    PARROT_FAIL_NULL(fmt);

    va_list args;
    va_start(args, fmt);
    ParrotLogger_vlogf(self, level, fmt, args);
    va_end(args);
}

void ParrotLogger_log(ParrotLogger *self, const ParrotLog *log) {
    PARROT_FAIL_NULL(self);
    PARROT_FAIL_NULL(log);
    PARROT_FAIL_NULL(log->message);

    if (log->level < self->level) {
        return;
    }

    ParrotScope *scope = ParrotScope_new(NULL);

    ParrotStringBuilder *builder = ParrotStringBuilder_new();
    ParrotScope_push(scope, ParrotStringBuilder_vdelete, builder);

    if (!self->config.no_format_time) {
        int64_t secs = log->time;
        int64_t days = secs / 86400;
        int64_t remainder = secs % 86400;

        if (remainder < 0) {
            remainder += 86400;
            days--;
        }

        int hour = (int)(remainder / 3600);
        int min = (int)((remainder % 3600) / 60);
        int sec = (int)(remainder % 60);

        days += 719468;
        int64_t era = (days >= 0 ? days : days - 146096) / 146097;
        uint64_t doe = (unsigned)(days - era * 146097);
        uint64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        int64_t y = (long long)yoe + era * 400;
        uint64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
        uint64_t mp = (5 * doy + 2) / 153;
        uint64_t d = doy - (153 * mp + 2) / 5 + 1;
        uint64_t m = mp < 10 ? mp + 3 : mp - 9;

        if (m <= 2) {
            y++;
        }

        // TODO: Honor 64-bit time fully
        ParrotStringBuilder_printf(
            builder, "[%04d-%02u-%02u %02d:%02d:%02d UTC] ", (int)y, (int)m, (int)d, (int)hour, (int)min, (int)sec);
    }

    if (!self->config.no_format_level) {
        ParrotStringBuilder_printf(builder, "[%s] ", ParrotLogLevel_to_string(log->level));
    }

    bool multiline = false;
    const char *message = log->message;

    const char *message_newline = strchr(message, '\n');
    if (message_newline) {
        if (message_newline != &message[strlen(message) - 1]) {
            multiline = true;
        }
    }

    if (multiline) {
        ParrotStringBuilder_printf(builder, "...\n");
    }

    for (;;) {
        if (multiline && *message != '\n') {
            ParrotStringBuilder_printf(builder, "  ");
        }

        while (*message && *message != '\n') {
            ParrotStringBuilder_printf(builder, "%c", *message);
            message++;
        }

        if (!(*message)) {
            break;
        }

        message++;
        if (!multiline || !(*message)) {
            break;
        }

        ParrotStringBuilder_append(builder, "\n");
    }

    char *formatted = ParrotStringBuilder_build_malloc(builder);
    ParrotScope_push_free(scope, formatted);

    for (size_t i = 0; i < ParrotArray_size(self->arr_callbacks); i++) {
        self->arr_callbacks[i].callback(self->arr_callbacks[i].ctx, log, formatted);
    }

    ParrotScope_delete(scope);
}

const char *ParrotLogLevel_to_string(ParrotLogLevel level) {
    switch (level) {
    case ParrotLogLevel_TRACE:
        return "TRACE";
    case ParrotLogLevel_DEBUG:
        return "DEBUG";
    default:
    case ParrotLogLevel_INFO:
        return "INFO";
    case ParrotLogLevel_WARN:
        return "WARN";
    case ParrotLogLevel_ERROR:
        return "ERROR";
    case ParrotLogLevel_FATAL:
        return "FATAL";
    }
}
