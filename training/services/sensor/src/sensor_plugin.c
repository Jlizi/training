#include "../include/sensor_plugin.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

typedef struct {
    int counter;
    double base_temp;
} SensorContext;

static int plugin_init(void** context) {
    SensorContext* ctx = malloc(sizeof(SensorContext));
    if (!ctx) return -1;
    
    ctx->counter = 0;
    ctx->base_temp = 85.0;
    *context = ctx;
    
    printf("Customer sensor plugin initialized\n");
    return 0;
}

static void plugin_cleanup(void* context) {
    if (context) {
        free(context);
    }
    printf("Customer sensor plugin cleaned up\n");
}

static int plugin_get_speed(void* context, double* speed) {
    SensorContext* ctx = (SensorContext*)context;
    // Simulate realistic speed variation
    *speed = 30 + 20 * sin(ctx->counter * 0.1);
    return 0;
}

static int plugin_get_temperature(void* context, double* temp) {
    SensorContext* ctx = (SensorContext*)context;
    // Simulate temperature with gradual increase
    ctx->counter++;
    *temp = ctx->base_temp + 5 * sin(ctx->counter * 0.05);
    if (*temp > 105) {
        ctx->base_temp = 85; // Reset after overheat
    }
    return 0;
}

static int plugin_get_gps(void* context, double* lat, double* lon) {
    SensorContext* ctx = (SensorContext*)context;
    // Simulate movement
    *lat = 48.8566 + (ctx->counter * 0.00001);
    *lon = 2.3522 + (ctx->counter * 0.00001);
    return 0;
}

static int plugin_get_rpm(void* context, double* rpm) {
    SensorContext* ctx = (SensorContext*)context;
    *rpm = 800 + 500 * sin(ctx->counter * 0.2);
    return 0;
}

static int plugin_get_dtc(void* context, uint32_t* dtc) {
    SensorContext* ctx = (SensorContext*)context;
    // Generate DTC occasionally
    if (ctx->counter % 100 == 0 && ctx->counter > 0) {
        *dtc = 0x12345678;
    } else {
        *dtc = 0;
    }
    return 0;
}

// Plugin entry point
SensorPlugin* create_plugin(void) {
    SensorPlugin* plugin = malloc(sizeof(SensorPlugin));
    if (!plugin) return NULL;
    
    strcpy(plugin->name, "Customer Sensor Plugin");
    strcpy(plugin->version, "1.0.0");
    
    plugin->init = plugin_init;
    plugin->cleanup = plugin_cleanup;
    plugin->get_speed = plugin_get_speed;
    plugin->get_temperature = plugin_get_temperature;
    plugin->get_gps = plugin_get_gps;
    plugin->get_rpm = plugin_get_rpm;
    plugin->get_dtc = plugin_get_dtc;
    
    return plugin;
}