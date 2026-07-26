#include "net_logger.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <time.h>

#include "app_config.h"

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
