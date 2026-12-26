# Board organization and migration

[简体中文](BOARDS_ZH.md) · [Home](../README.md)

## Catalog layout

The repository and component are named `waveshare_boards`; the registry identity
is `waveshare/waveshare_boards`. Keep all definitions in:

```text
boards/
  esp32_c5_touch_lcd_1_9/
  esp32_c6_touch_amoled_1_8/
  esp32_c6_touch_amoled_2_06/
  esp32_c6_touch_amoled_2_16/
  esp32_p4_core_dev_kit/
  esp32_p4_dsi_overlay/              DSI display overlays for -a, not a board
  esp32_p4_eth/
  esp32_p4_knob_touch_amoled_1_75/
  esp32_p4_nano/
  esp32_p4_nano_wifi6_db/
  esp32_p4_pico/
  esp32_p4_wifi6/
  esp32_p4_wifi6_db/
  esp32_p4_wifi6_db_poe_eth/
  esp32_p4_wifi6_db_touch_lcd_10_1/
  esp32_p4_wifi6_db_touch_lcd_7c/
  esp32_p4_wifi6_poe_eth/
  esp32_p4_wifi6_touch_lcd_3_5/
  esp32_p4_wifi6_touch_lcd_4_3/
  esp32_p4_wifi6_touch_lcd_4b/
  esp32_p4_wifi6_touch_lcd_5/
  esp32_p4_wifi6_touch_lcd_7b/
  esp32_p4_wifi6_touch_lcd_x/
  esp32_p4_wifi6_touch_lcd_xc/
  esp32_s31_touch_lcd_4_3c/
  esp32_s31_touch_lcd_7c/
  esp32_s31_touch_lcd_7d/
  esp32_s3_lr1121_epaper_2_13/
  esp32_s3_lr1121_epaper_2_9/
  esp32_s3_lr1121_oled_1_54_xf/
  esp32_s3_touch_amoled_1_75/
  esp32_s3_touch_amoled_1_75c/
  esp32_s3_touch_amoled_1_8/
  esp32_s3_touch_amoled_2_06/
  esp32_s3_touch_amoled_2_16/
  esp32_s3_touch_lcd_1_69/
  esp32_s3_touch_lcd_1_83/
  esp32_s3_touch_lcd_4/
  esp32_s3_touch_lcd_4b/
  esp32_s3_touch_lcd_7/
```

Each model keeps `board_info.yaml`, `board_devices.yaml`,
`board_peripherals.yaml`, setup source, and any board-local components together.
The model directory must equal the unique `board` field. Retain the chip prefix;
use the generated catalog's chip column to group products. Add a revision suffix
only when hardware revisions need independently selectable definitions.

Do not add `boards/esp32s3/<model>/`. Board Manager 0.7.2 scans local packs from
an application's `components/` root, so the package name itself consumes one of
its three search levels. `components/waveshare_boards/boards/<model>/` fits;
an extra chip folder does not. Managed and override scans start at the package,
but the layout must also work for local clones. The underscore suffix `_boards`
passes this version's override-dependency name filter. No upstream patch or
customer-path argument is needed. See the pinned
[discovery implementation](https://github.com/espressif/esp-board-manager/blob/2beb9b22b0892b343bd555a1ebc9929a7edce8fc/generators/config_generator.py).

## P4 Knob Touch AMOLED 1.75 definition scope

`esp32_p4_knob_touch_amoled_1_75` targets **ESP32-P4 (`esp32p4`)**. It defines a
466 × 466 CO5300 AMOLED on one MIPI-DSI data lane (480 Mbit/s, RGB565, three
frame buffers), CST9217 touch, ES8389 playback with an amplifier enable, ES7210
dual-microphone capture, microSD, SPIFFS, and GPIO declarations for the knob,
vibration motor, BOOT and power keys, and the RTC and IMU interrupts. The included
`setup_device.c` creates the CO5300 panel on the DSI bus prepared by Board Manager
and the CST9217 touch driver. Both drivers are managed dependencies at the versions
the product uses: `espressif/esp_lcd_co5300` 2.0.2 and
`waveshare/esp_lcd_touch_cst9217` 2.0.0.

The definition comes from the product's ESP-IDF examples, which use it with
ESP-IDF v6.1 and Board Manager 0.7.4; only comments were reworded for this pack.
The GPIO assignments and codec address straps below were checked against the
product schematic, which is not published. This is not a full schematic audit or
a physical-board test of this import.

| Interface | Configured GPIOs / parameters |
| --- | --- |
| I2C1 | SDA 7, SCL 8; touch, codecs, RTC and IMU share the bus |
| Display / touch | CO5300 reset 29; DSI PHY supply LDO_VO3 at 2500 mV; CST9217 reset 27, interrupt 26 |
| I2S1 | MCLK 13, BCLK 12, WS 10, DOUT 9 (ES8389), DIN 11 (ES7210); 16 kHz, 16-bit stereo |
| Amplifier | Enable 53 on the adapter board, active high |
| microSD | SDMMC slot 0, 4-bit: CLK 43, CMD 44, D0–D3 39–42 |
| Knob / vibration | Clockwise 20, counter-clockwise 21 (active low, both edges); DRV8837 IN1 22, IN2 23 |
| Keys / interrupts | BOOT 35, power 2 (active low); RTC 3; IMU INT1 4, INT2 5 |

ES8389 uses 7-bit `0x10` and ES7210 `0x40`; their YAML entries use the Board
Manager 8-bit forms `0x20` and `0x80`. CST9217 is configured at `0xB4`.

Display, touch, both codecs, the amplifier GPIO and `fs_spiffs` initialize
automatically. `fs_spiffs` expects an application partition labelled `storage`.
`fs_sdcard` uses `init_skip: true` and `ldo_chan_id: -1`: its IO supply, LDO_VO4,
is shared with the SDIO link to the ESP32-C6 co-processor and is not acquired by
this device. Applications must enable that supply, for example by starting the
wireless link, before mounting the card. `wireless` is a custom device with
`init_skip: true`; applications provide its adapter and driver, which this pack
does not include. `sdkconfig.defaults.board` selects QIO 32 MB flash and 200 MHz
HEX PSRAM, and a WARN-level bootloader log so the QIO bootloader fits before the
default partition table at `0x8000`. The partition table is left to the application.

The README uses the product image stored at
[`docs/images/esp32-p4-knob-touch-amoled-1.75.jpg`](images/esp32-p4-knob-touch-amoled-1.75.jpg).

## S31 Touch LCD 7C and 7D

Both boards target `esp32s31`. In the ESP-IDF application directory, run
`idf.py bmgr -b <board>` with the board name matching the installed panel.
This selects both the RGB timings and the GT911 touch range.

| Board | Resolution | PCLK | Horizontal pulse / back porch / front porch | Vertical pulse / back porch / front porch |
| --- | --- | --- | --- | --- |
| [`esp32_s31_touch_lcd_7c`](../boards/esp32_s31_touch_lcd_7c/) | 800 × 480 | 18 MHz | 80 / 80 / 120 | 8 / 8 / 16 |
| [`esp32_s31_touch_lcd_7d`](../boards/esp32_s31_touch_lcd_7d/) | 1024 × 600 | 35 MHz | 24 / 136 / 160 | 2 / 21 / 12 |

Both panels use RGB565, a falling pixel clock edge and two frame buffers in
PSRAM. Enable PSRAM in the application. GT911 coordinates use no axis swap or
mirroring. Pin assignments and timings follow `board_config/src/pin_config.h`
in the 7X examples. The `12_touch` example's `waveshare_7x_board.c` shows how
to handle reset, backlight and power.

Every device has `init_skip: true`. To bring up the display and touch panel,
follow these steps in the application.

1. Before `esp_board_manager_init()`, use `esp_board_device_set_ops()` to register
   operations for the CH32V003, `lcd_reset`, `touch_reset` and `lcd_brightness`.
   The pack does not include these custom drivers.
2. Call `esp_board_manager_init()`, then use `esp_board_manager_init_device_by_name()`
   to initialize `io_expander_ch32v003`, `display_lcd`, `lcd_touch` and
   `lcd_brightness` in that order.

The CH32V003 (I2C0, SDA 0, SCL 1, 7-bit address `0x24`) controls LCD reset on
EXIO2 and touch reset on EXIO3. Hold GPIO2 low during touch reset, then release
it for interrupts. GT911 uses 7-bit addresses `0x5D` or `0x14`, encoded as
`0xBA` and `0x28` in YAML. The pack's `setup_device.c` creates the GT911 driver
using the address probed by Board Manager. Applications can override the default
by defining `lcd_touch_factory_entry_t`. The backlight is active low. PWM 255
turns it off and PWM 0 gives full brightness.

Provide `sdcard_power` (EXIO5, active low) before mounting the 4-bit SDMMC card
and `camera_power` (keep EXIO4 as a high-impedance input) before starting the
DVP camera. ES8389 playback and capture share I2S0. EXIO6 separately controls the
amplifier. PCF85063ATL, QMI8658, BQ27220 and CAN-FD need application adapters.
RS485 uses UART1 in half-duplex mode.

On each board, display full-screen color bars and check for clipping or shifts.
Trace all four corners and edges to check touch alignment, then raise the
backlight from 0% to 100% and check that it goes from off to full brightness.

## S31 Touch LCD 4.3C definition scope

`esp32_s31_touch_lcd_4_3c` targets **ESP32-S31 (`esp32s31`)**, not ESP32-S3.
It defines an 800 × 480 RGB565 display with two PSRAM frame buffers, GT911 touch,
LEDC backlight (60% default), 4-bit SDMMC with active-low card power, ES8389
audio input/output, RS485 and custom RTC, IMU, battery-gauge and CAN-FD devices.
The included `setup_device.c` validates the selected GT911 address before
calling the managed touch driver.

The declared connections agree with the product's
[hardware reference](https://github.com/waveshareteam/ESP32-S31-Touch-LCD-4.3C/blob/8007c28a43f19fea878a61df5ad34ee61cecb5e4/HARDWARE_REFERENCE.md);
the [S31 schematic](https://github.com/waveshareteam/ESP32-S31-Touch-LCD-4.3C/blob/8007c28a43f19fea878a61df5ad34ee61cecb5e4/hardware/schematics/ESP32-S31-Touch-LCD-4.3C-Schematics.pdf)
is available for further review. This is not a full schematic audit or a
physical-board test of this import.

| Interface | Configured GPIOs / parameters |
| --- | --- |
| I2C0 | SDA 0, SCL 1 |
| RGB display | D0–D15: 8–19, 33–36; PCLK 40 at 26 MHz; DE 43, HSYNC 44, VSYNC 45 |
| Touch / backlight | GT911 reset 46, interrupt 2; backlight 47 at 5 kHz |
| SDMMC | CLK 24, CMD 25, D0–D3: 20–23; power enable 56, active low |
| I2S0 / amplifier | BCLK 37, WS 38, DOUT 39, DIN 42; amplifier enable 57 |
| RS485 | UART1 TX 6, RX 7, RTS/DE 61; 115200 baud, half-duplex |
| CAN-FD | TX 4, RX 5; 500 kbit/s arbitration, 2 Mbit/s data |
| RTC / IMU / battery | PCF85063ATL `0x51`, IRQ 3; QMI8658 `0x6B`/`0x6A`, IRQ 54; BQ27220 `0x55` |

The sensor addresses above are 7-bit. GT911 uses 7-bit `0x5D`/`0x14`, and
ES8389 uses `0x10`; their YAML entries use the Board Manager 8-bit forms
`0xBA`/`0x28` and `0x20`. Audio defaults to 48 kHz, 16-bit stereo with
no external MCLK configured; this does not prove the hardware lacks an MCLK net.
The battery design capacity of 650 mAh is a software default.

Display, touch, backlight, SD power/mount and audio do not skip initialization.
In particular, an absent SD card can make automatic board initialization fail;
mount failure never automatically formats the card. Applications must configure
PSRAM for the display frame buffers. No board-specific sdkconfig defaults are
included here. `rtc_pcf85063`, `imu_qmi8658`, `bat_bq27220` and `canfd`
use `init_skip: true`; using these custom devices through Board Manager requires
application-supplied adapters and explicit initialization. The RS485 entry
describes a UART, and no USB device or host-stack initialization is defined here.

The product's [toolchain configuration](https://github.com/waveshareteam/ESP32-S31-Touch-LCD-4.3C/blob/8007c28a43f19fea878a61df5ad34ee61cecb5e4/releases/config.json)
pins ESP-IDF `6.2.0-dev-08e0d30a74ad` (commit
`08e0d30a74ad0bfd5a34933142b80f45619ee410`), Board Manager `0.7.5`,
Component Manager `3.1.2` and codec `2.0.0-beta5`.
These are product-side references, not new validation results for this pack.
The [CI matrix](CI.md) builds S31 on the same stable ESP-IDF release as the other targets.

## LR1121 ePaper 2.13 definition scope

`esp32_s3_lr1121_epaper_2_13` defines ESP32-S3 with an SSD16xx-compatible
2.13-inch monochrome panel (122 × 250 visible pixels, 128 × 250 RAM), LR1121,
PCF85063A RTC, AXP2602 battery gauge, WS2812 status LED and GPIO power control.
The GPIO assignments match the product's [official pin definitions](https://github.com/waveshareteam/ESP32-S3-LR1121-ePaper-2.13/blob/43f490e8567c0b8a20e9fab52ddd1bc668d53a87/examples/arduino/libraries/board_config/src/WaveshareBoard.h#L23-L47).
Panel dimensions follow its [display configuration](https://github.com/waveshareteam/ESP32-S3-LR1121-ePaper-2.13/blob/43f490e8567c0b8a20e9fab52ddd1bc668d53a87/examples/arduino/libraries/board_config/src/WaveshareConfig.h#L3-L4).
The [schematic](https://github.com/waveshareteam/ESP32-S3-LR1121-ePaper-2.13/blob/43f490e8567c0b8a20e9fab52ddd1bc668d53a87/hardware/schematic/ESP32-S3-LR1121-ePaper-2.13-Schematics.pdf)
is available for hardware-revision verification; no physical-board test was performed for this import.

I2C uses SDA 13/SCL 14; RTC and battery-gauge addresses are `0x51` and `0x62`.
The display and radio share SPI2 (SCLK 40, MOSI 45, MISO 46), with separate
CS pins 18 and 42 and configured speeds of 10 MHz and 8 MHz. Display BUSY/reset/DC
are GPIO8/9/17; radio DIO1/reset/BUSY are GPIO6/39/41. RTC IRQ is GPIO7,
WS2812 is GPIO21, and BOOT is GPIO0.

`status_led` and the four custom devices retain `init_skip: true`.
Applications must explicitly initialize the LED and provide/register custom-device
initialization and deinitialization adapters and their driver dependencies.
This pack alone does not implement display refresh, RTC/battery reads or radio communication.
`epaper_power_ctrl` does not skip initialization and drives GPIO38 high by default;
this follows the [official shared-power implementation](https://github.com/waveshareteam/ESP32-S3-LR1121-ePaper-2.13/blob/43f490e8567c0b8a20e9fab52ddd1bc668d53a87/examples/arduino/libraries/board_config/src/WaveshareBoard.cpp#L20-L24), so applications must account for other
loads when powering down the display. No SD card or button device is declared.
The 10 mΩ battery sense-resistor and 1 mA idle-current threshold are configuration
values requiring confirmation against the installed hardware and driver.

## LR1121 ePaper 2.9 definition scope

`esp32_s3_lr1121_epaper_2_9` imports the three YAML files from the product's
original example board profile. The published [product examples](https://github.com/waveshareteam/ESP32-S3-LR1121-ePaper-2.9/blob/4aa6c326ca3a23317b180c86bbaea15d3327386f/examples/esp-idf/README.md#board-manager-integration)
consume this profile through `waveshare/waveshare_boards`. The profile describes
an ESP32-S3, an SSD16xx-compatible 2.9-inch e-paper device, LR1121 radio,
PCF85063A RTC, AXP2602 battery gauge, one WS2812 status LED and display power control.

The following values are configuration references, not verified schematic results:

| Interface | Configured GPIOs / parameters |
| --- | --- |
| I2C | SDA 13, SCL 14; RTC address `0x51`, battery gauge address `0x62` |
| Shared SPI2 | SCLK 40, MOSI 45, MISO 46; display 10 MHz, radio 8 MHz |
| E-paper | BUSY 8, reset 9, DC 17, CS 18; power GPIO 38, active high |
| LR1121 | DIO1 6, NSS 42, reset 39, BUSY 41 |
| Other | RTC interrupt 7; WS2812 GPIO 21, one GRB LED; BOOT input GPIO 0 |

`status_led` uses Board Manager's native RMT `led_strip` device.
It and the four custom devices (`epaper_ssd16xx`, `rtc_pcf85063a`,
`bat_axp2602`, `radio_lr1121`) retain `init_skip: true` and require explicit
initialization. Applications must provide and register initialization/deinitialization
adapters and their driver dependencies for the custom devices. These adapters are
not included in this pack; the YAML alone does not implement display refresh or
radio communication. Both devices share `spi_shared` and use separate chip selects.

`epaper_power_ctrl` uses the native GPIO power-control device and does **not** skip
initialization; its GPIO 38 default is high. The display references it through
`power_ctrl_device`. Applications must account for this power behavior during
startup and sleep. BOOT is only a GPIO declaration; no button device or SD card
device is defined. The AXP2602 sense-resistor value of 10 mΩ is a configuration
default that still needs checking against the installed hardware.

The published [hardware reference](https://github.com/waveshareteam/ESP32-S3-LR1121-ePaper-2.9/blob/4aa6c326ca3a23317b180c86bbaea15d3327386f/docs/hardware-facts.zh-CN.md)
and [Rev1.1 schematic](https://github.com/waveshareteam/ESP32-S3-LR1121-ePaper-2.9/blob/4aa6c326ca3a23317b180c86bbaea15d3327386f/hardware/schematics/ESP32-S3-LR1121-ePaper-2.9-XF-Schematics.pdf)
are available in the product repository. The GPIO assignments above agree with
that hardware reference; this import has not undergone a full schematic audit
or physical-board validation. Verify the exact PCB revision, display/power timing,
radio configuration and battery measurement separately. GPIO 38 controls a shared
power domain for the display, radio, WS2812 and microSD, despite the device name
`epaper_power_ctrl`.
The README uses the published [product image](https://raw.githubusercontent.com/waveshareteam/ESP32-S3-LR1121-ePaper-2.9/4aa6c326ca3a23317b180c86bbaea15d3327386f/docs/images/ESP32-S3-LR1121-ePaper-2.9-details-5-2.webp),
pinned to product-repository commit `4aa6c326ca3a23317b180c86bbaea15d3327386f`.

## LR1121 OLED 1.54 XF definition scope

`esp32_s3_lr1121_oled_1_54_xf` imports the three YAML files from the
[product's factory-source profile](https://github.com/waveshareteam/esp32-s3-lr1121-oled-1.54/tree/a0bf73932ef06d047810b17888cc7e33f064680e/firmware/12_factory_demo/components/esp32_s3_lr1121_oled_1_54_support/boards/esp32_s3_lr1121_oled_1_54_xf) without changing its hardware values.
The hardware reference is the product repository's [schematic](https://github.com/waveshareteam/esp32-s3-lr1121-oled-1.54/blob/a0bf73932ef06d047810b17888cc7e33f064680e/hardware/schematics/esp32-s3-lr1121-oled-1_54_schematics.pdf).
The profile describes ESP32-S3 GPIOs, shared I2C, LR1121 SPI, speaker/microphone
I2S, buttons and one-bit SDMMC.

This is a hardware-definition profile. All devices retain `init_skip: true` for
application-controlled initialization. `radio`, `oled`, `rtc`, `battery` and
`audio` are custom devices; this pack does not include their initialization
callbacks, product adapters or managed driver dependencies. Applications must
supply and register those adapters before initializing the devices by name.
Calling `esp_board_manager_init()` alone does not make these devices usable.
Buttons and SD use built-in Board Manager device types and also require explicit
initialization. SD mount failure does not automatically format the card.

The radio adapter must also initialize the separately declared `gpio_radio_busy`;
it is not in the custom radio's four-entry peripheral list. The audio defaults
are 16 kHz with STD speaker output and four-slot TDM microphone input. Application
profiles such as the walkie-talkie's 8 kHz capture need their own configuration.
When adopting this published profile, remove duplicate application-local board
YAML definitions while retaining the required product adapters.

Generation and compilation checks do not validate device initialization, shared
I2S operation, RF settings, power behavior or physical wiring. Hardware testing
has not been performed for this import; verify the exact PCB revision and those
functions separately before claiming complete product support.

## Imported source and adaptations

The three AMOLED definitions originate from
[Espressif Brookesia, commit 6a087b6](https://github.com/espressif/esp-brookesia/tree/6a087b6d76e989802b72fdb835928b273af76af8/hal/brookesia_hal_boards/boards/waveshare).
The existing LCD 7 definition is moved without hardware changes. This pack keeps
board-specific setup and AXP2101 glue, while display, touch, audio, and GPIO
expander drivers remain registry dependencies.

The migration makes these changes to the imported profiles:

- Include `dev_custom.h` explicitly for custom-device registration on Board Manager 0.7.2.
- Extract the unchanged QSPI brightness command into the public
  `waveshare_amoled_set_brightness()` helper for applications to control panel brightness.
  See [brightness control](INTEGRATIONS.md).
- Keep only hardware defaults in `sdkconfig.defaults.board`. Applications choose
  their own feature settings and partition layout.
- Disable automatic SD formatting after mount failure on the 1.8 and 2.16 boards.
  Mount failure is reported without erasing an existing card.
- Remove duplicate YAML keys with identical values and correct stale pin comments.

The imported PMU rail and charging initialization remains unchanged. Display,
touch, audio, SD, peripheral configuration, and panel initialization are retained
in each board directory. Runtime AMOLED brightness control remains available
through the public helper, with the original command format and percentage scaling.
The AXP2101 implementation remains board-local because the 1.8 setup also uses
its GPIO expander; merging those paths is a separate hardware change.

## Hardware reference checks

The following pins were checked against the official board schematics. Values
are ESP32 GPIO numbers unless marked as TCA9554 expander pins. Shared audio pins
are BCLK 9, WS 45, DOUT 8, DIN 10, and amplifier enable 46.

| Model | I2C SDA / SCL | QSPI clock / CS / data 0–3 | LCD reset | Touch reset / interrupt | Audio MCLK | SD CLK / CMD / D0 |
| --- | --- | --- | --- | --- | --- | --- |
| 1.75C | 15 / 14 | 38 / 12 / 4, 5, 6, 7 | 1 | 2 / 11 | 16 | Not declared |
| 1.8 | 15 / 14 | 11 / 12 / 4, 5, 6, 7 | Expander 0 | Expander 2 / 21 | 16 | 2 / 1 / 3 |
| 2.16 | 15 / 14 | 38 / 12 / 4, 5, 6, 7 | 39 | 40 / 11 | 42 | 2 / 1 / 3 |

The 1.8 display power enable is TCA9554 pin 1. All three profiles use the AXP2101
at 7-bit address `0x34`. The 1.75C and 2.16 use CO5300 displays, CST9217 touch,
ES8311 output, and ES7210 input; the original 1.8 profile uses SH8601, FT3168
through the FT5x06 driver, and ES8311 for input/output. Display dimensions are
466×466, 368×448, and 480×480 respectively.

Primary references:

- [1.75C product documentation](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75C)
  and [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75C/ESP32-S3-Touch-AMOLED-1.75C-schematic.pdf).
- [1.8 product documentation](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8)
  and [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.8/ESP32-S3-Touch-AMOLED-1.8.pdf).
- [2.16 product documentation](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16)
  and [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-2.16/ESP32-S3-Touch-AMOLED-2.16-Schematic.pdf).

These checks cover the declared pin mapping and controller selection. They do
not validate analog behavior, charging characteristics, power/reset timing,
PSRAM operation, display colors, touch coordinates, audio, or SD operation on
physical hardware. Test those functions on each matching board revision.

## Product and revision selection

### Automatic selection on Touch AMOLED 1.8 and 2.06

Use one board ID per processor. The 1.8 profiles are `esp32_c6_touch_amoled_1_8` and
`esp32_s3_touch_amoled_1_8`. Both panel types use 368 × 448 pixels. Before the display or touch
starts, the shared reset dependency probes 0x15 first, then 0x38 if needed.
The selection is logged and checked against the address Board Manager actually opens.
Initialization fails if neither responds or the addresses disagree.
The table uses seven-bit addresses. The corresponding YAML values are 0x2A and 0x70.

| Touch address | 1.8 display and touch | 2.06 touch |
| --- | --- | --- |
| 0x15 | CO5300, X offset 16, CST820 via CST816S | CST820B via CST816S |
| 0x38 | SH8601, X offset 0, FT5x06 family | FT6146 via FT5x06 |

For 2.06, select `esp32_c6_touch_amoled_2_06` or `esp32_s3_touch_amoled_2_06`. Both touch
variants use the same 410 × 502 CO5300 setup, SH8601 driver interface and X offset 22.
The address only selects the touch driver on these models.

The 1.8 S3 profile keeps the AXP2101 battery status interface. Only the SH8601 revision runs
the legacy rail and charger initialization. Both revisions follow the product examples for
I2C1, I2S1 and initial 22050 Hz mono audio. Mount SD on demand.

The [C6 driver](https://github.com/waveshareteam/Waveshare-ESP32-components/blob/fb1948e5d82a6b979b2a410f8680f6600e9e8723/bsp/esp32_c6_touch_amoled_1_8/esp32_c6_touch_amoled_1_8.c#L160-L220) holds TCA9554 P4/P5 low for 200 ms and waits 200 ms after release.
The [S3 revision probe](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8/blob/01fd3200370a4417b257e8a4c185a04ef931342a/examples/esp-idf/90_axp2101_pmu/components/board_variant/board_variant.c#L19-L118) keeps P7 high, holds P0/P1/P2 low for 20 ms and waits 150 ms.
Display and touch share a reset dependency so the first probe follows reset and
the second consumer reuses the initialized state.

#### C6 1.8 microSD and display bus

**Starting with 0.4.1, C6 1.8 `fs_sdcard` supports only the shared SPI2 routing below.
Legacy sockets wired to GPIO11/10/18 are unsupported.**
The [hardware resources](https://docs.waveshare.com/ESP32-C6-Touch-AMOLED-1.8/Resources-And-Documents) list
[this pin map](https://files.waveshare.net/wiki/ESP32-C6-Touch-AMOLED-1.8/ESP32-C6-Touch-AMOLED-1.8-schematic.pdf.pdf)
as V3. The [product revision notes](https://docs.waveshare.com/ESP32-C6-Touch-AMOLED-1.8)
identify the V3 PCB marking as `V1.2`. V2 and V3 both use CST820, so probing touch
selects the display and touch drivers only. Check the socket wiring before mounting.
Leave `fs_sdcard` disabled on boards with legacy routing.

The display and microSD share `spi_display` on GPIO0 for SCK, GPIO1 for MOSI and
GPIO2 for MISO. The display also uses GPIO3/4 for QSPI. The display and SD
chip selects are GPIO5 and GPIO6. Both start high before any SPI traffic.

With a card installed at power-up, follow the [ESP-IDF shared bus startup sequence](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c6/api-reference/peripherals/sdspi_share.html).
Mount the card before sending any display commands or other SPI traffic.

```c
ESP_ERROR_CHECK(esp_board_manager_init_device_by_name("fs_sdcard"));
ESP_ERROR_CHECK(esp_board_manager_init_device_by_name("display_lcd"));
```

Applications without a card can initialize the display directly. `fs_sdcard`
remains opt-in and a failed mount does not format the card. S3 1.8 continues to
use independent single-line SDMMC. Align display updates to 2 × 2 pixels in the application.

### Other touch products

| Product software | Board ID | Initialization notes |
| --- | --- | --- |
| [C6 Touch AMOLED 2.16](https://github.com/waveshareteam/ESP32-C6-Touch-AMOLED-2.16/tree/3f93d0b53cb62877e54ab5aea8c53f8caed9ef4d/examples/esp-idf) | `esp32_c6_touch_amoled_2_16` | SH8601 and CST9217, 480 × 480. Display and SD share an SPI bus. |
| [S3 Touch AMOLED 1.75](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75/tree/cd1df12be4ae488a0e940a80902494569feebb3e/examples/esp-idf) | `esp32_s3_touch_amoled_1_75` | Original non-C model, CO5300 and CST9217, 466 × 466. Touch mirrors both axes. Audio input and output share clocks. |
| [S3 Touch LCD 1.69](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.69/tree/f24f10d53d4cff5c2e2ac47a2e23da39a82454a6/examples/esp-idf) | `esp32_s3_touch_lcd_1_69` | ST7789, 240 × 280, 40 MHz, Y offset 20. Enable the GPIO15 backlight from the application. |
| [S3 Touch LCD 1.83](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.83/tree/011c734bdab6c77f27e7b1c7bb1c37408f3f4478/examples/esp-idf) | `esp32_s3_touch_lcd_1_83` | ST7789, 240 × 284, 24 MHz. Uses CST816S, ES8311 and ES7210. |
| [S3 Touch LCD 4](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-4/tree/390aaba10e80f1ef08506cb8d7db5e41cea09273/examples/esp-idf) | `esp32_s3_touch_lcd_4` | CH32V003. Mount SD after display initialization releases GPIO1/2. Move the console before using RS485 on GPIO44/43. |
| [S3 Touch LCD 4B](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-4B/tree/673532b0da8484ddf6b9623415d95dec46c6ff4b/examples/esp-idf) | `esp32_s3_touch_lcd_4b` | TCA9554. P3 drives the amplifier, GPIO4 drives the inverted backlight. No SD slot. |
| [P4 WIFI6 Touch LCD 5 and 5-C](https://github.com/waveshareteam/ESP32-P4-WIFI6-Touch-LCD-5/tree/8f7f3fc60c31701c4382f3adf60da64c1ed06dd1/examples/esp-idf) | `esp32_p4_wifi6_touch_lcd_5` | HX8394 V1, 720 × 1280, 58 MHz. Enable brightness from the application after startup at 0%. Start the 5-C kit's OV5647 on demand. |

For C6 2.16, ALDO4 follows the [ESP-IDF setup](https://github.com/waveshareteam/Waveshare-ESP32-components/blob/6dfe9e55d7ebbb6dc0de0176feb063bc9b04c69d/bsp/esp32_c6_touch_amoled_2_16/esp32_c6_touch_amoled_2_16.c#L198-L254) at 1.8 V.
The product's [precharge settings](https://github.com/waveshareteam/ESP32-C6-Touch-AMOLED-2.16/blob/3f93d0b53cb62877e54ab5aea8c53f8caed9ef4d/examples/arduino/libraries/XPowersLib/src/XPowersAXP2101.tpp#L50-L60) span codes 0 to 8. To restore the 50 mA factory setting, initialization checks the full low nibble of register `0x61` while preserving the upper bits. For example, `0xA6` becomes `0xA2`.
The old BSP passed seven-bit addresses directly to a control interface that shifts right.
Following the [product audio example](https://github.com/waveshareteam/ESP32-C6-Touch-AMOLED-2.16/blob/3f93d0b53cb62877e54ab5aea8c53f8caed9ef4d/examples/arduino/07_Audio_Test/src/codec_board/codec_init.c#L413-L477) and [driver](https://github.com/espressif/esp-audio-dev/blob/233e5e51fd0f753eca59e9603dfcc01a68cc505f/esp_codec_dev/platform/audio_codec_ctrl_i2c.c#L38-L43),
the pack supplies 0x30 and 0x80 so ES8311 and ES7210 receive transactions at
0x18 and 0x40. Verify the rail, bus acknowledgements, playback and recording on hardware.

### P4 development boards

The [factory profiles](https://github.com/waveshareteam/ESP32-P4-Platform/blob/e789f22890e3cb83f1fcc25f63c64dad3373f69c/firmware/README.md#L8-L16) group ESP32-P4-NANO, ESP32-P4-Module-DEV-KIT and
ESP32-P4-WIFI6-DEV-KIT under the same 16 MB configuration. All three use the
following command. The NANO profile has no separate Ethernet device entry.

```bash
idf.py bmgr -b esp32_p4_nano
```

The following new 32 MB profiles use the [factory defaults](https://github.com/waveshareteam/ESP32-P4-Platform/blob/e789f22890e3cb83f1fcc25f63c64dad3373f69c/examples/factory/sdkconfig.defaults#L4-L52) for rev3.x
and the JD9365 10.1-DSI-TOUCH-A panel. Headless applications can initialize
devices individually by name. Start the camera, SD and SPIFFS on demand.
SPIFFS requires an application-provided `storage` partition.

| Product | Board ID | Network and peripherals |
| --- | --- | --- |
| ESP32-P4-ETH | `esp32_p4_eth` | IP101, ES8311 and microSD |
| ESP32-P4-Pico | `esp32_p4_pico` | Offline, with ES8311 and microSD |
| ESP32-P4-Core-DEV-KIT | `esp32_p4_core_dev_kit` | No onboard network, audio or microSD |
| ESP32-P4-WIFI6-POE-ETH | `esp32_p4_wifi6_poe_eth` | IP101, **C6**, ES8311 and microSD |
| ESP32-P4-WIFI6-DB-POE-ETH | `esp32_p4_wifi6_db_poe_eth` | Existing dual-band profile with **C5** |

The C6 PoE board uses SDIO slot 1, CLK/CMD on GPIO18/19, D0–D3 on GPIO14–17 and reset on GPIO54.
For applications with `esp_wifi_remote` 1.6.x and `esp_hosted` 2.x,
append the [hosted defaults](../boards/esp32_p4_wifi6_poe_eth/sdkconfig.defaults.hosted) to `SDKCONFIG_DEFAULTS` or copy the three settings
into the application defaults. Check the coprocessor selection in an existing sdkconfig
because saved choices override defaults. The application starts the network stack and supplies
adapters for custom entries that describe wiring only.

With ESP-Hosted enabled, both PoE test binaries exceed the default 1 MB application partition.
Size the application partition for the actual binary. The C6 PoE [factory layout](https://github.com/waveshareteam/ESP32-P4-Platform/blob/e789f22890e3cb83f1fcc25f63c64dad3373f69c/examples/factory/partitions.csv#L3-L9) reserves 9 MB for the application.
That layout overlaps by 4 KB at the DB board's `0x9000` partition table offset.
The DB test uses `CONFIG_PARTITION_TABLE_SINGLE_APP_LARGE=y`. Applications
using SPIFFS need a compatible custom partition table.

## Source licenses

Brookesia's board package carries Apache-2.0; individual imported files retain
SPDX notices, including CC0-1.0 on setup code. Preserve the original copyright
headers.
Managed drivers retain their respective licenses; this pack does not relicense
them. See [the upstream package license](https://github.com/espressif/esp-brookesia/blob/6a087b6d76e989802b72fdb835928b273af76af8/hal/brookesia_hal_boards/license.txt)
and [CC0-1.0 terms](https://creativecommons.org/publicdomain/zero/1.0/legalcode.en).
