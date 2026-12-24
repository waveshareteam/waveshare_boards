/* SPDX-License-Identifier: Apache-2.0 */

#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_board_device.h"
#include "esp_board_periph.h"
#include "dev_custom.h"
#include "gen_board_device_custom.h"

static const char *TAG = "AXP2101";

static esp_err_t read_reg(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t *value)
{
    return i2c_master_transmit_receive(dev, &reg, 1, value, 1, 1000);
}

static esp_err_t configure_axp2101(i2c_master_dev_handle_t dev)
{
    uint8_t value;
    ESP_RETURN_ON_ERROR(read_reg(dev, 0x03, &value), TAG, "Read chip ID failed");
    ESP_RETURN_ON_FALSE(value == 0x4A, ESP_ERR_NOT_FOUND, TAG, "Unexpected chip ID 0x%02x", value);

    /* Factory system_status and 01_AXP2101 charging profile. Compare entire
     * setting fields, including high bits left by a previous configuration.
     * Leave rail enables, charger enable and key behaviour unchanged. */
    static const struct {
        uint8_t reg;
        uint8_t mask;
        uint8_t value;
    } fields[] = {
        {0x30, 0x02, 0x00},  // TS measurement off
        {0x61, 0x0F, 0x02},  // 50 mA precharge
        {0x62, 0x1F, 0x0A},  // 400 mA constant current
        {0x63, 0x0F, 0x01},  // 25 mA termination
        {0x64, 0x07, 0x03},  // 4.2 V
    };
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i) {
        const uint8_t reg = fields[i].reg;
        const uint8_t mask = fields[i].mask;
        ESP_RETURN_ON_ERROR(read_reg(dev, reg, &value), TAG, "Read 0x%02x failed", reg);
        if ((value & mask) != fields[i].value) {
            const uint8_t data[] = {reg, (value & ~mask) | fields[i].value};
            ESP_RETURN_ON_ERROR(i2c_master_transmit(dev, data, sizeof(data), 1000),
                                TAG, "Write 0x%02x failed", reg);
            ESP_RETURN_ON_ERROR(read_reg(dev, reg, &value), TAG, "Readback 0x%02x failed", reg);
            ESP_RETURN_ON_FALSE((value & mask) == fields[i].value, ESP_ERR_INVALID_RESPONSE,
                                TAG, "Verification failed at 0x%02x, read 0x%02x", reg, value);
        }
    }
    return ESP_OK;
}

static int power_manager_init(void *config, int size, void **handle)
{
    const dev_custom_axp2101_power_manager_config_t *cfg = config;
    if (!cfg || size != sizeof(*cfg) || !handle) {
        return ESP_ERR_INVALID_ARG;
    }
    i2c_master_bus_handle_t bus = NULL;
    ESP_RETURN_ON_ERROR(esp_board_periph_ref_handle(cfg->peripheral_name, (void **)&bus),
                        TAG, "Get I2C bus failed");
    const i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = cfg->i2c_addr,
        .scl_speed_hz = cfg->frequency,
    };
    i2c_master_dev_handle_t dev = NULL;
    esp_err_t ret = i2c_master_bus_add_device(bus, &device_config, &dev);
    if (ret == ESP_OK) {
        ret = configure_axp2101(dev);
        if (ret == ESP_OK) {
            *handle = dev;
            return ESP_OK;
        }
        i2c_master_bus_rm_device(dev);
    }
    esp_board_periph_unref_handle(cfg->peripheral_name);
    return ret;
}

static int power_manager_deinit(void *handle)
{
    const dev_custom_axp2101_power_manager_config_t *cfg = NULL;
    ESP_RETURN_ON_ERROR(esp_board_device_get_config_by_handle(handle, (void **)&cfg),
                        TAG, "Get AXP2101 configuration failed");
    ESP_RETURN_ON_ERROR(i2c_master_bus_rm_device(handle), TAG, "Remove AXP2101 failed");
    return esp_board_periph_unref_handle(cfg->peripheral_name);
}

CUSTOM_DEVICE_IMPLEMENT(axp2101_power_manager, power_manager_init, power_manager_deinit);
