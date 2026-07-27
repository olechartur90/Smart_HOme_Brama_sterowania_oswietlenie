#pragma once
#include <Arduino.h>

// --- BEZPIECZNA KONFIGURACJA PINÓW (ESP32-S3) ---
#define PIN_LED_GARAGE       16 // Oświetlenie garaż (Mosfet / PWM)
#define PIN_LED_ENTRY        17 // Oświetlenie wejście/schody (Mosfet / PWM)
#define PIN_FAN_LAUNDRY      18 // Wentylator pralnia (Przekaźnik)
#define PIN_FAN_BATHROOM     22 // Wentylator łazienka (Przekaźnik)
#define PIN_SENSOR_DOOR_DOWN 14 // Dolny kontaktron Satel (Brama zamknięta)
#define PIN_SENSOR_DOOR_UP   5  // Górny kontaktron Satel (ZMIENIONO Z 26 NA BEZPIECZNE GPIO 5)
#define PIN_RELAY_DOOR       4  // Przekaźnik bramy (styk bezpotencjałowy)
#define PIN_RF_RX            6  // Odbiornik 433MHz DATA (ZMIENIONO Z 27 NA BEZPIECZNE GPIO 6)

#define AP_SSID "ESP32-Garaz-Setup"
#define AP_PASSWORD "12345678"

#define LEDC_FREQ_HZ      5000
#define LEDC_RESOLUTION   12
#define LEDC_MAX          4095

enum LightEffect { EFFECT_FADE, EFFECT_INSTANT, EFFECT_PULSE, EFFECT_WAVE };
enum FanMode { FAN_AUTO, FAN_TIMER, FAN_SCHEDULE, FAN_OFF };

struct ZoneProfile {
    String timeFrom = "18:00";
    String timeTo = "00:00";
    int activeBrightness = 70;
    int idleBrightness = 20;
};

struct ZoneConfig {
    ZoneProfile prof1;
    ZoneProfile prof2;
    int holdTime = 60;
    int fadeInTime = 1000;
    int fadeOutTime = 2000;
    bool enabled = true;
    LightEffect effect = EFFECT_FADE;
    unsigned long rfCode = 0;
};

struct FanConfig {
    String name;
    FanMode mode = FAN_AUTO;
    float humidityMax = 75.0f;
    float humidityThreshold = 65.0f;
    float hysUpper = 2.0f; 
    float hysLower = 2.0f; 
    int runTime = 600; 
    String scheduleOn = "06:00"; 
    String scheduleOff = "22:00";
};

struct SystemConfig {
    char ssid[64] = "";
    char password[64] = "";
    char bleMac1[18] = "";
    char bleMac2[18] = "";
    char bleDesc1[32] = "Pralnia";
    char bleDesc2[32] = "Lazienka";
    char name1[32] = "Garaz";
    char name2[32] = "Wejscie";
    
    // Auto-zamykanie bramy
    char autoCloseTime[6] = "21:00";
    bool autoCloseEnabled = false;
};