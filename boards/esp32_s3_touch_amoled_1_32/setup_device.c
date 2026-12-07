/*
 * SPDX-FileCopyrightText: 2026 Anton Petrusevich
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <string.h>
#include "esp_log.h"
#include "esp_check.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_co5300.h"
#include "esp_lcd_touch_cst816s.h"
#include "esp_board_device.h"
#include "esp_board_periph.h"

static const char *TAG = "SETUP_DEVICE";

/* The visible 466 columns start at column 6 of the controller */
#define LCD_X_GAP 6

/* From 08_FactoryProgram of the product examples */
static const co5300_lcd_init_cmd_t vendor_specific_init_default[] = {
    {0xFE, (uint8_t[]){0x00}, 1, 0},
    {0xC4, (uint8_t[]){0x80}, 1, 0},
    {0x3A, (uint8_t[]){0x55}, 1, 0},
    {0x35, (uint8_t[]){0x00}, 1, 0},
    {0x53, (uint8_t[]){0x20}, 1, 0},
    {0x51, (uint8_t[]){0xFF}, 1, 0},
    {0x63, (uint8_t[]){0xFF}, 1, 0},
    {0x2A, (uint8_t[]){0x00, 0x06, 0x01, 0xD7}, 4, 0},
    {0x2B, (uint8_t[]){0x00, 0x00, 0x01, 0xD1}, 4, 0},
    {0x11, NULL, 0, 100},
    {0x29, NULL, 0, 0},
};

static const co5300_vendor_config_t vendor_config = {
    .init_cmds      = vendor_specific_init_default,
    .init_cmds_size = sizeof(vendor_specific_init_default) / sizeof(vendor_specific_init_default[0]),
    .flags          = {
        .use_qspi_interface = 1,
    }};

esp_err_t lcd_panel_factory_entry_t(esp_lcd_panel_io_handle_t io, const esp_lcd_panel_dev_config_t *panel_dev_config, esp_lcd_panel_handle_t *ret_panel)
{
    esp_lcd_panel_dev_config_t panel_dev_cfg = {0};
    memcpy(&panel_dev_cfg, panel_dev_config, sizeof(esp_lcd_panel_dev_config_t));
    panel_dev_cfg.vendor_config = (void *)&vendor_config;

    esp_err_t ret = esp_lcd_new_panel_co5300(io, &panel_dev_cfg, ret_panel);
    ESP_RETURN_ON_ERROR(ret, TAG, "esp_lcd_new_panel_co5300: %s", esp_err_to_name(ret));
    ret = esp_lcd_panel_reset(*ret_panel);
    ESP_GOTO_ON_ERROR(ret, err, TAG, "esp_lcd_panel_reset: %s", esp_err_to_name(ret));
    ret = esp_lcd_panel_init(*ret_panel);
    ESP_GOTO_ON_ERROR(ret, err, TAG, "esp_lcd_panel_init: %s", esp_err_to_name(ret));
    ret = esp_lcd_panel_set_gap(*ret_panel, LCD_X_GAP, 0);
    ESP_GOTO_ON_ERROR(ret, err, TAG, "esp_lcd_panel_set_gap: %s", esp_err_to_name(ret));
    ret = esp_lcd_panel_disp_on_off(*ret_panel, true);
    ESP_GOTO_ON_ERROR(ret, err, TAG, "esp_lcd_panel_disp_on_off: %s", esp_err_to_name(ret));
    return ESP_OK;

err:
    esp_lcd_panel_del(*ret_panel);
    *ret_panel = NULL;
    return ret;
}

esp_err_t lcd_touch_factory_entry_t(esp_lcd_panel_io_handle_t io, const esp_lcd_touch_config_t *touch_dev_config, esp_lcd_touch_handle_t *ret_touch)
{
    esp_lcd_touch_config_t touch_cfg = {0};
    memcpy(&touch_cfg, touch_dev_config, sizeof(esp_lcd_touch_config_t));
    esp_err_t ret = esp_lcd_touch_new_i2c_cst816s(io, &touch_cfg, ret_touch);
    ESP_RETURN_ON_ERROR(ret, TAG, "esp_lcd_touch_new_i2c_cst816s: %s", esp_err_to_name(ret));
    return ESP_OK;
}
