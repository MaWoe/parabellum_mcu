#include <Arduino.h>

#include <FS.h>
#include <SPIFFS.h>
#include <SD.h>
#include <Audio.h>

constexpr uint32_t LOOP_TASK_STACK_SIZE = 16384; // Stack size for the loop task
constexpr auto filePath = "/soft_bell.mp3";    // Path to the audio file
constexpr int TRIGGER_PIN = 2;             // GPIO pin to trigger audio playback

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

    // Setup trigger pin with internal pulldown
    pinMode(TRIGGER_PIN, INPUT_PULLDOWN);
    Serial.printf("Trigger pin %d configured\n", TRIGGER_PIN);

    Serial.println("Audio system initialized - waiting for trigger");
    audio.setPinout(36, 35, 37); // BCLK, LRC, DOUT
    audio.setVolume(6);         // Set volume (0-21)
}


// main loop
void loop()
{
    if (digitalRead(TRIGGER_PIN) == HIGH) {
        Serial.println("Trigger pressed");
    }
    audio.loop();

    // Check if audio finished and trigger pin is HIGH to start new playback
    if (!audio.isRunning() && digitalRead(TRIGGER_PIN) == HIGH)
    {
        Serial.println("Trigger detected - starting audio playback");
        audio.connecttoFS(*fileSystem, filePath);
    }
}
