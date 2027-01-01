#ifndef PARROT_CORE_INCLUDE_PARROT_CORE_LOGGER_H_
#define PARROT_CORE_INCLUDE_PARROT_CORE_LOGGER_H_

#include "parrot/core/util.h"
#include <stdio.h>
#include <time.h>

typedef struct ParrotLogger ParrotLogger;

typedef enum {
    ParrotLogLevel_TRACE = 0,
    ParrotLogLevel_DEBUG,
    ParrotLogLevel_INFO,
    ParrotLogLevel_WARN,
    ParrotLogLevel_ERROR,
    ParrotLogLevel_FATAL,
} ParrotLogLevel;

typedef struct {
    bool no_format_time;
    bool no_format_level;
} ParrotLoggerConfig;

typedef struct {
    ParrotLogLevel level;
    time_t time;
    const char *message;
} ParrotLog;

typedef void (*ParrotLoggerCallback)(void *ctx, const ParrotLog *log, const char *formatted);

PARROT_API ParrotLogger *ParrotLogger_new(ParrotLoggerConfig config);
PARROT_API void ParrotLogger_delete(ParrotLogger *self);
PARROT_API void ParrotLogger_vdelete(ParrotLogger *self);

PARROT_API void ParrotLogger_hook_crash_handler(ParrotLogger *self);

PARROT_API void ParrotLogger_set_log_level(ParrotLogger *self, ParrotLogLevel level);

PARROT_API void ParrotLogger_add(ParrotLogger *self, ParrotLoggerCallback callback, void *ctx);
PARROT_API void ParrotLogger_add_file(ParrotLogger *self, FILE *file);

PARROT_API void ParrotLogger_vlogf(ParrotLogger *self, ParrotLogLevel level, const char *fmt, va_list args);
PARROT_API void ParrotLogger_logf(ParrotLogger *self, ParrotLogLevel level, const char *fmt, ...);
PARROT_API void ParrotLogger_log(ParrotLogger *self, const ParrotLog *log);

PARROT_API const char *ParrotLogLevel_to_string(ParrotLogLevel self);

#endif // PARROT_CORE_INCLUDE_PARROT_CORE_LOGGER_H_
