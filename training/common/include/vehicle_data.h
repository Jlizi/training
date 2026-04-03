#ifndef VEHICLE_DATA_H
#define VEHICLE_DATA_H

#include "common.h"

// Shared memory context (can be extended to actual shared memory)
typedef struct {
    VehicleData data;
    pthread_mutex_t mutex;
    pthread_cond_t cond;
} VehicleDataContext;

// Create shared vehicle data
VehicleDataContext* vehicle_data_create(void);

// Destroy shared vehicle data
void vehicle_data_destroy(VehicleDataContext* ctx);

// Read vehicle data (thread-safe)
VehicleData vehicle_data_read(VehicleDataContext* ctx);

// Write vehicle data (thread-safe)
void vehicle_data_write(VehicleDataContext* ctx, const VehicleData* data);

// Update specific fields
void vehicle_data_update_speed(VehicleDataContext* ctx, double speed);
void vehicle_data_update_temp(VehicleDataContext* ctx, double temp);
void vehicle_data_update_gps(VehicleDataContext* ctx, double lat, double lon);
void vehicle_data_add_dtc(VehicleDataContext* ctx, uint32_t dtc);

#endif // VEHICLE_DATA_H