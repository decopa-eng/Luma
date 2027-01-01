#!/usr/bin/env python3
"""Synthetic static report parser fixtures, not Xtensa compile results."""
from pathlib import Path
import struct
import unittest

from run_target_ocean_object import (WRAPPER, LAYOUT, LAYOUT_SECTION, section_sizes,
    retained_symbols, layout_words, stack_records, undefined_symbols, relocations,
    dependency_set)


class StaticFixtures(unittest.TestCase):
    def setUp(self):
        self.sizes = (f"section size addr\n.text 0 0\n.text.{WRAPPER} 72 0\n"
                      f".literal.{WRAPPER} 8 0\n{LAYOUT_SECTION} 40 0\n.rodata.extra 12 0\n")
        self.symbols = f"00000000 00000028 R {LAYOUT}\n00000000 00000048 T {WRAPPER}\n"
        self.layout = (0x4C4F4353, 1, 2, 112, 4, 20, 4, 88, 4, 4)
        self.stack = f"/tmp/target_ocean_probe.cpp:43:22:uint64_t {WRAPPER}(const Prepared&, size_t, uint64_t)\t80\tstatic\n"
        self.reloc = (f"RELOCATION RECORDS FOR [.literal.{WRAPPER}]:\n"
                      "OFFSET TYPE VALUE\n00000000 R_XTENSA_32 __udivdi3\n"
                      f"RELOCATION RECORDS FOR [.text.{WRAPPER}]:\n"
                      "00000004 R_XTENSA_SLOT0_OP .literal.other\n")

    def test_section_groups(self):
        report = section_sizes(self.sizes)
        self.assertEqual(report["group_bytes"][".text"], 72)
        self.assertEqual(report["group_bytes"][".literal"], 8)
        self.assertEqual(report["rodata_except_layout_bytes"], 12)

    def test_bad_sections(self):
        for bad in (self.sizes + ".text 0 0\n", self.sizes.replace("72 0","bad 0"),
                    self.sizes.replace("40 0","39 0"), self.sizes.replace(".text."+WRAPPER, ".text.other")):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                section_sizes(bad)

    def test_retained_symbols(self):
        result = retained_symbols(self.symbols)
        self.assertEqual(result[WRAPPER]["bytes"], 72)
        self.assertEqual(result[LAYOUT]["bytes"], 40)

    def test_bad_symbols(self):
        for bad in (self.symbols + self.symbols, self.symbols.replace(" R ", " T "),
                    self.symbols.replace("00000028","00000027"),
                    self.symbols.replace(WRAPPER,"different")):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                retained_symbols(bad)

    def test_layout(self):
        report = layout_words(struct.pack("<10I",*self.layout),"ocean")
        self.assertEqual(report["prepared_bytes"],112)
        self.assertEqual(report["pointer_bytes"],4)

    def test_bad_layout(self):
        for index,value in ((0,0),(2,1),(3,80),(4,3),(5,0),(9,8)):
            words=list(self.layout)
            words[index]=value
            with self.subTest(index=index),self.assertRaises(ValueError):
                layout_words(struct.pack("<10I",*words),"ocean")
        with self.assertRaises(ValueError):
            layout_words(b"\0"*39,"ocean")

    def test_stack(self):
        self.assertEqual(stack_records(self.stack)["wrapper"]["bytes"],80)

    def test_bad_stack(self):
        for bad in (self.stack+self.stack,self.stack.replace("static","dynamic"),
                    self.stack.replace("target_ocean_probe.cpp","wrong.cpp"),
                    self.stack.replace("\t80\t","\t-1\t")):
            with self.subTest(bad=bad),self.assertRaises(ValueError):
                stack_records(bad)

    def test_external_relocations(self):
        u=undefined_symbols(" U __udivdi3\n")
        x=relocations(self.reloc,u)
        self.assertEqual(len(x["division_modulo_64bit_helper_relocations"]),1)
        self.assertEqual(x["wrapper_named_section_matches"][0]["symbol"],"__udivdi3")

    def test_bad_external_relocations(self):
        for bad in (" U __udivdi3\n U __udivdi3\n","bad"):
            with self.subTest(bad=bad),self.assertRaises(ValueError):
                undefined_symbols(bad)
        with self.assertRaises(ValueError):
            relocations(self.reloc,{"__different":"U"})
        with self.assertRaises(ValueError):
            relocations(self.reloc+self.reloc,{"__udivdi3":"U"})

    def test_exact_dependencies(self):
        obj,probe,pinned=Path("object.o"),Path("probe.cpp"),Path("pinned")
        expected={"a.hpp":"hash"}
        raw=f"{obj}: {probe} \\\n {pinned/'a.hpp'}\n"
        self.assertEqual(dependency_set(raw,obj,probe,pinned,expected),sorted([str(probe),str(pinned/"a.hpp")]))
        for bad in (raw+" extra.hpp",raw.replace(str(obj),"different.o"),raw+f" {pinned/'a.hpp'}"):
            with self.subTest(bad=bad),self.assertRaises(ValueError):
                dependency_set(bad,obj,probe,pinned,expected)

    def test_shadow_dependency_rejected(self):
        obj = Path("object.o")
        probe = Path("experiment/qualification/ocean-dynamics/target_ocean_probe.cpp")
        pinned = Path("pinned")
        rel = "qualification/ocean-dynamics/ocean_dynamics.hpp"
        raw = f"{obj}: {probe} {probe.parent / 'ocean_dynamics.hpp'}"
        with self.assertRaisesRegex(ValueError, r'"unexpected":'):
            dependency_set(raw, obj, probe, pinned, {rel: "hash"})


if __name__ == "__main__":
    unittest.main()
