#include "signal_handler.h"
#include "logger.h"
#include <signal.h>
#include <string.h>

static volatile sig_atomic_t g_shutdown_requested = 0;
static signal_callback_t g_user_callback = NULL;
static void* g_user_data = NULL;
static char g_service_name[64] = "unknown";

static void handle_signal(int sig) {
    LOG_INFO("Received signal %d", sig);
    
    if (sig == SIGTERM || sig == SIGINT) {
        g_shutdown_requested = 1;
    }
    
    if (g_user_callback) {
        g_user_callback(sig, g_user_data);
    }
}

void signal_handler_init(const char* service_name, signal_callback_t callback, void* user_data) {
    strncpy(g_service_name, service_name, sizeof(g_service_name) - 1);
    g_user_callback = callback;
    g_user_data = user_data;
    
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGHUP, &sa, NULL);
    
    LOG_INFO("Signal handlers registered");
}

void signal_handler_cleanup(void) {
    // Restore default handlers
    signal(SIGTERM, SIG_DFL);
    signal(SIGINT, SIG_DFL);
    signal(SIGHUP, SIG_DFL);
}

bool signal_shutdown_requested(void) {
    return g_shutdown_requested;
}