/* SPDX-License-Identifier: Apache-2.0 */

#include "lcd_brightness.h"
#include "../../include/waveshare_p4_platform_brightness.h"

esp_err_t esp_custom_lcd_brightness_set(void *handle, int percent)
{
    return waveshare_p4_platform_set_brightness(handle, percent);
}

esp_err_t esp_custom_lcd_brightness_get(void *handle, int *percent)
{
    return waveshare_p4_platform_get_brightness(handle, percent);
}

CUSTOM_DEVICE_IMPLEMENT(lcd_brightness, waveshare_p4_platform_brightness_init, waveshare_p4_platform_brightness_deinit);
