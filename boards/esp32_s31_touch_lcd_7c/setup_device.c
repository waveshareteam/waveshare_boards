/* SPDX-License-Identifier: Apache-2.0 */

#include "esp_lcd_touch_gt911.h"

/**
 * @brief Create a GT911 after the application resets it through the CH32V003.
 * @param io Panel IO at the address probed by Board Manager.
 * @param config Touch settings for the selected panel.
 * @param touch Receives the touch handle on success.
 * @return ESP_OK or the GT911 driver's error.
 */
__attribute__((weak)) esp_err_t lcd_touch_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                                          const esp_lcd_touch_config_t *config,
                                                          esp_lcd_touch_handle_t *touch)
{
    return esp_lcd_touch_new_i2c_gt911(io, config, touch);
}
