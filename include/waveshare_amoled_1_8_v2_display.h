/*
 * SPDX-FileCopyrightText: 2026 Waveshare Team
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include "esp_lcd_co5300.h"
#include "esp_lcd_panel_ops.h"

/* The C6 and S3 V2 examples use the same CO5300 command sequence. */
static const co5300_lcd_init_cmd_t waveshare_amoled_1_8_v2_init_cmds[] = {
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

static inline esp_err_t waveshare_amoled_1_8_v2_new_panel(
    esp_lcd_panel_io_handle_t io, const esp_lcd_panel_dev_config_t *config,
    esp_lcd_panel_handle_t *ret_panel)
{
    co5300_vendor_config_t vendor = {
        .init_cmds = waveshare_amoled_1_8_v2_init_cmds,
        .init_cmds_size = sizeof(waveshare_amoled_1_8_v2_init_cmds) / sizeof(waveshare_amoled_1_8_v2_init_cmds[0]),
        .flags.use_qspi_interface = 1,
    };
    esp_lcd_panel_dev_config_t panel_config = *config;
    panel_config.vendor_config = &vendor;
    esp_lcd_panel_handle_t panel;
    esp_err_t ret = esp_lcd_new_panel_co5300(io, &panel_config, &panel);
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
