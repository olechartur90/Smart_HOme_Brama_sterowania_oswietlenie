#pragma once
#include <Arduino.h>
#include <RCSwitch.h>

class RfManager {
private:
    RCSwitch mySwitch;
    unsigned long _lastCode = 0;
    unsigned long _firstReceiveTime = 0;
    int _receiveCount = 0;

public:
    int learningZone = 0; 
    unsigned long lastLearnedCode = 0;

    void init(int pin) {
        mySwitch = RCSwitch();
        mySwitch.enableReceive(digitalPinToInterrupt(pin));
        Serial.println("[RF] Odbiornik KERUI zainicjowany");
    }

    unsigned long getValidCode() {
        if (mySwitch.available()) {
            unsigned long code = mySwitch.getReceivedValue();
            mySwitch.resetAvailable();
            
            if (code == 0) return 0;

            if (learningZone > 0) {
                lastLearnedCode = code;
                Serial.println("[RF] NAUCZONO KOD: " + String(code));
                return 0; 
            }

            if (code == _lastCode) {
                if (millis() - _firstReceiveTime < 500) {
                    _receiveCount++;
                    if (_receiveCount >= 3) {
                        _receiveCount = 0;
                        return code;
                    }
                } else {
                    _firstReceiveTime = millis();
                    _receiveCount = 1;
                }
            } else {
                _lastCode = code;
                _firstReceiveTime = millis();
                _receiveCount = 1;
            }
        }
        return 0;
    }
};