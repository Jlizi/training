#include "sensor_plugin.h"
#include "logger.h"
#include <dlfcn.h>
#include <stdlib.h>

SensorPlugin* sensor_plugin_load(const char* library_path) {
    void* handle = dlopen(library_path, RTLD_NOW);
    if (!handle) {
        LOG_WARN("Failed to load plugin %s: %s", library_path, dlerror());
        return NULL;
    }
    
    // Get plugin creation function
    SensorPlugin* (*create_plugin)(void) = dlsym(handle, "create_plugin");
    if (!create_plugin) {
        LOG_WARN("Plugin doesn't have create_plugin function");
        dlclose(handle);
        return NULL;
    }
    
    SensorPlugin* plugin = create_plugin();
    if (!plugin) {
        dlclose(handle);
        return NULL;
    }
    
    plugin->private_data = handle; // Store dl handle for cleanup
    
    if (plugin->init) {
        void* context = NULL;
        if (plugin->init(&context) == 0) {
            plugin->private_data = context;
        }
    }
    
    LOG_INFO("Plugin loaded successfully: %s", plugin->name);
    return plugin;
}

void sensor_plugin_unload(SensorPlugin* plugin) {
    if (!plugin) return;
    
    if (plugin->cleanup && plugin->private_data) {
        plugin->cleanup(plugin->private_data);
    }
    
    void* handle = plugin->private_data;
    if (handle) {
        dlclose(handle);
    }
    
    free(plugin);
}