/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include "esp_board_manager_includes.h"

#if __has_include("esp_lcd_jd9365.h")
#include "esp_lcd_jd9365.h"
#include "waveshare_p4_platform_brightness.h"

// 10.1-DSI-TOUCH-A uses the Waveshare JD9365 driver's default command table.
static inline esp_err_t waveshare_p4_platform_new_panel(esp_lcd_dsi_bus_handle_t bus,
                                                       const dev_display_lcd_config_t *cfg,
                                                       dev_display_lcd_handles_t *handles)
{
    if (!bus || !cfg || !handles || !handles->io_handle) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_lcd_dpi_panel_config_t dpi = cfg->sub_cfg.dsi.dpi_config;
    jd9365_vendor_config_t vendor = {
        .mipi_config = {
            .dsi_bus = bus,
            .dpi_config = &dpi,
            .lane_num = 2,
        },
    };
    const esp_lcd_panel_dev_config_t panel = {
        .reset_gpio_num = cfg->sub_cfg.dsi.reset_gpio_num,
        .rgb_ele_order = cfg->rgb_ele_order,
        .bits_per_pixel = cfg->bits_per_pixel,
        .data_endian = cfg->data_endian,
        .flags.reset_active_high = cfg->sub_cfg.dsi.reset_active_high,
        .vendor_config = &vendor,
    };

    // The brightness dependency holds I2C1 while the JD9365 constructor
    // programs the power controller. It writes 0xff to register 0x96 on
    // every creation, even when the brightness device is already active.
    void *backlight = NULL;
    esp_err_t ret = esp_board_device_get_handle("lcd_brightness", &backlight);
    if (ret != ESP_OK) {
        return ret;
    }
    ret = esp_lcd_new_panel_jd9365(handles->io_handle, &panel, &handles->panel_handle);
    if (ret != ESP_OK) {
        return ret;
    }
    int percent;
    ret = waveshare_p4_platform_get_brightness(backlight, &percent);
    if (ret != ESP_OK) {
        return ret;
    }
    // On error the Board Manager DSI factory caller releases the panel.
    return waveshare_p4_platform_set_brightness(backlight, percent);
}
#endif
