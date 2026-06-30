#pragma once

// LCD 引脚（DNESP32S3B 8080并口）
#define PIN_LCD_CS    1
#define PIN_LCD_RS    2
#define PIN_LCD_WR   42
#define PIN_LCD_RD   41
#define PIN_LCD_D0   40
#define PIN_LCD_D1   39
#define PIN_LCD_D2   38
#define PIN_LCD_D3   12
#define PIN_LCD_D4   11
#define PIN_LCD_D5   10
#define PIN_LCD_D6    9
#define PIN_LCD_D7   46
#define PIN_LCD_BL   -1      // 由 XL9555 IO扩展器控制，暂不直接操作

// IMU 引脚
#define PIN_IMU_SCL  45      // IIC_SCL
#define PIN_IMU_SDA  48      // IIC_SDA

// Task 配置
#define TASK_DISPLAY_STACK  8192
#define TASK_DISPLAY_PRIO   1
#define TASK_BLE_STACK      8192
#define TASK_BLE_PRIO       1
