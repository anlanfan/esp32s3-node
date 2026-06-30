#pragma once
#include <Arduino.h>
#include <Wire.h>

#define XL9555_ADDR     0x20
#define XL9555_SDA      48
#define XL9555_SCL      45

// XL9555 IO 定义（对应原理图 IO EXPANDER）
#define LCD_BL_IO       0x0080   // IO0_7 背光
#define CTP_RST_IO      0x0040   // IO0_6 触摸屏复位（LOW=复位）
#define SPK_EN_IO       0x0020   // IO0_5 音频使能（LOW=关闭放大器）
#define KEY0_IO         0x0010   // IO0_4 按键0
#define KEY1_IO         0x0008   // IO0_3 按键1
#define BEEP_IO         0x0004   // IO0_2 蜂鸣器（HIGH=静音 LOW=响，PNP Q2 S8550）

void xl9555_init();
void xl9555_write(uint16_t val);
uint8_t  xl9555_read(uint8_t reg);
void xl9555_pin_set(uint16_t pin, bool val);
void xl9555_pin_write(uint16_t pin, bool val); // alias for xl9555_pin_set (used by lcd.h)
