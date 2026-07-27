#pragma once
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include "config.h"

extern SystemConfig sysConfig;

struct SensorData {
    float humidity = -1, temperature = -1;
    int battery = -1;
    unsigned long lastUpdate = 0;
    bool found = false;

    bool isValid() { return (lastUpdate > 0 && (millis() - lastUpdate < 300000)); }
};

class BleSensorManager {
public:
    SensorData sensor1;
    SensorData sensor2;

    class MyCallbacks : public BLEAdvertisedDeviceCallbacks {
        BleSensorManager* _mgr;
    public:
        MyCallbacks(BleSensorManager* m) : _mgr(m) {}
        void onResult(BLEAdvertisedDevice dev) {
            String addr = dev.getAddress().toString().c_str();
            SensorData* sensor = nullptr;

            if (addr.equalsIgnoreCase(sysConfig.bleMac1)) sensor = &_mgr->sensor1;
            else if (addr.equalsIgnoreCase(sysConfig.bleMac2)) sensor = &_mgr->sensor2;
            else return; 

            uint8_t* raw = dev.getPayload();
            size_t len = dev.getPayloadLength();

            int i = 0;
            while (i < len) {
                uint8_t adLen = raw[i];
                if (adLen == 0 || i + adLen >= len) break;
                if (raw[i + 1] == 0x16) { 
                    uint16_t uuid = raw[i + 2] | (raw[i + 3] << 8);
                    if (uuid == 0x181A) { 
                        uint8_t* sData = &raw[i + 4];
                        uint8_t sLen = adLen - 3; 

                        if (sLen == 13) { 
                            sensor->temperature = ((sData[6] << 8) | sData[7]) / 10.0f;
                            sensor->humidity = sData[8];
                            sensor->battery = sData[9];
                            sensor->found = true;
                            sensor->lastUpdate = millis();
                        } 
                        else if (sLen == 15) { 
                            sensor->temperature = (sData[6] | (sData[7] << 8)) / 100.0f;
                            sensor->humidity = (sData[8] | (sData[9] << 8)) / 100.0f;
                            sensor->battery = sData[12];
                            sensor->found = true;
                            sensor->lastUpdate = millis();
                        }
                    }
                }
                i += adLen + 1; 
            }
        }
    };

    void init() { xTaskCreatePinnedToCore(bleTask, "BLE_Task", 4096, this, 1, NULL, 0); }

    static void bleTask(void* pvParameters) {
        BleSensorManager* instance = (BleSensorManager*)pvParameters;
        BLEDevice::init("");
        BLEScan* pBLEScan = BLEDevice::getScan();
        pBLEScan->setAdvertisedDeviceCallbacks(new MyCallbacks(instance));
        pBLEScan->setActiveScan(true);
        for (;;) {
            pBLEScan->start(5, false);
            pBLEScan->clearResults();
            vTaskDelay(pdMS_TO_TICKS(30000));
        }
    }
};

extern BleSensorManager bleSensors;