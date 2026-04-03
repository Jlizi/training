#ifndef VEHICLE_LOGGER_H
#define VEHICLE_LOGGER_H

#include "common.h"

// Initialize logger for a service
void logger_init(const char* service_name, bool use_syslog, bool use_dlt);

// Log a message
void logger_log(LogLevel level, const char* file, int line, const char* fmt, ...);

// Cleanup logger
void logger_cleanup(void);

// Macros
#define LOG_DEBUG(fmt, ...) logger_log(LOG_LEVEL_DEBUG, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...)  logger_log(LOG_LEVEL_INFO,  __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)  logger_log(LOG_LEVEL_WARN,  __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) logger_log(LOG_LEVEL_ERROR, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

#endif // VEHICLE_LOGGER_H