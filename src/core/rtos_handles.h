#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

extern QueueHandle_t     g_imu_queue;
extern SemaphoreHandle_t g_imu_mutex;
extern volatile bool     g_ble_connected;
