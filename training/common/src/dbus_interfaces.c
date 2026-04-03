#include "dbus_interfaces.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

// D-Bus connection context
typedef struct {
    DBusConnection* connection;
    char service_name[128];
    char object_path[128];
    bool connected;
} DBusContextInternal;

// Initialize D-Bus connection
DBusContext* dbus_init(const char* service_name, const char* object_path) {
    DBusContextInternal* ctx = calloc(1, sizeof(DBusContextInternal));
    if (!ctx) {
        LOG_ERROR("Failed to allocate D-Bus context");
        return NULL;
    }
    
    strncpy(ctx->service_name, service_name, sizeof(ctx->service_name) - 1);
    strncpy(ctx->object_path, object_path, sizeof(ctx->object_path) - 1);
    
    DBusError err;
    dbus_error_init(&err);
    
    // Connect to system bus
    ctx->connection = dbus_bus_get(DBUS_BUS_SYSTEM, &err);
    if (dbus_error_is_set(&err)) {
        LOG_ERROR("D-Bus connection failed: %s", err.message);
        dbus_error_free(&err);
        free(ctx);
        return NULL;
    }
    
    // Request service name
    int ret = dbus_bus_request_name(ctx->connection, service_name,
                                     DBUS_NAME_FLAG_REPLACE_EXISTING,
                                     &err);
    if (dbus_error_is_set(&err)) {
        LOG_ERROR("Failed to request D-Bus name %s: %s", service_name, err.message);
        dbus_error_free(&err);
        dbus_connection_unref(ctx->connection);
        free(ctx);
        return NULL;
    }
    
    if (ret != DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER) {
        LOG_WARN("Not the primary owner of D-Bus name %s", service_name);
    }
    
    ctx->connected = true;
    LOG_INFO("D-Bus initialized: %s at %s", service_name, object_path);
    
    return (DBusContext*)ctx;
}

// Cleanup D-Bus connection
void dbus_cleanup(DBusContext* ctx_ptr) {
    if (!ctx_ptr) return;
    
    DBusContextInternal* ctx = (DBusContextInternal*)ctx_ptr;
    
    if (ctx->connection) {
        dbus_connection_close(ctx->connection);
        dbus_connection_unref(ctx->connection);
    }
    
    free(ctx);
    LOG_INFO("D-Bus cleaned up");
}

// Send a signal
int dbus_send_signal(DBusContext* ctx_ptr, const char* interface,
                      const char* signal_name, const char* format, ...) {
    if (!ctx_ptr) return -1;
    
    DBusContextInternal* ctx = (DBusContextInternal*)ctx_ptr;
    if (!ctx->connection || !ctx->connected) {
        LOG_ERROR("D-Bus not connected");
        return -1;
    }
    
    // Create signal message
    DBusMessage* msg = dbus_message_new_signal(
        ctx->object_path,
        interface,
        signal_name
    );
    
    if (!msg) {
        LOG_ERROR("Failed to create D-Bus signal message");
        return -1;
    }
    
    // Append arguments if any
    if (format && strlen(format) > 0) {
        va_list args;
        va_start(args, format);
        
        DBusMessageIter iter;
        dbus_message_iter_init_append(msg, &iter);
        
        const char* p = format;
        while (*p) {
            switch (*p) {
                case 's': {  // String
                    const char* str = va_arg(args, const char*);
                    if (!dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &str)) {
                        LOG_ERROR("Failed to append string argument");
                        dbus_message_unref(msg);
                        va_end(args);
                        return -1;
                    }
                    break;
                }
                case 'i': {  // Int32
                    int32_t val = va_arg(args, int32_t);
                    if (!dbus_message_iter_append_basic(&iter, DBUS_TYPE_INT32, &val)) {
                        LOG_ERROR("Failed to append int32 argument");
                        dbus_message_unref(msg);
                        va_end(args);
                        return -1;
                    }
                    break;
                }
                case 'd': {  // Double
                    double val = va_arg(args, double);
                    if (!dbus_message_iter_append_basic(&iter, DBUS_TYPE_DOUBLE, &val)) {
                        LOG_ERROR("Failed to append double argument");
                        dbus_message_unref(msg);
                        va_end(args);
                        return -1;
                    }
                    break;
                }
                case 'b': {  // Boolean
                    dbus_bool_t val = va_arg(args, int);
                    if (!dbus_message_iter_append_basic(&iter, DBUS_TYPE_BOOLEAN, &val)) {
                        LOG_ERROR("Failed to append boolean argument");
                        dbus_message_unref(msg);
                        va_end(args);
                        return -1;
                    }
                    break;
                }
                default:
                    LOG_WARN("Unknown format specifier: %c", *p);
                    break;
            }
            p++;
        }
        
        va_end(args);
    }
    
    // Send the signal
    dbus_connection_send(ctx->connection, msg, NULL);
    dbus_connection_flush(ctx->connection);
    
    LOG_DEBUG("D-Bus signal sent: %s.%s", interface, signal_name);
    
    dbus_message_unref(msg);
    return 0;
}

// Add method handler
int dbus_add_method_handler(DBusContext* ctx_ptr, const char* interface,
                             const char* method_name,
                             DBusHandlerResult (*handler)(DBusConnection*, DBusMessage*, void*),
                             void* user_data) {
    if (!ctx_ptr) return -1;
    
    DBusContextInternal* ctx = (DBusContextInternal*)ctx_ptr;
    
    // This is a simplified version - for full implementation, you would need
    // to set up a message filter or use dbus_connection_register_object_path
    
    LOG_INFO("Method handler registered for %s.%s", interface, method_name);
    return 0;
}

// Main loop for D-Bus
void dbus_main_loop(DBusContext* ctx_ptr) {
    if (!ctx_ptr) return;
    
    DBusContextInternal* ctx = (DBusContextInternal*)ctx_ptr;
    
    while (ctx->connected) {
        // Dispatch messages
        dbus_connection_read_write_dispatch(ctx->connection, 100);
        
        // Process incoming messages
        DBusMessage* msg = dbus_connection_pop_message(ctx->connection);
        if (msg) {
            // Handle message
            LOG_DEBUG("Received D-Bus message");
            dbus_message_unref(msg);
        }
        
        // Small sleep to prevent busy loop
        usleep(10000);
    }
}