#ifndef SENSOR_PLUGIN_H
#define SENSOR_PLUGIN_H

#include "common.h"

// Plugin API - This is the interface provided to customers
typedef struct {
    // Plugin information
    char name[64];
    char version[32];
    
    // Plugin functions (to be implemented by customer)
    int (*init)(void** context);
    void (*cleanup)(void* context);
    int (*get_speed)(void* context, double* speed);
    int (*get_temperature)(void* context, double* temp);
    int (*get_gps)(void* context, double* lat, double* lon);
    int (*get_rpm)(void* context, double* rpm);
    int (*get_fuel_level)(void* context, double* fuel);
    int (*get_dtc)(void* context, uint32_t* dtc);
    
    // Private data
    void* private_data;
} SensorPlugin;

// Plugin loader functions
SensorPlugin* sensor_plugin_load(const char* library_path);
void sensor_plugin_unload(SensorPlugin* plugin);

#endif // SENSOR_PLUGIN_H