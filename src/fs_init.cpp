#include "fs_init.h"

#include <Arduino.h>

bool initializeSPIFFS(fs::SPIFFSFS &spiffs, fs::FS *&fileSystem) {
    if (!spiffs.begin(true, "/spiffs")) {
        Serial.println("Failed to mount SPIFFS, formatting.");
        if (!spiffs.format()) {
            Serial.println("Failed to format SPIFFS");
            return false;
        } else if (!spiffs.begin(true, "/spiffs")) {
            Serial.println("Failed to mount SPIFFS after formatting");
            return false;
        } else {
            Serial.println("SPIFFS mounted successfully after formatting");
        }
    }
    fileSystem = &spiffs;
    Serial.println("SPIFFS mounted successfully");
    return true;
}

bool initializeSD(fs::SDFS &sd, fs::FS *&fileSystem) {
    if (!sd.begin()) {
        Serial.println("Failed to mount SD");
        return false;
    }

    Serial.println("SD mounted successfully");
    fileSystem = &sd;
    return true;
}

[[noreturn]] void failHard() {
    Serial.println("ABORTING");
    while (true) {
        delay(1000);
    }
}
