/* SPDX-License-Identifier: Apache-2.0 */

#include "custom_io_expander_ch32v003.h"
#include "driver/gpio.h"
#include "esp_board_manager.h"
#include "esp_lcd_panel_interface.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "../../include/waveshare_s3_rgb_st7701.h"

#define I2C_SDA       GPIO_NUM_15
#define I2C_SCL       GPIO_NUM_7
#define TOUCH_RESET   IO_EXPANDER_PIN_NUM_1
#define LCD_RESET     IO_EXPANDER_PIN_NUM_3
#define SYSTEM_ENABLE IO_EXPANDER_PIN_NUM_5
#define BUZZER_ENABLE IO_EXPANDER_PIN_NUM_6
#define RTC_INTERRUPT IO_EXPANDER_PIN_NUM_7

static const char *TAG = "ws_lcd_4";

// The product examples recover SDA and send a STOP before probing the CH32V003.
// Do this before Board Manager creates the master bus or any attached device.
esp_err_t esp_board_runtime_pre_init(void)
{
    esp_err_t ret;
    const gpio_config_t pins = {
        .pin_bit_mask = (1ULL << I2C_SDA) | (1ULL << I2C_SCL),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&pins), TAG, "Configure I2C recovery pins");
    esp_rom_delay_us(20);
    ESP_GOTO_ON_ERROR(gpio_set_level(I2C_SCL, 1), cleanup, TAG, "Release SCL");
    ESP_GOTO_ON_ERROR(gpio_set_direction(I2C_SCL, GPIO_MODE_OUTPUT_OD), cleanup, TAG, "Configure SCL");
    esp_rom_delay_us(10);
    for (int i = 0; i < 9 && !gpio_get_level(I2C_SDA); ++i) {
        ESP_GOTO_ON_ERROR(gpio_set_level(I2C_SCL, 0), cleanup, TAG, "Pull SCL low");
        esp_rom_delay_us(10);
        ESP_GOTO_ON_ERROR(gpio_set_level(I2C_SCL, 1), cleanup, TAG, "Release SCL");
        esp_rom_delay_us(10);
    }
    ESP_GOTO_ON_ERROR(gpio_set_level(I2C_SDA, 0), cleanup, TAG, "Pull SDA low");
    ESP_GOTO_ON_ERROR(gpio_set_direction(I2C_SDA, GPIO_MODE_OUTPUT_OD), cleanup, TAG, "Configure SDA");
    esp_rom_delay_us(10);
    ESP_GOTO_ON_ERROR(gpio_set_level(I2C_SDA, 1), cleanup, TAG, "Send STOP");
    esp_rom_delay_us(10);
    ESP_GOTO_ON_ERROR(gpio_config(&pins), cleanup, TAG, "Release I2C pins");
    vTaskDelay(pdMS_TO_TICKS(20));
    return ESP_OK;

cleanup:
    gpio_reset_pin(I2C_SDA);
    gpio_reset_pin(I2C_SCL);
    return ret;
}

esp_err_t io_expander_factory_entry_t(i2c_master_bus_handle_t bus, uint16_t address,
                                      esp_io_expander_handle_t *out)
{
    ESP_RETURN_ON_ERROR(custom_io_expander_new_i2c_ch32v003(bus, address, out), TAG, "Create CH32V003");
    const uint32_t outputs = TOUCH_RESET | LCD_RESET | SYSTEM_ENABLE | BUZZER_ENABLE;
    ESP_RETURN_ON_ERROR(esp_io_expander_set_dir(*out, outputs, IO_EXPANDER_OUTPUT), TAG, "Set outputs");
    ESP_RETURN_ON_ERROR(esp_io_expander_set_dir(*out, RTC_INTERRUPT, IO_EXPANDER_INPUT), TAG, "Set RTC input");
    ESP_RETURN_ON_ERROR(esp_io_expander_set_level(*out, outputs, 0), TAG, "Assert resets");
    vTaskDelay(pdMS_TO_TICKS(200));
    ESP_RETURN_ON_ERROR(esp_io_expander_set_level(*out, TOUCH_RESET | LCD_RESET | SYSTEM_ENABLE, 1),
                        TAG, "Enable system and release resets");
    vTaskDelay(pdMS_TO_TICKS(200));
    return ESP_OK;
}

// GPIO1/2 become SDMMC CMD/CLK after the ST7701 releases its command bus.
// The init table already enables the display, so use the active-low PWM for blanking.
static esp_err_t display_on_off(esp_lcd_panel_t *panel, bool on)
{
    esp_io_expander_handle_t *expander = NULL;
    ESP_RETURN_ON_ERROR(esp_board_device_get_handle("gpio_expander", (void **)&expander), TAG, "Get CH32V003");
    return custom_io_expander_set_pwm(*expander, on ? 0 : UINT8_MAX);
}

esp_err_t lcd_panel_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_panel_dev_config_t *config,
                                    esp_lcd_panel_handle_t *ret_panel)
{
    ESP_RETURN_ON_ERROR(waveshare_s3_rgb_new_panel(io, config, ret_panel), TAG, "Create ST7701");
    (*ret_panel)->disp_on_off = display_on_off;
    return ESP_OK;
}

esp_err_t lcd_touch_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_touch_config_t *config,
                                    esp_lcd_touch_handle_t *ret_touch)
{
    return esp_lcd_touch_new_i2c_gt911(io, config, ret_touch);
}
