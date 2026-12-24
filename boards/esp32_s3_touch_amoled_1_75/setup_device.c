/* SPDX-License-Identifier: Apache-2.0 */

#include "esp_io_expander_tca9554.h"
#include "esp_lcd_co5300.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch_cst9217.h"

/* ESP32-S3-Touch-AMOLED-1.75 BSP 3.0.2. The visible columns start at 6. */
static const co5300_lcd_init_cmd_t lcd_init_cmds[] = {
    {0xFE, (const uint8_t[]){0x20}, 1, 0},
    {0x19, (const uint8_t[]){0x10}, 1, 0},
    {0x1C, (const uint8_t[]){0xA0}, 1, 0},
    {0xFE, (const uint8_t[]){0x00}, 1, 0},
    {0xC4, (const uint8_t[]){0x80}, 1, 0},
    {0x3A, (const uint8_t[]){0x55}, 1, 0},
    {0x35, (const uint8_t[]){0x00}, 1, 0},
    {0x53, (const uint8_t[]){0x20}, 1, 0},
    {0x51, (const uint8_t[]){0xFF}, 1, 0},
    {0x63, (const uint8_t[]){0xFF}, 1, 0},
    {0x2A, (const uint8_t[]){0x00, 0x06, 0x01, 0xD7}, 4, 0},
    {0x2B, (const uint8_t[]){0x00, 0x00, 0x01, 0xD1}, 4, 600},
    {0x11, NULL, 0, 600},
    {0x29, NULL, 0, 0},
};

esp_err_t lcd_panel_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_panel_dev_config_t *config,
                                    esp_lcd_panel_handle_t *ret_panel)
{
    static const co5300_vendor_config_t vendor_config = {
        .init_cmds = lcd_init_cmds,
        .init_cmds_size = sizeof(lcd_init_cmds) / sizeof(lcd_init_cmds[0]),
        .flags.use_qspi_interface = 1,
    };
    esp_lcd_panel_dev_config_t panel_config = *config;
    panel_config.vendor_config = (void *)&vendor_config;
    esp_err_t ret = esp_lcd_new_panel_co5300(io, &panel_config, ret_panel);
    if (ret != ESP_OK) {
        return ret;
    }
    /* Board Manager performs the reset, initialization and display-on sequence. */
    return esp_lcd_panel_set_gap(*ret_panel, 6, 0);
}

esp_err_t lcd_touch_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_touch_config_t *config,
                                    esp_lcd_touch_handle_t *ret_touch)
{
    return esp_lcd_touch_new_i2c_cst9217(io, config, ret_touch);
}

esp_err_t io_expander_factory_entry_t(i2c_master_bus_handle_t bus, uint16_t address,
                                      esp_io_expander_handle_t *ret_expander)
{
    return esp_io_expander_new_i2c_tca9554(bus, address, ret_expander);
}
