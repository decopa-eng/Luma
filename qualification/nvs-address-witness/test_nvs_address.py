#!/usr/bin/env python3
"""Synthetic parser and exact-source body fixtures, never native runtime evidence."""
from pathlib import Path
from types import SimpleNamespace as S
import unittest

from run_nvs_address import (Rejected, SYMBOLS, check_config, check_flags, pointer_witness,
                              linked_function, map_member, VENDOR_ARCHIVE, VENDOR_SOURCE)

CONFIG = b"""CONFIG_IDF_TARGET="esp32"
CONFIG_IDF_TARGET_ESP32=y
CONFIG_ESPTOOLPY_FLASHSIZE_4MB=y
CONFIG_COMPILER_OPTIMIZATION_SIZE=y
CONFIG_LIBC_PICOLIBC=y
CONFIG_PARTITION_TABLE_CUSTOM=y
CONFIG_PARTITION_TABLE_MD5=y
CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="../../docs/research/DUAL_PARTITIONS_CANDIDATE.csv"
CONFIG_PARTITION_TABLE_OFFSET=0xE000
CONFIG_ESP_MAIN_TASK_STACK_SIZE=8192
CONFIG_ESP32_REV_MIN_FULL=300
CONFIG_ESP_REV_MIN_FULL=300
CONFIG_ESP_REV_MAX_FULL=399
"""
FLAGS = ["xtensa-esp32-elf-g++", "-std=gnu++26", "-O2", "-std=c++20", "-Os",
         "-fno-exceptions", "-fno-rtti", "-DLUMA_NVS_ADDRESS_QUALIFICATION_ONLY=1"]


def literal_fixture():
    symbols = [S(name="", binding=0, section=0), S(name="", binding=0, section=2)]
    symbols.extend(S(name=n, binding=1, section=0) for n in SYMBOLS)
    sections = [S(name="", size=0), S(name=".text.app_main", size=32), S(name=".literal.app_main", size=20)]
    relocs = [S(kind=20, section=1, symbol=1, offset=0)]
    relocs.extend(S(kind=1, section=2, symbol=j + 2, offset=j * 4) for j in range(len(SYMBOLS)))
    return S(sections=sections, symbols=symbols, relocations=relocs,
             undefined_names=lambda: [s.name for s in symbols[1:] if s.section == 0]), S(section=1)


def link_fixture():
    value, length = 0x400d0120, 12
    sym = S(name=SYMBOLS[0], binding=1, kind=2, section=1, size=length, value=value)
    sec = S(kind=1, flags=6, addr=0x400d0000, offset=0x100, size=0x400)
    elf = S(symbols=[sym], sections=[None, sec], loads=[(0x100, 0x400d0000, 0x400)])
    member = Path(VENDOR_SOURCE).name + ".obj"
    map_text = ("Discarded input sections\n .text.fake 0x0 0xc old.o\n"
                "Linker script and memory map\n"
                f" .text.{sym.name}\n    {value:#x} {length:#x} {VENDOR_ARCHIVE}({member})\n"
                "Cross Reference Table\n")
    return elf, sym, member, map_text


class Fixtures(unittest.TestCase):
    def test_config(self):
        self.assertEqual(check_config(CONFIG), (300, 399))

    def test_wrong_config(self):
        for raw in (CONFIG.replace(b"ESP_REV_MAX_FULL=399", b"ESP_REV_MAX_FULL=300"),
                    CONFIG + b"CONFIG_SPIRAM=y\n",
                    CONFIG.replace(b"CONFIG_LIBC_PICOLIBC=y", b"CONFIG_LIBC_PICOLIBC=n"),
                    CONFIG + b"CONFIG_COMPILER_CXX_EXCEPTIONS=y\n", CONFIG + CONFIG):
            with self.subTest(raw=raw), self.assertRaises(Rejected):
                check_config(raw)

    def test_effective_flags(self):
        self.assertEqual(check_flags(FLAGS, True), {"standard": "-std=c++20", "optimization": "-Os"})
        self.assertEqual(check_flags(["g++", "-std=gnu++26", "-Os"], False)["standard"], "-std=gnu++26")

    def test_wrong_flags(self):
        for argv in (FLAGS + ["-std=gnu++26"], FLAGS + ["-O2"], FLAGS + ["-frtti"], FLAGS + ["-flto"],
                     FLAGS[:-1], FLAGS + ["-fexceptions"]):
            with self.subTest(argv=argv), self.assertRaises(Rejected):
                check_flags(argv, True)
        with self.assertRaises(Rejected):
            check_flags(FLAGS, False)

    def test_exact_literal_witness(self):
        obj, main = literal_fixture()
        report = pointer_witness(obj, main)
        self.assertEqual(set(report), set(SYMBOLS))
        self.assertEqual(sorted(v["offset"] for v in report.values()), [0, 4, 8, 12, 16])

    def test_missing_or_extra_symbols(self):
        for name in ("unexpected", SYMBOLS[0]):
            obj, main = literal_fixture()
            obj.symbols[-1].name = name
            with self.subTest(name=name), self.assertRaises(Rejected):
                pointer_witness(obj, main)

    def test_bad_literal_relocations(self):
        for field, value in (("kind", 2), ("kind", 0), ("section", 1), ("offset", 2), ("offset", 20), ("offset", 4)):
            obj, main = literal_fixture()
            setattr(obj.relocations[1], field, value)
            with self.subTest(field=field, value=value), self.assertRaises(Rejected):
                pointer_witness(obj, main)
        obj, main = literal_fixture()
        obj.relocations.append(obj.relocations[1])
        with self.assertRaises(Rejected):
            pointer_witness(obj, main)

    def test_missing_literal_code_association(self):
        obj, main = literal_fixture()
        obj.relocations.pop(0)
        with self.assertRaises(Rejected):
            pointer_witness(obj, main)

    def test_wrong_literal_section(self):
        obj, main = literal_fixture()
        obj.sections[2].name = ".data.other"
        with self.assertRaises(Rejected):
            pointer_witness(obj, main)

    def test_link_and_map(self):
        elf, sym, member, text = link_fixture()
        result = map_member(text, linked_function(elf, sym.name), VENDOR_ARCHIVE, member, Path("/tmp/build"))
        self.assertEqual(result["symbol_bytes"], 12)
        self.assertEqual(result["archive"], VENDOR_ARCHIVE)

    def test_wrong_link(self):
        for kind, binding, value in ((0, 1, 0x400d0120), (2, 0, 0x400d0120), (2, 1, 0x400d0400)):
            elf, sym, _, _ = link_fixture()
            sym.kind, sym.binding, sym.value = kind, binding, value
            with self.assertRaises(Rejected):
                linked_function(elf, sym.name)
        elf, sym, _, _ = link_fixture()
        elf.loads = []
        with self.assertRaises(Rejected):
            linked_function(elf, sym.name)

    def test_wrong_map(self):
        elf, sym, member, text = link_fixture()
        for bad in (text.replace(VENDOR_ARCHIVE, "other/libnvs_flash.a"),
                    text.replace(member, "other.cpp.obj"), text.replace("0xc esp-idf", "0x4 esp-idf")):
            with self.subTest(bad=bad), self.assertRaises(Rejected):
                map_member(bad, sym, VENDOR_ARCHIVE, member, Path("/tmp/build"))

    def test_source_body_is_address_only(self):
        source = (Path(__file__).parent / "main/nvs_address_witness.cpp").read_text(encoding="utf-8")
        expected = ('extern "C" void app_main() noexcept {\n' +
                    "".join(f'    asm volatile("" : : "r"(&{name}) : "memory");\n' for name in SYMBOLS) +
                    '}')
        self.assertEqual(source[source.index('extern "C" void app_main'):].strip(), expected)


if __name__ == "__main__":
    unittest.main()

