#ifndef VEHICLE_DBUS_INTERFACES_H
#define VEHICLE_DBUS_INTERFACES_H

#include "common.h"
#include <dbus/dbus.h>
#include <stdarg.h>

// D-Bus connection wrapper (opaque type)
typedef struct DBusContext DBusContext;

// Initialize D-Bus connection for a service
DBusContext* dbus_init(const char* service_name, const char* object_path);

// Cleanup D-Bus connection
void dbus_cleanup(DBusContext* ctx);

// Send a signal with variable arguments
// Format specifiers: s=string, i=int32, d=double, b=boolean
int dbus_send_signal(DBusContext* ctx, const char* interface, 
                      const char* signal_name, const char* format, ...);

// Add method handler
int dbus_add_method_handler(DBusContext* ctx, const char* interface,
                             const char* method_name,
                             DBusHandlerResult (*handler)(DBusConnection*, DBusMessage*, void*),
                             void* user_data);

// Main loop for D-Bus
void dbus_main_loop(DBusContext* ctx);

#endif // VEHICLE_DBUS_INTERFACES_H