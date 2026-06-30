#include <Arduino.h>
#include "tasks/display_task.h"
#include "tasks/sensor_task.h"
#include "tasks/ble_task.h"
#include "core/rtos_handles.h"
#include "core/shared_data.h"
#include "config.h"

QueueHandle_t     g_imu_queue;
SemaphoreHandle_t g_imu_mutex;
ImuData           g_imu_latest  = {};
volatile bool     g_ble_connected = false;

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("=== ESP32-S3 Node Boot ===");

    g_imu_queue = xQueueCreate(5, sizeof(ImuData));
    g_imu_mutex = xSemaphoreCreateMutex();

    xTaskCreate(sensorTask,  "Sensor",  4096,              NULL, 2,               NULL);
    xTaskCreate(displayTask, "Display", TASK_DISPLAY_STACK, NULL, TASK_DISPLAY_PRIO, NULL);
    xTaskCreate(bleTask,     "BLE",     TASK_BLE_STACK,    NULL, TASK_BLE_PRIO,   NULL);
}

void loop() {
    vTaskDelay(portMAX_DELAY);
}
