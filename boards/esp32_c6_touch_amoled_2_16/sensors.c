/* SPDX-License-Identifier: Apache-2.0 */

#include <stdlib.h>
#include "esp_check.h"
#include "esp_board_periph.h"
#include "dev_custom.h"
#include "gen_board_device_custom.h"
#include "pcf85063a.h"
#include "qmi8658.h"

static const char *TAG = "c6_amoled_sensors";

/* These driver versions leave the I2C device registered after a failed probe
   and expose no deinit function. Release the device before its bus reference. */
static esp_err_t remove_sensor(void *handle, i2c_master_bus_handle_t bus, i2c_master_dev_handle_t device)
{
    const char *name = NULL;
    ESP_RETURN_ON_ERROR(esp_board_periph_get_name_by_handle(bus, &name), TAG, "Get sensor bus name");
    if (device) {
        ESP_RETURN_ON_ERROR(i2c_master_bus_rm_device(device), TAG, "Remove sensor");
    }
    free(handle);
    esp_board_periph_unref_handle(name);
    return ESP_OK;
}

static int imu_deinit(void *handle)
{
    qmi8658_dev_t *imu = handle;
    return remove_sensor(imu, imu->bus_handle, imu->dev_handle);
}

static int imu_init(void *cfg, int size, void **handle)
{
    const dev_custom_imu_qmi8658_config_t *config = cfg;
    if (!config || size != sizeof(*config) || !handle) {
        return ESP_ERR_INVALID_ARG;
    }
    void *bus = NULL;
    ESP_RETURN_ON_ERROR(esp_board_periph_ref_handle(config->peripheral_name, &bus), TAG, "Get IMU bus");
    qmi8658_dev_t *imu = calloc(1, sizeof(*imu));
    if (!imu) {
        esp_board_periph_unref_handle(config->peripheral_name);
        return ESP_ERR_NO_MEM;
    }
    /* Driver 2.0.3 selects 8 g and 512 dps at 1 kHz for both sensors. */
    esp_err_t ret = qmi8658_init(imu, bus, config->address);
    if (ret != ESP_OK) {
        imu_deinit(imu);
        return ret;
    }
    qmi8658_set_accel_unit_mps2(imu, true);
    qmi8658_set_gyro_unit_rads(imu, true);
    qmi8658_set_display_precision(imu, 4);
    *handle = imu;
    return ESP_OK;
}

static int rtc_deinit(void *handle)
{
    pcf85063a_dev_t *rtc = handle;
    return remove_sensor(rtc, rtc->bus_handle, rtc->dev_handle);
}

static int rtc_init(void *cfg, int size, void **handle)
{
    const dev_custom_rtc_pcf85063a_config_t *config = cfg;
    if (!config || size != sizeof(*config) || !handle) {
        return ESP_ERR_INVALID_ARG;
    }
    void *bus = NULL;
    ESP_RETURN_ON_ERROR(esp_board_periph_ref_handle(config->peripheral_name, &bus), TAG, "Get RTC bus");
    pcf85063a_dev_t *rtc = calloc(1, sizeof(*rtc));
    if (!rtc) {
        esp_board_periph_unref_handle(config->peripheral_name);
        return ESP_ERR_NO_MEM;
    }
    esp_err_t ret = pcf85063a_init(rtc, bus, config->address);
    if (ret != ESP_OK) {
        rtc_deinit(rtc);
        return ret;
    }
    *handle = rtc;
    return ESP_OK;
}

CUSTOM_DEVICE_IMPLEMENT(imu_qmi8658, imu_init, imu_deinit);
CUSTOM_DEVICE_IMPLEMENT(rtc_pcf85063a, rtc_init, rtc_deinit);
