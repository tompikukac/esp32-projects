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
    config = ConfigData();  // start clean if called again
    storage.begin();
    ConfigData* stored = storage.loadConfig();  // nullptr on a new device
    int attempts = stored != nullptr ? 2 : 5;  // a new device cannot work without a config

    logger.println("Reading default configuration...");
    String* defaultJson = net.getConfig(configRoot + "default.json", attempts);
    if (defaultJson == nullptr || !config.parse(*defaultJson)) {
        logger.println("Failed to load default configuration!");
        if (stored != nullptr) {
            config = *stored;
        }
    }

    logger.println("Reading specific configuration...");
    String* configJson = net.getConfig(configRoot + deviceId + ".json", attempts);
    if (configJson != nullptr) {
        logger.println("Config JSON: " + *configJson);
    }
    if (configJson == nullptr || !config.parse(*configJson) || !config.isComplete()) {
        logger.println("No usable configuration found for device " + deviceId);
        if (stored != nullptr) {
            logger.println("Using the stored configuration");
            config = *stored;
        }
    }
    delete stored;

    if (config.isComplete()) {
        logger.println("Saving configuration...");
        storage.saveConfig(config);
    }

    storage.end();
    return config;
}