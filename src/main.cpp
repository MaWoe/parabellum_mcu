#include <Arduino.h>

#include <WiFi.h>
#include <ArduinoOTA.h>
#include "wifi_credentials.h"

#include <FS.h>
#include <SPIFFS.h>
#include <SD.h>
#include <Audio.h>
#include <WiFiUdp.h>
#include <time.h>

constexpr uint32_t LOOP_TASK_STACK_SIZE = 16384; // Stack size for the loop task
constexpr auto LOG_HOST = "192.168.0.95"; // IP of your log receiver (run: nc -ulk 5514)
constexpr uint16_t LOG_PORT = 5514;
constexpr auto TIMEZONE_TZ = "CET-1CEST,M3.5.0/2,M10.5.0/3"; // Europe/Berlin (with DST)
constexpr auto HEARTBEAT_AUDIO_FILE = "/heartbeat_silent.mp3";
constexpr auto TRIGGER_AUDIO_FILE = "/soft_bell_short.mp3";

struct DateOverride {
    const char *date; // "MM-DD"
    const char *file; // SPIFFS path, e.g. "/happy.mp3"
};

static const DateOverride DATE_OVERRIDES[] = {
    {"07-05", "/jingle_bells.mp3"},
    {"06-15", "/happy.mp3"},
    {"07-02", "/happy.mp3"},
    {"07-07", "/happy.mp3"},
    {"09-07", "/happy.mp3"},
    {"12-24", "/jingle_bells.mp3"},
    {"12-25", "/jingle_bells.mp3"},
    {"12-26", "/jingle_bells.mp3"},

    // {"09-17", "/star_wars.mp3"},
};
static const size_t DATE_OVERRIDES_COUNT = sizeof(DATE_OVERRIDES) / sizeof(DATE_OVERRIDES[0]);
constexpr int HEARTBEAT_VOLUME = 10; // Volume for heartbeat playback
constexpr int TRIGGER_VOLUME = 15;   // Volume for trigger playback
constexpr int TRIGGER_PIN = 2;             // GPIO pin to trigger audio playback
const unsigned long HEARTBEAT_INTERVAL = 10UL * 60UL * 1000UL; // 10 minutes in ms
const unsigned long CONTINUOUS_LOG_INTERVAL = 5000UL; // 5 second in ms
constexpr int TRIGGER_HIGH_LATENCY = 250; // ms to wait before considering the trigger as "high"

SET_LOOP_TASK_STACK_SIZE(LOOP_TASK_STACK_SIZE); // Set the stack size for the loop task

fs::FS *fileSystem;
Audio audio;
static WiFiUDP logUdp;

static IPAddress logIP;
static bool logIPInitialized = false;

bool getCurrentDateTime(char *out, size_t outSize) {
    struct tm timeInfo;
    if (!getLocalTime(&timeInfo, 5)) {
        return false;
    }
    return strftime(out, outSize, "%Y-%m-%d %H:%M:%S", &timeInfo) > 0;
}

/**
 * On the log host use:
 * nc -ulk 5514
 */
void netLog(const char *msg) {
    Serial.println(msg);

    if (!logIPInitialized) {
        logIP.fromString(LOG_HOST);
        logIPInitialized = true;
    }

    char timestamp[32];
    char udpLine[320];
    if (getCurrentDateTime(timestamp, sizeof(timestamp))) {
        snprintf(udpLine, sizeof(udpLine), "[%s] %s", timestamp, msg);
    } else {
        snprintf(udpLine, sizeof(udpLine), "[millis:%lu] %s", millis(), msg);
    }

    logUdp.beginPacket(logIP, LOG_PORT);
    logUdp.write((const uint8_t *)udpLine, strlen(udpLine));
    logUdp.write((const uint8_t *)"\n", 1);
    logUdp.endPacket();
}

void netLogf(const char *fmt, ...) {
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    netLog(buf);
}

const char *getTriggerAudioFile()
{
    if (DATE_OVERRIDES_COUNT == 0) {
        return TRIGGER_AUDIO_FILE;
    }
    struct tm timeInfo;
    if (!getLocalTime(&timeInfo, 5)) {
        return TRIGGER_AUDIO_FILE;
    }
    char today[6]; // "MM-DD"
    snprintf(today, sizeof(today), "%02d-%02d", timeInfo.tm_mon + 1, timeInfo.tm_mday);
    for (size_t i = 0; i < DATE_OVERRIDES_COUNT; i++) {
        if (strcmp(DATE_OVERRIDES[i].date, today) == 0) {
            netLogf("Date override active: %s -> %s", today, DATE_OVERRIDES[i].file);
            return DATE_OVERRIDES[i].file;
        }
    }
    return TRIGGER_AUDIO_FILE;
}

void playTriggerAudio()
{
    audio.setVolume(TRIGGER_VOLUME);
    audio.connecttoFS(*fileSystem, getTriggerAudioFile());
}

// Sends a UDP packet with payload "GRZFML" to vocabula.de:41234
void sendUdpPacket() {
    static WiFiUDP udp;
    const char* host = "vocabula.de";
    const uint16_t port = 41234;
    const char* payload = "GRZFML";
    IPAddress remoteIP;
    if (WiFi.hostByName(host, remoteIP)) {
        Serial.println("Sending UDP packet to " + String(host) + " (" + remoteIP.toString() + "):" + String(port));
        udp.beginPacket(remoteIP, port);
        udp.write((const uint8_t*)payload, strlen(payload));
        udp.endPacket();
    }
}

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
    int serialConnectionTryCount = 10;
    Serial.begin(115200);
    while (!Serial && serialConnectionTryCount-- > 0)
    {
        delay(100); // Wait for serial to be ready
    }

    // WiFi setup (replace with your SSID/PASSWORD)
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi connected. IP: " + WiFi.localIP().toString());
    // Network logging is ready from this point

    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    setenv("TZ", TIMEZONE_TZ, 1);
    tzset();
    netLog("NTP synchronization started (TZ: Europe/Berlin)");

    // OTA setup
    ArduinoOTA.setHostname("parabellum-mcu");
    ArduinoOTA.onStart([]() {
        Serial.println("Start updating via OTA...");
    });
    ArduinoOTA.onEnd([]() {
        Serial.println("\nOTA Update Complete");
    });
    ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("OTA Error[%u]: ", error);
        if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
        else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
        else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
        else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
        else if (error == OTA_END_ERROR) Serial.println("End Failed");
    });
    ArduinoOTA.begin();

    // Initialize SPIFFS
    if (!doInitializeFS(SPIFFS))
    {
        netLog("FS init failed, halting.");
        fail();
    }

    // Setup trigger pin with internal pulldown
    pinMode(TRIGGER_PIN, INPUT_PULLDOWN);
    netLogf("Trigger pin %d configured", TRIGGER_PIN);

    netLog("Audio system initialized - waiting for trigger");
    audio.setPinout(36, 35, 37); // BCLK, LRC, DOUT
    audio.setVolume(10);         // Set volume (0-21)
}


// main loop
void loop()
{
    ArduinoOTA.handle();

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
            playTriggerAudio();

        }
    } else {
        // If not playing, start playback on trigger
        if (isTriggered) {
            netLog("Trigger detected - starting audio playback");
            playTriggerAudio();
            sendUdpPacket();
        }
    }

    // Play heartbeat.mp3 every X minutes if nothing else is playing
    if (!audio.isRunning()) {
        unsigned long now = millis();
        if (now - lastHeartbeat >= HEARTBEAT_INTERVAL || lastHeartbeat == 0) {
            netLog("Playing heartbeat");
            audio.setVolume(HEARTBEAT_VOLUME);
            audio.connecttoFS(*fileSystem, HEARTBEAT_AUDIO_FILE);
            lastHeartbeat = now;
        }
    }

    wasTriggered = isTriggered;
}
