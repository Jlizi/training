#include "sensor.h"
#include "logger.h"
#include "vehicle_data.h"
#include <stdlib.h>
#include <dlfcn.h>

static void* sensor_simulation_thread(void* arg) {
    SensorContext* ctx = (SensorContext*)arg;
    
    while (ctx->running) {
        double speed = 0, temp = 0, rpm = 0, fuel = 0, lat = 0, lon = 0;
        uint32_t dtc = 0;
        
        if (ctx->plugin) {
            // Use customer plugin
            if (ctx->plugin->get_speed) {
                ctx->plugin->get_speed(ctx->plugin->private_data, &speed);
            }
            if (ctx->plugin->get_temperature) {
                ctx->plugin->get_temperature(ctx->plugin->private_data, &temp);
            }
            if (ctx->plugin->get_gps) {
                ctx->plugin->get_gps(ctx->plugin->private_data, &lat, &lon);
            }
            if (ctx->plugin->get_rpm) {
                ctx->plugin->get_rpm(ctx->plugin->private_data, &rpm);
            }
            if (ctx->plugin->get_dtc) {
                ctx->plugin->get_dtc(ctx->plugin->private_data, &dtc);
            }
        } else {
            // Default simulation
            static int counter = 0;
            speed = (counter % 12000) / 100.0;
            temp = 80 + (counter % 40);
            rpm = 600 + (counter % 5400);
            fuel = 75.0 - (counter % 7500) / 100.0;
            lat = 48.8566 + ((counter % 1000) - 500) / 1000000.0;
            lon = 2.3522 + ((counter % 1000) - 500) / 1000000.0;
            
            if (counter % 10 == 0 && temp > 105) {
                dtc = 0x12345678; // Simulate DTC
            }
            counter++;
        }
        
        // Update shared data
        vehicle_data_update_speed(ctx->vehicle_data, speed);
        vehicle_data_update_temp(ctx->vehicle_data, temp);
        vehicle_data_update_gps(ctx->vehicle_data, lat, lon);
        
        if (dtc != 0) {
            vehicle_data_add_dtc(ctx->vehicle_data, dtc);
        }
        
        LOG_DEBUG("Sensor update: Speed=%.1f, Temp=%.1f, RPM=%.0f", speed, temp, rpm);
        
        // Emit D-Bus signal
        if (ctx->dbus) {
            char data[128];
            snprintf(data, sizeof(data), "speed=%.1f,temp=%.1f", speed, temp);
            dbus_send_signal(ctx->dbus, DBUS_INTERFACE_SENSOR, 
                           "SensorDataUpdated", "s", data);
        }
        
        sleep(1);
    }
    
    return NULL;
}

SensorContext* sensor_init(const char* config_file) {
    SensorContext* ctx = calloc(1, sizeof(SensorContext));
    if (!ctx) {
        LOG_ERROR("Failed to allocate sensor context");
        return NULL;
    }
    
    ctx->vehicle_data = vehicle_data_create();
    if (!ctx->vehicle_data) {
        LOG_ERROR("Failed to create vehicle data");
        free(ctx);
        return NULL;
    }
    
    // Load customer plugin
    strcpy(ctx->plugin_path, "/usr/lib/vehicle/sensor_plugin.so");
    ctx->plugin = sensor_plugin_load(ctx->plugin_path);
    if (ctx->plugin) {
        LOG_INFO("Loaded sensor plugin: %s v%s", 
                 ctx->plugin->name, ctx->plugin->version);
    } else {
        LOG_INFO("No plugin found, using default simulation");
    }
    
    ctx->running = true;
    LOG_INFO("Sensor service initialized");
    return ctx;
}

void sensor_run(SensorContext* ctx) {
    if (!ctx) return;
    
    pthread_create(&ctx->sensor_thread, NULL, sensor_simulation_thread, ctx);
    
    while (ctx->running) {
        sleep(1);
    }
    
    pthread_join(ctx->sensor_thread, NULL);
}

void sensor_shutdown(SensorContext* ctx) {
    if (!ctx) return;
    
    ctx->running = false;
    
    if (ctx->plugin) {
        sensor_plugin_unload(ctx->plugin);
    }
    
    if (ctx->vehicle_data) {
        vehicle_data_destroy(ctx->vehicle_data);
    }
    
    free(ctx);
}