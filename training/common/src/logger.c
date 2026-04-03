#include "logger.h"
#include <stdarg.h>
#include <syslog.h>

static char g_service_name[64] = "unknown";
static bool g_use_syslog = false;
static bool g_use_dlt = false;

#ifdef HAVE_DLT
#include <dlt/dlt.h>
static DltContext g_dlt_ctx;
#endif

void logger_init(const char* service_name, bool use_syslog, bool use_dlt) {
    strncpy(g_service_name, service_name, sizeof(g_service_name) - 1);
    g_use_syslog = use_syslog;
    g_use_dlt = use_dlt;
    
    if (use_syslog) {
        openlog(service_name, LOG_PID | LOG_CONS, LOG_DAEMON);
    }
    
#ifdef HAVE_DLT
    if (use_dlt) {
        char app_id[5];
        strncpy(app_id, service_name, 4);
        app_id[4] = '\0';
        DLT_REGISTER_APP(app_id, service_name);
        DLT_REGISTER_CONTEXT(g_dlt_ctx, "MAIN", "Main context");
    }
#endif
}

void logger_log(LogLevel level, const char* file, int line, const char* fmt, ...) {
    char buffer[1024];
    va_list args;
    
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    
    const char* level_str;
    int syslog_priority;
    
    switch(level) {
        case LOG_LEVEL_DEBUG:
            level_str = "DEBUG";
            syslog_priority = LOG_DEBUG;
            break;
        case LOG_LEVEL_INFO:
            level_str = "INFO";
            syslog_priority = LOG_INFO;
            break;
        case LOG_LEVEL_WARN:
            level_str = "WARN";
            syslog_priority = LOG_WARNING;
            break;
        case LOG_LEVEL_ERROR:
            level_str = "ERROR";
            syslog_priority = LOG_ERR;
            break;
        default:
            level_str = "INFO";
            syslog_priority = LOG_INFO;
            break;
    }
    
#ifdef HAVE_DLT
    if (g_use_dlt) {
        DltLogLevel dlt_level;
        switch(level) {
            case LOG_LEVEL_DEBUG: dlt_level = DLT_LOG_DEBUG; break;
            case LOG_LEVEL_INFO:  dlt_level = DLT_LOG_INFO; break;
            case LOG_LEVEL_WARN:  dlt_level = DLT_LOG_WARN; break;
            case LOG_LEVEL_ERROR: dlt_level = DLT_LOG_ERROR; break;
            default: dlt_level = DLT_LOG_INFO; break;
        }
        DLT_LOG(g_dlt_ctx, dlt_level, DLT_STRING(buffer));
    }
#endif
    
    if (g_use_syslog) {
        syslog(syslog_priority, "[%s:%d] %s", file, line, buffer);
    } else {
        fprintf(stderr, "[%s] [%s] [%s:%d] %s\n", 
                level_str, g_service_name, file, line, buffer);
    }
}

void logger_cleanup(void) {
    if (g_use_syslog) {
        closelog();
    }
#ifdef HAVE_DLT
    if (g_use_dlt) {
        DLT_UNREGISTER_CONTEXT(g_dlt_ctx);
        DLT_UNREGISTER_APP();
    }
#endif
}