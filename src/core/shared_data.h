#pragma once
#include <stdint.h>

struct ImuData {
    float ax, ay, az;
    float gx, gy, gz;
    float roll, pitch, yaw;
    uint32_t timestamp;
};

extern ImuData g_imu_latest;
