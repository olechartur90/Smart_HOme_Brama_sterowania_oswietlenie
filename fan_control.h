#pragma once
#include <Arduino.h>
#include "config.h"

class FanControl {
private:
    int _pin;
    unsigned long _timerEndTime = 0;

public:
    String name;
    FanConfig config;
    bool running = false;
    String statusMsg = "Czuwanie";

    void init(int pin, String n) {
        _pin = pin;
        name = n;
        pinMode(_pin, OUTPUT);
        digitalWrite(_pin, LOW);
        running = false;
        config.name = n;
    }

    void startFan(String reason) {
        if (!running) {
            digitalWrite(_pin, HIGH);
            running = true;
            statusMsg = reason;
            Serial.println("[" + name + "] WLACZONY: " + reason);
        }
    }

    void stopFan(String reason) {
        if (running) {
            digitalWrite(_pin, LOW);
            running = false;
            statusMsg = reason;
            Serial.println("[" + name + "] WYLACZONY: " + reason);
        }
    }

    void startTimer(int seconds) {
        config.mode = FAN_TIMER;
        _timerEndTime = millis() + (seconds * 1000UL);
        startFan("Timer");
    }

    void update(float humidity) {
        if (config.mode == FAN_TIMER) {
            if (millis() > _timerEndTime) {
                config.mode = FAN_AUTO;
                stopFan("Koniec Timera - AUTO");
            }
        } else if (config.mode == FAN_OFF) {
            if (running) stopFan("Tryb OFF");
        }
    }
};