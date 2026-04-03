#include "sensor.h"
#include "logger.h"
#include "signal_handler.h"

static SensorContext* g_ctx = NULL;

static void signal_callback(int sig, void* user_data) {
    if (g_ctx) {
        LOG_INFO("Shutting down sensor service...");
        sensor_shutdown(g_ctx);
    }
}

int main(int argc, char* argv[]) {
    const char* config_file = "/etc/vehicle/sensor.conf";
    bool foreground = false;
    int opt;
    
    while ((opt = getopt(argc, argv, "fc:h")) != -1) {
        switch (opt) {
            case 'f':
                foreground = true;
                break;
            case 'c':
                config_file = optarg;
                break;
            case 'h':
                printf("Sensor Service v%d.%d.%d\n", 
                       VERSION_MAJOR, VERSION_MINOR, VERSION_PATCH);
                return 0;
        }
    }
    
    logger_init("sensor", !foreground, false);
    signal_handler_init("sensor", signal_callback, NULL);
    
    LOG_INFO("Sensor Service v%d.%d.%d starting...", 
             VERSION_MAJOR, VERSION_MINOR, VERSION_PATCH);
    
    g_ctx = sensor_init(config_file);
    if (!g_ctx) {
        LOG_ERROR("Failed to initialize sensor service");
        return 1;
    }
    
    sensor_run(g_ctx);
    sensor_shutdown(g_ctx);
    signal_handler_cleanup();
    logger_cleanup();
    
    LOG_INFO("Sensor service stopped");
    return 0;
}