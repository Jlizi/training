#ifndef TELEMATIC_SERVICE_H
#define TELEMATIC_SERVICE_H

#include "common.h"
#include "vehicle_data.h"
#include "dbus_interfaces.h"

typedef struct {
    VehicleDataContext* vehicle_data;
    DBusContext* dbus;
    int socket_fd;
    pthread_t socket_thread;
    pthread_t dbus_thread;
    volatile bool running;
    int client_count;
    pthread_mutex_t client_mutex;
} TelematicContext;

// Function prototypes
TelematicContext* telematic_init(const char* config_file);
void telematic_run(TelematicContext* ctx);
void telematic_shutdown(TelematicContext* ctx);

#endif // TELEMATIC_SERVICE_H