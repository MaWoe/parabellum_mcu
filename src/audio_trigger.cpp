#include "audio_trigger.h"

#include <time.h>

#include "net_logger.h"

struct DateOverride {
    const char *date;
    const char *file;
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
};

static const size_t DATE_OVERRIDES_COUNT = sizeof(DATE_OVERRIDES) / sizeof(DATE_OVERRIDES[0]);

const char *resolveTriggerAudioFile(const char *defaultFile) {
    if (DATE_OVERRIDES_COUNT == 0) {
        return defaultFile;
    }

    struct tm timeInfo;
    if (!getLocalTime(&timeInfo, 5)) {
        return defaultFile;
    }

    char today[6];
    snprintf(today, sizeof(today), "%02d-%02d", timeInfo.tm_mon + 1, timeInfo.tm_mday);

    for (size_t i = 0; i < DATE_OVERRIDES_COUNT; i++) {
        if (strcmp(DATE_OVERRIDES[i].date, today) == 0) {
            netLogf("Date override active: %s -> %s", today, DATE_OVERRIDES[i].file);
            return DATE_OVERRIDES[i].file;
        }
    }

    return defaultFile;
}

void playTriggerAudio(Audio &audio, fs::FS &fileSystem, int volume, const char *defaultFile) {
    audio.setVolume(volume);
    audio.connecttoFS(fileSystem, resolveTriggerAudioFile(defaultFile));
}
