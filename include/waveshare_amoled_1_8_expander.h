/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "dev_custom.h"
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
    *out = cfg;  /* The reset owns no resources beyond its managed dependency. */
    return ESP_OK;
}

static inline int waveshare_amoled_1_8_reset_deinit(void *handle)
{
    (void)handle;
    return ESP_OK;
}
