#include "lcd.h"
#include "lcdfont.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_idf_version.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "LCD";
esp_lcd_panel_handle_t panel_handle = NULL;
uint32_t g_back_color = 0xFFFF;
lcd_obj_t lcd_dev;

void lcd_clear(uint16_t color)
{
    // Static buffer: I80 DMA is async; using a static avoids use-after-free
    static uint16_t s_line[320];
    uint16_t w = (lcd_dev.width <= 320) ? lcd_dev.width : 320;
    for (uint16_t i = 0; i < w; i++) s_line[i] = color;
    for (uint16_t y = 0; y < lcd_dev.height; y++) {
        esp_lcd_panel_draw_bitmap(panel_handle, 0, y, w, y + 1, s_line);
    }
}

void lcd_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t color)
{
    if (sx >= lcd_dev.width || sy >= lcd_dev.height || ex > lcd_dev.width || ey > lcd_dev.height || sx >= ex || sy >= ey) {
        ESP_LOGE(TAG, "Invalid fill area");
        return;
    }
    uint16_t width = ex - sx;
    uint16_t height = ey - sy;
    uint16_t *buffer = (uint16_t *)heap_caps_malloc(width * sizeof(uint16_t), MALLOC_CAP_INTERNAL);
    if (NULL == buffer) {
        ESP_LOGE(TAG, "Memory for bitmap is not enough");
        return;
    }
    for (uint16_t i = 0; i < width; i++) buffer[i] = color;
    for (uint16_t y = 0; y < height; y++) {
        // Fix: use ex as x_end (official code incorrectly passes 'width' here)
        esp_lcd_panel_draw_bitmap(panel_handle, sx, sy + y, ex, sy + y + 1, buffer);
    }
    heap_caps_free(buffer);
}

void lcd_color_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *color)
{
    if (sx >= lcd_dev.width || sy >= lcd_dev.height || ex > lcd_dev.width || ey > lcd_dev.height || sx >= ex || sy >= ey) {
        ESP_LOGE(TAG, "Invalid fill area");
        return;
    }
    uint16_t width = ex - sx + 1;
    uint16_t height = ey - sy + 1;
    uint32_t buf_index = 0;
    uint16_t *buffer = (uint16_t *)heap_caps_malloc(width * sizeof(uint16_t), MALLOC_CAP_INTERNAL);
    if (NULL == buffer) {
        ESP_LOGE(TAG, "Memory for bitmap is not enough");
        return;
    }
    for (uint16_t y_index = 0; y_index < height; y_index++) {
        for (uint16_t x_index = 0; x_index < width; x_index++) {
            buffer[x_index] = color[buf_index++];
        }
        esp_lcd_panel_draw_bitmap(panel_handle, sx, sy + y_index, ex, sy + 1 + y_index, buffer);
    }
    heap_caps_free(buffer);
}

void lcd_app_show_mono_icos(uint16_t x, uint16_t y, uint8_t width, uint8_t height, uint8_t *icosbase, uint16_t color, uint16_t bkcolor)
{
    uint16_t rsize = width / 8 + ((width % 8) ? 1 : 0);
    uint16_t x0 = x;
    uint8_t t = 0;
    for (uint16_t i = 0; i < rsize * height; i++) {
        uint8_t temp = icosbase[i];
        for (uint16_t j = 0; j < 8; j++) {
            lcd_draw_point(x, y, (temp & 0x80) ? color : bkcolor);
            temp <<= 1;
            x++;
            t++;
            if (t == width) { t = 0; x = x0; y++; break; }
        }
    }
}

void lcd_draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    int xerr = 0, yerr = 0;
    int delta_x = x2 - x1;
    int delta_y = y2 - y1;
    int row = x1, col = y1;
    int incx = (delta_x > 0) ? 1 : (delta_x == 0) ? 0 : (delta_x = -delta_x, -1);
    int incy = (delta_y > 0) ? 1 : (delta_y == 0) ? 0 : (delta_y = -delta_y, -1);
    int distance = (delta_x > delta_y) ? delta_x : delta_y;
    for (int t = 0; t <= distance + 1; t++) {
        lcd_draw_point(row, col, color);
        xerr += delta_x;
        yerr += delta_y;
        if (xerr > distance) { xerr -= distance; row += incx; }
        if (yerr > distance) { yerr -= distance; col += incy; }
    }
}

void lcd_draw_hline(uint16_t x, uint16_t y, uint16_t len, uint16_t color)
{
    if (len == 0 || x >= lcd_dev.width || y >= lcd_dev.height) return;
    uint16_t ex = (uint16_t)fmin((double)(lcd_dev.width - 1), (double)(x + len - 1));
    uint32_t w = ex - x + 1;
    static uint16_t s_hline[320];
    uint32_t draw_w = (w <= 320) ? w : 320;
    for (uint32_t i = 0; i < draw_w; i++) s_hline[i] = color;
    esp_lcd_panel_draw_bitmap(panel_handle, x, y, x + (int)draw_w, y + 1, s_hline);
}

void lcd_draw_rectangle(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    lcd_draw_line(x0, y0, x1, y0, color);
    lcd_draw_line(x0, y0, x0, y1, color);
    lcd_draw_line(x0, y1, x1, y1, color);
    lcd_draw_line(x1, y0, x1, y1, color);
}

void lcd_draw_circle(uint16_t x0, uint16_t y0, uint8_t r, uint16_t color)
{
    int a = 0, b = r;
    int di = 3 - (r << 1);
    while (a <= b) {
        lcd_draw_point(x0 + a, y0 - b, color);
        lcd_draw_point(x0 + b, y0 - a, color);
        lcd_draw_point(x0 + b, y0 + a, color);
        lcd_draw_point(x0 + a, y0 + b, color);
        lcd_draw_point(x0 - a, y0 + b, color);
        lcd_draw_point(x0 - b, y0 + a, color);
        lcd_draw_point(x0 - a, y0 - b, color);
        lcd_draw_point(x0 - b, y0 - a, color);
        a++;
        if (di < 0) di += 4 * a + 6;
        else { di += 10 + 4 * (a - b); b--; }
    }
}

void lcd_draw_point(uint16_t x, uint16_t y, uint16_t color)
{
    // Static buffer: avoid passing stack address to async DMA
    static uint16_t s_px;
    s_px = color;
    esp_lcd_panel_draw_bitmap(panel_handle, x, y, x + 1, y + 1, &s_px);
}

void lcd_show_char(uint16_t x, uint16_t y, char chr, uint8_t size, uint8_t mode, uint16_t color)
{
    uint8_t temp, t1, t;
    uint16_t y0 = y;
    uint8_t csize = (size / 8 + ((size % 8) ? 1 : 0)) * (size / 2);
    uint8_t *pfont = NULL;
    chr = (char)chr - ' ';

    switch (size) {
        case 12: pfont = (uint8_t *)asc2_1206[(uint8_t)chr]; break;
        case 16: pfont = (uint8_t *)asc2_1608[(uint8_t)chr]; break;
        case 24: pfont = (uint8_t *)asc2_2412[(uint8_t)chr]; break;
        case 32: pfont = (uint8_t *)asc2_3216[(uint8_t)chr]; break;
        default: return;
    }

    for (t = 0; t < csize; t++) {
        temp = pfont[t];
        for (t1 = 0; t1 < 8; t1++) {
            if (temp & 0x80)      lcd_draw_point(x, y, color);
            else if (mode == 0)   lcd_draw_point(x, y, g_back_color);
            temp <<= 1;
            y++;
            if (y >= lcd_dev.height) return;
            if ((y - y0) == size) {
                y = y0;
                x++;
                if (x >= lcd_dev.width) return;
                break;
            }
        }
    }
}

static uint32_t lcd_pow(uint8_t m, uint8_t n)
{
    uint32_t result = 1;
    while (n--) result *= m;
    return result;
}

void lcd_show_num(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size, uint16_t color)
{
    uint8_t t, temp;
    uint8_t enshow = 0;
    for (t = 0; t < len; t++) {
        temp = (num / lcd_pow(10, len - t - 1)) % 10;
        if (enshow == 0 && t < (len - 1)) {
            if (temp == 0) { lcd_show_char(x + (size / 2) * t, y, ' ', size, 0, color); continue; }
            else enshow = 1;
        }
        lcd_show_char(x + (size / 2) * t, y, temp + '0', size, 0, color);
    }
}

void lcd_show_xnum(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size, uint8_t mode, uint16_t color)
{
    uint8_t t, temp;
    uint8_t enshow = 0;
    for (t = 0; t < len; t++) {
        temp = (num / lcd_pow(10, len - t - 1)) % 10;
        if (enshow == 0 && t < (len - 1)) {
            if (temp == 0) {
                if (mode & 0x80) lcd_show_char(x + (size / 2) * t, y, '0', size, mode & 0x01, color);
                else             lcd_show_char(x + (size / 2) * t, y, ' ', size, mode & 0x01, color);
                continue;
            } else enshow = 1;
        }
        lcd_show_char(x + (size / 2) * t, y, temp + '0', size, mode & 0x01, color);
    }
}

void lcd_show_string(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t size, char *p, uint16_t color)
{
    uint8_t x0 = x;
    width += x;
    height += y;
    while ((*p <= '~') && (*p >= ' ')) {
        if (x >= width) { x = x0; y += size; }
        if (y >= height) break;
        lcd_show_char(x, y, *p, size, 0, color);
        x += size / 2;
        p++;
    }
}

void lcd_display_dir(uint8_t dir)
{
    lcd_dev.dir = dir;
    if (dir == 0) {
        lcd_dev.width  = lcd_dev.pheight;
        lcd_dev.height = lcd_dev.pwidth;
        esp_lcd_panel_swap_xy(panel_handle, false);
        esp_lcd_panel_mirror(panel_handle, false, false);
    } else {
        lcd_dev.width  = lcd_dev.pwidth;
        lcd_dev.height = lcd_dev.pheight;
        esp_lcd_panel_swap_xy(panel_handle, true);
        esp_lcd_panel_mirror(panel_handle, true, false);
    }
}

void lcd_init(lcd_cfg_t lcd_config)
{
    gpio_config_t gpio_init_struct = {0};
    esp_lcd_panel_io_handle_t io_handle = NULL;

    lcd_dev.wr = LCD_NUM_WR;
    lcd_dev.cs = LCD_NUM_CS;
    lcd_dev.dc = LCD_NUM_DC;
    lcd_dev.rd = LCD_NUM_RD;
    lcd_dev.pwidth  = 320;
    lcd_dev.pheight = 240;

    /* RD 引脚拉高（读操作不使用，固定高电平） */
    gpio_init_struct.intr_type    = GPIO_INTR_DISABLE;
    gpio_init_struct.mode         = GPIO_MODE_INPUT_OUTPUT;
    gpio_init_struct.pin_bit_mask = 1ULL << LCD_NUM_RD;
    gpio_init_struct.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_init_struct.pull_up_en   = GPIO_PULLUP_ENABLE;
    gpio_config(&gpio_init_struct);
    gpio_set_level(LCD_NUM_RD, 1);

    esp_lcd_i80_bus_handle_t i80_bus = NULL;
    esp_lcd_i80_bus_config_t bus_config = {
        .dc_gpio_num = LCD_NUM_DC,
        .wr_gpio_num = LCD_NUM_WR,
        .clk_src     = LCD_CLK_SRC_XTAL,
        .data_gpio_nums = {
            GPIO_LCD_D0, GPIO_LCD_D1, GPIO_LCD_D2, GPIO_LCD_D3,
            GPIO_LCD_D4, GPIO_LCD_D5, GPIO_LCD_D6, GPIO_LCD_D7,
            // bus_width=8，高 8 位未使用；设 -1 避免把 GPIO0 错配为数据线
            -1, -1, -1, -1, -1, -1, -1, -1,
        },
        .bus_width          = 8,
        .max_transfer_bytes = 320 * 240 * sizeof(uint16_t),
        .psram_trans_align  = 64,  // IDF 4.4 存在此字段，对齐 PSRAM DMA
        .sram_trans_align   = 4,   // IDF 4.4 存在此字段，对齐 SRAM DMA
    };
    ESP_ERROR_CHECK(esp_lcd_new_i80_bus(&bus_config, &i80_bus));
    ESP_LOGI(TAG, "I80 bus OK");

    /* 实际字段顺序（Arduino ESP32 2.0.9 / IDF 4.4）:
     * cs_gpio_num, pclk_hz, trans_queue_depth,
     * on_color_trans_done, user_ctx, lcd_cmd_bits, lcd_param_bits,
     * dc_levels, flags
     */
    esp_lcd_panel_io_i80_config_t io_config = {
        .cs_gpio_num         = LCD_NUM_CS,
        .pclk_hz             = 4 * 1000 * 1000,   /* 降速调试，排除信号完整性问题 */
        .trans_queue_depth   = 10,
        .on_color_trans_done = lcd_config.notify_flush_ready,
        .user_ctx            = lcd_config.user_ctx,
        .lcd_cmd_bits        = 8,
        .lcd_param_bits      = 8,
        .dc_levels = {
            .dc_idle_level  = 0,
            .dc_cmd_level   = 0,
            .dc_dummy_level = 0,
            .dc_data_level  = 1,
        },
        .flags = {
            .swap_color_bytes = 1,
        },
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i80(i80_bus, &io_config, &io_handle));
    ESP_LOGI(TAG, "Panel IO OK");

    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = LCD_NUM_RST,
        /* IDF 4.4 无 rgb_ele_order 字段，color_space 默认 0 = RGB */
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle));
    ESP_LOGI(TAG, "ST7789 panel OK");

    esp_lcd_panel_reset(panel_handle);
    ESP_LOGI(TAG, "panel_reset OK");
    esp_lcd_panel_init(panel_handle);
    ESP_LOGI(TAG, "panel_init OK");
    esp_lcd_panel_invert_color(panel_handle, true);
    esp_lcd_panel_set_gap(panel_handle, 0, 0);

    /* 使用局部变量替代 C99 复合字面量（C++ 中可能报 warning/error） */
    uint8_t param_madctl[] = {0x00};
    esp_lcd_panel_io_tx_param(io_handle, 0x36, param_madctl, 1);
    uint8_t param_colmod[] = {0x65};
    esp_lcd_panel_io_tx_param(io_handle, 0x3A, param_colmod, 1);

    lcd_display_dir(0);  /* 竖屏 240×320 */

    /* 先清屏再开显示：避免背光亮时 GRAM 是随机内容 */
    ESP_LOGI(TAG, "clearing screen...");
    lcd_clear(WHITE);
    vTaskDelay(pdMS_TO_TICKS(20));  /* 等待 DMA 完成最后几行 */
    ESP_LOGI(TAG, "lcd_clear OK");

    /* IDF 4.4 和 5.x 语义相同：true = 开显示（DISPON 0x29） */
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));
    vTaskDelay(pdMS_TO_TICKS(10));

    LCD_BL(1);   /* IO0_7=HIGH → NPN Q1 导通 → 背光亮 */

    ESP_LOGI(TAG, "LCD init done, %d x %d", lcd_dev.width, lcd_dev.height);
}
