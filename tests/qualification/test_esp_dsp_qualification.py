"""Inert/static fixtures for the separate DSP candidate; no ESP-DSP or SDK is run."""
import json
from pathlib import Path
import re
import struct
import sys
import tempfile
from types import SimpleNamespace as NS
import unittest
from unittest.mock import patch

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import qualify_esp_dsp as q


def config():
    return b'''CONFIG_IDF_TARGET="esp32"
CONFIG_IDF_TARGET_ESP32=y
CONFIG_ESPTOOLPY_FLASHSIZE_4MB=y
CONFIG_COMPILER_OPTIMIZATION_SIZE=y
CONFIG_LIBC_PICOLIBC=y
CONFIG_DSP_OPTIMIZED=y
CONFIG_DSP_MAX_FFT_SIZE_512=y
CONFIG_DSP_MAX_FFT_SIZE=512
CONFIG_PARTITION_TABLE_CUSTOM=y
CONFIG_PARTITION_TABLE_MD5=y
CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="../../docs/research/DUAL_PARTITIONS_CANDIDATE.csv"
CONFIG_PARTITION_TABLE_OFFSET=0xE000
CONFIG_ESP_MAIN_TASK_STACK_SIZE=8192
CONFIG_ESP32_REV_MIN_FULL=300
CONFIG_ESP_REV_MIN_FULL=300
CONFIG_ESP_REV_MAX_FULL=399
'''


class DspFixtures(unittest.TestCase):
    def test_static_isolation_and_call_free_source(self):
        cmake = (ROOT / q.PROJECT_PATH / "CMakeLists.txt").read_text()
        main = (ROOT / q.PROJECT_PATH / "main/CMakeLists.txt").read_text()
        source = (ROOT / q.MAIN_SOURCE).read_text()
        defaults = (ROOT / q.PROJECT_PATH / "sdkconfig.defaults").read_text()
        self.assertIn('LUMA_BUILD_MODE STREQUAL "esp-dsp-qualification"', cmake)
        self.assertIn('"$ENV{IDF_COMPONENT_MANAGER}" STREQUAL "0"', cmake)
        self.assertIn('set(EXTRA_COMPONENT_DIRS "${LUMA_ESP_DSP_SOURCE}")', cmake)
        self.assertNotIn("FetchContent", cmake)
        self.assertNotIn("ExternalProject", cmake)
        self.assertIn('SRCS "dsp_qualification.cpp"', main)
        self.assertIn("PRIV_REQUIRES esp-dsp", main)
        self.assertIn("-std=c++20 -fno-exceptions -fno-rtti", main)
        self.assertIn("-fstack-usage", main)
        self.assertIn("CONFIG_DSP_MAX_FFT_SIZE_512=y", defaults)
        self.assertIn("CONFIG_DSP_OPTIMIZED=y", defaults)
        for symbol in q.LINK_SYMBOLS:
            self.assertEqual(source.count("decltype(&" + symbol + ")"), 1)
            self.assertEqual(source.count("= &" + symbol + ";"), 1)
            self.assertIsNone(re.search(r"\b" + re.escape(symbol) + r"\s*\(", source))
        self.assertIn("sizeof(Workspace512) == 3072", source)
        self.assertNotIn("Workspace512 workspace", source)
        self.assertNotIn("gpio_", source)

    def test_config_profile(self):
        self.assertEqual(q.check_config(config()), (300, 399))

    def test_config_rejects_alternates_duplicates_and_unsafe_flags(self):
        for changed in (
            config().replace(b"CONFIG_DSP_MAX_FFT_SIZE=512", b"CONFIG_DSP_MAX_FFT_SIZE=1024"),
            config().replace(b"CONFIG_DSP_OPTIMIZED=y", b"CONFIG_DSP_OPTIMIZED=n"),
            config().replace(b"CONFIG_LIBC_PICOLIBC=y", b"CONFIG_LIBC_PICOLIBC=n"),
            config().replace(b"CONFIG_ESP_REV_MAX_FULL=399", b"CONFIG_ESP_REV_MAX_FULL=300"),
            config() + b"CONFIG_COMPILER_CXX_RTTI=y\n",
            config() + b"CONFIG_DSP_MAX_FFT_SIZE=512\n",
            config().replace(b"../../docs/research/", b"../docs/research/"),
        ):
            with self.subTest(changed=changed[-80:]), self.assertRaises(q.Rejected):
                q.check_config(changed)

    def test_paths_fresh_separate(self):
        with tempfile.TemporaryDirectory() as tmp:
            parent = Path(tmp).resolve()
            root, sdk, dsp, output = [parent / x for x in ("luma", "sdk", "esp-dsp", "esp32")]
            for p in (root, sdk, dsp):
                p.mkdir()
            q.check_paths(root, sdk, dsp, output)
            for bad in (root / "esp32", sdk / "esp32", dsp / "esp32", parent / "esp32c3"):
                with self.assertRaises(q.Rejected):
                    q.check_paths(root, sdk, dsp, bad)
            output.mkdir()
            with self.assertRaises(q.Rejected):
                q.check_paths(root, sdk, dsp, output)

    def test_map_owned_range_and_zero_size_assembly(self):
        symbol = NS(name="dsps_fft2r_sc16_ae32_", value=0x1004, size=0)
        archive = "esp-idf/esp-dsp/libesp-dsp.a"
        member = "dsps_fft2r_sc16_ae32.S.obj"
        text = f"Discarded input sections\n .text 0x1004 0x50 other.a(x.o)\nLinker script and memory map\n .text 0x1000 0x50 {archive}({member})\nCross Reference Table\n"
        row = q.map_member(text, symbol, archive, member, Path("/tmp/esp32"))
        self.assertEqual(row["symbol_bytes"], 0)
        self.assertEqual(row["map_input_bytes"], 0x50)
        multiline = text.replace(" .text 0x1000", " .text\n    0x1000")
        self.assertEqual(q.map_member(multiline, symbol, archive, member, Path("/tmp/esp32")), row)
        for change in (text.replace(member, "fake.S.obj"), text.replace("0x1000 0x50", "0x1000 0x0"),
                       text.replace("0x1000 0x50", "0x2000 0x50"),
                       text.replace("Linker script and memory map", "Discarded input sections"),
                       text.replace("Cross Reference Table", f" .text 0x1000 0x50 {archive}({member})\nCross Reference Table")):
            with self.assertRaises(q.Rejected):
                q.map_member(change, symbol, archive, member, Path("/tmp/esp32"))

    def test_linked_function_requires_executable_range(self):
        sym = NS(name="dsps_fft2r_sc16_ae32_", value=0x1004, size=0, binding=1, kind=2, section=1)
        section = NS(kind=1, flags=6, addr=0x1000, offset=0x300, size=0x40)
        elf = NS(symbols=[sym], sections=[None, section], loads=[(0x300, 0x1000, 0x40)])
        self.assertIs(q.linked_function(elf, sym.name), sym)
        sym.name = "dsps_fft2r_sc16_ansi_"
        with self.assertRaises(q.Rejected):
            q.linked_function(elf, sym.name)
        sym.size = 16
        self.assertIs(q.linked_function(elf, sym.name), sym)
        elf.loads = [(0x400, 0x1000, 0x40)]
        with self.assertRaises(q.Rejected):
            q.linked_function(elf, sym.name)

    def test_pointer_sections_require_all_names(self):
        symbols = [NS(name="", binding=0, section=0), NS(name="", binding=0, section=2)]
        symbols += [NS(name=s, binding=1, section=0) for s in q.LINK_SYMBOLS]
        sections = [NS(name=""), NS(name=".text.app_main"), NS(name=".literal.app_main")]
        relocations = [NS(kind=11, section=1, symbol=1, offset=23)]
        relocations += [NS(kind=1, section=2, symbol=i, offset=4*i) for i in range(2, len(symbols))]
        obj = NS(symbols=symbols, sections=sections, relocations=relocations)
        self.assertEqual(set(q.pointer_witness(obj, NS(section=1))), set(q.LINK_SYMBOLS))
        obj.relocations = relocations[1:]
        with self.assertRaises(q.Rejected):
            q.pointer_witness(obj, NS(section=1))
        obj.relocations = relocations[:-1]
        with self.assertRaises(q.Rejected):
            q.pointer_witness(obj, NS(section=1))

    def test_compile_db_selected_vendor_and_first_party_rows(self):
        with tempfile.TemporaryDirectory() as tmp:
            parent = Path(tmp).resolve()
            root, sdk, dsp, build, compiler = [parent / x for x in ("luma", "sdk", "esp-dsp", "esp32", "tools")]
            for p in (root, sdk, dsp, build, compiler):
                p.mkdir()
            for ext in ("gcc", "g++"):
                (compiler / ("xtensa-esp32-elf-" + ext)).write_bytes(b"inert compiler fixture")
            rows = []
            for source, owner, ext in [(root/q.MAIN_SOURCE,"main","g++"), (dsp/q.ANSI,"esp-dsp","gcc"),
                                       (dsp/q.AE32,"esp-dsp","gcc"), (dsp/q.COMMON,"esp-dsp","g++")]:
                source.parent.mkdir(parents=True, exist_ok=True)
                source.write_bytes(b"inert source")
                obj = build / f"esp-idf/{owner}/CMakeFiles/__idf_{owner}.dir" / (source.name + ".obj")
                obj.parent.mkdir(parents=True, exist_ok=True)
                obj.write_bytes(b"inert object")
                flags = ["-std=c++20", "-Os", "-fno-exceptions", "-fno-rtti", "-DLUMA_DSP_LINK_QUALIFICATION_ONLY=1", "-fstack-usage"] if owner == "main" else []
                rows.append({"directory": str(build), "file": str(source), "arguments": [str(compiler / ("xtensa-esp32-elf-" + ext)), *flags, "-o", str(obj), "-c", str(source)]})
            def audit(items):
                return q.inspect_compile_db(json.dumps(items).encode(), root, sdk, dsp, build)
            result = audit(rows)
            self.assertEqual(result["first_party_translation_units"], 1)
            self.assertEqual(result["vendor_compile_db_rows"], 3)
            self.assertEqual(set(result["selected_rows"]), {q.MAIN_SOURCE, q.ANSI, q.AE32, q.COMMON})
            self.assertEqual(result["selected_rows"][q.MAIN_SOURCE]["stack_usage_flag"], "-fstack-usage")
            self.assertNotIn("stack_usage_flag", result["selected_rows"][q.ANSI])
            for invalid in (rows[:-1], rows + rows[:1]):
                with self.assertRaises(q.Rejected):
                    audit(invalid)
            for args in ([a for a in rows[0]["arguments"] if a != "-fstack-usage"],
                         rows[0]["arguments"] + ["-fstack-usage"],
                         rows[0]["arguments"] + ["-fno-stack-usage"]):
                with self.assertRaisesRegex(q.Rejected, "first-party stack usage flag"):
                    audit([{**rows[0], "arguments": args}, *rows[1:]])
            rows[0]["arguments"].insert(2, "-std=c++23")
            with self.assertRaises(q.Rejected):
                audit(rows)

    def test_owner_link_source_is_address_only_in_entry(self):
        main = (ROOT / q.MAIN_SOURCE).read_text()
        owner = (ROOT / q.OWNER_SOURCE).read_text()
        cmake = (ROOT / q.PROJECT_PATH / "main/CMakeLists.txt").read_text()
        self.assertIn("if(LUMA_DSP_OWNER_LINK_QUALIFICATION)", cmake)
        self.assertEqual(main.count("= &" + q.OWNER_PROBE + ";"), 1)
        self.assertEqual(main.count("= " + q.OWNER_LAYOUT + ";"), 1)
        self.assertEqual(len(re.findall(r"\b" + q.OWNER_PROBE + r"\s*\(", main)), 1) # declaration only
        self.assertNotIn("app_main()", owner)
        self.assertIn("dsps_fft2r_sc16_ae32_(data,n,table)", owner)

    def test_stack_usage_parser_named_and_bounded(self):
        with tempfile.TemporaryDirectory() as tmp:
            root, build = Path(tmp).resolve() / "luma", Path(tmp).resolve() / "esp32"
            build.mkdir()
            source = root / q.OWNER_SOURCE
            source.parent.mkdir(parents=True)
            source.write_text("// qualification only\nextern unsigned int " + q.BRIDGE_PROBE + "() noexcept {}\n")
            # Real GCC format: path:line:col:signature TAB bytes TAB qualifier.
            witness = f"{source.as_posix()}:2:21:uint32_t {q.BRIDGE_PROBE}()\t4256\tstatic\n".encode()
            other = b"/sdk/include/helper.hpp:10:4:void helper() [clone .isra.0]\t64\tdynamic,bounded\n"
            unknown = b"/sdk/include/helper.hpp:11:5:void unknown()\t16\tdynamic\n"
            report = q.stack_records(other + witness + unknown, root, build, q.OWNER_SOURCE, q.BRIDGE_PROBE)
            self.assertEqual(report["required_witness"]["bytes"], 4256)
            self.assertEqual(report["required_witness"]["classification"], "static")
            self.assertEqual(report["record_count"], 3)
            self.assertEqual(report["other_unbounded_records"], 1)
            self.assertEqual(report["records"][0]["classification"], "dynamic,bounded")
            self.assertTrue(report["records"][0]["bounded"])
            self.assertEqual(report["raw_utf8"].encode(), other + witness + unknown)
            self.assertEqual(report["raw_sha256"], q.sha(other + witness + unknown))
            self.assertEqual(q.stack_records(witness.replace(b"static", b"dynamic,bounded"), root, build, q.OWNER_SOURCE, q.BRIDGE_PROBE)["required_witness"]["classification"], "dynamic,bounded")
            wrong = root / q.MAIN_SOURCE
            wrong.write_text("// wrong TU\nextern unsigned int " + q.BRIDGE_PROBE + "() noexcept {}\n")
            for bad in (b"", other, witness[:-1], witness + witness,
                        witness + witness.replace(b":2:21:", b":2:22:"),
                        witness.replace(b"static", b"dynamic"), witness.replace(b"static", b"unknown"),
                        witness.replace(b"4256", b"4294967296"), witness.replace(b"4256", b"-1"),
                        witness.replace(b"\t4256\t", b" 4256 "),
                        witness + b"malformed\n",
                        witness.replace(b"()\t", b"() [clone .isra.0]\t"),
                        witness.replace(q.BRIDGE_PROBE.encode(), q.OWNER_PROBE.encode()),
                        witness.replace(source.as_posix().encode(), wrong.as_posix().encode()),
                        witness.replace(b":2:21:", b":1:21:"),
                        witness.replace(b":2:21:", b":2:0:"),
                        witness.replace(b"static", b"static\x00")):
                with self.subTest(bad=bad[-90:]), self.assertRaises(q.Rejected):
                    q.stack_records(bad, root, build, q.OWNER_SOURCE, q.BRIDGE_PROBE)

    def test_stack_usage_exact_artifact_and_mode(self):
        with tempfile.TemporaryDirectory() as tmp:
            root, build = Path(tmp).resolve() / "luma", Path(tmp).resolve() / "esp32"
            selection, artifacts = {}, {}
            for rel, symbol, signature in ((q.MAIN_SOURCE, "app_main", "void"), (q.OWNER_SOURCE, q.OWNER_PROBE, "uint32_t")):
                src = root / rel
                src.parent.mkdir(parents=True, exist_ok=True)
                src.write_text(f"{signature} {symbol}() {{}}\n")
                obj = Path("esp-idf/main/CMakeFiles/__idf_main.dir") / (src.name + ".obj")
                (build / obj).parent.mkdir(parents=True, exist_ok=True)
                (build / obj).write_bytes(b"inert object")
                artifact = obj.with_suffix(".su")
                data = f"{src.as_posix()}:1:4:{signature} {symbol}()\t128\tstatic\n".encode()
                (build / artifact).write_bytes(data)
                selection[rel] = {"object": obj.as_posix(), "stack_usage_flag": "-fstack-usage"}
                artifacts[rel] = (artifact, data)
            info = {"selected_rows": selection}
            raw = {}
            report = q.inspect_stack_usage(root, build, info, raw)
            self.assertEqual(set(report["translation_units"]), {q.MAIN_SOURCE})
            self.assertEqual(raw, {artifacts[q.MAIN_SOURCE][0].as_posix(): artifacts[q.MAIN_SOURCE][1]})
            self.assertEqual(report["runtime_high_water_and_task_admission"], "NOT RUN")
            raw = {}
            report = q.inspect_stack_usage(root, build, info, raw, table_owner_link=True)
            self.assertEqual(set(report["translation_units"]), {q.MAIN_SOURCE, q.OWNER_SOURCE})
            self.assertEqual(len(raw), 2)
            with self.assertRaisesRegex(q.Rejected, "witness missing/ambiguous"):
                q.inspect_stack_usage(root, build, info, {}, typed_bridge_link=True)
            (root / q.OWNER_SOURCE).write_text(f"uint32_t {q.BRIDGE_PROBE}() {{}}\n")
            (build / artifacts[q.OWNER_SOURCE][0]).write_bytes(artifacts[q.OWNER_SOURCE][1].replace(q.OWNER_PROBE.encode(), q.BRIDGE_PROBE.encode()))
            bridge = q.inspect_stack_usage(root, build, info, {}, typed_bridge_link=True)
            self.assertEqual(bridge["translation_units"][q.OWNER_SOURCE]["required_witness"]["symbol"], q.BRIDGE_PROBE)
            with self.assertRaises(q.Rejected):
                q.inspect_stack_usage(root, build, info, {}, resident_bridge_link=True)
            (root / q.OWNER_SOURCE).write_text(f"uint32_t {q.RESIDENT_PROBE}() {{}}\n")
            (build / artifacts[q.OWNER_SOURCE][0]).write_bytes(artifacts[q.OWNER_SOURCE][1].replace(q.OWNER_PROBE.encode(), q.RESIDENT_PROBE.encode()))
            resident = q.inspect_stack_usage(root, build, info, {}, resident_bridge_link=True)
            self.assertEqual(resident["translation_units"][q.OWNER_SOURCE]["required_witness"]["symbol"], q.RESIDENT_PROBE)
            for flags in ({"typed_bridge_link": True}, {"table_owner_link": True}, {"typed_bridge_link": True, "resident_bridge_link": True}):
                with self.assertRaises(q.Rejected):
                    q.inspect_stack_usage(root, build, info, {}, **flags)
            with self.assertRaisesRegex(q.Rejected, "duplicate stack usage artifact"):
                q.inspect_stack_usage(root, build, info, raw)
            (build / artifacts[q.MAIN_SOURCE][0]).unlink()
            # A same-named .su elsewhere is not a fallback.
            (build / Path(artifacts[q.MAIN_SOURCE][0]).name).write_bytes(artifacts[q.MAIN_SOURCE][1])
            with self.assertRaises((q.Rejected, OSError)):
                q.inspect_stack_usage(root, build, info, {})

    def test_owner_layout_record_exact_and_mutants(self):
        sym = NS(name=q.OWNER_LAYOUT, size=28, kind=1, binding=1, value=0, section=1)
        sec = NS(name=".rodata.luma_dsp_owner_target_layout", kind=1, flags=2, addr=0, offset=0, size=28)
        elf = NS(symbols=[sym], sections=[None, sec])
        values = (0x4c44534f, 1, 1056, 16, 1024, 2048, 4)
        raw = struct.pack("<7I", *values)
        self.assertEqual(q.owner_layout(raw, elf, False)["owner_bytes"], 1056)
        for index in range(len(values)):
            changed = list(values)
            changed[index] += 1
            with self.subTest(index=index), self.assertRaises(q.Rejected):
                q.owner_layout(struct.pack("<7I", *changed), elf, False)
        sec.flags = 3
        with self.assertRaises(q.Rejected):
            q.owner_layout(raw, elf, False)
        # The exact final ESP32 output aggregates constructor tables.
        sec.name = ".flash.rodata"
        self.assertEqual(q.owner_layout(raw, elf, True)["owner_bytes"], 1056)
        for name, flags, kind in ((".dram0.data", 3, 1), (".flash.rodata", 7, 1),
                                  (".flash.rodata", 1, 1), (".flash.rodata", 3, 8)):
            sec.name, sec.flags, sec.kind = name, flags, kind
            with self.subTest(name=name, flags=flags, kind=kind), self.assertRaises(q.Rejected):
                q.owner_layout(raw, elf, True)

    def test_owner_data_map_exact_member_and_range(self):
        sym = NS(name=q.OWNER_STORAGE, value=0x4000, size=1056)
        archive, member = "esp-idf/main/libmain.a", "dsp_owner_link_qualification.cpp.obj"
        row = f"Linker script and memory map\n .bss.owner\n 0x4000 0x420 {archive}({member})\n"
        self.assertEqual(q.map_data_member(row, sym, archive, member, Path("/tmp/esp32"))["symbol_bytes"], 1056)
        for bad in (row.replace("0x420", "0x41f"), row.replace(member, "different.obj"),
                    row+row.split("\n",1)[1], row.replace(".bss.owner", ".text.owner")):
            with self.assertRaises(q.Rejected):
                q.map_data_member(bad, sym, archive, member, Path("/tmp/esp32"))


    def test_bridge_source_has_distinct_address_only_mode(self):
        main = (ROOT / q.MAIN_SOURCE).read_text()
        owner = (ROOT / q.OWNER_SOURCE).read_text()
        cmake = (ROOT / q.PROJECT_PATH / "main/CMakeLists.txt").read_text()
        self.assertIn("if(LUMA_DSP_BRIDGE_LINK_QUALIFICATION AND NOT LUMA_DSP_OWNER_LINK_QUALIFICATION)", cmake)
        self.assertIn("if(LUMA_DSP_BRIDGE_LINK_QUALIFICATION)", cmake)
        self.assertEqual(main.count("= &" + q.BRIDGE_PROBE + ";"), 1)
        self.assertEqual(main.count("= " + q.BRIDGE_LAYOUT + ";"), 1)
        self.assertEqual(len(re.findall(r"\b" + q.BRIDGE_PROBE + r"\s*\(", main)), 1)
        self.assertEqual(len(re.findall(r"\b" + q.OWNER_PROBE + r"\s*\(", main)), 1)
        self.assertIn("Bridge bridge(*lease.get());", owner)
        self.assertIn("Workspace workspace{};", owner)
        self.assertIn("bridge.transform(workspace)", owner)
        self.assertIn("bridge.scratch_clear()", owner)
        self.assertIn("for(const auto& component:workspace)", owner)
        self.assertNotIn("app_main()", owner)

    def test_resident_mode_address_only_in_entry(self):
        main = (ROOT / q.MAIN_SOURCE).read_text()
        owner = (ROOT / q.OWNER_SOURCE).read_text()
        cmake = (ROOT / q.PROJECT_PATH / "main/CMakeLists.txt").read_text()
        self.assertIn("LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION", cmake)
        self.assertEqual(main.count("= &" + q.RESIDENT_PROBE + ";"), 1)
        self.assertEqual(main.count("= " + q.RESIDENT_LAYOUT + ";"), 1)
        self.assertEqual(main.count("= &" + q.RESIDENT_STORAGE + ";"), 1)
        self.assertEqual(len(re.findall(r"\b" + q.RESIDENT_PROBE + r"\s*\(", main)), 1)
        self.assertIn("constinit CallerStorage " + q.RESIDENT_STORAGE + "{};", owner)
        self.assertIn("caller_storage.run(EspDspTableOps", owner)
        self.assertNotIn("app_main()", owner)

    def test_bridge_layout_exact_and_mutants(self):
        sym = NS(name=q.BRIDGE_LAYOUT, size=48, kind=1, binding=1, value=0, section=1)
        sec = NS(name=".rodata.luma_dsp_bridge_target_layout", kind=1, flags=2, addr=0, offset=0, size=48)
        elf = NS(symbols=[sym], sections=[None, sec])
        values = (0x4c445342, 1, 2064, 16, 2048, 2048, 2, 4, 4, 1056, 4, 5168)
        raw = struct.pack("<12I", *values)
        record = q.bridge_layout(raw, elf, False, 1056)
        self.assertEqual(record["bridge_bytes"], 2064)
        self.assertEqual(record["sum_of_compiled_object_extents_bytes"], 5168)
        for index in range(len(values)):
            changed = list(values)
            changed[index] += 1
            with self.subTest(index=index), self.assertRaises(q.Rejected):
                q.bridge_layout(struct.pack("<12I", *changed), elf, False, 1056)
        with self.assertRaises(q.Rejected):
            q.bridge_layout(raw, elf, False, 1072)
        with self.assertRaises(q.Rejected):
            q.bridge_layout(raw[:-1], elf, False, 1056)
        sec.flags = 3
        with self.assertRaises(q.Rejected):
            q.bridge_layout(raw, elf, False, 1056)
        sec.name = ".flash.rodata"
        self.assertEqual(q.bridge_layout(raw, elf, True, 1056), record)
        for name, flags, kind in ((".dram0.data", 3, 1), (".flash.rodata", 7, 1),
                                  (".flash.rodata", 1, 1), (".flash.rodata", 3, 8)):
            sec.name, sec.flags, sec.kind = name, flags, kind
            with self.subTest(name=name, flags=flags, kind=kind), self.assertRaises(q.Rejected):
                q.bridge_layout(raw, elf, True, 1056)

    def test_explicit_bridge_and_owner_compile_modes(self):
        with tempfile.TemporaryDirectory() as tmp:
            parent = Path(tmp).resolve()
            root, sdk, dsp, build, compiler = [parent / x for x in ("luma", "sdk", "esp-dsp", "esp32", "tools")]
            for p in (root, sdk, dsp, build, compiler):
                p.mkdir()
            for ext in ("gcc", "g++"):
                (compiler / ("xtensa-esp32-elf-" + ext)).write_bytes(b"inert compiler fixture")
            base_flags = ["-std=c++20", "-Os", "-fno-exceptions", "-fno-rtti", "-DLUMA_DSP_LINK_QUALIFICATION_ONLY=1", "-fstack-usage"]
            owner_flag = "-DLUMA_DSP_OWNER_LINK_QUALIFICATION=1"
            bridge_flag = "-DLUMA_DSP_BRIDGE_LINK_QUALIFICATION=1"
            resident_flag = "-DLUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION=1"
            rows = []
            for source, owner, ext in [(root/q.MAIN_SOURCE,"main","g++"), (root/q.OWNER_SOURCE,"main","g++"),
                                       (dsp/q.ANSI,"esp-dsp","gcc"), (dsp/q.AE32,"esp-dsp","gcc"),
                                       (dsp/q.COMMON,"esp-dsp","g++")]:
                source.parent.mkdir(parents=True, exist_ok=True)
                source.write_bytes(b"inert source")
                obj = build / f"esp-idf/{owner}/CMakeFiles/__idf_{owner}.dir" / (source.name + ".obj")
                obj.parent.mkdir(parents=True, exist_ok=True)
                obj.write_bytes(b"inert object")
                flags = [*base_flags, owner_flag] if owner == "main" else []
                rows.append({"directory": str(build), "file": str(source), "arguments":
                             [str(compiler / ("xtensa-esp32-elf-" + ext)), *flags, "-o", str(obj), "-c", str(source)]})
            def audit(items, owner=False, bridge=False, resident=False):
                return q.inspect_compile_db(json.dumps(items).encode(), root, sdk, dsp, build, owner, bridge, resident)
            self.assertEqual(audit(rows, owner=True)["first_party_translation_units"], 2)
            with self.assertRaises(q.Rejected):
                audit(rows, bridge=True)
            for row in rows[:2]:
                row["arguments"].insert(1, bridge_flag)
            result = audit(rows, bridge=True)
            self.assertEqual(result["first_party_translation_units"], 2)
            self.assertEqual(set(result["selected_rows"]), {q.MAIN_SOURCE, q.OWNER_SOURCE, q.ANSI, q.AE32, q.COMMON})
            for owner, bridge in ((True, False), (False, False), (True, True)):
                with self.assertRaises(q.Rejected):
                    audit(rows, owner, bridge)
            with self.assertRaises(q.Rejected):
                audit(rows, resident=True)
            for row in rows[:2]:
                row["arguments"].insert(1, resident_flag)
            self.assertEqual(audit(rows, resident=True)["first_party_translation_units"], 2)
            for modes in ((True,False,False), (False,True,False), (False,False,False), (True,False,True), (False,True,True)):
                with self.assertRaises(q.Rejected):
                    audit(rows, *modes)
            for flag in (owner_flag, bridge_flag, resident_flag):
                rows[1]["arguments"].remove(flag)
                with self.assertRaises(q.Rejected):
                    audit(rows, resident=True)
                rows[1]["arguments"].insert(1, flag)
            for bad in (resident_flag, resident_flag[:-1] + "0", "-ULUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION"):
                rows[0]["arguments"].insert(1, bad)
                with self.assertRaises(q.Rejected):
                    audit(rows, resident=True)
                rows[0]["arguments"].pop(1)
            for row in rows[:2]:
                row["arguments"].remove(resident_flag)
            rows[1]["arguments"].remove(owner_flag)
            with self.assertRaises(q.Rejected):
                audit(rows, bridge=True)

    def test_bridge_pointer_relocations_distinct_layouts(self):
        names = (q.BRIDGE_PROBE, q.OWNER_LAYOUT, q.BRIDGE_LAYOUT)
        symbols = [NS(name="", binding=0, section=0), NS(name="", binding=0, section=2)]
        symbols += [NS(name=s, binding=1, section=0) for s in names]
        sections = [NS(name=""), NS(name=".text.app_main"), NS(name=".literal.app_main")]
        relocations = [NS(kind=11, section=1, symbol=1, offset=23)]
        relocations += [NS(kind=1, section=2, symbol=i, offset=4*i) for i in range(2, len(symbols))]
        obj = NS(symbols=symbols, sections=sections, relocations=relocations)
        self.assertEqual(set(q.pointer_witness(obj, NS(section=1), names)), set(names))
        for removed in range(1, len(relocations)):
            obj.relocations = [r for i, r in enumerate(relocations) if i != removed]
            with self.assertRaises(q.Rejected):
                q.pointer_witness(obj, NS(section=1), names)

    def test_resident_pointer_relocations_distinct_layouts_and_storage(self):
        names = (q.RESIDENT_PROBE, q.OWNER_LAYOUT, q.BRIDGE_LAYOUT, q.RESIDENT_LAYOUT, q.RESIDENT_STORAGE)
        symbols = [NS(name="", binding=0, section=0), NS(name="", binding=0, section=2)]
        symbols += [NS(name=s, binding=1, section=0) for s in names]
        sections = [NS(name=""), NS(name=".text.app_main"), NS(name=".literal.app_main")]
        relocs = [NS(kind=11, section=1, symbol=1, offset=23)]
        relocs += [NS(kind=1, section=2, symbol=i, offset=4*i) for i in range(2, len(symbols))]
        obj = NS(symbols=symbols, sections=sections, relocations=relocs)
        self.assertEqual(set(q.pointer_witness(obj, NS(section=1), names)), set(names))
        for removed in range(len(relocs)):
            obj.relocations = [r for i, r in enumerate(relocs) if i != removed]
            with self.assertRaises(q.Rejected):
                q.pointer_witness(obj, NS(section=1), names)

    def test_bridge_selected_header_dependencies(self):
        with tempfile.TemporaryDirectory() as tmp:
            parent = Path(tmp).resolve()
            root, dsp, build = [parent / x for x in ("luma", "esp-dsp", "esp32")]
            for path in (root, dsp, build):
                path.mkdir()
            headers = (q.OWNER_HEADER, q.OWNER_RESULT_HEADER, *q.BRIDGE_DEPENDENCIES)
            vendor = dsp / "modules/fft/include/dsps_fft2r.h"
            dependencies = [*(root / name for name in headers), vendor]
            for i, path in enumerate(dependencies):
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(f"inert dependency fixture {i}".encode())
            def blob(_, operation, ref):
                self.assertEqual(operation, "rev-parse")
                self.assertTrue(ref.startswith("HEAD:"))
                return q.git_blob((root / ref.removeprefix("HEAD:")).read_bytes())
            resident = root / q.RESIDENT_HEADER
            resident.write_bytes(b"inert resident fixture")
            def audit(paths, resident_mode=False):
                result = NS(stdout="inert object deps\n" + "".join(f"    {p}\n" for p in paths), stderr="")
                with patch.object(q.subprocess, "run", return_value=result), patch.object(q, "git_text", side_effect=blob):
                    return q.owner_dependencies(root, dsp, build, "fixture.obj", not resident_mode, resident_mode)
            report = audit(dependencies)
            self.assertEqual(set(report["selected_first_party_headers"]), set(headers))
            self.assertEqual(report["selected_dependency_count"], len(dependencies))
            for n in range(len(dependencies)):
                with self.subTest(missing=n), self.assertRaises(q.Rejected):
                    audit(dependencies[:n] + dependencies[n + 1:])
            with self.assertRaises(q.Rejected):
                audit(dependencies + dependencies[:1])
            resident_paths = [*dependencies, resident]
            report = audit(resident_paths, True)
            self.assertEqual(set(report["selected_first_party_headers"]), {*headers, q.RESIDENT_HEADER})
            for n in range(len(resident_paths)):
                with self.subTest(missing_resident_mode=n), self.assertRaises(q.Rejected):
                    audit(resident_paths[:n] + resident_paths[n+1:], True)

    def test_resident_layout_exact_and_mutants(self):
        bridge = {"bridge_bytes": 2064, "bridge_alignment": 16, "canonical_workspace_bytes": 2048, "owner_bytes": 1056}
        sym = NS(name=q.RESIDENT_LAYOUT, size=60, kind=1, binding=1, value=0, section=1)
        sec = NS(name=".rodata." + q.RESIDENT_LAYOUT, kind=1, flags=2, addr=0, offset=0, size=60)
        elf = NS(symbols=[sym], sections=[None, sec])
        values = (0x4c445352, 1, 4128, 16, 0, 2064, 2064, 2048, 4112, 1, 1056, 4, 5184, 4112, 15)
        raw = struct.pack("<15I", *values)
        record = q.resident_layout(raw, elf, False, bridge)
        self.assertEqual(record["storage_bytes"], 4128)
        self.assertEqual(record["sum_of_resident_compiled_object_extents_bytes"], 5184)
        self.assertEqual(record["tail_padding_bytes"], 15)
        for i in range(len(values)):
            changed = list(values)
            changed[i] += 1
            with self.subTest(index=i), self.assertRaises(q.Rejected):
                q.resident_layout(struct.pack("<15I", *changed), elf, False, bridge)
        sec.flags = 3
        with self.assertRaises(q.Rejected):
            q.resident_layout(raw, elf, False, bridge)
        sec.name = ".flash.rodata"
        self.assertEqual(q.resident_layout(raw, elf, True, bridge), record)
        for name, flags, kind in ((".dram0.data", 3, 1), (".flash.rodata", 7, 1), (".flash.rodata", 1, 1), (".flash.rodata", 3, 8)):
            sec.name, sec.flags, sec.kind = name, flags, kind
            with self.subTest(name=name, flags=flags, kind=kind), self.assertRaises(q.Rejected):
                q.resident_layout(raw, elf, True, bridge)

    def test_resident_storage_bss_and_references(self):
        storage = NS(name=q.RESIDENT_STORAGE, size=4128, kind=1, binding=1, value=0, section=1)
        sec = NS(name=".bss." + q.RESIDENT_STORAGE, kind=8, flags=3, addr=0, offset=0, size=4128)
        elf = NS(symbols=[storage], sections=[None, sec])
        self.assertEqual(q.caller_storage_symbol(elf, 4128, False), (storage, sec))
        for kind, flags, size in ((1,3,4128), (8,2,4128), (8,7,4128), (8,3,4144)):
            sec.kind, sec.flags, sec.size = kind, flags, size
            with self.subTest(kind=kind, flags=flags, size=size), self.assertRaises(q.Rejected):
                q.caller_storage_symbol(elf, 4128, False)
        sec.kind, sec.flags, sec.size = 8, 3, 4128
        sec.name, sec.addr, storage.value = ".dram0.bss", 0x4000, 0x4000
        self.assertEqual(q.caller_storage_symbol(elf, 4128, True), (storage, sec))
        sec.size += 4
        storage.value += 4
        with self.assertRaises(q.Rejected):
            q.caller_storage_symbol(elf, 4128, True)
        sec.name = ".bss." + q.RESIDENT_STORAGE
        sec.addr, storage.value, sec.size = 0, 0, 4128
        probe = NS(section=2)
        sections = [NS(name=""), sec, NS(name=".text." + q.RESIDENT_PROBE), NS(name=".literal." + q.RESIDENT_PROBE), NS(name=".text.other")]
        symbols = [NS(name="", kind=0, section=0, value=0), storage,
                   NS(name="", kind=3, section=1, value=0), NS(name="", kind=3, section=3, value=0)]
        ref = NS(kind=1, section=3, symbol=2, offset=0)
        code = NS(kind=11, section=2, symbol=3, offset=23)
        obj = NS(symbols=symbols, sections=sections, relocations=[ref, code])
        self.assertEqual(q.caller_storage_reference(obj, probe, storage), [{"section": sections[3].name, "offset": 0, "type": 1}])
        obj.relocations = [NS(kind=1, section=2, symbol=1, offset=4)]
        self.assertEqual(q.caller_storage_reference(obj, probe, storage)[0]["section"], sections[2].name)
        for relocs in ([ref], [code], [NS(kind=1, section=4, symbol=1, offset=0)], [NS(kind=0, section=2, symbol=1, offset=0)]):
            obj.relocations = relocs
            with self.assertRaises(q.Rejected):
                q.caller_storage_reference(obj, probe, storage)


if __name__ == "__main__":
    unittest.main()
