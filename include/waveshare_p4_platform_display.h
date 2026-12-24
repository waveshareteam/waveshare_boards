/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include "esp_board_manager_includes.h"

#if __has_include("esp_lcd_jd9365.h")
#include "esp_lcd_jd9365.h"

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

    // The panel driver uses i2c_bus to program 0x45 during creation. Let it
    // reuse Board Manager's I2C1 even when the LCD is the first device opened.
    void *i2c = NULL;
    esp_err_t ret = esp_board_periph_ref_handle(ESP_BOARD_PERIPH_NAME_I2C_MASTER, &i2c);
    if (ret != ESP_OK) {
        return ret;
    }
    ret = esp_lcd_new_panel_jd9365(handles->io_handle, &panel, &handles->panel_handle);
    esp_board_periph_unref_handle(ESP_BOARD_PERIPH_NAME_I2C_MASTER);
    return ret;
}
#endif
