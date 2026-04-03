#include "vehicle_data.h"
#include "logger.h"
#include <stdlib.h>
#include <string.h>

VehicleDataContext* vehicle_data_create(void) {
    VehicleDataContext* ctx = calloc(1, sizeof(VehicleDataContext));
    if (!ctx) {
        LOG_ERROR("Failed to allocate vehicle data context");
        return NULL;
    }
    
    pthread_mutex_init(&ctx->mutex, NULL);
    pthread_cond_init(&ctx->cond, NULL);
    
    // Initialize default values
    ctx->data.speed = 0.0;
    ctx->data.rpm = 800.0;
    ctx->data.engine_temp = 85.0;
    ctx->data.fuel_level = 75.0;
    ctx->data.latitude = 48.8566;
    ctx->data.longitude = 2.3522;
    ctx->data.mil_status = false;
    ctx->data.diagnostic_code_count = 0;
    
    clock_gettime(CLOCK_REALTIME, &ctx->data.timestamp);
    
    LOG_INFO("Vehicle data context created");
    return ctx;
}

void vehicle_data_destroy(VehicleDataContext* ctx) {
    if (ctx) {
        pthread_mutex_destroy(&ctx->mutex);
        pthread_cond_destroy(&ctx->cond);
        free(ctx);
        LOG_INFO("Vehicle data context destroyed");
    }
}

VehicleData vehicle_data_read(VehicleDataContext* ctx) {
    VehicleData data;
    memset(&data, 0, sizeof(data));
    
    if (!ctx) return data;
    
    pthread_mutex_lock(&ctx->mutex);
    memcpy(&data, &ctx->data, sizeof(VehicleData));
    pthread_mutex_unlock(&ctx->mutex);
    
    return data;
}

void vehicle_data_write(VehicleDataContext* ctx, const VehicleData* data) {
    if (!ctx || !data) return;
    
    pthread_mutex_lock(&ctx->mutex);
    memcpy(&ctx->data, data, sizeof(VehicleData));
    clock_gettime(CLOCK_REALTIME, &ctx->data.timestamp);
    pthread_cond_broadcast(&ctx->cond);
    pthread_mutex_unlock(&ctx->mutex);
}

void vehicle_data_update_speed(VehicleDataContext* ctx, double speed) {
    if (!ctx) return;
    
    pthread_mutex_lock(&ctx->mutex);
    ctx->data.speed = speed;
    clock_gettime(CLOCK_REALTIME, &ctx->data.timestamp);
    pthread_cond_broadcast(&ctx->cond);
    pthread_mutex_unlock(&ctx->mutex);
    
    LOG_DEBUG("Speed updated: %.1f km/h", speed);
}

void vehicle_data_update_temp(VehicleDataContext* ctx, double temp) {
    if (!ctx) return;
    
    pthread_mutex_lock(&ctx->mutex);
    ctx->data.engine_temp = temp;
    clock_gettime(CLOCK_REALTIME, &ctx->data.timestamp);
    pthread_cond_broadcast(&ctx->cond);
    pthread_mutex_unlock(&ctx->mutex);
    
    LOG_DEBUG("Temperature updated: %.1f °C", temp);
}

void vehicle_data_update_gps(VehicleDataContext* ctx, double lat, double lon) {
    if (!ctx) return;
    
    pthread_mutex_lock(&ctx->mutex);
    ctx->data.latitude = lat;
    ctx->data.longitude = lon;
    pthread_cond_broadcast(&ctx->cond);
    pthread_mutex_unlock(&ctx->mutex);
    
    LOG_DEBUG("GPS updated: %.6f, %.6f", lat, lon);
}

void vehicle_data_add_dtc(VehicleDataContext* ctx, uint32_t dtc) {
    if (!ctx) return;
    
    pthread_mutex_lock(&ctx->mutex);
    if (ctx->data.diagnostic_code_count < 10) {
        ctx->data.diagnostic_codes[ctx->data.diagnostic_code_count++] = dtc;
        ctx->data.mil_status = true;
        LOG_WARN("DTC added: 0x%08X, count: %d", dtc, ctx->data.diagnostic_code_count);
    }
    pthread_mutex_unlock(&ctx->mutex);
}