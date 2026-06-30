#include "sensor_task.h"
#include "../drivers/imu.h"
#include "../core/rtos_handles.h"
#include "../core/shared_data.h"
#include <Arduino.h>

void sensorTask(void* pvParam) {
    imu_init();
    Serial.println("[Sensor] Task started, IMU init done");

    for (;;) {
        ImuData d = imu_read();

        // Display task: queue (non-blocking, drop if full)
        xQueueSend(g_imu_queue, &d, 0);

        // BLE task: shared global protected by mutex
        if (xSemaphoreTake(g_imu_mutex, pdMS_TO_TICKS(5)) == pdTRUE) {
            g_imu_latest = d;
            xSemaphoreGive(g_imu_mutex);
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
