#include "usb_comm.h"
#include "uds_handler.h"
#include "logger.h"
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <stdlib.h>

USBCommContext* usb_comm_init(VehicleDataContext* vehicle_data, 
                               DBusContext* dbus,
                               const char* usb_device) {
    USBCommContext* ctx = calloc(1, sizeof(USBCommContext));
    if (!ctx) {
        LOG_ERROR("Failed to allocate USB comm context");
        return NULL;
    }
    
    ctx->vehicle_data = vehicle_data;
    ctx->dbus = dbus;
    strncpy(ctx->usb_device, usb_device, sizeof(ctx->usb_device) - 1);
    ctx->running = true;
    
    // Open USB device
    ctx->usb_fd = open(usb_device, O_RDWR | O_NOCTTY);
    if (ctx->usb_fd < 0) {
        LOG_WARN("Failed to open USB device %s: %s (simulating)", 
                 usb_device, strerror(errno));
        // Continue in simulation mode
    } else {
        // Configure serial port
        struct termios tty;
        memset(&tty, 0, sizeof(tty));
        tcgetattr(ctx->usb_fd, &tty);
        cfsetospeed(&tty, B115200);
        cfsetispeed(&tty, B115200);
        tty.c_cflag |= (CLOCAL | CREAD);
        tty.c_cflag &= ~CSIZE;
        tty.c_cflag |= CS8;
        tty.c_cflag &= ~PARENB;
        tty.c_cflag &= ~CSTOPB;
        tcsetattr(ctx->usb_fd, TCSANOW, &tty);
        
        LOG_INFO("USB device opened: %s", usb_device);
    }
    
    return ctx;
}

static void process_usb_data(USBCommContext* ctx, const uint8_t* data, int len) {
    // Parse UDS request
    if (len < 1) return;
    
    UDSRequest req;
    req.service_id = data[0];
    req.sub_function = (len > 1) ? data[1] : 0;
    req.data_len = (len > 2) ? len - 2 : 0;
    if (req.data_len > 0) {
        memcpy(req.data, data + 2, req.data_len);
    }
    
    LOG_DEBUG("UDS Request: SID=0x%02X, SubFunc=0x%02X", 
              req.service_id, req.sub_function);
    
    // Handle the request
    UDSResponse resp = uds_handle_request(&req, ctx->vehicle_data);
    
    // Send response back via USB
    uint8_t response_buffer[256];
    int resp_len;
    uds_encode_response(&resp, response_buffer, &resp_len);
    
    if (ctx->usb_fd >= 0) {
        write(ctx->usb_fd, response_buffer, resp_len);
    }
    
    // Notify via D-Bus about diagnostic request
    if (ctx->dbus) {
        char data_str[128];
        snprintf(data_str, sizeof(data_str), "SID=0x%02X", req.service_id);
        dbus_send_signal(ctx->dbus, DBUS_INTERFACE_DIAGNOSTIC,
                        "DiagnosticRequest", "s", data_str);
    }
    
    LOG_INFO("UDS Response sent: SID=0x%02X, RC=0x%02X", 
             resp.service_id, resp.response_code);
}

void* usb_comm_thread(void* arg) {
    USBCommContext* ctx = (USBCommContext*)arg;
    uint8_t buffer[256];
    int bytes;
    
    while (ctx->running) {
        if (ctx->usb_fd >= 0) {
            bytes = read(ctx->usb_fd, buffer, sizeof(buffer));
            if (bytes > 0) {
                process_usb_data(ctx, buffer, bytes);
            } else if (bytes < 0 && errno != EAGAIN) {
                LOG_ERROR("USB read error: %s", strerror(errno));
            }
        } else {
            // Simulation mode: generate test diagnostic requests
            static int sim_counter = 0;
            if (sim_counter++ % 10 == 0) {
                uint8_t sim_data[] = {UDS_SID_READ_DTC_INFO, 0x01};
                process_usb_data(ctx, sim_data, sizeof(sim_data));
            }
            sleep(1);
        }
        
        usleep(100000); // 100ms
    }
    
    return NULL;
}

void usb_comm_shutdown(USBCommContext* ctx) {
    if (!ctx) return;
    
    if (ctx->usb_fd >= 0) {
        close(ctx->usb_fd);
    }
    
    free(ctx);
}