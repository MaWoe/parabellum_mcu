#include <Arduino.h>

#include <FS.h>
#include <SPIFFS.h>
#include <SD.h>
#include <Audio.h>

constexpr uint32_t LOOP_TASK_STACK_SIZE = 16384; // Stack size for the loop task
constexpr auto filePath = "/funny_voice.mp3";    // Path to the audio file

SET_LOOP_TASK_STACK_SIZE(LOOP_TASK_STACK_SIZE); // Set the stack size for the loop task

fs::FS *fileSystem;
Audio audio;

bool doInitializeFS(fs::SPIFFSFS &fs)
{
    if (!fs.begin(true, "/spiffs"))
    {
        Serial.println("Failed to mount SPIFFS, formatting.");
        if (!fs.format())
        {
            Serial.println("Failed to format SPIFFS");
            return false;
        }
        else if (!fs.begin(true, "/spiffs"))
        {
            Serial.println("Failed to mount SPIFFS after formatting");
            return false;
        }
        else
        {
            Serial.println("SPIFFS mounted successfully after formatting");
        }
    }
    fileSystem = &fs;
    Serial.println("SPIFFS mounted successfully");
    return true;
}

bool doInitializeFS(fs::SDFS &fs)
{
    if (!fs.begin())
    {
        Serial.println("Failed to mount SD");
        return false;
    }
    else
    {
        Serial.println("SD mounted successfully");
    }
    fileSystem = &fs;
    return true;
}

void fail()
{
    Serial.println("ABORTING");
    while (true)
    {
        delay(1000); // Halt the program
    }
}

void setup()
{
    Serial.begin(115200);
    while (!Serial)
    {
        delay(100); // Wait for serial to be ready
    }

    // Initialize SPIFFS
    if (!doInitializeFS(SPIFFS))
    {
        Serial.println("FS init failed, halting.");
        fail();
    }

    Serial.println("starting audio playback");
    audio.setPinout(36, 35, 37); // BCLK, LRC, DOUT
    audio.setVolume(21);         // Set volume (0-21)
    audio.connecttoFS(*fileSystem, filePath);
}

// main loop
void loop()
{
    audio.loop();

    if (!audio.isRunning())
    {
        // loop audio
        audio.connecttoFS(*fileSystem, filePath);
    }
}
