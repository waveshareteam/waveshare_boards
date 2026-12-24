/* SPDX-License-Identifier: Apache-2.0 */

#include <stdlib.h>
#include "esp_check.h"
#include "esp_board_device.h"
#include "esp_board_periph.h"
#include "dev_custom.h"
#include "gen_board_device_custom.h"

/* qmi8658.h defines M_PI, also provided by IDF 6.x picolibc. */
#ifdef M_PI
#undef M_PI
#endif
#include "qmi8658.h"

static const char *TAG = "QMI8658_BOARD";

static int imu_init(void *config, int size, void **handle)
{
    const dev_custom_imu_qmi8658_config_t *cfg = config;
    if (!cfg || size != sizeof(*cfg) || !handle) {
        return ESP_ERR_INVALID_ARG;
    }
    i2c_master_bus_handle_t bus = NULL;
    ESP_RETURN_ON_ERROR(esp_board_periph_ref_handle(cfg->peripheral_name, (void **)&bus),
                        TAG, "Get I2C bus failed");
    qmi8658_dev_t *imu = calloc(1, sizeof(*imu));
    if (!imu) {
        esp_board_periph_unref_handle(cfg->peripheral_name);
        return ESP_ERR_NO_MEM;
    }

    /* Match 04_Immersive_block and the factory Gravitysphere app. */
    esp_err_t ret = qmi8658_init(imu, bus, cfg->address);
    if (ret == ESP_OK) {
        ret = qmi8658_set_accel_range(imu, QMI8658_ACCEL_RANGE_8G);
    }
    if (ret == ESP_OK) {
        ret = qmi8658_set_accel_odr(imu, QMI8658_ACCEL_ODR_500HZ);
    }
    if (ret == ESP_OK) {
        qmi8658_set_accel_unit_mps2(imu, true);
        ret = qmi8658_write_register(imu, QMI8658_CTRL5, 0x03);
    }
    if (ret != ESP_OK) {
        /* The driver may already have added its I2C device before probing. */
        if (imu->dev_handle) {
            i2c_master_bus_rm_device(imu->dev_handle);
        }
        free(imu);
        esp_board_periph_unref_handle(cfg->peripheral_name);
        return ret;
    }
    *handle = imu;
    return ESP_OK;
}

static int imu_deinit(void *handle)
{
    const dev_custom_imu_qmi8658_config_t *cfg = NULL;
    ESP_RETURN_ON_ERROR(esp_board_device_get_config_by_handle(handle, (void **)&cfg),
                        TAG, "Get QMI8658 configuration failed");
    qmi8658_dev_t *imu = handle;
    ESP_RETURN_ON_ERROR(i2c_master_bus_rm_device(imu->dev_handle), TAG, "Remove QMI8658 failed");
    free(imu);
    return esp_board_periph_unref_handle(cfg->peripheral_name);
}

CUSTOM_DEVICE_IMPLEMENT(imu_qmi8658, imu_init, imu_deinit);
