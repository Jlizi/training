#include "socket_server.h"
#include "logger.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdlib.h>

static const char* SOCKET_PATH = "/tmp/telematic.sock";

SocketServerContext* socket_server_init(VehicleDataContext* vehicle_data, 
                                         DBusContext* dbus,
                                         const char* socket_path) {
    SocketServerContext* ctx = calloc(1, sizeof(SocketServerContext));
    if (!ctx) {
        LOG_ERROR("Failed to allocate socket server context");
        return NULL;
    }
    
    ctx->vehicle_data = vehicle_data;
    ctx->dbus = dbus;
    ctx->running = true;
    pthread_mutex_init(&ctx->client_mutex, NULL);
    
    // Create socket
    ctx->server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (ctx->server_fd < 0) {
        LOG_ERROR("Failed to create socket: %s", strerror(errno));
        free(ctx);
        return NULL;
    }
    
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, socket_path ? socket_path : SOCKET_PATH, 
            sizeof(addr.sun_path) - 1);
    unlink(addr.sun_path);
    
    if (bind(ctx->server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        LOG_ERROR("Failed to bind socket: %s", strerror(errno));
        close(ctx->server_fd);
        free(ctx);
        return NULL;
    }
    
    if (listen(ctx->server_fd, 10) < 0) {
        LOG_ERROR("Failed to listen: %s", strerror(errno));
        close(ctx->server_fd);
        free(ctx);
        return NULL;
    }
    
    LOG_INFO("Socket server listening on %s", addr.sun_path);
    return ctx;
}

static void handle_client(int client_fd, VehicleDataContext* vehicle_data, DBusContext* dbus) {
    char buffer[1024];
    int bytes = read(client_fd, buffer, sizeof(buffer) - 1);
    
    if (bytes <= 0) {
        close(client_fd);
        return;
    }
    
    buffer[bytes] = '\0';
    buffer[strcspn(buffer, "\n")] = 0;
    
    VehicleData data = vehicle_data_read(vehicle_data);
    char response[2048];
    
    if (strcmp(buffer, "GET_ALL") == 0) {
        snprintf(response, sizeof(response),
                 "SPEED=%.1f\nRPM=%.1f\nTEMP=%.1f\nFUEL=%.1f\n"
                 "LAT=%.6f\nLON=%.6f\nDTC_COUNT=%d\nMIL=%d\n",
                 data.speed, data.rpm, data.engine_temp, data.fuel_level,
                 data.latitude, data.longitude,
                 data.diagnostic_code_count, data.mil_status ? 1 : 0);
        write(client_fd, response, strlen(response));
        
        // Notify via D-Bus that data was requested
        if (dbus) {
            dbus_send_signal(dbus, DBUS_INTERFACE_TELEMATIC, 
                           "ClientDataRequested", "s", buffer);
        }
    }
    else if (strcmp(buffer, "GET_SPEED") == 0) {
        snprintf(response, sizeof(response), "%.1f\n", data.speed);
        write(client_fd, response, strlen(response));
    }
    else if (strcmp(buffer, "GET_TEMP") == 0) {
        snprintf(response, sizeof(response), "%.1f\n", data.engine_temp);
        write(client_fd, response, strlen(response));
    }
    else if (strcmp(buffer, "GET_DTCS") == 0) {
        char dtc_str[256] = "";
        for (int i = 0; i < data.diagnostic_code_count && i < 10; i++) {
            char tmp[32];
            snprintf(tmp, sizeof(tmp), "0x%08X ", data.diagnostic_codes[i]);
            strcat(dtc_str, tmp);
        }
        snprintf(response, sizeof(response), "%s\n", dtc_str);
        write(client_fd, response, strlen(response));
    }
    else {
        write(client_fd, "UNKNOWN_COMMAND\n", 16);
    }
    
    close(client_fd);
}

void* socket_server_thread(void* arg) {
    SocketServerContext* ctx = (SocketServerContext*)arg;
    
    while (ctx->running) {
        int client_fd = accept(ctx->server_fd, NULL, NULL);
        if (client_fd < 0) {
            if (ctx->running) {
                LOG_ERROR("Accept failed: %s", strerror(errno));
            }
            continue;
        }
        
        pthread_mutex_lock(&ctx->client_mutex);
        ctx->active_clients++;
        pthread_mutex_unlock(&ctx->client_mutex);
        
        // Handle client in this thread (simple sequential handling)
        handle_client(client_fd, ctx->vehicle_data, ctx->dbus);
        
        pthread_mutex_lock(&ctx->client_mutex);
        ctx->active_clients--;
        pthread_mutex_unlock(&ctx->client_mutex);
    }
    
    return NULL;
}

void socket_server_shutdown(SocketServerContext* ctx) {
    if (!ctx) return;
    
    ctx->running = false;
    close(ctx->server_fd);
    unlink("/tmp/telematic.sock");
    pthread_mutex_destroy(&ctx->client_mutex);
    free(ctx);
}