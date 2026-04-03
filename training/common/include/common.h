#ifndef VEHICLE_COMMON_H
#define VEHICLE_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>

// Version
#define VERSION_MAJOR 1
#define VERSION_MINOR 0
#define VERSION_PATCH 0

// D-Bus service names
#define DBUS_TELEMATIC_SERVICE   "com.vehicle.Telematic"
#define DBUS_DIAGNOSTIC_SERVICE  "com.vehicle.Diagnostic"
#define DBUS_SENSOR_SERVICE      "com.vehicle.Sensor"

// D-Bus object paths
#define DBUS_TELEMATIC_PATH      "/com/vehicle/telematic"
#define DBUS_DIAGNOSTIC_PATH     "/com/vehicle/diagnostic"
#define DBUS_SENSOR_PATH         "/com/vehicle/sensor"

// D-Bus interfaces
#define DBUS_INTERFACE_TELEMATIC  "com.vehicle.Telematic"
#define DBUS_INTERFACE_DIAGNOSTIC "com.vehicle.Diagnostic"
#define DBUS_INTERFACE_SENSOR     "com.vehicle.Sensor"

// Log levels
typedef enum {
    LOG_LEVEL_DEBUG,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR
} LogLevel;

// Vehicle data structure (shared across services)
typedef struct {
    // Engine data
    double speed;
    int rpm;
    double engine_temp;
    double fuel_level;
    uint32_t odometer;
    
    // GPS data
    double latitude;
    double longitude;
    uint8_t satellite_count;
    
    // Diagnostic data
    uint32_t diagnostic_codes[10];
    int diagnostic_code_count;
    bool mil_status;  // Malfunction Indicator Lamp
    
    // Timestamp
    struct timespec timestamp;
} VehicleData;

// D-Bus signal data
typedef struct {
    char service_name[64];
    char signal_name[64];
    char data[256];
} DBusSignal;

// Function prototypes for common services
void common_log(LogLevel level, const char* service, const char* fmt, ...);

#endif // VEHICLE_COMMON_H