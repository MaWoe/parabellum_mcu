#pragma once

#include <FS.h>
#include <SD.h>
#include <SPIFFS.h>

bool initializeSPIFFS(fs::SPIFFSFS &spiffs, fs::FS *&fileSystem);
bool initializeSD(fs::SDFS &sd, fs::FS *&fileSystem);
[[noreturn]] void failHard();
