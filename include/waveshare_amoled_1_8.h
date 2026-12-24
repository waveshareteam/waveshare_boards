/*
 * SPDX-FileCopyrightText: 2026 Waveshare Team
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include "waveshare_amoled_1_8_expander.h"
#include "esp_lcd_sh8601.h"
#include "esp_lcd_co5300.h"
#include "esp_lcd_panel_ops.h"

static const sh8601_lcd_init_cmd_t waveshare_amoled_1_8_sh8601_cmds[] = {
    {0x11, NULL, 0, 120},
    {0x44, (const uint8_t[]){0x01, 0xD1}, 2, 0},
    {0x35, (const uint8_t[]){0x00}, 1, 0},
    {0x53, (const uint8_t[]){0x20}, 1, 10},
    {0x2A, (const uint8_t[]){0x00, 0x00, 0x01, 0x6F}, 4, 0},
    {0x2B, (const uint8_t[]){0x00, 0x00, 0x01, 0xBF}, 4, 0},
    {0x51, (const uint8_t[]){0x00}, 1, 10},
    {0x29, NULL, 0, 10},
    {0x51, (const uint8_t[]){0xFF}, 1, 0},
};

/* The C6 and S3 V2 examples use the same CO5300 command sequence. */
static const co5300_lcd_init_cmd_t waveshare_amoled_1_8_co5300_cmds[] = {
    {0xFE, (const uint8_t[]){0x00}, 1, 0},
    {0xC4, (const uint8_t[]){0x80}, 1, 0},
    {0x3A, (const uint8_t[]){0x55}, 1, 0},
    {0x35, (const uint8_t[]){0x00}, 1, 0},
    {0x53, (const uint8_t[]){0x20}, 1, 0},
    {0x51, (const uint8_t[]){0xFF}, 1, 0},
    {0x63, (const uint8_t[]){0xFF}, 1, 0},
    {0x2A, (const uint8_t[]){0x00, 0x00, 0x01, 0x6F}, 4, 0},
    {0x2B, (const uint8_t[]){0x00, 0x00, 0x01, 0xBF}, 4, 0},
    {0x11, NULL, 0, 100},
    {0x29, NULL, 0, 0},
};

static inline esp_err_t waveshare_amoled_1_8_new_panel(
    esp_lcd_panel_io_handle_t io, const esp_lcd_panel_dev_config_t *config,
    esp_lcd_panel_handle_t *ret_panel)
{
    uint16_t address;
    esp_err_t ret = waveshare_amoled_1_8_touch_address(&address);
    if (ret != ESP_OK) {
        return ret;
    }
    esp_lcd_panel_dev_config_t panel_config = *config;
    if (address == ESP_LCD_TOUCH_IO_I2C_FT5x06_ADDRESS) {
        sh8601_vendor_config_t vendor = {
            .init_cmds = waveshare_amoled_1_8_sh8601_cmds,
            .init_cmds_size = sizeof(waveshare_amoled_1_8_sh8601_cmds) / sizeof(waveshare_amoled_1_8_sh8601_cmds[0]),
            .flags.use_qspi_interface = 1,
        };
        panel_config.vendor_config = &vendor;
        return esp_lcd_new_panel_sh8601(io, &panel_config, ret_panel);
    }

    co5300_vendor_config_t vendor = {
        .init_cmds = waveshare_amoled_1_8_co5300_cmds,
        .init_cmds_size = sizeof(waveshare_amoled_1_8_co5300_cmds) / sizeof(waveshare_amoled_1_8_co5300_cmds[0]),
        .flags.use_qspi_interface = 1,
    };
    panel_config.vendor_config = &vendor;
    esp_lcd_panel_handle_t panel;
    ret = esp_lcd_new_panel_co5300(io, &panel_config, &panel);
    if (ret != ESP_OK) {
        return ret;
    }
    /* The 368 visible columns start at column 16 in V2 panel RAM. */
    ret = esp_lcd_panel_set_gap(panel, 16, 0);
    if (ret != ESP_OK) {
        esp_lcd_panel_del(panel);
        return ret;
    }
    *ret_panel = panel;
    return ESP_OK;
}

static inline esp_err_t waveshare_amoled_1_8_new_touch(
    esp_lcd_panel_io_handle_t io, const esp_lcd_touch_config_t *config,
    esp_lcd_touch_handle_t *ret_touch)
{
    uint16_t selected, effective;
    esp_err_t ret = waveshare_amoled_1_8_touch_address(&selected);
    if (ret != ESP_OK) {
        return ret;
    }
    ret = esp_board_device_get_i2c_effective_addr("lcd_touch", &effective);
    if (ret != ESP_OK) {
        return ret;
    }
    // Board Manager probes again when it constructs the I2C panel IO.
    if (effective != (selected << 1)) {
        ESP_LOGE("amoled_1_8", "Touch address changed after panel selection");
        return ESP_ERR_INVALID_STATE;
    }
    if (selected == ESP_LCD_TOUCH_IO_I2C_CST816S_ADDRESS) {
        return esp_lcd_touch_new_i2c_cst816s(io, config, ret_touch);
    }
    return esp_lcd_touch_new_i2c_ft5x06(io, config, ret_touch);
}
