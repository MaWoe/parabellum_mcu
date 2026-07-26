#include "network_services.h"

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <time.h>

#include "app_config.h"
#include "net_logger.h"
#include "wifi_credentials.h"

void connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting to WiFi");

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println("\nWiFi connected. IP: " + WiFi.localIP().toString());
}

void initializeTime() {
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    setenv("TZ", TIMEZONE_TZ, 1);
    tzset();
    netLog("NTP synchronization started (TZ: Europe/Berlin)");
}

void initializeOta(const char *hostname) {
    ArduinoOTA.setHostname(hostname);
    ArduinoOTA.onStart([]() {
        Serial.println("Start updating via OTA...");
    });
    ArduinoOTA.onEnd([]() {
        Serial.println("\nOTA Update Complete");
    });
    ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("OTA Error[%u]: ", error);
        if (error == OTA_AUTH_ERROR) {
            Serial.println("Auth Failed");
        } else if (error == OTA_BEGIN_ERROR) {
            Serial.println("Begin Failed");
        } else if (error == OTA_CONNECT_ERROR) {
            Serial.println("Connect Failed");
        } else if (error == OTA_RECEIVE_ERROR) {
            Serial.println("Receive Failed");
        } else if (error == OTA_END_ERROR) {
            Serial.println("End Failed");
        }
    });
    ArduinoOTA.begin();
}

void handleOta() {
    ArduinoOTA.handle();
}

void sendTriggerUdpPacket() {
    static WiFiUDP udp;
    constexpr auto HOST = "vocabula.de";
    constexpr uint16_t PORT = 41234;
    constexpr auto PAYLOAD = "GRZFML";

    IPAddress remoteIP;
    if (WiFi.hostByName(HOST, remoteIP)) {
        Serial.println("Sending UDP packet to " + String(HOST) + " (" + remoteIP.toString() + "):" + String(PORT));
        udp.beginPacket(remoteIP, PORT);
        udp.write((const uint8_t *)PAYLOAD, strlen(PAYLOAD));
        udp.endPacket();
    }
}
