/*
 * SPDX-FileCopyrightText: 2026 Waveshare Team
 * SPDX-License-Identifier: Apache-2.0
 */

#include "../../include/waveshare_amoled_1_8_expander.h"
#include "../../include/waveshare_c6_amoled_1_8_audio.h"
#include "esp_lcd_sh8601.h"
#include "esp_lcd_touch_ft5x06.h"

static const sh8601_lcd_init_cmd_t sh8601_init_cmds[] = {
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

CUSTOM_DEVICE_IMPLEMENT(display_touch_reset, waveshare_amoled_1_8_reset_init, waveshare_amoled_1_8_reset_deinit);
CUSTOM_DEVICE_IMPLEMENT(audio_pa, waveshare_c6_amoled_1_8_pa_init, waveshare_c6_amoled_1_8_pa_deinit);

esp_err_t io_expander_factory_entry_t(i2c_master_bus_handle_t bus, uint16_t addr,
                                      esp_io_expander_handle_t *out)
{
    return esp_io_expander_new_i2c_tca9554(bus, addr, out);
}

esp_err_t lcd_panel_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_panel_dev_config_t *config,
                                    esp_lcd_panel_handle_t *ret_panel)
{
    sh8601_vendor_config_t vendor = {
        .init_cmds = sh8601_init_cmds,
        .init_cmds_size = sizeof(sh8601_init_cmds) / sizeof(sh8601_init_cmds[0]),
        .flags.use_qspi_interface = 1,
    };
    esp_lcd_panel_dev_config_t panel_config = *config;
    panel_config.vendor_config = &vendor;
    return esp_lcd_new_panel_sh8601(io, &panel_config, ret_panel);
}

esp_err_t lcd_touch_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_touch_config_t *config,
                                    esp_lcd_touch_handle_t *ret_touch)
{
    return esp_lcd_touch_new_i2c_ft5x06(io, config, ret_touch);
}
