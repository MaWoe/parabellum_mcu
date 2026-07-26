#include <Arduino.h>
#include <FS.h>
#include <SPIFFS.h>
#include <Audio.h>

#include "app_config.h"
#include "audio_trigger.h"
#include "fs_init.h"
#include "net_logger.h"
#include "network_services.h"

SET_LOOP_TASK_STACK_SIZE(LOOP_TASK_STACK_SIZE);

static fs::FS *fileSystem;
static Audio audio;

void setup()
{
    int serialConnectionTryCount = 10;
    Serial.begin(115200);
    while (!Serial && serialConnectionTryCount-- > 0)
    {
        delay(100); // Wait for serial to be ready
    }

    connectWiFi();
    initializeTime();
    initializeOta(OTA_HOSTNAME);

    // Initialize SPIFFS
    if (!initializeSPIFFS(SPIFFS, fileSystem))
    {
        netLog("FS init failed, halting.");
        failHard();
    }

    // Setup trigger pin with internal pulldown
    pinMode(TRIGGER_PIN, INPUT_PULLDOWN);
    netLogf("Trigger pin %d configured", TRIGGER_PIN);

    netLog("Audio system initialized - waiting for trigger");
    audio.setPinout(36, 35, 37); // BCLK, LRC, DOUT
    audio.setVolume(HEARTBEAT_VOLUME);
}


// main loop
void loop()
{
    handleOta();

    static bool wasTriggered = false;
    static unsigned long lastHeartbeat = 0;
    static unsigned long triggerHighStart = 0;
    bool isTriggered = false;
    int triggerState = digitalRead(TRIGGER_PIN);
    unsigned long now = millis();
    if (triggerState == HIGH) {
        if (triggerHighStart == 0) {
            triggerHighStart = now;
        }
        if (now - triggerHighStart >= TRIGGER_HIGH_LATENCY) {
            isTriggered = true;
        }
    } else {
        triggerHighStart = 0;
    }

    // Log state every second
    static unsigned long lastLogTime = 0;
    if (now - lastLogTime >= CONTINUOUS_LOG_INTERVAL) {
        netLogf("wasTriggered: %d, isTriggered: %d, lastHeartbeat: %lu",
                (int)wasTriggered, (int)isTriggered, lastHeartbeat);
        lastLogTime = now;
    }

    audio.loop();
    
    if (audio.isRunning()) {
        // Instantly restart playback if the trigger
        // was not pressed last loop, but is pressed now, and audio is playing.
        if (isTriggered && !wasTriggered) {
            netLog("Trigger re-pressed during playback - restarting audio");
            playTriggerAudio(audio, *fileSystem, TRIGGER_VOLUME, TRIGGER_AUDIO_FILE);

        }
    } else {
        // If not playing, start playback on trigger
        if (isTriggered) {
            netLog("Trigger detected - starting audio playback");
            playTriggerAudio(audio, *fileSystem, TRIGGER_VOLUME, TRIGGER_AUDIO_FILE);
            sendTriggerUdpPacket();
        }
    }

    // Play heartbeat.mp3 every X minutes if nothing else is playing
    if (!audio.isRunning()) {
        if (now - lastHeartbeat >= HEARTBEAT_INTERVAL || lastHeartbeat == 0) {
            netLog("Playing heartbeat");
            audio.setVolume(HEARTBEAT_VOLUME);
            audio.connecttoFS(*fileSystem, HEARTBEAT_AUDIO_FILE);
            lastHeartbeat = now;
        }
    }

    wasTriggered = isTriggered;
}
