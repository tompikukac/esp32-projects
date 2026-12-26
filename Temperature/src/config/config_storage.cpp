#include "config_storage.h"

// One JSON text. Older code used one key per setting ("name", "ip", ...); those are left alone.
static const char* KEY = "nodeConfig";

void ConfigStorage::begin() {
    preferences.begin("config", false);
}

void ConfigStorage::saveConfig(const ConfigData& cfg) {
    preferences.putString(KEY, cfg.toJson());
}

ConfigData* ConfigStorage::loadConfig() {
    if (!preferences.isKey(KEY)) {
        return nullptr;
    }

    ConfigData* cfg = new ConfigData();
    if (!cfg->parse(preferences.getString(KEY, "")) || !cfg->isComplete()) {
        delete cfg;
        return nullptr;
    }
    return cfg;
}

void ConfigStorage::end() {
    preferences.end();
}
