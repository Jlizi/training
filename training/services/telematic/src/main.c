#include "telematic.h"
#include "logger.h"
#include "signal_handler.h"

static TelematicContext* g_ctx = NULL;

static void signal_callback(int sig, void* user_data) {
    if (g_ctx) {
        LOG_INFO("Shutting down telematic service...");
        telematic_shutdown(g_ctx);
    }
}

int main(int argc, char* argv[]) {
    const char* config_file = "/etc/vehicle/telematic.conf";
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
                printf("Telematic Service v%d.%d.%d\n", 
                       VERSION_MAJOR, VERSION_MINOR, VERSION_PATCH);
                printf("Usage: %s [-f] [-c config_file]\n", argv[0]);
                return 0;
        }
    }
    
    // Initialize logger
    logger_init("telematic", !foreground, false);
    
    // Setup signal handlers
    signal_handler_init("telematic", signal_callback, NULL);
    
    LOG_INFO("Telematic Service v%d.%d.%d starting...", 
             VERSION_MAJOR, VERSION_MINOR, VERSION_PATCH);
    
    // Initialize telematic service
    g_ctx = telematic_init(config_file);
    if (!g_ctx) {
        LOG_ERROR("Failed to initialize telematic service");
        return 1;
    }
    
    // Run service
    telematic_run(g_ctx);
    
    // Cleanup
    telematic_shutdown(g_ctx);
    signal_handler_cleanup();
    logger_cleanup();
    
    LOG_INFO("Telematic service stopped");
    return 0;
}