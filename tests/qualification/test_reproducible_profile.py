"""Profile-selection and resolved-output observation fixtures (no native build)."""
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from audit_qualification import Rejected
from build_qualification import qualification_command, verify_reproducible_profile


class ProfileFixtures(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="luma-repro-profile-")
        self.addCleanup(self.temp.cleanup)
        base = Path(self.temp.name).resolve()
        self.source, self.sdk, self.build = base / "source", base / "sdk", base / "esp32"
        self.project = self.source / "firmware"
        self.project.mkdir(parents=True)
        self.sdk.mkdir()
        self.build.mkdir()
        (self.build / "config").mkdir()
        (self.build / "bootloader/config").mkdir(parents=True)
        self.config = (self.build / "sdkconfig")
        self.config.write_text("CONFIG_APP_REPRODUCIBLE_BUILD=y\nCONFIG_COMPILER_HIDE_PATHS_MACROS=y\n"
                               "# CONFIG_APP_COMPILE_TIME_DATE is not set\n"
                               "# CONFIG_BOOTLOADER_COMPILE_TIME_DATE is not set\n", encoding="ascii")
        self.app_header = self.build / "config/sdkconfig.h"
        self.boot_header = self.build / "bootloader/config/sdkconfig.h"
        self.header = "#define CONFIG_APP_REPRODUCIBLE_BUILD 1\n#define CONFIG_COMPILER_HIDE_PATHS_MACROS 1\n"
        for path in (self.app_header, self.boot_header):
            path.write_text(self.header, encoding="ascii")
        self.rules = [f"-fdebug-prefix-map={path}={label}" for path, label in
                      ((self.sdk, "/IDF"), (self.project, "/IDF_PROJECT"), (self.build, "/IDF_BUILD"))]
        self.rows = [{"directory": str(self.build), "file": str(self.project / "main" / name),
                      "arguments": ["xtensa-esp32-elf-g++", *self.rules, "-specs=" + str(self.build / "specs/picolibc.specs"), "-Os", "-c", name]}
                     for name in ("qualification_core.cpp", "qualification_main.cpp")]
        self.write_db()

    def write_db(self):
        (self.build / "compile_commands.json").write_text(json.dumps(self.rows), encoding="ascii")

    def observe(self):
        return verify_reproducible_profile(self.build, self.sdk, self.source)

    def test_explicit_opt_in_only(self):
        canonical = qualification_command(self.sdk, self.build, "esp32", "picolibc", source_root=self.source)
        expected = [sys.executable, str(self.sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(self.project),
                    "-B", str(self.build), "-DLUMA_BUILD_MODE=qualification", "-DIDF_TARGET=esp32",
                    "-DSDKCONFIG=" + str(self.config), "build"]
        self.assertEqual(canonical, expected)
        self.assertEqual(qualification_command(self.sdk, self.build, "esp32", "picolibc", True, source_root=self.source),
                         expected[:-1] + ["-DLUMA_QUALIFICATION_REPRODUCIBLE=on", "build"])
        self.assertEqual(qualification_command(self.sdk, self.build, "esp32", "newlib", source_root=self.source),
                         expected[:-1] + ["-DLUMA_QUALIFICATION_LIBC=newlib", "build"])
        with self.assertRaises(Rejected):
            qualification_command(self.sdk, self.build, "esp32", "newlib", True, source_root=self.source)
        with self.assertRaises(Rejected):
            qualification_command(self.sdk, self.build, "esp32", "picolibc", "on", source_root=self.source)

    def test_config_overlay_does_not_change_default_files(self):
        overlay = ROOT / "firmware/sdkconfig.defaults.reproducible"
        self.assertEqual([l for l in overlay.read_text().splitlines() if l and not l.startswith("#")],
                         ["CONFIG_APP_REPRODUCIBLE_BUILD=y"])
        cmake = (ROOT / "firmware/CMakeLists.txt").read_text()
        self.assertIn('set(LUMA_QUALIFICATION_REPRODUCIBLE "off")', cmake)
        self.assertIn('if(LUMA_QUALIFICATION_REPRODUCIBLE STREQUAL "on")', cmake)
        self.assertIn('list(APPEND SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_SOURCE_DIR}/sdkconfig.defaults.reproducible")', cmake)

    def test_resolved_profile_and_env(self):
        with patch.dict(os.environ, {"SOURCE_DATE_EPOCH": "17"}):
            report = self.observe()
        self.assertEqual(report["source_date_epoch"], "17")
        self.assertEqual(report["source_date_epoch_policy"], "inherited, not manipulated")
        self.assertEqual(len(report["selected_first_party_compile_rows"]), 2)
        self.assertEqual(len(report["generated_config_headers"]), 2)
        self.assertEqual(report["byte_reproducibility"], "NOT ATTESTED BY PROFILE CHECK")

    def test_wrong_resolved_configuration(self):
        self.config.write_text(self.config.read_text().replace("CONFIG_APP_REPRODUCIBLE_BUILD=y", "CONFIG_APP_REPRODUCIBLE_BUILD=n"))
        with self.assertRaises(Rejected):
            self.observe()

    def test_timestamp_enabled(self):
        self.config.write_text(self.config.read_text().replace("# CONFIG_BOOTLOADER_COMPILE_TIME_DATE is not set", "CONFIG_BOOTLOADER_COMPILE_TIME_DATE=y"))
        with self.assertRaises(Rejected):
            self.observe()

    def test_even_zero_timestamp_macro_rejected(self):
        self.app_header.write_text(self.header + "#define CONFIG_APP_COMPILE_TIME_DATE 0\n")
        with self.assertRaises(Rejected):
            self.observe()

    def test_bootloader_header_missing(self):
        self.boot_header.unlink()
        with self.assertRaises((Rejected, OSError)):
            self.observe()

    def test_conflicting_debug_prefix(self):
        self.rows[0]["arguments"].append(f"-fdebug-prefix-map={self.build}=/OTHER")
        self.write_db()
        with self.assertRaises(Rejected):
            self.observe()

    def test_missing_debug_prefix(self):
        self.rows[1]["arguments"].remove(self.rules[2])
        self.write_db()
        with self.assertRaises(Rejected):
            self.observe()

    def test_conflicting_or_missing_specs(self):
        expected = "-specs=" + str(self.build / "specs/picolibc.specs")
        self.rows[0]["arguments"].remove(expected)
        self.write_db()
        with self.assertRaises(Rejected):
            self.observe()
        self.rows[0]["arguments"].extend([expected, "-specs=/other/specs"])
        self.write_db()
        with self.assertRaises(Rejected):
            self.observe()

    def test_missing_or_duplicate_tu(self):
        second = self.rows.pop()
        self.write_db()
        with self.assertRaises(Rejected):
            self.observe()
        self.rows.extend([second, self.rows[0]])
        self.write_db()
        with self.assertRaises(Rejected):
            self.observe()


if __name__ == "__main__":
    unittest.main()
