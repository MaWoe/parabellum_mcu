#pragma once

#include <Arduino.h>

inline constexpr uint32_t LOOP_TASK_STACK_SIZE = 16384;

inline constexpr auto LOG_HOST = "192.168.0.95";
inline constexpr uint16_t LOG_PORT = 5514;

inline constexpr auto TIMEZONE_TZ = "CET-1CEST,M3.5.0/2,M10.5.0/3";
inline constexpr auto OTA_HOSTNAME = "parabellum-mcu";

inline constexpr auto HEARTBEAT_AUDIO_FILE = "/heartbeat_silent.mp3";
inline constexpr auto TRIGGER_AUDIO_FILE = "/soft_bell_short.mp3";

inline constexpr int HEARTBEAT_VOLUME = 10;
inline constexpr int TRIGGER_VOLUME = 15;

inline constexpr int TRIGGER_PIN = 2;
inline constexpr unsigned long HEARTBEAT_INTERVAL = 10UL * 60UL * 1000UL;
inline constexpr unsigned long CONTINUOUS_LOG_INTERVAL = 5000UL;
inline constexpr int TRIGGER_HIGH_LATENCY = 250;
