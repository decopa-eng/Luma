#!/usr/bin/env python3
"""Synthetic asset-placement record fixtures, not compiled target evidence."""
from pathlib import Path
from types import SimpleNamespace
import struct
import unittest

from run_target_assets import (Rejected, config, drom_range, input_asset, linked_asset,
                               map_symbol, image_segments, DROM_START, DROM_END)

SYMBOL = "luma_qual_web_index_html"
ADDRESS = 0x3f400100
DATA = b"\x01\x02\x03\x04"
BUILD = Path("/tmp/luma-asset-build")


def map_bytes(address=ADDRESS, size=len(DATA), owner="esp-idf/main/libmain.a(assets.cpp.obj)"):
    return (f"Discarded input sections\n .rodata.{SYMBOL} 0x0 0x4 old.o\n"
            f"Linker script and memory map\n .rodata.{SYMBOL}\n"
            f"                {address:#010x} {size:#x} {owner}\n"
            "Cross Reference Table\n").encode()


def fixture():
    section = SimpleNamespace(name=".flash.rodata", kind=1, flags=2,
                              addr=ADDRESS, size=4, offset=128)
    symbol = SimpleNamespace(name=SYMBOL, kind=1, binding=1, size=4, section=1, value=ADDRESS)
    elf = SimpleNamespace(sections=[None, section], symbols=[symbol])
    raw = bytearray(132)
    struct.pack_into("<I", raw, 28, 52)
    struct.pack_into("<HH", raw, 42, 32, 1)
    struct.pack_into("<8I", raw, 52, 1, 128, ADDRESS, ADDRESS, 4, 4, 4, 4)
    raw[128:] = DATA
    image = bytearray(24)
    image[1] = 1
    image.extend(struct.pack("<II", ADDRESS, len(DATA)) + DATA)
    return elf, raw, image


def input_fixture():
    section = SimpleNamespace(name=".rodata." + SYMBOL, kind=1, flags=2,
                              addr=0, size=4, offset=144)
    symbol = SimpleNamespace(name=SYMBOL, kind=1, binding=1, size=4, section=1, value=0)
    elf = SimpleNamespace(sections=[SimpleNamespace(name=""), section], symbols=[symbol], relocations=[])
    raw = bytearray(148)
    struct.pack_into("<I", raw, 32, 64)
    struct.pack_into("<HH", raw, 46, 40, 2)
    struct.pack_into("<I", raw, 64 + 40 + 32, 4)
    raw[144:] = DATA
    return elf, raw


CONFIG = {
    "CONFIG_IDF_TARGET": '"esp32"', "CONFIG_IDF_TARGET_ESP32": "y",
    "CONFIG_APP_BUILD_USE_FLASH_SECTIONS": "y",
    "CONFIG_ESPTOOLPY_FLASHSIZE_4MB": "y", "CONFIG_COMPILER_OPTIMIZATION_SIZE": "y",
    "CONFIG_LIBC_PICOLIBC": "y", "CONFIG_PARTITION_TABLE_CUSTOM": "y",
    "CONFIG_PARTITION_TABLE_MD5": "y",
    "CONFIG_PARTITION_TABLE_CUSTOM_FILENAME": '"../../docs/research/DUAL_PARTITIONS_CANDIDATE.csv"',
    "CONFIG_PARTITION_TABLE_OFFSET": "0xe000", "CONFIG_ESP_MAIN_TASK_STACK_SIZE": "8192",
    "CONFIG_ESP32_REV_MIN_FULL": "300", "CONFIG_ESP_REV_MIN_FULL": "300",
    "CONFIG_ESP_REV_MAX_FULL": "399",
}


def config_bytes(values):
    return ("\n".join(f"{k}={v}" for k, v in values.items()) + "\n").encode()


class ParserFixtures(unittest.TestCase):
    def test_exact_map(self):
        r = map_symbol(map_bytes(), SYMBOL, ADDRESS, len(DATA), BUILD)
        self.assertEqual(r["input_bytes"], len(DATA))
        self.assertEqual(r["virtual_address"], ADDRESS)

    def test_wrong_map_owner_extent_and_address(self):
        for bad in (map_bytes(owner="other.a(assets.cpp.obj)"),
                    map_bytes(size=8), map_bytes(address=ADDRESS + 4)):
            with self.subTest(bad=bad), self.assertRaises(Rejected):
                map_symbol(bad, SYMBOL, ADDRESS, len(DATA), BUILD)

    def test_duplicate_active_map(self):
        raw = map_bytes()
        line = (f" .rodata.{SYMBOL} {ADDRESS:#x} 0x4 esp-idf/main/libmain.a(assets.cpp.obj)\n").encode()
        with self.assertRaises(Rejected):
            map_symbol(raw.replace(b"Cross Reference Table", line + b"Cross Reference Table"),
                       SYMBOL, ADDRESS, len(DATA), BUILD)

    def test_exact_placement(self):
        elf, raw, image = fixture()
        self.assertEqual(list(image_segments(image)), [(ADDRESS, 32, 4)])
        result = linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)
        self.assertEqual(result["elf_file_offset"], 128)
        self.assertEqual(result["image_file_offset"], 32)
        self.assertEqual(result["linked_output_section"], ".flash.rodata")

    def test_wrong_elf_or_image_bytes(self):
        elf, raw, image = fixture()
        raw[-1] ^= 1
        with self.assertRaises(Rejected):
            linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)
        elf, raw, image = fixture()
        image[-1] ^= 1
        with self.assertRaises(Rejected):
            linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)

    def test_aggregate_output_and_load_flags_recorded(self):
        for section_flags in (2, 3):
            for load_flags in (4, 6):
                elf, raw, image = fixture()
                elf.sections[1].flags = section_flags
                struct.pack_into("<I", raw, 52 + 24, load_flags)
                with self.subTest(section_flags=section_flags, load_flags=load_flags):
                    result = linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)
                    self.assertEqual(result["linked_section_flags"], section_flags)
                    self.assertEqual(result["elf_load"]["flags"], load_flags)

    def test_wrong_symbol_section_or_load_flags(self):
        for field, value in (("name", ".dram0.data"), ("flags", 1), ("flags", 6),
                             ("flags", 7), ("kind", 8), ("size", 3)):
            elf, raw, image = fixture()
            setattr(elf.sections[1], field, value)
            with self.subTest(field=field, value=value), self.assertRaises(Rejected):
                linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)
        for flags in (0, 2, 5, 7):
            elf, raw, image = fixture()
            struct.pack_into("<I", raw, 52 + 24, flags)
            with self.subTest(flags=flags), self.assertRaises(Rejected):
                linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)

    def test_section_rejection_diagnostic(self):
        elf, raw, image = fixture()
        elf.sections[1].flags = 7
        with self.assertRaisesRegex(Rejected, r'"section_flags": 7'):
            linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)

    def test_drom_bounds_and_flash_config(self):
        self.assertTrue(drom_range(DROM_START, DROM_END - DROM_START))
        self.assertFalse(drom_range(DROM_START - 1, 1))
        self.assertFalse(drom_range(DROM_END, 1))
        self.assertFalse(drom_range(DROM_END - 1, 2))
        self.assertFalse(drom_range(DROM_START, 0))
        self.assertEqual(config(config_bytes(CONFIG))[1:], (300, 399))
        for bad in ({**CONFIG, "CONFIG_APP_BUILD_USE_FLASH_SECTIONS": "n"},
                    {k: v for k, v in CONFIG.items() if k != "CONFIG_APP_BUILD_USE_FLASH_SECTIONS"}):
            with self.assertRaisesRegex(Rejected, "CONFIG_APP_BUILD_USE_FLASH_SECTIONS"):
                config(config_bytes(bad))
        for address in (DROM_START - 4, DROM_END, 0x3ffb1000):
            elf, raw, image = fixture()
            elf.sections[1].addr = elf.symbols[0].value = address
            struct.pack_into("<II", raw, 52 + 8, address, address)
            struct.pack_into("<I", image, 24, address)
            with self.subTest(address=address), self.assertRaises(Rejected):
                linked_asset(elf, raw, image, map_bytes(address=address), SYMBOL, DATA, BUILD)
        elf, raw, image = fixture()
        elf.sections[1].size = DROM_END - ADDRESS + 4
        with self.assertRaises(Rejected):
            linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)

    def test_nonexact_load_mapping(self):
        elf, raw, image = fixture()
        elf.sections[1].size = 8  # Full section not file-backed in this segment.
        with self.assertRaisesRegex(Rejected, "full output/file-backed"):
            linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)
        elf, raw, image = fixture()
        struct.pack_into("<I", raw, 52 + 4, 124)  # Symbol offset mismatches.
        with self.assertRaises(Rejected):
            linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)

    def test_immutable_generated_input(self):
        elf, raw = input_fixture()
        result = input_asset(elf, raw, SYMBOL, DATA)
        self.assertEqual(result["generated_input_section_flags"], 2)
        self.assertEqual(result["generated_input_section_alignment"], 4)
        self.assertEqual(result["generated_input_symbol_bytes"], 4)

    def test_wrong_generated_section(self):
        for field, value in (("flags", 3), ("flags", 6), ("flags", 0),
                             ("kind", 8), ("size", 8), ("addr", 4), ("name", ".data." + SYMBOL)):
            elf, raw = input_fixture()
            setattr(elf.sections[1], field, value)
            with self.subTest(field=field, value=value), self.assertRaises(Rejected):
                input_asset(elf, raw, SYMBOL, DATA)
        elf, raw = input_fixture()
        elf.sections.append(elf.sections[1])
        with self.assertRaises(Rejected):
            input_asset(elf, raw, SYMBOL, DATA)

    def test_wrong_generated_symbol(self):
        for field, value in (("size", 3), ("value", 4), ("binding", 0),
                             ("kind", 2), ("section", 0)):
            elf, raw = input_fixture()
            setattr(elf.symbols[0], field, value)
            with self.subTest(field=field, value=value), self.assertRaises(Rejected):
                input_asset(elf, raw, SYMBOL, DATA)
        elf, raw = input_fixture()
        elf.symbols.append(elf.symbols[0])
        with self.assertRaises(Rejected):
            input_asset(elf, raw, SYMBOL, DATA)

    def test_wrong_generated_bytes_alignment_or_relocation(self):
        elf, raw = input_fixture()
        raw[-1] ^= 1
        with self.assertRaisesRegex(Rejected, "generated asset input bytes"):
            input_asset(elf, raw, SYMBOL, DATA)
        for alignment in (0, 2, 3):
            elf, raw = input_fixture()
            struct.pack_into("<I", raw, 64 + 40 + 32, alignment)
            with self.subTest(alignment=alignment), self.assertRaises(Rejected):
                input_asset(elf, raw, SYMBOL, DATA)
        elf, raw = input_fixture()
        elf.relocations.append(SimpleNamespace(section=1))
        with self.assertRaisesRegex(Rejected, "contains relocation"):
            input_asset(elf, raw, SYMBOL, DATA)

    def test_wrong_symbol_extent_or_identity(self):
        for field, value in (("size", 3), ("value", ADDRESS + 1), ("binding", 0), ("kind", 2)):
            elf, raw, image = fixture()
            setattr(elf.symbols[0], field, value)
            with self.subTest(field=field), self.assertRaises(Rejected):
                linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)
        elf, raw, image = fixture()
        elf.symbols.append(elf.symbols[0])
        with self.assertRaises(Rejected):
            linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)


if __name__ == "__main__":
    unittest.main()

