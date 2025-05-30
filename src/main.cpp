#include <Arduino.h>

#include <FS.h>
#include <SPIFFS.h>
#include <SD.h>

#include <ESP32I2SAudio.h>
#include <BackgroundAudio.h>

fs::FS* fileSystem;
File playingFile;
uint8_t fileBuffer[512]; // Buffer for audio data

ESP32I2SAudio espAudio(4, 5, 6); // BCLK, LRCLK, DOUT
BackgroundAudioWAV audio(espAudio);

bool doInitializeFS(fs::SPIFFSFS& fs) {
    if (!fs.begin(true, "/spiffs")) {
        Serial.println("Failed to mount SPIFFS, formatting.");
        if (!fs.format()) {
            Serial.println("Failed to format SPIFFS");
            return false;
        } else if (!fs.begin(true, "/spiffs")) {
            Serial.println("Failed to mount SPIFFS after formatting");
            return false;
        } else {
            Serial.println("SPIFFS mounted successfully after formatting");
        }
    } 
    fileSystem = &fs;
    return true;
} 

bool doInitializeFS(fs::SDFS& fs) {
    if (!fs.begin()) {
        Serial.println("Failed to mount SD");
        return false;
    } else {
        Serial.println("SD mounted successfully");
    }
    fileSystem = &fs;
    return true;
}

void fail() {
    Serial.println("Initialization failed, halting.");
    while (true) {
        delay(1000); // Halt the program
    }
}

void setup() {
    Serial.begin(115200);
    while (!Serial) {
        delay(100); // Wait for serial to be ready
    }

    // Initialize SPIFFS
    if(!doInitializeFS(SPIFFS)) {
        Serial.println("FS init failed, halting.");
        fail();
    }

    // Initialize audio output
    espAudio.setBuffers(4, 1024);
    espAudio.setBitsPerSample(16);
    espAudio.setFrequency(44100);
    espAudio.setStereo(false);
    
    if (!espAudio.begin()) {
        Serial.println("Failed to initialize audio output");
        fail();
    }

    playingFile = fileSystem->open("/bell.wav", "r");

    if (!playingFile.available()) {
        Serial.println("Failed to open audio file");
        fail();
    }
    
    Serial.println("starting audio playback");
    audio.begin();
}

// main loop
void loop() {
    while (playingFile && audio.availableForWrite() > 512) {
    int len = playingFile.read(fileBuffer, 512);
    audio.write(fileBuffer, len);
    if (len != 512) {
      playingFile.seek(0, SeekSet); // End of file reached
    }
  }
}
