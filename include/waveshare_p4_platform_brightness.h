/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdint.h>
#include <stdlib.h>

#include "driver/i2c_master.h"
#include "esp_board_manager_includes.h"
#include "gen_board_device_custom.h"

typedef struct {
    const char *bus_name;
    i2c_master_dev_handle_t device;
    uint8_t brightness_register;
    int percent;
} waveshare_p4_platform_brightness_t;

static inline esp_err_t waveshare_p4_platform_set_brightness(void *handle, int percent)
{
    waveshare_p4_platform_brightness_t *backlight = handle;
    if (!backlight || !backlight->device) {
        return ESP_ERR_INVALID_ARG;
    }

    if (percent < 0) {
        percent = 0;
    } else if (percent > 100) {
        percent = 100;
    }
    const uint8_t data[] = {backlight->brightness_register, (uint8_t)(255 * percent / 100)};
    esp_err_t ret = i2c_master_transmit(backlight->device, data, sizeof(data), 50);
    if (ret == ESP_OK) {
        backlight->percent = percent;
    }
    return ret;
}

static inline esp_err_t waveshare_p4_platform_get_brightness(void *handle, int *percent)
{
    const waveshare_p4_platform_brightness_t *backlight = handle;
    if (!backlight || !percent) {
        return ESP_ERR_INVALID_ARG;
    }
    *percent = backlight->percent;
    return ESP_OK;
}

static inline int waveshare_p4_platform_brightness_deinit(void *handle)
{
    waveshare_p4_platform_brightness_t *backlight = handle;
    if (!backlight) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret = ESP_OK;
    if (backlight->device) {
        ret = i2c_master_bus_rm_device(backlight->device);
    }
    esp_err_t bus_ret = esp_board_periph_unref_handle(backlight->bus_name);
    free(backlight);
    return ret != ESP_OK ? ret : bus_ret;
}

static inline int waveshare_p4_platform_brightness_init(void *cfg, int size, void **handle)
{
    const dev_custom_lcd_brightness_config_t *config = cfg;
    if (!config || size != sizeof(*config) || !config->peripheral_name || !handle) {
        return ESP_ERR_INVALID_ARG;
    }

    waveshare_p4_platform_brightness_t *backlight = calloc(1, sizeof(*backlight));
    if (!backlight) {
        return ESP_ERR_NO_MEM;
    }

    backlight->bus_name = config->peripheral_name;
    backlight->brightness_register = config->brightness_register;
    i2c_master_bus_handle_t bus = NULL;
    esp_err_t ret = esp_board_periph_ref_handle(backlight->bus_name, (void **)&bus);
    if (ret != ESP_OK) {
        free(backlight);
        return ret;
    }

    const i2c_device_config_t i2c_config = {
        .device_address = config->i2c_address,
        .scl_speed_hz = config->scl_speed_hz,
    };
    ret = i2c_master_bus_add_device(bus, &i2c_config, &backlight->device);
    if (ret == ESP_OK) {
        ret = waveshare_p4_platform_set_brightness(backlight, config->default_percent);
    }
    if (ret != ESP_OK) {
        waveshare_p4_platform_brightness_deinit(backlight);
        return ret;
    }
    *handle = backlight;
    return ESP_OK;
}
