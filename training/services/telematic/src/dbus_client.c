#include "dbus_client.h"
#include "telematic.h"
#include "logger.h"
#include <stdlib.h>

TelematicDBusClient* telematic_dbus_client_init(VehicleDataContext* vehicle_data) {
    TelematicDBusClient* ctx = calloc(1, sizeof(TelematicDBusClient));
    if (!ctx) {
        LOG_ERROR("Failed to allocate D-Bus client context");
        return NULL;
    }
    
    ctx->vehicle_data = vehicle_data;
    ctx->running = true;
    
    // Connect to system bus
    DBusError err;
    dbus_error_init(&err);
    
    ctx->dbus = dbus_bus_get(DBUS_BUS_SYSTEM, &err);
    if (dbus_error_is_set(&err)) {
        LOG_ERROR("D-Bus connection failed: %s", err.message);
        dbus_error_free(&err);
        free(ctx);
        return NULL;
    }
    
    LOG_INFO("D-Bus client connected to system bus");
    return ctx;
}

void* telematic_dbus_client_thread(void* arg) {
    TelematicContext* ctx = (TelematicContext*)arg;
    
    while (ctx->running) {
        // Listen for D-Bus messages from other services
        if (ctx->dbus) {
            dbus_connection_read_write_dispatch(ctx->dbus, 100);
        }
        
        // Subscribe to sensor data updates
        // This would be implemented with actual D-Bus method calls
        
        usleep(100000); // 100ms
    }
    
    return NULL;
}

void telematic_dbus_client_shutdown(TelematicDBusClient* ctx) {
    if (!ctx) return;
    
    if (ctx->dbus) {
        dbus_connection_close(ctx->dbus);
        dbus_connection_unref(ctx->dbus);
    }
    
    free(ctx);
    LOG_INFO("D-Bus client shutdown");
}