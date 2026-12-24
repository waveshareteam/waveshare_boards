/* SPDX-License-Identifier: Apache-2.0 */

#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_st7789.h"
#include "../../include/waveshare_cst816s.h"

esp_err_t esp_board_runtime_pre_init(void)
{
    return waveshare_cst816s_prepare();
}

esp_err_t lcd_panel_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_panel_dev_config_t *config,
                                    esp_lcd_panel_handle_t *ret_panel)
{
    esp_err_t ret = esp_lcd_new_panel_st7789(io, config, ret_panel);
    if (ret != ESP_OK) {
        return ret;
    }
    // The visible 280 rows start at row 20. ST7789 keeps this software offset across reset.
    return esp_lcd_panel_set_gap(*ret_panel, 0, 20);
}

esp_err_t lcd_touch_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_touch_config_t *config,
                                    esp_lcd_touch_handle_t *ret_touch)
{
    return esp_lcd_touch_new_i2c_cst816s(io, config, ret_touch);
}
