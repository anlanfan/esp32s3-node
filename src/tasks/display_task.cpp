#include "display_task.h"
#include <Arduino.h>
#include <math.h>
#include "esp_system.h"
#include "../drivers/lcd.h"
#include "../drivers/xl9555.h"
#include "../core/rtos_handles.h"
#include "../core/shared_data.h"

// ── Color palette ────────────────────────────────────────────────────────────
#define UI_BAR_BG   0x1082U  // dark blue-gray header/footer
#define UI_DIVIDER  0x4208U  // dark gray grid lines
#define UI_LABEL    0x7BEFU  // medium gray card labels
#define UI_ORANGE   0xFD20U  // orange for temperature
// WHITE, BLACK, GREEN, BLUE defined in lcd.h

// ── Layout constants (portrait 240×320) ──────────────────────────────────────
#define SCR_W   240
#define SCR_H   320
#define TOP_H   24      // top bar height
#define BOT_Y   292     // bottom bar top edge
#define GRID_Y  25      // grid start (TOP_H + 1)
#define ROW2_Y  158     // 2nd card row: GRID_Y + (BOT_Y-GRID_Y)/2
#define MID_X   120     // vertical grid divider

extern uint32_t g_back_color;

// ── Helpers ──────────────────────────────────────────────────────────────────

static void vline(uint16_t x, uint16_t y0, uint16_t y1, uint16_t color) {
    lcd_fill(x, y0, x + 1, y1, color);
}

// Clear value+unit zone and redraw.
// Within each card (height 133/134 px):
//   label drawn once at  yc+38 (12px, static)
//   value redrawn at     yc+56 (24px)
//   unit  redrawn at     yc+84 (12px)
//   clear zone:    [xc+4, yc+54] → [xc+116, yc+98)
static void card_update(uint16_t xc, uint16_t yc,
                        const char *val, const char *unit, uint16_t color) {
    lcd_fill(xc + 4, yc + 54, xc + 116, yc + 98, BLACK);
    lcd_show_string(xc + 8, yc + 56, 104, 24, 24, (char*)val,  color);
    lcd_show_string(xc + 8, yc + 84, 104, 12, 12, (char*)unit, color);
}

static void update_time(uint32_t s) {
    char buf[14];
    snprintf(buf, sizeof(buf), "UP %02lu:%02lu:%02lu",
             (unsigned long)(s / 3600),
             (unsigned long)((s % 3600) / 60),
             (unsigned long)(s % 60));
    lcd_fill(100, 1, SCR_W, TOP_H, UI_BAR_BG);
    lcd_show_string(104, 4, 132, 16, 16, buf, WHITE);
}

// ── Static skeleton (drawn once on boot) ─────────────────────────────────────

static void ui_draw_skeleton() {
    lcd_clear(BLACK);
    g_back_color = BLACK;  // text functions use this as background pixel color

    // Top bar
    lcd_fill(0, 0, SCR_W, TOP_H, UI_BAR_BG);
    lcd_show_string(6, 4, 80, 16, 16, (char*)"NODE-S3", WHITE);
    lcd_draw_hline(0, TOP_H, SCR_W, UI_DIVIDER);

    // Card labels (12px gray, vertically centered within each 133px card)
    lcd_show_string(8,         GRID_Y + 38, 104, 12, 12, (char*)"CHIP TEMP", UI_LABEL);
    lcd_show_string(MID_X + 8, GRID_Y + 38, 104, 12, 12, (char*)"FREE HEAP", UI_LABEL);
    lcd_show_string(8,         ROW2_Y + 38, 104, 12, 12, (char*)"IMU ROLL",  UI_LABEL);
    lcd_show_string(MID_X + 8, ROW2_Y + 38, 104, 12, 12, (char*)"IMU PITCH", UI_LABEL);

    // Grid dividers
    lcd_draw_hline(0, ROW2_Y, SCR_W, UI_DIVIDER);  // horizontal mid-line
    vline(MID_X, GRID_Y, BOT_Y, UI_DIVIDER);        // vertical mid-line

    // Bottom status bar
    lcd_fill(0, BOT_Y, SCR_W, SCR_H, UI_BAR_BG);
    lcd_draw_hline(0, BOT_Y, SCR_W, UI_DIVIDER);
    // 4 status slots, 60px each (font 12px = 6px/char)
    lcd_show_string(12,  BOT_Y + 8, 48, 12, 12, (char*)"LCD OK",  GREEN);
    lcd_show_string(69,  BOT_Y + 8, 42, 12, 12, (char*)"WiFi --", UI_DIVIDER);
    lcd_show_string(132, BOT_Y + 8, 36, 12, 12, (char*)"BLE --",  UI_DIVIDER);
    lcd_show_string(192, BOT_Y + 8, 42, 12, 12, (char*)"IMU --",  UI_DIVIDER);
    // Slot dividers (short vertical lines inside bottom bar)
    vline(60,  BOT_Y + 4, SCR_H, UI_DIVIDER);
    vline(120, BOT_Y + 4, SCR_H, UI_DIVIDER);
    vline(180, BOT_Y + 4, SCR_H, UI_DIVIDER);
}

static void imu_status_ok() {
    lcd_fill(182, BOT_Y + 1, SCR_W, SCR_H, UI_BAR_BG);
    lcd_show_string(192, BOT_Y + 8, 42, 12, 12, (char*)"IMU OK", GREEN);
}

static void ble_status_update(bool connected) {
    // BLE slot: x=60..119 in bottom bar
    lcd_fill(62, BOT_Y + 1, 119, SCR_H, UI_BAR_BG);
    lcd_show_string(69, BOT_Y + 8, 42, 12, 12,
        connected ? (char*)"BLE OK" : (char*)"BLE --",
        connected ? GREEN : UI_DIVIDER);
}

// ── Task ─────────────────────────────────────────────────────────────────────

void displayTask(void* pvParam) {
    xl9555_init();
    lcd_cfg_t cfg = {nullptr, nullptr};
    lcd_init(cfg);
    ui_draw_skeleton();

    float    last_temp  = -999.0f;
    uint32_t last_heap  = 0xFFFFFFFFU;
    float    last_roll  = -999.0f;
    float    last_pitch = -999.0f;
    uint32_t last_s     = 0xFFFFFFFFU;
    bool     imu_ok          = false;
    bool     last_ble_state  = false;

    char buf[24];
    for (;;) {
        uint32_t s    = millis() / 1000;
        float    temp = temperatureRead();
        uint32_t heap = esp_get_free_heap_size() / 1024;

        // Top bar: uptime string, update every second
        if (s != last_s) {
            update_time(s);
            last_s = s;
        }

        // Top-left card: chip temperature (orange)
        if (fabsf(temp - last_temp) >= 0.1f) {
            snprintf(buf, sizeof(buf), "%.1f", temp);
            card_update(0, GRID_Y, buf, "C", UI_ORANGE);
            last_temp = temp;
        }

        // Top-right card: free heap (green)
        if (heap != last_heap) {
            snprintf(buf, sizeof(buf), "%lu", (unsigned long)heap);
            card_update(MID_X, GRID_Y, buf, "KB", GREEN);
            last_heap = heap;
        }

        // Bottom cards: IMU roll/pitch (blue)
        ImuData d;
        if (xQueueReceive(g_imu_queue, &d, pdMS_TO_TICKS(50))) {
            if (!imu_ok) { imu_status_ok(); imu_ok = true; }

        // BLE status: update on state change
        bool ble_now = g_ble_connected;
        if (ble_now != last_ble_state) {
            ble_status_update(ble_now);
            last_ble_state = ble_now;
        }

            if (fabsf(d.roll  - last_roll)  >= 0.2f) {
                snprintf(buf, sizeof(buf), "%+.1f", d.roll);
                card_update(0, ROW2_Y, buf, "deg", BLUE);
                last_roll = d.roll;
            }
            if (fabsf(d.pitch - last_pitch) >= 0.2f) {
                snprintf(buf, sizeof(buf), "%+.1f", d.pitch);
                card_update(MID_X, ROW2_Y, buf, "deg", BLUE);
                last_pitch = d.pitch;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(150));
    }
}
