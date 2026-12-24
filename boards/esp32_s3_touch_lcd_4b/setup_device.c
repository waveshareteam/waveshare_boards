/* SPDX-License-Identifier: Apache-2.0 */

#include "dev_power_ctrl.h"
#include "esp_board_manager.h"
#include "esp_io_expander_tca9554.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "../../include/waveshare_s3_rgb_st7701.h"

#define PA_ENABLE   IO_EXPANDER_PIN_NUM_3
#define TOUCH_RESET IO_EXPANDER_PIN_NUM_5
#define TOUCH_INT   IO_EXPANDER_PIN_NUM_6

static const char *TAG = "ws_lcd_4b";

esp_err_t io_expander_factory_entry_t(i2c_master_bus_handle_t bus, uint16_t address,
                                      esp_io_expander_handle_t *out)
{
    ESP_RETURN_ON_ERROR(esp_io_expander_new_i2c_tca9554(bus, address, out), TAG, "Create TCA9554");
    // Hold INT low across reset so the GT911 selects address 0x5d before probing.
    ESP_RETURN_ON_ERROR(esp_io_expander_set_dir(*out, TOUCH_RESET | TOUCH_INT, IO_EXPANDER_OUTPUT),
                        TAG, "Configure touch pins");
    ESP_RETURN_ON_ERROR(esp_io_expander_set_level(*out, TOUCH_INT, 0), TAG, "Pull INT low");
    vTaskDelay(pdMS_TO_TICKS(200));
    ESP_RETURN_ON_ERROR(esp_io_expander_set_level(*out, TOUCH_RESET, 0), TAG, "Assert touch reset");
    vTaskDelay(pdMS_TO_TICKS(200));
    ESP_RETURN_ON_ERROR(esp_io_expander_set_level(*out, TOUCH_RESET, 1), TAG, "Release touch reset");
    vTaskDelay(pdMS_TO_TICKS(200));
    return esp_io_expander_set_dir(*out, TOUCH_INT, IO_EXPANDER_INPUT);
}

static int init_display(void *cfg, int cfg_size, void **handle)
{
    if (!cfg || cfg_size != sizeof(dev_display_lcd_config_t) || !handle) {
        return ESP_ERR_INVALID_ARG;
    }
    // Let depends_on own the reference. A separate io_expander_name reference
    // cannot be released by public deinit while touch or the PA still uses it.
    esp_io_expander_handle_t *expander = NULL;
    ESP_RETURN_ON_ERROR(esp_board_device_get_handle("gpio_expander", (void **)&expander), TAG, "Get TCA9554");
    dev_display_lcd_config_t display = *(const dev_display_lcd_config_t *)cfg;
    display.sub_cfg.rgb_3wire_spi.io_3wire_spi_config.line_config.io_expander = *expander;
    return dev_display_lcd_init(&display, sizeof(display), handle);
}

esp_err_t esp_board_runtime_pre_init(void)
{
    return esp_board_device_set_ops("display_lcd", init_display, dev_display_lcd_deinit);
}

esp_err_t lcd_panel_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_panel_dev_config_t *config,
                                    esp_lcd_panel_handle_t *ret_panel)
{
    return waveshare_s3_rgb_new_panel(io, config, ret_panel);
}

esp_err_t lcd_touch_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_touch_config_t *config,
                                    esp_lcd_touch_handle_t *ret_touch)
{
    return esp_lcd_touch_new_i2c_gt911(io, config, ret_touch);
}

static int set_amplifier_power(void *context, const char *device_name, bool on)
{
    esp_io_expander_handle_t *expander = NULL;
    ESP_RETURN_ON_ERROR(esp_board_device_get_handle("gpio_expander", (void **)&expander), TAG, "Get TCA9554");
    return esp_io_expander_set_level(*expander, PA_ENABLE, on);
}

static int deinit_amplifier(void *context)
{
    return set_amplifier_power(context, "audio_dac", false);
}

static const dev_power_ctrl_custom_ops_t amplifier_ops = {
    .set_power = set_amplifier_power,
    .deinit = deinit_amplifier,
};
DEVICE_EXTRA_FUNC_REGISTER(audio_power_ctrl, &amplifier_ops);
