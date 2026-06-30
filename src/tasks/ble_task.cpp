#include "ble_task.h"
#include "../core/rtos_handles.h"
#include "../core/shared_data.h"
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define BLE_DEVICE_NAME  "ESP32-Node"
#define SERVICE_UUID     "12345678-1234-5678-1234-56789abcdef0"
#define IMU_CHAR_UUID    "12345678-1234-5678-1234-56789abcdef1"

static BLECharacteristic* s_imu_char = nullptr;

class ServerCallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer*) override {
        g_ble_connected = true;
        Serial.println("[BLE] Client connected");
    }
    void onDisconnect(BLEServer*) override {
        g_ble_connected = false;
        Serial.println("[BLE] Client disconnected, restarting advertising");
        BLEDevice::startAdvertising();
    }
};

void bleTask(void* pvParam) {
    BLEDevice::init(BLE_DEVICE_NAME);
    BLEDevice::setMTU(185);

    BLEServer* server = BLEDevice::createServer();
    server->setCallbacks(new ServerCallbacks());

    BLEService* svc = server->createService(SERVICE_UUID);

    s_imu_char = svc->createCharacteristic(
        IMU_CHAR_UUID,
        BLECharacteristic::PROPERTY_NOTIFY
    );
    s_imu_char->addDescriptor(new BLE2902());

    svc->start();

    BLEAdvertising* adv = BLEDevice::getAdvertising();
    adv->addServiceUUID(SERVICE_UUID);
    adv->setScanResponse(true);
    BLEDevice::startAdvertising();

    Serial.println("[BLE] Advertising: " BLE_DEVICE_NAME);

    char json[128];
    for (;;) {
        if (g_ble_connected) {
            ImuData d = {};
            if (xSemaphoreTake(g_imu_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
                d = g_imu_latest;
                xSemaphoreGive(g_imu_mutex);
            }

            int len = snprintf(json, sizeof(json),
                "{\"roll\":%+.1f,\"pitch\":%+.1f,\"ax\":%.2f,\"ay\":%.2f,\"az\":%.2f}",
                d.roll, d.pitch, d.ax, d.ay, d.az);

            s_imu_char->setValue((uint8_t*)json, len);
            s_imu_char->notify();
        }
        vTaskDelay(pdMS_TO_TICKS(200));  // 5Hz
    }
}
