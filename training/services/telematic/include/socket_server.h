#ifndef TELEMATIC_SOCKET_SERVER_H
#define TELEMATIC_SOCKET_SERVER_H

#include "common.h"
#include "vehicle_data.h"
#include "dbus_interfaces.h"
#include <pthread.h>

typedef struct {
    VehicleDataContext* vehicle_data;
    DBusContext* dbus;
    int server_fd;
    volatile bool running;
    pthread_mutex_t client_mutex;
    int active_clients;
} SocketServerContext;

SocketServerContext* socket_server_init(VehicleDataContext* vehicle_data, 
                                         DBusContext* dbus,
                                         const char* socket_path);
void* socket_server_thread(void* arg);
void socket_server_shutdown(SocketServerContext* ctx);

#endif // TELEMATIC_SOCKET_SERVER_H