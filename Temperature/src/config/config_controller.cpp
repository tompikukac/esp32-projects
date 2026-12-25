#include "config_controller.h"
#include <Arduino.h>
#include "logger.h"

ConfigController::ConfigController(const String& deviceId, const String& configRoot)
    : deviceId(deviceId), configRoot(configRoot) {}

ConfigData* ConfigController::load() {
    static ConfigData* config;
    storage.begin();
    config = storage.loadConfig();

    logger.println("Configuration loaded from storage: " + (config != nullptr ? config->toString() : "null"));
    storage.end();
    return config;
}


ConfigData& ConfigController::forceLoad() {
    static ConfigData config;
    storage.begin();
    ConfigData* stored = storage.loadConfig();  // nullptr on a new device

    logger.println("Reading default configuration...");
    String* defaultJson = net.getConfig(configRoot + "default.json");
    if (defaultJson == nullptr || !config.parse(*defaultJson)) {
        logger.println("Failed to load default configuration!");
        if (stored != nullptr) {
            config = *stored;
        }
    }

    logger.println("Reading specific configuration...");
    String* configJson = net.getConfig(configRoot + deviceId + ".json");
    if (configJson != nullptr) {
        logger.println("Config JSON: " + *configJson);
    }
    if (configJson == nullptr || !config.parse(*configJson)) {
        logger.println("No specific configuration found for device " + deviceId);
        if (stored != nullptr) {
            logger.println("Using the stored configuration");
            config = *stored;
        }
    }
    delete stored;

    if (config.name != "default-device") {
        logger.println("Saving configuration...");
        storage.saveConfig(config);
    }

    storage.end();
    return config;
}