/*
 * SPDX-FileCopyrightText: 2026 Waveshare Team
 * SPDX-License-Identifier: Apache-2.0
 *
 * ESP32-C6-Touch-AMOLED-2.16 PMU settings and SH8601 commands adapted from
 * waveshareteam/Waveshare-ESP32-components, bsp/esp32_c6_touch_amoled_2_16
 * at 6dfe9e55d7ebbb6dc0de0176feb063bc9b04c69d.
 */

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_board_device.h"
#include "esp_board_manager.h"
#include "esp_board_periph.h"
#include "dev_audio_codec.h"
#include "dev_custom.h"
#include "dev_lcd_touch.h"
#include "gen_board_device_custom.h"
#include "esp_lcd_sh8601.h"
#include "esp_lcd_touch_cst9217.h"

static const char *TAG = "c6_amoled_2_16";

enum {
    AXP2101_CHIP_ID = 0x03,
    AXP2101_LDO_ENABLE = 0x90,
    ALDO2_AUDIO = 1 << 1,
    ALDO3_DISPLAY = 1 << 2,
};

/* The display and speaker share one enable register on the board's AXP2101. */
static SemaphoreHandle_t ldo_lock;

static esp_err_t pmu_read(i2c_master_dev_handle_t pmu, uint8_t reg, uint8_t *value)
{
    return i2c_master_transmit_receive(pmu, &reg, 1, value, 1, 100);
}

static esp_err_t pmu_update(i2c_master_dev_handle_t pmu, uint8_t reg, uint8_t mask, uint8_t value)
{
    uint8_t current;
    ESP_RETURN_ON_ERROR(pmu_read(pmu, reg, &current), TAG, "Read AXP2101 0x%02x", reg);
    const uint8_t data[] = {reg, (current & ~mask) | (value & mask)};
    if (current == data[1]) {
        return ESP_OK;
    }
    ESP_RETURN_ON_ERROR(i2c_master_transmit(pmu, data, sizeof(data), 100), TAG, "Write AXP2101 0x%02x", reg);
    ESP_RETURN_ON_ERROR(pmu_read(pmu, reg, &current), TAG, "Verify AXP2101 0x%02x", reg);
    ESP_RETURN_ON_FALSE((current & mask) == (value & mask), ESP_ERR_INVALID_RESPONSE, TAG,
                        "AXP2101 0x%02x read 0x%02x, expected 0x%02x under mask 0x%02x", reg, current, value, mask);
    return ESP_OK;
}

static esp_err_t pmu_configure(i2c_master_dev_handle_t pmu)
{
    uint8_t id;
    ESP_RETURN_ON_ERROR(pmu_read(pmu, AXP2101_CHIP_ID, &id), TAG, "Read PMU identity");
    ESP_RETURN_ON_FALSE(id == 0x4a, ESP_ERR_NOT_FOUND, TAG, "Unexpected PMU ID 0x%02x", id);

    static const struct {
        uint8_t reg, mask, value;
    } settings[] = {
        {0x16, 0x07, 0x05},  // VBUS input limit, 2 A
        {0x82, 0x1f, 0x12},  // DCDC1, 3.3 V
        {0x92, 0x1f, 0x1c},  // ALDO1, 3.3 V
        {0x93, 0x1f, 0x1c},  // ALDO2, 3.3 V
        {0x94, 0x1f, 0x1c},  // ALDO3, 3.3 V
        {0x95, 0x1f, 0x0d},  // ALDO4, 1.8 V
        {0x80, 0x01, 0x01},  // Enable DCDC1
        {AXP2101_LDO_ENABLE, 0x09, 0x09},  // Enable ALDO1 and ALDO4
        // The product's precharge enum spans 0..8. Replace a stale 0x6 as well as 0x0.
        {0x61, 0x0f, 0x02},  // Precharge, 50 mA
        {0x62, 0x1f, 0x0b},  // Charge current, 500 mA
        {0x63, 0x0f, 0x02},  // Termination, 50 mA
        {0x30, 0x03, 0x01},  // Battery voltage ADC
        {0x68, 0x01, 0x01},  // Battery detection
    };
    for (size_t i = 0; i < sizeof(settings) / sizeof(settings[0]); ++i) {
        ESP_RETURN_ON_ERROR(pmu_update(pmu, settings[i].reg, settings[i].mask, settings[i].value),
                            TAG, "Configure AXP2101");
    }
    return ESP_OK;
}

static int pmu_init(void *cfg, int size, void **handle)
{
    const dev_custom_axp2101_power_manager_config_t *config = cfg;
    if (!config || size != sizeof(*config) || !handle) {
        return ESP_ERR_INVALID_ARG;
    }
    void *bus = NULL;
    ESP_RETURN_ON_ERROR(esp_board_periph_ref_handle(config->peripheral_name, &bus), TAG, "Get PMU bus");
    const i2c_device_config_t device = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = config->i2c_addr,
        .scl_speed_hz = config->frequency,
    };
    i2c_master_dev_handle_t pmu = NULL;
    esp_err_t ret = i2c_master_bus_add_device(bus, &device, &pmu);
    if (ret == ESP_OK) {
        ret = pmu_configure(pmu);
    }
    if (ret == ESP_OK) {
        ldo_lock = xSemaphoreCreateMutex();
        if (!ldo_lock) {
            ret = ESP_ERR_NO_MEM;
        }
    }
    if (ret != ESP_OK) {
        if (pmu) {
            i2c_master_bus_rm_device(pmu);
        }
        esp_board_periph_unref_handle(config->peripheral_name);
        return ret;
    }
    *handle = pmu;
    return ESP_OK;
}

static int pmu_deinit(void *handle)
{
    dev_custom_axp2101_power_manager_config_t *config = NULL;
    ESP_RETURN_ON_ERROR(esp_board_device_get_config_by_handle(handle, (void **)&config), TAG, "Get PMU config");
    ESP_RETURN_ON_ERROR(i2c_master_bus_rm_device(handle), TAG, "Remove AXP2101");
    vSemaphoreDelete(ldo_lock);
    ldo_lock = NULL;
    esp_board_periph_unref_handle(config->peripheral_name);
    return ESP_OK;
}

CUSTOM_DEVICE_IMPLEMENT(axp2101_power_manager, pmu_init, pmu_deinit);

static esp_err_t set_ldo(uint8_t mask, bool enable)
{
    void *pmu = NULL;
    ESP_RETURN_ON_ERROR(esp_board_device_get_handle("axp2101_power_manager", &pmu), TAG, "Get PMU");
    ESP_RETURN_ON_FALSE(xSemaphoreTake(ldo_lock, pdMS_TO_TICKS(100)) == pdTRUE,
                        ESP_ERR_TIMEOUT, TAG, "Lock PMU");
    esp_err_t ret = pmu_update(pmu, AXP2101_LDO_ENABLE, mask, enable ? mask : 0);
    xSemaphoreGive(ldo_lock);
    return ret;
}

static int speaker_init(void *cfg, int size, void **handle)
{
    ESP_RETURN_ON_ERROR(set_ldo(ALDO2_AUDIO, true), TAG, "Enable speaker");
    int ret = dev_audio_codec_init(cfg, size, handle);
    if (ret != ESP_OK) {
        set_ldo(ALDO2_AUDIO, false);
    }
    return ret;
}

static int speaker_deinit(void *handle)
{
    ESP_RETURN_ON_ERROR(set_ldo(ALDO2_AUDIO, false), TAG, "Disable speaker");
    return dev_audio_codec_deinit(handle);
}

static const sh8601_lcd_init_cmd_t lcd_init_cmds[] = {
    {0x11, NULL, 0, 600},
    {0xFE, (const uint8_t[]){0x20}, 1, 0},
    {0x19, (const uint8_t[]){0x10}, 1, 0},
    {0x1C, (const uint8_t[]){0xA0}, 1, 0},
    {0xFE, (const uint8_t[]){0x00}, 1, 0},
    {0xC4, (const uint8_t[]){0x80}, 1, 0},
    {0x3A, (const uint8_t[]){0x55}, 1, 0},
    {0x35, (const uint8_t[]){0x00}, 1, 0},
    {0x36, (const uint8_t[]){0x30}, 1, 0},
    {0x53, (const uint8_t[]){0x20}, 1, 0},
    {0x51, (const uint8_t[]){0xFF}, 1, 0},
    {0x63, (const uint8_t[]){0xFF}, 1, 0},
    {0x2A, (const uint8_t[]){0x00, 0x00, 0x01, 0xDF}, 4, 0},
    {0x2B, (const uint8_t[]){0x00, 0x00, 0x01, 0xDF}, 4, 0},
    {0x29, NULL, 0, 100},
};

esp_err_t lcd_panel_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_panel_dev_config_t *config,
                                    esp_lcd_panel_handle_t *ret_panel)
{
    ESP_RETURN_ON_ERROR(set_ldo(ALDO3_DISPLAY, false), TAG, "Disable display");
    vTaskDelay(pdMS_TO_TICKS(100));
    ESP_RETURN_ON_ERROR(set_ldo(ALDO3_DISPLAY, true), TAG, "Enable display");
    vTaskDelay(pdMS_TO_TICKS(100));

    static const sh8601_vendor_config_t vendor = {
        .init_cmds = lcd_init_cmds,
        .init_cmds_size = sizeof(lcd_init_cmds) / sizeof(lcd_init_cmds[0]),
        .flags.use_qspi_interface = 1,
    };
    esp_lcd_panel_dev_config_t panel = *config;
    panel.vendor_config = (void *)&vendor;
    /* Board Manager calls reset, init and display on once after the factory. */
    return esp_lcd_new_panel_sh8601(io, &panel, ret_panel);
}

static int touch_init(void *cfg, int size, void **handle)
{
    const dev_lcd_touch_config_t *device = cfg;
    if (!device || size != sizeof(*device) || !handle) {
        return ESP_ERR_INVALID_ARG;
    }
    /* Release reset before the Board Manager address probe. The CST9217 driver
       performs its 10 ms low / 50 ms high reset and owns the pin for recovery. */
    const gpio_num_t pin = device->touch_config.rst_gpio_num;
    if (pin == GPIO_NUM_NC) {
        return dev_lcd_touch_init(cfg, size, handle);
    }
    ESP_RETURN_ON_ERROR(gpio_set_direction(pin, GPIO_MODE_OUTPUT), TAG, "Configure touch reset");
    int ret = gpio_set_level(pin, !device->touch_config.levels.reset);
    if (ret == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(50));
        ret = dev_lcd_touch_init(cfg, size, handle);
    }
    if (ret != ESP_OK) {
        gpio_reset_pin(pin);
    }
    return ret;
}

esp_err_t lcd_touch_factory_entry_t(esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_touch_config_t *config,
                                    esp_lcd_touch_handle_t *ret_touch)
{
    return esp_lcd_touch_new_i2c_cst9217(io, config, ret_touch);
}

esp_err_t esp_board_runtime_pre_init(void)
{
    ESP_RETURN_ON_ERROR(esp_board_device_set_ops("audio_dac", speaker_init, speaker_deinit), TAG, "Set PA control");
    return esp_board_device_set_ops("lcd_touch", touch_init, dev_lcd_touch_deinit);
}
