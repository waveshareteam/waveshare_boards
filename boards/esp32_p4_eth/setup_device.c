/* SPDX-License-Identifier: Apache-2.0 */

#include "../../include/waveshare_p4_platform_display.h"
#include "esp_lcd_touch_gt911.h"

// Strong panel and touch factories from a selected DSI overlay take precedence.
#if __has_include("esp_lcd_jd9365.h")
__attribute__((weak)) esp_err_t lcd_dsi_panel_factory_entry_t(esp_lcd_dsi_bus_handle_t bus,
                                                              dev_display_lcd_config_t *cfg,
                                                              dev_display_lcd_handles_t *handles)
{
    return waveshare_p4_platform_new_panel(bus, cfg, handles);
}
#endif

__attribute__((weak)) esp_err_t lcd_touch_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                                          const esp_lcd_touch_config_t *config,
                                                          esp_lcd_touch_handle_t *touch)
{
    return esp_lcd_touch_new_i2c_gt911(io, config, touch);
}

#include "dev_ethernet.h"
#include "esp_eth_phy_ip101.h"

ESP_BOARD_ETHERNET_PHY_REGISTER(ip101, esp_eth_phy_new_ip101, NULL);
