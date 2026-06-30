#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "xl9555.h"
#include "driver/gpio.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"

/* 背光控制（经 XL9555 IO0_7） */
#define LCD_BL(x)   do { xl9555_pin_write(LCD_BL_IO, (x) ? 1 : 0); } while(0)

/* GPIO 引脚定义 */
#define LCD_NUM_CS      GPIO_NUM_1
#define LCD_NUM_DC      GPIO_NUM_2
#define LCD_NUM_RD      GPIO_NUM_41
#define LCD_NUM_WR      GPIO_NUM_42
#define LCD_NUM_RST     GPIO_NUM_NC

#define GPIO_LCD_D0     GPIO_NUM_40
#define GPIO_LCD_D1     GPIO_NUM_39
#define GPIO_LCD_D2     GPIO_NUM_38
#define GPIO_LCD_D3     GPIO_NUM_12
#define GPIO_LCD_D4     GPIO_NUM_11
#define GPIO_LCD_D5     GPIO_NUM_10
#define GPIO_LCD_D6     GPIO_NUM_9
#define GPIO_LCD_D7     GPIO_NUM_46

/* 常用颜色值（RGB565） */
#define WHITE       0xFFFF
#define BLACK       0x0000
#define RED         0xF800
#define GREEN       0x07E0
#define BLUE        0x001F
#define MAGENTA     0xF81F
#define YELLOW      0xFFE0
#define CYAN        0x07FF
#define BROWN       0xBC40
#define BRRED       0xFC07
#define GRAY        0x8430
#define DARKBLUE    0x01CF
#define LIGHTBLUE   0x7D7C
#define GRAYBLUE    0x5458
#define LIGHTGREEN  0x841F
#define LGRAY       0xC618
#define LGRAYBLUE   0xA651
#define LBBLUE      0x2B12

/* LCD 信息结构体 */
typedef struct {
    uint16_t width;
    uint16_t height;
    uint16_t pwidth;
    uint16_t pheight;
    uint8_t  dir;
    uint16_t wramcmd;
    uint16_t setxcmd;
    uint16_t setycmd;
    uint16_t wr;
    uint16_t cs;
    uint16_t dc;
    uint16_t rd;
} lcd_obj_t;

/* LCD 配置结构体（供 LVGL 回调使用） */
typedef struct {
    void *user_ctx;
    esp_lcd_panel_io_color_trans_done_cb_t notify_flush_ready;
} lcd_cfg_t;

extern lcd_obj_t lcd_dev;
extern esp_lcd_panel_handle_t panel_handle;
extern uint32_t g_back_color;

void lcd_init(lcd_cfg_t lcd_config);
void lcd_clear(uint16_t color);
void lcd_display_dir(uint8_t dir);
void lcd_draw_point(uint16_t x, uint16_t y, uint16_t color);
void lcd_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t color);
void lcd_color_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *color);
void lcd_draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void lcd_draw_hline(uint16_t x, uint16_t y, uint16_t len, uint16_t color);
void lcd_draw_circle(uint16_t x0, uint16_t y0, uint8_t r, uint16_t color);
void lcd_draw_rectangle(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void lcd_show_char(uint16_t x, uint16_t y, char chr, uint8_t size, uint8_t mode, uint16_t color);
void lcd_show_num(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size, uint16_t color);
void lcd_show_xnum(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size, uint8_t mode, uint16_t color);
void lcd_show_string(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t size, char *p, uint16_t color);
void lcd_app_show_mono_icos(uint16_t x, uint16_t y, uint8_t width, uint8_t height, uint8_t *icosbase, uint16_t color, uint16_t bkcolor);
