/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "dev_custom.h"
#include "driver/i2c_master.h"
#include "esp_board_periph.h"
#include "esp_lcd_touch_cst816s.h"
#include "esp_lcd_touch_ft5x06.h"
#include "esp_log.h"
#include "esp_board_device.h"
#include "esp_io_expander_tca9554.h"
#include "gen_board_device_custom.h"

static inline esp_err_t waveshare_amoled_1_8_get_expander(esp_io_expander_handle_t *out)
{
    esp_io_expander_handle_t *handle = NULL;
    esp_err_t ret = esp_board_device_get_handle("gpio_expander", (void **)&handle);
    if (ret != ESP_OK) {
        return ret;
    }
    if (!handle || !*handle) {
        return ESP_ERR_INVALID_STATE;
    }
    *out = *handle;
    return ESP_OK;
}

/* The shared dependency owns the detected address for the lifetime of
 * both consumers. Releasing both devices allows a fresh reset and probe. */
static inline esp_err_t waveshare_amoled_1_8_detect(void **out)
{
    i2c_master_bus_handle_t bus = NULL;
    // gpio_expander holds the bus for the entire dependency lifetime.
    esp_err_t ret = esp_board_periph_get_handle("i2c_master", (void **)&bus);
    if (ret != ESP_OK) {
        return ret;
    }

    static uint16_t addresses[] = {ESP_LCD_TOUCH_IO_I2C_CST816S_ADDRESS, ESP_LCD_TOUCH_IO_I2C_FT5x06_ADDRESS};
    for (size_t i = 0; i < sizeof(addresses) / sizeof(addresses[0]); ++i) {
        ret = i2c_master_probe(bus, addresses[i], 100);
        if (ret == ESP_OK) {
            *out = &addresses[i];
            ESP_LOGI("amoled_1_8", "Touch at 0x%02x, selecting %s", addresses[i],
                     addresses[i] == ESP_LCD_TOUCH_IO_I2C_CST816S_ADDRESS ? "CO5300 / CST820" : "SH8601 / FT5x06");
            return ESP_OK;
        }
        if (ret != ESP_ERR_NOT_FOUND) {
            return ret;
        }
    }
    ESP_LOGE("amoled_1_8", "No touch at 0x15 or 0x38, cannot select display");
    return ESP_ERR_NOT_FOUND;
}

static inline esp_err_t waveshare_amoled_1_8_touch_address(uint16_t *address)
{
    uint16_t *detected = NULL;
    esp_err_t ret = esp_board_device_get_handle("display_touch_reset", (void **)&detected);
    if (ret != ESP_OK) {
        return ret;
    }
    if (!detected || (*detected != ESP_LCD_TOUCH_IO_I2C_CST816S_ADDRESS &&
                      *detected != ESP_LCD_TOUCH_IO_I2C_FT5x06_ADDRESS)) {
        return ESP_ERR_INVALID_STATE;
    }
    *address = *detected;
    return ESP_OK;
}

/* Board Manager probes touch before its factory runs. Pulse both lines in a
 * shared prerequisite so initializing the second device leaves the first up. */
static inline int waveshare_amoled_1_8_reset_init(void *cfg, int cfg_size, void **out)
{
    const dev_custom_display_touch_reset_config_t *reset = cfg;
    if (!reset || cfg_size != (int)sizeof(*reset) || !out || reset->pin_mask <= 0 ||
        reset->hold_ms <= 0 || reset->settle_ms <= 0) {
        return ESP_ERR_INVALID_ARG;
    }
    esp_io_expander_handle_t expander;
    esp_err_t ret = waveshare_amoled_1_8_get_expander(&expander);
    if (ret != ESP_OK) {
        return ret;
    }
    ret = esp_io_expander_set_dir(expander, reset->pin_mask, IO_EXPANDER_OUTPUT);
    if (ret != ESP_OK) {
        return ret;
    }
    ret = esp_io_expander_set_level(expander, reset->pin_mask, 0);
    if (ret != ESP_OK) {
        return ret;
    }
    vTaskDelay(pdMS_TO_TICKS(reset->hold_ms));
    ret = esp_io_expander_set_level(expander, reset->pin_mask, 1);
    if (ret != ESP_OK) {
        return ret;
    }
    vTaskDelay(pdMS_TO_TICKS(reset->settle_ms));
    return waveshare_amoled_1_8_detect(out);
}

static inline int waveshare_amoled_1_8_reset_deinit(void *handle)
{
    (void)handle;
    return ESP_OK;
}
