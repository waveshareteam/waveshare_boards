/*
 * SPDX-FileCopyrightText: 2026 Waveshare Team
 * SPDX-License-Identifier: Apache-2.0
 */

#include "dev_display_lcd.h"
#include "dev_fs_fat.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "../../include/waveshare_c6_amoled_1_8_audio.h"
#include "../../include/waveshare_amoled_1_8.h"

CUSTOM_DEVICE_IMPLEMENT(display_touch_reset, waveshare_amoled_1_8_reset_init, waveshare_amoled_1_8_reset_deinit);
CUSTOM_DEVICE_IMPLEMENT(audio_pa, waveshare_c6_amoled_1_8_pa_init, waveshare_c6_amoled_1_8_pa_deinit);

// Deselect both devices before the first SPI2 transfer. The device drivers
// take over their respective CS lines when the application opens them.
esp_err_t esp_board_runtime_pre_init(void)
{
    const dev_display_lcd_config_t *lcd = NULL;
    const dev_fs_fat_config_t *sd = NULL;
    ESP_RETURN_ON_ERROR(esp_board_device_get_config("display_lcd", (void **)&lcd), "amoled_1_8", "LCD config");
    ESP_RETURN_ON_ERROR(esp_board_device_get_config("fs_sdcard", (void **)&sd), "amoled_1_8", "SD config");

    const gpio_num_t lcd_cs = lcd->sub_cfg.spi.io_spi_config.cs_gpio_num;
    const gpio_num_t sd_cs = sd->sub_cfg.spi.cs_gpio_num;
    if (lcd_cs == sd_cs || !GPIO_IS_VALID_OUTPUT_GPIO(lcd_cs) || !GPIO_IS_VALID_OUTPUT_GPIO(sd_cs)) {
        return ESP_ERR_INVALID_ARG;
    }
    ESP_RETURN_ON_ERROR(gpio_set_level(lcd_cs, 1), "amoled_1_8", "Deselect LCD");
    ESP_RETURN_ON_ERROR(gpio_set_level(sd_cs, 1), "amoled_1_8", "Deselect SD");
    const gpio_config_t idle = {
        .pin_bit_mask = (1ULL << lcd_cs) | (1ULL << sd_cs),
        .mode = GPIO_MODE_OUTPUT,
    };
    return gpio_config(&idle);
}

esp_err_t io_expander_factory_entry_t(i2c_master_bus_handle_t bus, uint16_t addr,
                                      esp_io_expander_handle_t *out)
{
    return esp_io_expander_new_i2c_tca9554(bus, addr, out);
}

esp_err_t lcd_panel_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_panel_dev_config_t *config,
                                    esp_lcd_panel_handle_t *ret_panel)
{
    return waveshare_amoled_1_8_new_panel(io, config, ret_panel);
}

esp_err_t lcd_touch_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_touch_config_t *config,
                                    esp_lcd_touch_handle_t *ret_touch)
{
    return waveshare_amoled_1_8_new_touch(io, config, ret_touch);
}
