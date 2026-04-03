#ifndef VEHICLE_SIGNAL_HANDLER_H
#define VEHICLE_SIGNAL_HANDLER_H

#include "common.h"

// Signal handler callback type
typedef void (*signal_callback_t)(int sig, void* user_data);

// Initialize signal handlers for a service
void signal_handler_init(const char* service_name, signal_callback_t callback, void* user_data);

// Cleanup signal handlers
void signal_handler_cleanup(void);

// Check if shutdown requested
bool signal_shutdown_requested(void);

#endif // VEHICLE_SIGNAL_HANDLER_H