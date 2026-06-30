#include "xl9555.h"

static uint16_t g_xl9555_val = 0;

void xl9555_init() {
    Wire.begin(XL9555_SDA, XL9555_SCL);
    delay(10);

    uint8_t err;

    // 先写输出寄存器：IO0_3(BEEP)=1 保持三极管截止，其余低电平
    // PNP 三极管：HIGH=截止(静音) LOW=导通(响)
    Wire.beginTransmission(XL9555_ADDR);
    Wire.write(0x02);
    Wire.write(0x04);  // IO0_2(BEEP)=HIGH → PNP Q2 截止 → 蜂鸣器静音
    err = Wire.endTransmission();
    Serial.printf("[XL9555] write output port0: err=%d\n", err);

    Wire.beginTransmission(XL9555_ADDR);
    Wire.write(0x03);
    Wire.write(0x00);              // port1 全低
    err = Wire.endTransmission();
    Serial.printf("[XL9555] write output port1: err=%d\n", err);

    // 配置为输出
    Wire.beginTransmission(XL9555_ADDR);
    Wire.write(0x06);
    Wire.write(0x00);
    err = Wire.endTransmission();
    Serial.printf("[XL9555] config port0 output: err=%d\n", err);

    Wire.beginTransmission(XL9555_ADDR);
    Wire.write(0x07);
    Wire.write(0x00);
    err = Wire.endTransmission();
    Serial.printf("[XL9555] config port1 output: err=%d\n", err);

    g_xl9555_val = 0x0004;  // IO0_2(BEEP) 默认 HIGH（蜂鸣器静音）

    // 回读确认
    uint8_t out0 = xl9555_read(0x02);
    uint8_t cfg0 = xl9555_read(0x06);
    uint8_t in0  = xl9555_read(0x00);
    Serial.printf("[XL9555] readback: out0=0x%02X cfg0=0x%02X in0=0x%02X\n", out0, cfg0, in0);
    // 期望: out0=0x04 cfg0=0x00 in0 bit2=1 → IO0_2=HIGH → 蜂鸣器静音
}

void xl9555_write(uint16_t val) {
    g_xl9555_val = val;
    Wire.beginTransmission(XL9555_ADDR);
    Wire.write(0x02);           // output port 0
    Wire.write(val & 0xFF);     // port 0 低8位
    Wire.endTransmission();
    Wire.beginTransmission(XL9555_ADDR);
    Wire.write(0x03);           // output port 1
    Wire.write((val >> 8) & 0xFF); // port 1 高8位
    Wire.endTransmission();
}

uint8_t xl9555_read(uint8_t reg) {
    Wire.beginTransmission(XL9555_ADDR);
    Wire.write(reg);
    Wire.endTransmission(false);
    Wire.requestFrom((uint8_t)XL9555_ADDR, (uint8_t)1);
    return Wire.available() ? Wire.read() : 0xFF;
}

void xl9555_pin_set(uint16_t pin, bool val) {
    if (val) g_xl9555_val |= pin;
    else     g_xl9555_val &= ~pin;
    xl9555_write(g_xl9555_val);
}

void xl9555_pin_write(uint16_t pin, bool val) {
    xl9555_pin_set(pin, val);
}
