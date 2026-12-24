/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

#include "waveshare_amoled_1_8_expander.h"

/* Both ES8311 directions use the C6 BSP's shared amplifier enable on P7.
 * Board Manager keeps gpio_expander alive until the final audio release. */
static inline int waveshare_c6_amoled_1_8_pa_init(void *cfg, int cfg_size, void **out)
{
    (void)cfg;
    (void)cfg_size;
    esp_io_expander_handle_t expander;
    esp_err_t ret = waveshare_amoled_1_8_get_expander(&expander);
    if (ret != ESP_OK) {
        return ret;
    }
    ret = esp_io_expander_set_dir(expander, IO_EXPANDER_PIN_NUM_7, IO_EXPANDER_OUTPUT);
    if (ret != ESP_OK) {
        return ret;
    }
    ret = esp_io_expander_set_level(expander, IO_EXPANDER_PIN_NUM_7, 1);
    if (ret == ESP_OK) {
        *out = expander;
    }
    return ret;
}

static inline int waveshare_c6_amoled_1_8_pa_deinit(void *handle)
{
    return esp_io_expander_set_level(handle, IO_EXPANDER_PIN_NUM_7, 0);
}
