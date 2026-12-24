"""Check software-defined revision, bus and device choices that a build cannot distinguish."""

from pathlib import Path
import unittest

import yaml


BOARDS = Path(__file__).resolve().parents[2] / "boards"


def read(model, filename):
    return (BOARDS / f"esp32_{model}" / filename).read_text(encoding="utf-8")


def devices(model):
    return {d["name"]: d for d in yaml.safe_load(read(model, "board_devices.yaml"))["devices"]}


class ProfileTests(unittest.TestCase):
    def test_p4_nano_aliases_share_one_selectable_board(self):
        info = yaml.safe_load(read("p4_nano", "board_info.yaml"))
        self.assertEqual("esp32_p4_nano", info["board"])
        for product in ("ESP32-P4-Module-DEV-KIT", "ESP32-P4-WIFI6-DEV-KIT"):
            self.assertIn(product, info["description"])
            self.assertFalse((BOARDS / product.lower().replace("-", "_")).exists())
        defaults = read("p4_nano", "sdkconfig.defaults.board")
        self.assertIn("CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y", defaults)
        self.assertIn("CONFIG_SLAVE_IDF_TARGET_ESP32C6=y", defaults)

    def test_poe_radios_and_transport(self):
        poe = devices("p4_wifi6_poe_eth")
        self.assertEqual("ip101", poe["ethernet"]["chip"])
        self.assertEqual("esp32c6", poe["wireless"]["chip"])
        pins = poe["wireless"]["config"]
        self.assertEqual([18, 19, 14, 15, 16, 17, 54],
                         [pins[f"{pin}_gpio"] for pin in ("clk", "cmd", "d0", "d1", "d2", "d3", "reset")])
        for name, filename, chip in (("p4_wifi6_poe_eth", "sdkconfig.defaults.hosted", "ESP32C6"),
                                     ("p4_wifi6_db_poe_eth", "sdkconfig.defaults.board", "ESP32C5")):
            targets = [s for s in read(name, filename).splitlines()
                       if s.startswith("CONFIG_SLAVE_IDF_TARGET_") and s.endswith("=y")]
            self.assertEqual([f"CONFIG_SLAVE_IDF_TARGET_{chip}=y"], targets)

    def test_platform_peripherals(self):
        for board in ("eth", "pico", "core_dev_kit", "wifi6_poe_eth"):
            with self.subTest(board=board):
                dev = devices(f"p4_{board}")
                self.assertEqual("jd9365", dev["display_lcd"]["chip"])
                self.assertIn("lcd_brightness", dev["display_lcd"]["depends_on"])
                self.assertEqual(board in ("eth", "wifi6_poe_eth"), "ethernet" in dev)
                for name in ("audio_dac", "audio_adc", "fs_sdcard"):
                    self.assertEqual(board != "core_dev_kit", name in dev)
                self.assertTrue(dev["fs_spiffs"]["init_skip"])
        kit = devices("p4_wifi6_touch_lcd_5")
        self.assertEqual("hx8394", kit["display_lcd"]["chip"])
        self.assertEqual(58, kit["display_lcd"]["config"]["dpi_config"]["dpi_clock_freq_mhz"])
        self.assertTrue(kit["camera"]["init_skip"])

    def test_amoled_revision_and_reset_order(self):
        for chip, mask, hold, settle in (("c6", 0x30, 200, 200), ("s3", 0x07, 20, 150)):
            model = f"{chip}_touch_amoled_1_8"
            self.assertFalse((BOARDS / f"esp32_{model}_v2").exists())
            dev = devices(model)
            reset = dev["display_touch_reset"]["config"]
            self.assertEqual((mask, hold, settle), (reset["pin_mask"], reset["hold_ms"], reset["settle_ms"]))
            for name in ("display_lcd", "lcd_touch"):
                self.assertIn("display_touch_reset", dev[name]["depends_on"])
            self.assertTrue(dev["fs_sdcard"]["init_skip"])
            self.assertEqual([0x2A, 0x70], dev["lcd_touch"]["peripherals"][0]["i2c_addr"])
            panels = {key.split("/")[-1] for key in dev["display_lcd"]["dependencies"]}
            self.assertEqual({"esp_lcd_co5300", "esp_lcd_sh8601"}, panels)
            self.assertEqual({"espressif/esp_lcd_touch_cst816s", "espressif/esp_lcd_touch_ft5x06"},
                             set(dev["lcd_touch"]["dependencies"]))
            if chip == "s3":
                self.assertIn("display_touch_reset", dev["axp2101_power_manager"]["depends_on"])

    def test_c6_amoled_1_8_shares_spi2_with_sd(self):
        model = "c6_touch_amoled_1_8"
        peripherals = yaml.safe_load(read(model, "board_peripherals.yaml"))["peripherals"]
        buses = [p for p in peripherals if p["type"] == "spi"]
        self.assertEqual(1, len(buses))
        spi = buses[0]
        bus = spi["config"]["spi_bus_config"]
        self.assertEqual("SPI2_HOST", bus["spi_port"])
        self.assertEqual((0, 1, 2, 3, 4), (bus["sclk_io_num"], bus["mosi_io_num"],
                                          bus["miso_io_num"], bus["quadwp_io_num"], bus["quadhd_io_num"]))
        dev = devices(model)
        lcd, sd = dev["display_lcd"], dev["fs_sdcard"]
        for device in (lcd, sd):
            self.assertEqual([{"spi_name": spi["name"]}], device["peripherals"])
        self.assertEqual(5, lcd["config"]["io_spi_config"]["cs_gpio_num"])
        self.assertEqual(6, sd["config"]["sub_config"]["cs_gpio_num"])
        self.assertTrue(sd["init_skip"])
        self.assertFalse(sd["config"]["vfs_config"]["format_if_mount_failed"])

    def test_round_amoled_panels_and_codec_addresses(self):
        for model, size, panel in (("c6_touch_amoled_2_16", 480, "sh8601"),
                                   ("s3_touch_amoled_1_75", 466, "co5300")):
            dev = devices(model)
            self.assertEqual(panel, dev["display_lcd"]["chip"])
            lcd = dev["display_lcd"]["config"]
            self.assertEqual((size, size), (lcd["x_max"], lcd["y_max"]))
            self.assertEqual("cst9217", dev["lcd_touch"]["chip"])
            for name, address in (("audio_dac", 0x18), ("audio_adc", 0x40)):
                bus = next(p for p in dev[name]["peripherals"] if "address" in p)
                self.assertEqual(address << 1, bus["address"])

    def test_s3_touch_lcd_variants(self):
        for model, height, clock in (("1_69", 280, 40000000), ("1_83", 284, 24000000)):
            dev = devices(f"s3_touch_lcd_{model}")
            lcd = dev["display_lcd"]["config"]
            self.assertEqual((240, height), (lcd["x_max"], lcd["y_max"]))
            self.assertEqual(clock, lcd["io_spi_config"]["pclk_hz"])
        lcd4, lcd4b = devices("s3_touch_lcd_4"), devices("s3_touch_lcd_4b")
        self.assertEqual("ch32v003", lcd4["gpio_expander"]["chip"])
        self.assertEqual("tca9554", lcd4b["gpio_expander"]["chip"])
        self.assertIn("display_lcd", lcd4["fs_sdcard"]["depends_on"])
        self.assertTrue(lcd4["fs_sdcard"]["init_skip"])
        self.assertNotIn("fs_sdcard", lcd4b)
