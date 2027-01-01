#!/usr/bin/env python3
"""Synthetic asset-placement record fixtures, not compiled target evidence."""
from pathlib import Path
from types import SimpleNamespace
import struct
import unittest

from run_target_assets import (Rejected, linked_asset, map_symbol, image_segments)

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

    def test_wrong_symbol_section_or_load_flags(self):
        for field, value in (("name", ".dram0.data"), ("flags", 3), ("size", 3)):
            elf, raw, image = fixture()
            setattr(elf.sections[1], field, value)
            with self.subTest(field=field), self.assertRaises(Rejected):
                linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)
        elf, raw, image = fixture()
        struct.pack_into("<I", raw, 52 + 24, 6)
        with self.assertRaises(Rejected):
            linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)

    def test_section_rejection_diagnostic(self):
        elf, raw, image = fixture()
        elf.sections[1].flags = 3
        with self.assertRaisesRegex(Rejected, r'"section_flags": 3'):
            linked_asset(elf, raw, image, map_bytes(), SYMBOL, DATA, BUILD)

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
