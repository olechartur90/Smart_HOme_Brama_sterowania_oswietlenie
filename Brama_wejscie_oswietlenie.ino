#define FIRMWARE_VERSION "10.0"

#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <time.h>
#include "config.h"
#include "led_zone.h"
#include "fan_control.h"
#include "ble_sensor.h"
#include "rf_sensor.h"
#include "door_control.h"
// Usunięto: #include "mqtt_client.h"
#include "web_server.h"

AsyncWebServer server(80); 
AsyncWebSocket ws("/ws");
Preferences    preferences;

LedZone        zoneGarage;
LedZone        zoneEntry;
FanControl     fanLaundry;
FanControl     fanBathroom;
BleSensorManager bleSensors;
RfManager      rfManager;
DoorControl      garageDoor;
// Usunięto instancję MqttManager mqttClient;
SystemConfig    sysConfig;

unsigned long _saveScheduled = 0; 
unsigned long _lastStatusTime = 0;

void scheduleSave() { _saveScheduled = millis() + 3000; }

void loadConfig() {
    preferences.begin("smarthome", true); 

    strlcpy(sysConfig.bleDesc1, preferences.getString("n_l", "Pralnia").c_str(), 32);
    strlcpy(sysConfig.bleDesc2, preferences.getString("n_b", "Lazienka").c_str(), 32);
    strlcpy(sysConfig.name1, preferences.getString("n_g", "Garaz").c_str(), 32);
    strlcpy(sysConfig.name2, preferences.getString("n_e", "Wejscie").c_str(), 32);
    strlcpy(sysConfig.ssid, preferences.getString("ssid", "").c_str(), 64);
    strlcpy(sysConfig.password, preferences.getString("pass", "").c_str(), 64);
    strlcpy(sysConfig.bleMac1, preferences.getString("m1", "").c_str(), 18);
    strlcpy(sysConfig.bleMac2, preferences.getString("m2", "").c_str(), 18);
    
    strlcpy(sysConfig.autoCloseTime, preferences.getString("a_time", "21:00").c_str(), 6);
    sysConfig.autoCloseEnabled = preferences.getBool("a_en", false);

    zoneGarage.config.rfCode            = preferences.getULong("g_rf", 0);
    zoneGarage.config.effect            = (LightEffect)preferences.getInt("g_eff", 0);
    zoneGarage.config.holdTime          = preferences.getInt("g_hld", 60);
    zoneGarage.config.fadeInTime        = preferences.getInt("g_fin", 1000);
    zoneGarage.config.fadeOutTime       = preferences.getInt("g_fout", 2000);
    zoneGarage.config.prof1.activeBrightness = preferences.getInt("g_p1_act", 70);
    zoneGarage.config.prof1.idleBrightness   = preferences.getInt("g_p1_idl", 20);
    zoneGarage.config.prof1.timeFrom         = preferences.getString("g_p1_f", "18:00");
    zoneGarage.config.prof1.timeTo           = preferences.getString("g_p1_t", "00:00");
    zoneGarage.config.prof2.activeBrightness = preferences.getInt("g_p2_act", 40);
    zoneGarage.config.prof2.idleBrightness   = preferences.getInt("g_p2_idl", 0);
    zoneGarage.config.prof2.timeFrom         = preferences.getString("g_p2_f", "00:01");
    zoneGarage.config.prof2.timeTo           = preferences.getString("g_p2_t", "07:00");

    zoneEntry.config.rfCode             = preferences.getULong("e_rf", 0);
    zoneEntry.config.effect             = (LightEffect)preferences.getInt("e_eff", 0);
    zoneEntry.config.holdTime           = preferences.getInt("e_hld", 60);
    zoneEntry.config.fadeInTime         = preferences.getInt("e_fin", 1000);
    zoneEntry.config.fadeOutTime        = preferences.getInt("e_fout", 2000);
    zoneEntry.config.prof1.activeBrightness  = preferences.getInt("e_p1_act", 70);
    zoneEntry.config.prof1.idleBrightness    = preferences.getInt("e_p1_idl", 20);
    zoneEntry.config.prof1.timeFrom          = preferences.getString("e_p1_f", "18:00");
    zoneEntry.config.prof1.timeTo            = preferences.getString("e_p1_t", "00:00");
    zoneEntry.config.prof2.activeBrightness  = preferences.getInt("e_p2_act", 40);
    zoneEntry.config.prof2.idleBrightness    = preferences.getInt("e_p2_idl", 0);
    zoneEntry.config.prof2.timeFrom          = preferences.getString("e_p2_f", "00:01");
    zoneEntry.config.prof2.timeTo            = preferences.getString("e_p2_t", "07:00");

    fanLaundry.config.humidityMax       = preferences.getFloat("l_hMax", 75.0);
    fanLaundry.config.humidityThreshold = preferences.getFloat("l_hMin", 65.0);
    fanLaundry.config.hysUpper          = preferences.getFloat("l_hysU", 2.0);
    fanLaundry.config.hysLower          = preferences.getFloat("l_hysL", 2.0);

    fanBathroom.config.humidityMax      = preferences.getFloat("b_hMax", 75.0);
    fanBathroom.config.humidityThreshold = preferences.getFloat("b_hMin", 65.0);
    fanBathroom.config.hysUpper         = preferences.getFloat("b_hysU", 2.0);
    fanBathroom.config.hysLower         = preferences.getFloat("b_hysL", 2.0);

    preferences.end(); 
}

void saveConfig() {
    preferences.begin("smarthome", false); 

    preferences.putString("n_l", sysConfig.bleDesc1);
    preferences.putString("n_b", sysConfig.bleDesc2);
    preferences.putString("n_g", sysConfig.name1);
    preferences.putString("n_e", sysConfig.name2);
    preferences.putString("ssid", sysConfig.ssid);
    preferences.putString("pass", sysConfig.password);
    preferences.putString("m1", sysConfig.bleMac1);
    preferences.putString("m2", sysConfig.bleMac2);
    
    preferences.putString("a_time", sysConfig.autoCloseTime);
    preferences.putBool("a_en", sysConfig.autoCloseEnabled);

    preferences.putULong("g_rf", zoneGarage.config.rfCode);
    preferences.putInt("g_eff", zoneGarage.config.effect);
    preferences.putInt("g_hld", zoneGarage.config.holdTime);
    preferences.putInt("g_fin", zoneGarage.config.fadeInTime);
    preferences.putInt("g_fout", zoneGarage.config.fadeOutTime);
    preferences.putInt("g_p1_act", zoneGarage.config.prof1.activeBrightness);
    preferences.putInt("g_p1_idl", zoneGarage.config.prof1.idleBrightness);
    preferences.putString("g_p1_f", zoneGarage.config.prof1.timeFrom);
    preferences.putString("g_p1_t", zoneGarage.config.prof1.timeTo);
    preferences.putInt("g_p2_act", zoneGarage.config.prof2.activeBrightness);
    preferences.putInt("g_p2_idl", zoneGarage.config.prof2.idleBrightness);
    preferences.putString("g_p2_f", zoneGarage.config.prof2.timeFrom);
    preferences.putString("g_p2_t", zoneGarage.config.prof2.timeTo);

    preferences.putULong("e_rf", zoneEntry.config.rfCode);
    preferences.putInt("e_eff", zoneEntry.config.effect);
    preferences.putInt("e_hld", zoneEntry.config.holdTime);
    preferences.putInt("e_fin", zoneEntry.config.fadeInTime);
    preferences.putInt("e_fout", zoneEntry.config.fadeOutTime);
    preferences.putInt("e_p1_act", zoneEntry.config.prof1.activeBrightness);
    preferences.putInt("e_p1_idl", zoneEntry.config.prof1.idleBrightness);
    preferences.putString("e_p1_f", zoneEntry.config.prof1.timeFrom);
    preferences.putString("e_p1_t", zoneEntry.config.prof1.timeTo);
    preferences.putInt("e_p2_act", zoneEntry.config.prof2.activeBrightness);
    preferences.putInt("e_p2_idl", zoneEntry.config.prof2.idleBrightness);
    preferences.putString("e_p2_f", zoneEntry.config.prof2.timeFrom);
    preferences.putString("e_p2_t", zoneEntry.config.prof2.timeTo);

    preferences.putFloat("l_hMax", fanLaundry.config.humidityMax);
    preferences.putFloat("l_hMin", fanLaundry.config.humidityThreshold);
    preferences.putFloat("l_hysU", fanLaundry.config.hysUpper);
    preferences.putFloat("l_hysL", fanLaundry.config.hysLower);
    preferences.putFloat("b_hMax", fanBathroom.config.humidityMax);
    preferences.putFloat("b_hMin", fanBathroom.config.humidityThreshold);
    preferences.putFloat("b_hysU", fanBathroom.config.hysUpper);
    preferences.putFloat("b_hysL", fanBathroom.config.hysLower);

    preferences.end(); 
}

void handleFans() {
    if (bleSensors.sensor1.isValid()) {
        float h = bleSensors.sensor1.humidity;
        if (fanLaundry.config.mode == FAN_AUTO) {
            float startPoint = fanLaundry.config.humidityMax + fanLaundry.config.hysUpper;
            float stopPoint  = fanLaundry.config.humidityThreshold - fanLaundry.config.hysLower;
            if (h > startPoint && !fanLaundry.running) fanLaundry.startFan("AUTO: Wilgotnosc wysoka");
            else if (h < stopPoint && fanLaundry.running) fanLaundry.stopFan("AUTO: Wilgotnosc w normie");
        } else { fanLaundry.update(h); }
    } else {
        if (fanLaundry.config.mode == FAN_AUTO && fanLaundry.running) fanLaundry.stopFan("Failsafe: Brak odczytow");
        fanLaundry.update(-1); 
    }

    if (bleSensors.sensor2.isValid()) {
        float h = bleSensors.sensor2.humidity;
        if (fanBathroom.config.mode == FAN_AUTO) {
            float startPoint = fanBathroom.config.humidityMax + fanBathroom.config.hysUpper;
            float stopPoint  = fanBathroom.config.humidityThreshold - fanBathroom.config.hysLower;
            if (h > startPoint && !fanBathroom.running) fanBathroom.startFan("AUTO: Wilgotnosc wysoka");
            else if (h < stopPoint && fanBathroom.running) fanBathroom.stopFan("AUTO: Wilgotnosc w normie");
        } else { fanBathroom.update(h); }
    } else {
        if (fanBathroom.config.mode == FAN_AUTO && fanBathroom.running) fanBathroom.stopFan("Failsafe: Brak odczytow");
        fanBathroom.update(-1);
    }
}

void setup() {
    Serial.begin(115200);
    
    // INFO O WERSJI PRZY STARCIE
    Serial.println();
    Serial.print("=== START SYSTEMU | WERSJA FIRMWARE: ");
    Serial.print(FIRMWARE_VERSION);
    Serial.println(" ===");
    
    loadConfig(); 

    zoneGarage.init(PIN_LED_GARAGE, 1);
    zoneEntry.init(PIN_LED_ENTRY, 2);
    fanLaundry.init(PIN_FAN_LAUNDRY, "Wentylator 1");
    fanBathroom.init(PIN_FAN_BATHROOM, "Wentylator 2");
    garageDoor.init(PIN_RELAY_DOOR, PIN_SENSOR_DOOR_DOWN, PIN_SENSOR_DOOR_UP);

    WiFi.mode(WIFI_STA); 
    bool wifiConnected = false;

    if (strlen(sysConfig.ssid) > 0) {
        Serial.print("Laczenie z domowym WiFi: ");
        Serial.println(sysConfig.ssid);
        
        if (strlen(sysConfig.password) > 0) {
            WiFi.begin(sysConfig.ssid, sysConfig.password);
        } else {
            WiFi.begin(sysConfig.ssid);
        }
        
        int attempts = 0;
        while (WiFi.status() != WL_CONNECTED && attempts < 20) {
            delay(500);
            Serial.print(".");
            attempts++;
        }
        Serial.println();
        
        if (WiFi.status() == WL_CONNECTED) {
            wifiConnected = true;
            Serial.println("==================================================");
            Serial.print("SUKCES! Polaczono z routerem domowym: ");
            Serial.println(WiFi.SSID());
            Serial.print("Przydzielony adres IP ESP32 to: ");
            Serial.println(WiFi.localIP());
            Serial.println("==================================================");
        }
    }

    if (!wifiConnected) {
        Serial.println("Brak polaczenia z domowym WiFi. Uruchamiam AP...");
        
        WiFi.softAPdisconnect(true);
        delay(100);
        WiFi.mode(WIFI_AP);
        delay(100);
        
        // UTWORZENIE DYNAMICZNEJ NAZWY SIECI Z WERSJĄ KODU
        char currentApName[64];
        snprintf(currentApName, sizeof(currentApName), "%s_v%s", AP_SSID, FIRMWARE_VERSION);
        
        WiFi.softAP(currentApName, AP_PASSWORD);
        Serial.print("Nazwa sieci AP (SSID): ");
        Serial.println(currentApName);
        Serial.print("Adres IP trybu AP: ");
        Serial.println(WiFi.softAPIP());
    }

    configTime(3600, 3600, "pool.ntp.org", "time.nist.gov");

    setupServer(); 
    bleSensors.init(); 
    rfManager.init(PIN_RF_RX);
}

void loop() {
    zoneGarage.update();
    zoneEntry.update();
    garageDoor.update();
    handleFans();

    // AUTO-ZAMYKANIE NA NOC
    static int lastCheckedMinute = -1;
    struct tm timeinfo;
    if (sysConfig.autoCloseEnabled && getLocalTime(&timeinfo, 0) && timeinfo.tm_year >= 120) {
        if (timeinfo.tm_min != lastCheckedMinute) {
            lastCheckedMinute = timeinfo.tm_min;
            char nowTime[6];
            sprintf(nowTime, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
            
            if (strcmp(nowTime, sysConfig.autoCloseTime) == 0) {
                if (garageDoor.currentState != DOOR_CLOSED) {
                    Serial.println("[AUTO-ZAMYKANIE] Wybiła zadana godzina! Zamykam bramę.");
                    garageDoor.trigger();
                }
            }
        }
    }

    unsigned long incomingCode = rfManager.getValidCode();
    if (incomingCode > 0) {
        if (incomingCode == zoneGarage.config.rfCode) {
            zoneGarage.triggerMotion();
            Serial.println("RUCH (KERUI): Garaz");
        }
        if (incomingCode == zoneEntry.config.rfCode) {
            zoneEntry.triggerMotion();
            Serial.println("RUCH (KERUI): Wejscie");
        }
    }

    if (millis() - _lastStatusTime > 2000) {
        broadcastStatus();
        _lastStatusTime = millis();
    }

    if (_saveScheduled > 0 && millis() > _saveScheduled) {
        _saveScheduled = 0;
        saveConfig();
        Serial.println("[NVS] Zapisano ustawienia w tle.");
    }
    delay(5);
}