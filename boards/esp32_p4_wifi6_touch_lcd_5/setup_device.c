#include "esp_board_manager_includes.h"
#include "esp_lcd_hx8394.h"
#include "esp_lcd_touch_gt911.h"

__attribute__((weak)) esp_err_t lcd_dsi_panel_factory_entry_t(esp_lcd_dsi_bus_handle_t dsi_handle,
                                                             dev_display_lcd_config_t *lcd_cfg,
                                                             dev_display_lcd_handles_t *lcd_handles)
{
    if (!dsi_handle || !lcd_cfg || !lcd_handles || !lcd_handles->io_handle) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_lcd_dpi_panel_config_t dpi = lcd_cfg->sub_cfg.dsi.dpi_config;

    // Use the driver's built-in command table, as in the LCD-5 BSP.
    hx8394_vendor_config_t vendor = {
        .mipi_config = {
            .dsi_bus = dsi_handle,
            .dpi_config = &dpi,
            .lane_num = 2,
        },
    };
    esp_lcd_panel_dev_config_t panel = {
        .reset_gpio_num = lcd_cfg->sub_cfg.dsi.reset_gpio_num,
        .flags.reset_active_high = lcd_cfg->sub_cfg.dsi.reset_active_high,
        .rgb_ele_order = lcd_cfg->rgb_ele_order,
        .bits_per_pixel = lcd_cfg->bits_per_pixel,
        .data_endian = lcd_cfg->data_endian,
        .vendor_config = &vendor,
    };
    return esp_lcd_new_panel_hx8394(lcd_handles->io_handle, &panel, &lcd_handles->panel_handle);
}

__attribute__((weak)) esp_err_t lcd_touch_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                                         const esp_lcd_touch_config_t *cfg,
                                                         esp_lcd_touch_handle_t *touch)
{
    return esp_lcd_touch_new_i2c_gt911(io, cfg, touch);
}
