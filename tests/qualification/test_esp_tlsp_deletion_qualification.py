"""Host-only synthetic TLSP config audit controls; no SDK or native execution."""
from pathlib import Path
import sys
import unittest

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import qualify_esp_tlsp_deletion as q

VALUES = {
    "CONFIG_FREERTOS_THREAD_LOCAL_STORAGE_POINTERS": "2",
    "CONFIG_FREERTOS_TLSP_DELETION_CALLBACKS": "y",
    "CONFIG_FREERTOS_NUMBER_OF_CORES": "2",
    "CONFIG_IDF_TARGET": '"esp32"',
    "CONFIG_IDF_TARGET_ESP32": "y",
    "CONFIG_ESPTOOLPY_FLASHSIZE_4MB": "y",
    "CONFIG_COMPILER_OPTIMIZATION_SIZE": "y",
    "CONFIG_LIBC_PICOLIBC": "y",
    "CONFIG_PARTITION_TABLE_CUSTOM": "y",
    "CONFIG_PARTITION_TABLE_MD5": "y",
    "CONFIG_PARTITION_TABLE_CUSTOM_FILENAME": '"../../docs/research/DUAL_PARTITIONS_CANDIDATE.csv"',
    "CONFIG_PARTITION_TABLE_OFFSET": "0xe000",
    "CONFIG_ESP_MAIN_TASK_STACK_SIZE": "8192",
    "CONFIG_ESP32_REV_MIN_FULL": "300",
    "CONFIG_ESP_REV_MIN_FULL": "300",
    "CONFIG_ESP_REV_MAX_FULL": "399",
}
HEADER = {
    "CONFIG_FREERTOS_THREAD_LOCAL_STORAGE_POINTERS": "2",
    "CONFIG_FREERTOS_TLSP_DELETION_CALLBACKS": "1",
    "CONFIG_FREERTOS_NUMBER_OF_CORES": "2",
}


def raw(values=VALUES, extras=""):
    return ("".join(f"{k}={v}\n" for k,v in values.items()) + extras).encode()


def generated(values=HEADER, extras=""):
    return ("".join(f"#define {k} {v}\n" for k,v in values.items()) + extras).encode()


class ConfigTest(unittest.TestCase):
    def test_exact_config(self):
        low, high, result = q.check_config(raw(), generated())
        self.assertEqual((low, high), (300, 399))
        self.assertEqual(result["generated"], HEADER)

    def test_insufficient_slot_or_wrong_count(self):
        for candidate in ("0", "1", "3", "4"):
            with self.subTest(candidate=candidate), self.assertRaises(q.Rejected):
                q.check_config(raw(dict(VALUES, CONFIG_FREERTOS_THREAD_LOCAL_STORAGE_POINTERS=candidate)), generated())

    def test_callback_disabled_or_missing(self):
        for value in ("n", "0"):
            with self.subTest(value=value), self.assertRaises(q.Rejected):
                q.check_config(raw(dict(VALUES, CONFIG_FREERTOS_TLSP_DELETION_CALLBACKS=value)), generated())
        without = dict(VALUES)
        del without["CONFIG_FREERTOS_TLSP_DELETION_CALLBACKS"]
        with self.assertRaises(q.Rejected):
            q.check_config(raw(without), generated())

    def test_wrong_cores_or_smp(self):
        for delta in ({"CONFIG_FREERTOS_NUMBER_OF_CORES":"1"}, {"CONFIG_FREERTOS_SMP":"y"}, {"CONFIG_FREERTOS_UNICORE":"y"}):
            with self.subTest(delta=delta), self.assertRaises(q.Rejected):
                q.check_config(raw(dict(VALUES, **delta)), generated())

    def test_wrong_generated_header(self):
        for key, bad in (("CONFIG_FREERTOS_THREAD_LOCAL_STORAGE_POINTERS","4"),
                         ("CONFIG_FREERTOS_TLSP_DELETION_CALLBACKS","0"),
                         ("CONFIG_FREERTOS_NUMBER_OF_CORES","1")):
            with self.subTest(key=key), self.assertRaises(q.Rejected):
                q.check_config(raw(), generated(dict(HEADER, **{key:bad})))

    def test_duplicate_resolved_or_generated(self):
        with self.assertRaises(q.Rejected):
            q.check_config(raw(extras="CONFIG_FREERTOS_THREAD_LOCAL_STORAGE_POINTERS=2\n"), generated())
        with self.assertRaises(q.Rejected):
            q.check_config(raw(), generated(extras="#define CONFIG_FREERTOS_THREAD_LOCAL_STORAGE_POINTERS 2\n"))

    def test_revision_coverage_and_target(self):
        for delta in ({"CONFIG_IDF_TARGET":'"esp32c3"'}, {"CONFIG_ESP32_REV_MIN_FULL":"301"},
                      {"CONFIG_ESP_REV_MAX_FULL":"300"}):
            with self.subTest(delta=delta), self.assertRaises(q.Rejected):
                q.check_config(raw(dict(VALUES, **delta)), generated())


if __name__ == "__main__":
    unittest.main()
