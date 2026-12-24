/*
 * SPDX-FileCopyrightText: 2026 Waveshare Team
 * SPDX-License-Identifier: Apache-2.0
 */

#include "../../include/waveshare_amoled_1_8_expander.h"
#include "../../include/waveshare_c6_amoled_1_8_audio.h"
#include "../../include/waveshare_amoled_1_8_v2_display.h"
#include "esp_lcd_touch_cst816s.h"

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
    return waveshare_amoled_1_8_v2_new_panel(io, config, ret_panel);
}

esp_err_t lcd_touch_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_touch_config_t *config,
                                    esp_lcd_touch_handle_t *ret_touch)
{
    return esp_lcd_touch_new_i2c_cst816s(io, config, ret_touch);
}
