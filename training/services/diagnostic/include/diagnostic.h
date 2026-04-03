#ifndef DIAGNOSTIC_SERVICE_H
#define DIAGNOSTIC_SERVICE_H

#include "common.h"
#include "vehicle_data.h"
#include "dbus_interfaces.h"

typedef struct {
    VehicleDataContext* vehicle_data;
    DBusContext* dbus;
    pthread_t usb_thread;
    pthread_t dbus_thread;
    volatile bool running;
    char usb_device[64];
} DiagnosticContext;

DiagnosticContext* diagnostic_init(const char* config_file);
void diagnostic_run(DiagnosticContext* ctx);
void diagnostic_shutdown(DiagnosticContext* ctx);

#endif // DIAGNOSTIC_SERVICE_H