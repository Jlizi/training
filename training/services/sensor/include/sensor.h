#ifndef SENSOR_SERVICE_H
#define SENSOR_SERVICE_H

#include "common.h"
#include "vehicle_data.h"
#include "dbus_interfaces.h"
#include "sensor_plugin.h"

typedef struct {
    VehicleDataContext* vehicle_data;
    DBusContext* dbus;
    pthread_t sensor_thread;
    pthread_t dbus_thread;
    volatile bool running;
    SensorPlugin* plugin;
    char plugin_path[256];
} SensorContext;

SensorContext* sensor_init(const char* config_file);
void sensor_run(SensorContext* ctx);
void sensor_shutdown(SensorContext* ctx);

#endif // SENSOR_SERVICE_H