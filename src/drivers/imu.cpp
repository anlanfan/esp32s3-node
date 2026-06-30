#include "imu.h"
#include <math.h>

#define REG_WHO_AM_I  0x00
#define REG_CTRL1     0x02
#define REG_CTRL2     0x03
#define REG_CTRL3     0x04
#define REG_CTRL5     0x06
#define REG_CTRL7     0x08
#define REG_STATUS0   0x2E  // register 46
#define REG_AX_L      0x35  // register 53
#define REG_RESET     0x60  // register 96

static void write_reg(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(QMI8658_ADDR);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
}

static uint8_t read_reg(uint8_t reg) {
    Wire.beginTransmission(QMI8658_ADDR);
    Wire.write(reg);
    Wire.endTransmission(false);
    Wire.requestFrom((uint8_t)QMI8658_ADDR, (uint8_t)1);
    return Wire.available() ? Wire.read() : 0xFF;
}

void imu_init() {
    Wire.begin(48, 45);
    vTaskDelay(pdMS_TO_TICKS(20));

    // Software reset
    write_reg(REG_RESET, 0xB0);
    vTaskDelay(pdMS_TO_TICKS(200));
    write_reg(REG_RESET, 0x00);
    vTaskDelay(pdMS_TO_TICKS(10));

    // WHO_AM_I diagnostic
    uint8_t who = read_reg(REG_WHO_AM_I);
    Serial.printf("[IMU] WHO_AM_I=0x%02X (expect 0x05)\n", who);
    if (who != 0x05) {
        Serial.println("[IMU] ERROR: device not found, check wiring/address");
        return;
    }

    // I2C interface select
    write_reg(REG_CTRL1, 0x60);
    // Disable all sensors first
    write_reg(REG_CTRL7, 0x00);
    vTaskDelay(pdMS_TO_TICKS(5));

    // Acc: ±8g, 500Hz (range=0x20, odr=0x04)
    write_reg(REG_CTRL2, 0x24);
    // Gyro: ±512dps, 500Hz (range=0x50, odr=0x04)
    write_reg(REG_CTRL3, 0x54);
    // Enable LPF for acc (mode3) and gyro (mode3)
    write_reg(REG_CTRL5, 0x77);
    vTaskDelay(pdMS_TO_TICKS(5));

    // Enable ACC + GYRO
    write_reg(REG_CTRL7, 0x03);
    vTaskDelay(pdMS_TO_TICKS(20));

    Serial.println("[IMU] init OK");
}

ImuData imu_read() {
    ImuData d = {};

    // Check data ready (Status0 bit0=ACC ready, bit1=GYRO ready)
    uint8_t status = read_reg(REG_STATUS0);
    if ((status & 0x03) == 0) {
        Serial.printf("[IMU] data not ready, Status0=0x%02X\n", status);
        return d;
    }

    Wire.beginTransmission(QMI8658_ADDR);
    Wire.write(REG_AX_L);
    Wire.endTransmission(false);
    uint8_t n = Wire.requestFrom((uint8_t)QMI8658_ADDR, (uint8_t)12);
    if (n < 12) {
        Serial.printf("[IMU] requestFrom got %d/12 bytes\n", n);
        return d;
    }

    uint8_t buf[12];
    for (int i = 0; i < 12; i++) {
        buf[i] = Wire.read();
    }

    int16_t raw_ax = (int16_t)((buf[1] << 8) | buf[0]);
    int16_t raw_ay = (int16_t)((buf[3] << 8) | buf[2]);
    int16_t raw_az = (int16_t)((buf[5] << 8) | buf[4]);
    int16_t raw_gx = (int16_t)((buf[7] << 8) | buf[6]);
    int16_t raw_gy = (int16_t)((buf[9] << 8) | buf[8]);
    int16_t raw_gz = (int16_t)((buf[11] << 8) | buf[10]);

    // ±8g → sensitivity 1/4096 g/LSB
    d.ax = raw_ax / 4096.0f;
    d.ay = raw_ay / 4096.0f;
    d.az = raw_az / 4096.0f;
    // ±512dps → sensitivity 1/64 dps/LSB
    d.gx = raw_gx / 64.0f;
    d.gy = raw_gy / 64.0f;
    d.gz = raw_gz / 64.0f;
    d.timestamp = millis();

    d.roll  = atan2f(d.ay, d.az) * 57.3f;
    d.pitch = atan2f(-d.ax, sqrtf(d.ay * d.ay + d.az * d.az)) * 57.3f;

    // Yaw via gyro-Z integration (drifts over time, no magnetometer)
    static float s_yaw = 0.0f;
    static uint32_t s_last_ms = 0;
    if (s_last_ms != 0) {
        float dt = (d.timestamp - s_last_ms) / 1000.0f;
        if (dt > 0.0f && dt < 0.5f) {
            s_yaw += d.gz * dt;
            if (s_yaw >  180.0f) s_yaw -= 360.0f;
            if (s_yaw < -180.0f) s_yaw += 360.0f;
        }
    }
    s_last_ms = d.timestamp;
    d.yaw = s_yaw;

    return d;
}
