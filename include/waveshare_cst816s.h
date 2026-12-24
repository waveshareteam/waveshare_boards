/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

#include "dev_lcd_touch.h"
#include "driver/gpio.h"
#include "esp_board_device.h"
#include "esp_board_manager.h"
#include "esp_check.h"
#include "esp_lcd_touch_cst816s.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Board Manager probes the address before invoking the touch factory. Move
// the driver's 200 ms reset and 200 ms startup delay ahead of that probe.
static inline esp_err_t waveshare_cst816s_reset(const esp_lcd_touch_config_t *touch)
{
    const gpio_num_t pin = touch->rst_gpio_num;
    const gpio_config_t reset = {
        .pin_bit_mask = BIT64(pin),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&reset), "ws_cst816s", "Configure reset");
    ESP_RETURN_ON_ERROR(gpio_set_level(pin, touch->levels.reset), "ws_cst816s", "Assert reset");
    vTaskDelay(pdMS_TO_TICKS(200));
    ESP_RETURN_ON_ERROR(gpio_set_level(pin, !touch->levels.reset), "ws_cst816s", "Release reset");
    vTaskDelay(pdMS_TO_TICKS(200));
    return ESP_OK;
}

static inline int waveshare_cst816s_init(void *cfg, int size, void **handle)
{
    if (!cfg || size != sizeof(dev_lcd_touch_config_t) || !handle) {
        return -1;
    }
    dev_lcd_touch_config_t local = *(const dev_lcd_touch_config_t *)cfg;
    const gpio_num_t pin = local.touch_config.rst_gpio_num;
    if (pin == GPIO_NUM_NC) {
        return dev_lcd_touch_init(cfg, size, handle);
    }
    if (!GPIO_IS_VALID_OUTPUT_GPIO(pin)) {
        return -1;
    }
    if (waveshare_cst816s_reset(&local.touch_config) == ESP_OK) {
        // Only the driver copy skips reset. Keep the effective config for teardown and reinit.
        local.touch_config.rst_gpio_num = GPIO_NUM_NC;
        if (dev_lcd_touch_init(&local, size, handle) == 0) {
            return 0;
        }
    }
    gpio_reset_pin(pin);
    return -1;
}

static inline int waveshare_cst816s_deinit(void *handle)
{
    dev_lcd_touch_config_t *cfg = NULL;
    if (esp_board_device_get_config_by_handle(handle, (void **)&cfg) != ESP_OK || !cfg) {
        return -1;
    }
    const gpio_num_t pin = cfg->touch_config.rst_gpio_num;
    int ret = dev_lcd_touch_deinit(handle);
    if (ret == 0 && pin != GPIO_NUM_NC) {
        gpio_reset_pin(pin);
    }
    return ret;
}

static inline esp_err_t waveshare_cst816s_prepare(void)
{
    return esp_board_device_set_ops("lcd_touch", waveshare_cst816s_init, waveshare_cst816s_deinit);
}
