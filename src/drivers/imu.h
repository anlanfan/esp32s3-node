#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "../core/shared_data.h"

#define QMI8658_ADDR  0x6A  // SA0=1 on DNESP32S3B board

void imu_init();
ImuData imu_read();
