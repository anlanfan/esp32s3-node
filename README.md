# ESP32-S3 Node

基于正点原子 **DNESP32S3B**（ESP32-S3-WROOM-1）的嵌入式传感器节点，集成 LCD 仪表盘、六轴 IMU 数据采集与 BLE 无线推送。

---

## 效果预览

| LCD 仪表盘 | BLE 数据推送（LightBlue） |
|:-----------:|:------------------------:|
| ![LCD Dashboard](docs/img/lcd_dashboard.jpg) | ![BLE Notify](docs/img/ble_notify.jpg) |

> 截图说明：左图为四宫格仪表盘实机效果；右图为 LightBlue App 接收 IMU JSON Notify 数据。

---

## 硬件

| 组件 | 型号 / 参数 |
|---|---|
| 主控 | ESP32-S3-WROOM-1（240 MHz，512 KB SRAM，16 MB Flash） |
| 开发板 | 正点原子 DNESP32S3B |
| 显示屏 | ST7789，240×320，8080 8-bit 并口 |
| IO 扩展 | XL9555，I2C（0x20），控制背光 / 蜂鸣器 |
| IMU | QMI8658A，六轴加速度计 + 陀螺仪，I2C（0x6A） |
| I2C 总线 | SDA = IO48，SCL = IO45（IMU / XL9555 共用） |

---

## 功能

### Phase 1 — LCD 仪表盘 ✅
- ST7789 通过 `esp_lcd_panel` IDF API 驱动（8080 并口，DMA）
- 竖屏 240×320，四宫格卡片布局
  - **左上**：芯片温度（橙色）
  - **右上**：空闲堆内存（绿色）
  - **左下**：IMU Roll 角（蓝色）
  - **右下**：IMU Pitch 角（蓝色）
- 顶栏：设备名 + 运行时长；底栏：LCD / WiFi / BLE / IMU 状态指示
- 局部刷新，无全屏重绘闪烁

### Phase 2 — IMU 数据采集 ✅
- QMI8658A 驱动（I2C，软件复位 + WHO_AM_I 校验）
- `sensorTask`（50 ms）→ FreeRTOS Queue → `displayTask`（150 ms）
- 互补滤波计算 Roll / Pitch；陀螺仪积分计算 Yaw（展示用）

### Phase 3 — BLE 推送 ✅
- BLE GATT Server，设备名 `ESP32-Node`
- 5 Hz Notify，JSON 格式：
  ```json
  {"roll":+12.3,"pitch":-4.5,"ax":0.01,"ay":-0.02,"az":0.98}
  ```
- `sensorTask` → `g_imu_latest`（Mutex 保护）→ `bleTask`
- 连接/断开自动更新状态栏 "BLE OK / BLE --"

### Phase 4 — Monitor Task 📋（计划中）
- 各任务堆栈水位监控（`uxTaskGetStackHighWaterMark`）
- `esp_task_wdt` 看门狗

---

## 软件架构

```
main.cpp
├── sensorTask   (priority 2, 50ms)   — IMU 采集
│     ├── → g_imu_queue              — Queue → displayTask
│     └── → g_imu_latest (mutex)     — 共享 → bleTask
├── displayTask  (priority 1, 150ms)  — LCD 刷新
└── bleTask      (priority 1, 200ms)  — BLE GATT Notify
```

---

## 构建与烧录

**环境**：PlatformIO + `espressif32 @ 6.3.2`（Arduino-ESP32 2.0.9 / IDF 4.4.4）

```bash
# 编译
pio run

# 烧录 + 监视串口
pio run -t upload && pio device monitor -b 115200
```

**串口启动日志（正常）**：
```
=== ESP32-S3 Node Boot ===
[IMU] WHO_AM_I=0x05 (expect 0x05)
[IMU] init OK
[Sensor] Task started, IMU init done
[BLE] Advertising: ESP32-Node
```

---

## 目录结构

```
ESP32_TEST/
├── include/
│   └── config.h          # 引脚定义、Task 配置
├── src/
│   ├── core/
│   │   ├── shared_data.h # ImuData 结构体、全局共享数据
│   │   └── rtos_handles.h# Queue / Mutex / 状态变量
│   ├── drivers/
│   │   ├── lcd.cpp/h     # ST7789 驱动
│   │   ├── imu.cpp/h     # QMI8658A 驱动
│   │   ├── xl9555.cpp/h  # IO 扩展器驱动
│   │   └── lcdfont.h     # ASCII 字库（12/16/24/32px）
│   ├── tasks/
│   │   ├── sensor_task.cpp/h
│   │   ├── display_task.cpp/h
│   │   └── ble_task.cpp/h
│   └── main.cpp
└── platformio.ini
```

---

## License

MIT
