/* The "AI" mark on the BOX-3's screen (box3_ai_label.h).
 * The panel's start is the order and the values of bsp_display_new() in Espressif's esp-bsp, bsp/esp-box-3 3.2.1: the pins, 40 MHz, SPI3, the
 * ILI9342C's table and which panel a board has. That package itself needs esp_codec_dev 1.5, and LiveKit's av_render needs 1.4.
 * SPDX-FileCopyrightText: 2022-2026 Espressif Systems (Shanghai) CO LTD (ili9342c_table and the start's order)
 * SPDX-License-Identifier: Apache-2.0 */
#include "box3_ai_label.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "box3_ai_label_pictures.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_lcd_ili9341.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_st7789.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#define LABEL_SPI SPI3_HOST
#define LABEL_PIN_DC GPIO_NUM_4
#define LABEL_PIN_CS GPIO_NUM_5
#define LABEL_PIN_DATA GPIO_NUM_6
#define LABEL_PIN_CLOCK GPIO_NUM_7
#define LABEL_PIN_RESET GPIO_NUM_48 /* the touch panel's reset too */
#define LABEL_PIN_BACKLIGHT GPIO_NUM_47
#define LABEL_TT21100 0x24 /* the touch controller of the boards with an ST7789; the others have an ILI9342C */
#define LABEL_WIDTH 320
#define LABEL_HEIGHT 240
#define LABEL_STRIP 8 /* rows sent at once: a buffer of 5 KB, freed after the last one */
#define LABEL_PROBES 3 /* a bus that does not answer in time is asked again, after LABEL_PROBE_GAP_MS */
#define LABEL_PROBE_GAP_MS 20U
#define LABEL_SENT_MS 200U /* a strip needs about 1 ms */

/* esp-bsp's vendor_specific_init without its last rows (0x36, 0x3A, 0x11, 0x29 and the end mark): the driver sends those itself. */
static const ili9341_lcd_init_cmd_t ili9342c_table[] = {
    {0xC8, (uint8_t[]){0xFF, 0x93, 0x42}, 3, 0},
    {0xC0, (uint8_t[]){0x0E, 0x0E}, 2, 0},
    {0xC5, (uint8_t[]){0xD0}, 1, 0},
    {0xC1, (uint8_t[]){0x02}, 1, 0},
    {0xB4, (uint8_t[]){0x02}, 1, 0},
    {0xE0, (uint8_t[]){0x00, 0x03, 0x08, 0x06, 0x13, 0x09, 0x39, 0x39, 0x48, 0x02, 0x0a, 0x08, 0x17, 0x17, 0x0F}, 15, 0},
    {0xE1, (uint8_t[]){0x00, 0x28, 0x29, 0x01, 0x0d, 0x03, 0x3f, 0x33, 0x52, 0x04, 0x0f, 0x0e, 0x37, 0x38, 0x0F}, 15, 0},
    {0xB1, (uint8_t[]){0x00, 0x1B}, 2, 0},
    {0xB7, (uint8_t[]){0x06}, 1, 0},
};

typedef enum { DRAWN, REFUSED, STUCK } label_draw_t;

static StaticSemaphore_t sent_storage; /* never deleted: a late interrupt may still give it */
static SemaphoreHandle_t sent;

static bool strip_sent(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *event, void *context) {
    (void)io; (void)event; (void)context;
    BaseType_t woken = pdFALSE;
    (void)xSemaphoreGiveFromISR(sent, &woken);
    return woken == pdTRUE;
}

static const uint8_t *picture_of(const char *language) {
    static const char *const names[BOX3_AI_LABEL_PICTURES] = {"en", "zh", "ja"}; /* the pictures' order */
    for (size_t i = 0U; language != NULL && i < BOX3_AI_LABEL_PICTURES; i++) if (strcmp(language, names[i]) == 0) return BOX3_AI_LABEL_BITS[i];
    return BOX3_AI_LABEL_BITS[1];
}

/* White on black, so the two panels' byte order does not matter. The driver queues a strip and returns: the buffer is written again, or
 * freed, only after the strip was sent. */
static label_draw_t draw(esp_lcd_panel_handle_t panel, const uint8_t *picture) {
    uint16_t *strip = heap_caps_malloc(LABEL_WIDTH * LABEL_STRIP * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (strip == NULL) return REFUSED;
    const int top = (LABEL_HEIGHT - BOX3_AI_LABEL_ROWS) / 2;
    for (int y = 0; y < LABEL_HEIGHT; y += LABEL_STRIP) {
        for (int i = 0; i < LABEL_WIDTH * LABEL_STRIP; i++) {
            const int row = y + i / LABEL_WIDTH - top, x = i % LABEL_WIDTH;
            const bool ink = row >= 0 && row < BOX3_AI_LABEL_ROWS && (picture[(row * LABEL_WIDTH + x) / 8] >> (7 - x % 8) & 1) != 0;
            strip[i] = ink ? 0xFFFFU : 0U;
        }
        if (esp_lcd_panel_draw_bitmap(panel, 0, y, LABEL_WIDTH, y + LABEL_STRIP, strip) != ESP_OK) {
            heap_caps_free(strip);
            return REFUSED;
        }
        if (xSemaphoreTake(sent, pdMS_TO_TICKS(LABEL_SENT_MS)) != pdTRUE) return STUCK; /* the strip stays: the DMA may still read it */
    }
    heap_caps_free(strip);
    return DRAWN;
}

static bool failed(const char *step) {
    printf("ONESAY_BOARD_HINT the screen did not start (%s): this build shows the AI mark in every call, so no call begins\n", step);
    fflush(stdout);
    return false;
}

bool box3_ai_label_start(void *i2c_bus, const char *language) {
    /* The level first, so the light does not flash when the pin becomes an output. */
    const gpio_config_t light = {.pin_bit_mask = 1ULL << LABEL_PIN_BACKLIGHT, .mode = GPIO_MODE_OUTPUT};
    if (gpio_set_level(LABEL_PIN_BACKLIGHT, 0) != ESP_OK || gpio_config(&light) != ESP_OK) return failed("backlight pin");
    if (i2c_bus == NULL) return failed("i2c bus");
    sent = xSemaphoreCreateBinaryStatic(&sent_storage);
    const spi_bus_config_t bus = {.sclk_io_num = LABEL_PIN_CLOCK, .mosi_io_num = LABEL_PIN_DATA, .miso_io_num = GPIO_NUM_NC,
        .quadwp_io_num = GPIO_NUM_NC, .quadhd_io_num = GPIO_NUM_NC, .max_transfer_sz = LABEL_WIDTH * LABEL_STRIP * (int)sizeof(uint16_t)};
    if (spi_bus_initialize(LABEL_SPI, &bus, SPI_DMA_CH_AUTO) != ESP_OK) return failed("spi bus");

    esp_lcd_panel_io_handle_t io = NULL;
    esp_lcd_panel_handle_t panel = NULL;
    const char *step = "panel io";
    const esp_lcd_panel_io_spi_config_t io_config = {.dc_gpio_num = LABEL_PIN_DC, .cs_gpio_num = LABEL_PIN_CS, .pclk_hz = 40 * 1000 * 1000,
        .lcd_cmd_bits = 8, .lcd_param_bits = 8, .spi_mode = 0, .trans_queue_depth = 10, .on_color_trans_done = strip_sent};
    if (esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LABEL_SPI, &io_config, &io) != ESP_OK) goto close;

    step = "panel";
    const ili9341_vendor_config_t vendor = {.init_cmds = ili9342c_table, .init_cmds_size = sizeof(ili9342c_table) / sizeof(ili9342c_table[0])};
    esp_lcd_panel_dev_config_t config = {.reset_gpio_num = LABEL_PIN_RESET, .flags.reset_active_high = 1,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR, .bits_per_pixel = 16};
    /* Only "nobody answers there" says that the board has the other panel. A bus that does not work says nothing, and the wrong driver would
     * leave the screen without the mark while the call starts. */
    esp_err_t touch = i2c_master_probe((i2c_master_bus_handle_t)i2c_bus, LABEL_TT21100, 100);
    for (int asked = 1; asked < LABEL_PROBES && touch != ESP_OK && touch != ESP_ERR_NOT_FOUND; asked++) {
        vTaskDelay(pdMS_TO_TICKS(LABEL_PROBE_GAP_MS));
        touch = i2c_master_probe((i2c_master_bus_handle_t)i2c_bus, LABEL_TT21100, 100);
    }
    if (touch != ESP_OK && touch != ESP_ERR_NOT_FOUND) goto close;
    const bool st7789 = touch == ESP_OK;
    if (!st7789) config.vendor_config = (void *)&vendor;
    if ((st7789 ? esp_lcd_new_panel_st7789(io, &config, &panel) : esp_lcd_new_panel_ili9341(io, &config, &panel)) != ESP_OK) goto close;

    step = "panel start";
    if (esp_lcd_panel_reset(panel) != ESP_OK || esp_lcd_panel_init(panel) != ESP_OK || esp_lcd_panel_mirror(panel, true, true) != ESP_OK) goto close;
    step = "picture";
    const label_draw_t drawn = draw(panel, picture_of(language));
    /* A transfer that does not end: deleting the panel's io would wait for it without end, and its buffer may still be read. So nothing more is
     * sent, closed or freed; the board makes no call until it is restarted. */
    if (drawn == STUCK) return failed("the picture was not sent");
    if (drawn != DRAWN || esp_lcd_panel_disp_on_off(panel, true) != ESP_OK) goto close;
    /* The panel and its bus stay open: deleting the panel lets go of its reset line. */
    printf("AI voice label on (%s)\n", st7789 ? "st7789" : "ili9342c");
    fflush(stdout);
    return true;

close:
    if (panel != NULL) (void)esp_lcd_panel_del(panel);
    if (io != NULL) (void)esp_lcd_panel_io_del(io);
    (void)spi_bus_free(LABEL_SPI);
    return failed(step);
}

bool box3_ai_label_show(void) {
    return gpio_set_level(LABEL_PIN_BACKLIGHT, 1) == ESP_OK;
}

void box3_ai_label_hide(void) {
    (void)gpio_set_level(LABEL_PIN_BACKLIGHT, 0);
}
