#pragma once
#include <Arduino.h>

enum DoorState { DOOR_MOVING = 0, DOOR_CLOSED = 1, DOOR_OPEN = 2 };

class DoorControl {
private:
    int _relayPin;
    int _sensorDownPin;
    int _sensorUpPin;
    unsigned long _relayTriggerTime = 0;
    bool _isRelayActive = false;

public:
    DoorState currentState = DOOR_MOVING;

    void init(int relayPin, int sensorDownPin, int sensorUpPin) {
        _relayPin = relayPin;
        _sensorDownPin = sensorDownPin;
        _sensorUpPin = sensorUpPin;
        pinMode(_relayPin, OUTPUT);
        digitalWrite(_relayPin, LOW); 
        pinMode(_sensorDownPin, INPUT_PULLUP);
        pinMode(_sensorUpPin, INPUT_PULLUP);
    }

    void trigger() {
        if (!_isRelayActive) {
            digitalWrite(_relayPin, HIGH);
            _relayTriggerTime = millis();
            _isRelayActive = true;
            Serial.println("[BRAMA] Wyslano impuls otwierania/zamykania");
        }
    }

    void update() {
        if (_isRelayActive && (millis() - _relayTriggerTime > 500)) {
            digitalWrite(_relayPin, LOW);
            _isRelayActive = false;
            Serial.println("[BRAMA] Impuls zakonczony");
        }
        
        bool downClosed = (digitalRead(_sensorDownPin) == LOW);
        bool upClosed = (digitalRead(_sensorUpPin) == LOW);
        
        DoorState newState = DOOR_MOVING;
        if (downClosed && !upClosed) newState = DOOR_CLOSED;
        else if (!downClosed && upClosed) newState = DOOR_OPEN;
        
        if (newState != currentState) {
            currentState = newState;
            if (currentState == DOOR_CLOSED) Serial.println("[BRAMA] Stan: ZAMKNIETA");
            else if (currentState == DOOR_OPEN) Serial.println("[BRAMA] Stan: OTWARTA");
            else Serial.println("[BRAMA] Stan: W RUCHU / UCHYLONA");
        }
    }
};