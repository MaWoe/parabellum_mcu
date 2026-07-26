#pragma once

#include <Audio.h>
#include <FS.h>

const char *resolveTriggerAudioFile(const char *defaultFile);
void playTriggerAudio(Audio &audio, fs::FS &fileSystem, int volume, const char *defaultFile);
