#include "telematic.h"
#include "socket_server.h"
#include "dbus_client.h"
#include "logger.h"
#include "vehicle_data.h"
#include <stdlib.h>

TelematicContext* telematic_init(const char* config_file) {
    TelematicContext* ctx = calloc(1, sizeof(TelematicContext));
    if (!ctx) {
        LOG_ERROR("Failed to allocate telematic context");
        return NULL;
    }
    
    // Create shared vehicle data
    ctx->vehicle_data = vehicle_data_create();
    if (!ctx->vehicle_data) {
        LOG_ERROR("Failed to create vehicle data");
        free(ctx);
        return NULL;
    }
    
    // Initialize D-Bus client
    ctx->dbus = telematic_dbus_client_init(ctx->vehicle_data);
    if (!ctx->dbus) {
        LOG_WARN("Failed to initialize D-Bus client, continuing without D-Bus");
    }
    
    ctx->running = true;
    pthread_mutex_init(&ctx->client_mutex, NULL);
    
    LOG_INFO("Telematic service initialized");
    return ctx;
}

void telematic_run(TelematicContext* ctx) {
    if (!ctx) return;
    
    // Create socket server thread
    SocketServerContext* socket_ctx = socket_server_init(
        ctx->vehicle_data, ctx->dbus, "/tmp/telematic.sock");
    
    if (socket_ctx) {
        pthread_create(&ctx->socket_thread, NULL, socket_server_thread, socket_ctx);
        LOG_INFO("Socket server thread started");
    }
    
    // Create D-Bus client thread
    if (ctx->dbus) {
        pthread_create(&ctx->dbus_thread, NULL, telematic_dbus_client_thread, ctx);
        LOG_INFO("D-Bus client thread started");
    }
    
    // Main loop
    while (ctx->running) {
        sleep(1);
    }
    
    // Wait for threads
    if (socket_ctx) {
        pthread_join(ctx->socket_thread, NULL);
        socket_server_shutdown(socket_ctx);
    }
    
    if (ctx->dbus) {
        pthread_join(ctx->dbus_thread, NULL);
        telematic_dbus_client_shutdown(ctx->dbus);
    }
}

void telematic_shutdown(TelematicContext* ctx) {
    if (!ctx) return;
    
    ctx->running = false;
    
    if (ctx->vehicle_data) {
        vehicle_data_destroy(ctx->vehicle_data);
    }
    
    pthread_mutex_destroy(&ctx->client_mutex);
    free(ctx);
}