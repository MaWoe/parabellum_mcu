#pragma once

void connectWiFi();
void initializeTime();
void initializeOta(const char *hostname);
void handleOta();
void sendTriggerUdpPacket();
