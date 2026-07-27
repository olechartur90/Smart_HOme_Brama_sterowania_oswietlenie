#pragma once
#include <Arduino.h>
#include "config.h"

enum ZoneState { ZONE_OFF, ZONE_IDLE, ZONE_FADE_IN, ZONE_ACTIVE, ZONE_FADE_OUT, ZONE_PREVIEW };
enum LedMode { LED_AUTO, LED_ON, LED_OFF };

class LedZone {
private:
    int _pwmPin;
    int _currentBrightness = 0, _targetBrightness = 0;
    unsigned long _fadeStartTime = 0, _fadeDuration = 0;
    int _fadeStartBrightness = 0;
    unsigned long _previewEndTime = 0;
    int _previewVal = 0;

    int _pctToRaw(int pct) { return (pct <= 0) ? 0 : (pct >= 100) ? LEDC_MAX : (pct * LEDC_MAX) / 100; }

    void _setLedRaw(int val) {
        if (val < 0) val = 0; if (val > LEDC_MAX) val = LEDC_MAX;
        _currentBrightness = val;
        ledcWrite(_pwmPin, val);
    }

    void _startFade(int startVal, int endVal, unsigned long duration) {
        _targetBrightness = endVal;
        if (startVal == endVal || config.effect == EFFECT_INSTANT || duration <= 0) {
            _setLedRaw(endVal);
            _fadeDuration = 0;
        } else {
            _fadeStartBrightness = startVal;
            _fadeDuration = duration;
        }
        _fadeStartTime = millis();
    }

    bool _inProfile(const String& start, const String& end, int nowMin) {
        int s = start.substring(0,2).toInt()*60 + start.substring(3,5).toInt();
        int e = end.substring(0,2).toInt()*60 + end.substring(3,5).toInt();
        if (s == e) return true;
        if (s < e) return (nowMin >= s && nowMin < e);
        return (nowMin >= s || nowMin < e);
    }

    bool getActiveProfileParams(int &actOut, int &idlOut) {
        struct tm timeinfo;
        if (!getLocalTime(&timeinfo, 0) || timeinfo.tm_year < 120) {
            actOut = config.prof1.activeBrightness; idlOut = config.prof1.idleBrightness;
            return true;
        }
        int nowMin = timeinfo.tm_hour * 60 + timeinfo.tm_min;
        if (_inProfile(config.prof1.timeFrom, config.prof1.timeTo, nowMin)) {
            actOut = config.prof1.activeBrightness; idlOut = config.prof1.idleBrightness; return true;
        }
        if (_inProfile(config.prof2.timeFrom, config.prof2.timeTo, nowMin)) {
            actOut = config.prof2.activeBrightness; idlOut = config.prof2.idleBrightness; return true;
        }
        return false;
    }

public:
    ZoneConfig config;
    ZoneState state = ZONE_IDLE;
    unsigned long lastMotionTime = 0;
    LedMode mode = LED_AUTO;

    void init(int pwmPin, int id) {
        _pwmPin = pwmPin;
        // Zaktualizowane API sterowania PWM w ESP32 Core 3.x
        ledcAttach(_pwmPin, LEDC_FREQ_HZ, LEDC_RESOLUTION);
        _setLedRaw(0);
    }

    void triggerMotion() { lastMotionTime = millis(); }

    void preview(int pct) {
        _previewVal = pct;
        _previewEndTime = millis() + 3000;
        state = ZONE_PREVIEW;
    }

    void update() {
        if (mode == LED_ON) { _setLedRaw(LEDC_MAX); state = ZONE_ACTIVE; return; }
        if (mode == LED_OFF) { _setLedRaw(0); state = ZONE_OFF; return; }

        if (millis() < _previewEndTime) {
            _setLedRaw(_pctToRaw(_previewVal));
            state = ZONE_PREVIEW;
            return;
        }

        int actB, idlB;
        if (!getActiveProfileParams(actB, idlB)) {
            if (_currentBrightness > 0) _setLedRaw(0);
            state = ZONE_OFF; 
            return;
        }

        unsigned long hTime = (config.holdTime > 0) ? config.holdTime : 1; 
        bool isMotion = (millis() - lastMotionTime < hTime * 1000);

        if (isMotion && state == ZONE_FADE_OUT) {
            _startFade(_currentBrightness, _pctToRaw(actB), config.fadeInTime);
            state = ZONE_FADE_IN;
        } 
        else if (!isMotion && state == ZONE_FADE_IN) {
            _startFade(_currentBrightness, _pctToRaw(idlB), config.fadeOutTime);
            state = ZONE_FADE_OUT;
        }

        if (state == ZONE_FADE_IN || state == ZONE_FADE_OUT) {
            unsigned long elapsed = millis() - _fadeStartTime;
            if (elapsed >= _fadeDuration) {
                _setLedRaw(_targetBrightness);
                state = (state == ZONE_FADE_IN) ? ZONE_ACTIVE : ZONE_IDLE;
            } else {
                float progress = (float)elapsed / (float)_fadeDuration;
                _setLedRaw(_fadeStartBrightness + (int)((_targetBrightness - _fadeStartBrightness) * progress));
            }
            return;
        }

        if (isMotion) {
            if (state == ZONE_IDLE || state == ZONE_OFF || state == ZONE_PREVIEW) {
                _startFade(_currentBrightness, _pctToRaw(actB), config.fadeInTime);
                state = ZONE_FADE_IN;
            } else if (state == ZONE_ACTIVE) {
                if (config.effect == EFFECT_PULSE) {
                    float wave = (sin(millis() / 500.0) + 1.0) / 2.0;
                    _setLedRaw(_pctToRaw(idlB + (actB - idlB) * wave));
                } else if (config.effect == EFFECT_WAVE) {
                    float wave = (sin(millis() / 150.0) + 1.0) / 2.0;
                    _setLedRaw(_pctToRaw(idlB + (actB - idlB) * wave));
                } else {
                    if (_currentBrightness != _pctToRaw(actB)) _setLedRaw(_pctToRaw(actB));
                }
            }
        } else {
            if (state == ZONE_ACTIVE || state == ZONE_PREVIEW) {
                _startFade(_currentBrightness, _pctToRaw(idlB), config.fadeOutTime);
                state = ZONE_FADE_OUT;
            } else if (state == ZONE_IDLE) {
                if (_currentBrightness != _pctToRaw(idlB)) _setLedRaw(_pctToRaw(idlB));
            }
        }
    }
};