#ifndef DIAGNOSTIC_USB_COMM_H
#define DIAGNOSTIC_USB_COMM_H

#include "common.h"
#include "vehicle_data.h"
#include "dbus_interfaces.h"

typedef struct {
    VehicleDataContext* vehicle_data;
    DBusContext* dbus;
    char usb_device[64];
    int usb_fd;
    volatile bool running;
} USBCommContext;

USBCommContext* usb_comm_init(VehicleDataContext* vehicle_data, 
                               DBusContext* dbus,
                               const char* usb_device);
void* usb_comm_thread(void* arg);
void usb_comm_shutdown(USBCommContext* ctx);

#endif // DIAGNOSTIC_USB_COMM_H