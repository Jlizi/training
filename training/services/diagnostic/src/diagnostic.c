#include "diagnostic.h"
#include "usb_comm.h"
#include "logger.h"
#include "vehicle_data.h"
#include <stdlib.h>

DiagnosticContext* diagnostic_init(const char* config_file) {
    DiagnosticContext* ctx = calloc(1, sizeof(DiagnosticContext));
    if (!ctx) {
        LOG_ERROR("Failed to allocate diagnostic context");
        return NULL;
    }
    
    ctx->vehicle_data = vehicle_data_create();
    if (!ctx->vehicle_data) {
        LOG_ERROR("Failed to create vehicle data");
        free(ctx);
        return NULL;
    }
    
    // Default USB device
    strcpy(ctx->usb_device, "/dev/ttyUSB0");
    
    ctx->running = true;
    LOG_INFO("Diagnostic service initialized");
    return ctx;
}

void diagnostic_run(DiagnosticContext* ctx) {
    if (!ctx) return;
    
    // Start USB communication thread
    USBCommContext* usb_ctx = usb_comm_init(ctx->vehicle_data, ctx->dbus, ctx->usb_device);
    if (usb_ctx) {
        pthread_create(&ctx->usb_thread, NULL, usb_comm_thread, usb_ctx);
        LOG_INFO("USB communication thread started");
    }
    
    while (ctx->running) {
        sleep(1);
    }
    
    if (usb_ctx) {
        pthread_join(ctx->usb_thread, NULL);
        usb_comm_shutdown(usb_ctx);
    }
}

void diagnostic_shutdown(DiagnosticContext* ctx) {
    if (!ctx) return;
    
    ctx->running = false;
    
    if (ctx->vehicle_data) {
        vehicle_data_destroy(ctx->vehicle_data);
    }
    
    free(ctx);
}