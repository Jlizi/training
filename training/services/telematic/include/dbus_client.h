#ifndef TELEMATIC_DBUS_CLIENT_H
#define TELEMATIC_DBUS_CLIENT_H

#include "common.h"
#include "dbus_interfaces.h"
#include "vehicle_data.h"

typedef struct {
    VehicleDataContext* vehicle_data;
    DBusContext* dbus;
    volatile bool running;
} TelematicDBusClient;

TelematicDBusClient* telematic_dbus_client_init(VehicleDataContext* vehicle_data);
void* telematic_dbus_client_thread(void* arg);
void telematic_dbus_client_shutdown(TelematicDBusClient* ctx);

#endif // TELEMATIC_DBUS_CLIENT_H