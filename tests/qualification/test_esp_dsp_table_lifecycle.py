#!/usr/bin/env python3
"""Synthetic parser controls only; actual pinned vendor execution is separate."""
import json
from pathlib import Path
import sys
import unittest

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from qualify_esp_dsp_table_lifecycle import COUNTERS, SCENARIOS, Rejected, parse_result


def synthetic(scenario):
    return dict(zip(COUNTERS, SCENARIOS[scenario]), scenario=scenario,
                quarantined=scenario != "normal", owner_bytes=1072, status="PASS")


class ReceiptTests(unittest.TestCase):
    def test_all_ten_positive_controls(self):
        self.assertEqual(len(SCENARIOS), 10)
        for scenario in SCENARIOS:
            with self.subTest(scenario=scenario):
                value = synthetic(scenario)
                self.assertEqual(parse_result(json.dumps(value), scenario), value)

    def test_each_counter_mismatch(self):
        for scenario in SCENARIOS:
            for key in COUNTERS:
                with self.subTest(scenario=scenario, counter=key):
                    value = synthetic(scenario)
                    value[key] += 1
                    with self.assertRaises(Rejected):
                        parse_result(json.dumps(value), scenario)

    def test_boolean_is_not_integer(self):
        value = synthetic("foreign_caller")
        value["init_calls"] = False
        with self.assertRaises(Rejected):
            parse_result(json.dumps(value), "foreign_caller")

    def test_wrong_scenario(self):
        with self.assertRaises(Rejected):
            parse_result(json.dumps(synthetic("normal")), "close_fault")

    def test_extra_missing_duplicate_fields(self):
        value = synthetic("normal")
        with self.assertRaises(Rejected):
            parse_result(json.dumps(dict(value, extra=True)), "normal")
        del value["checks"]
        with self.assertRaises(Rejected):
            parse_result(json.dumps(value), "normal")
        with self.assertRaises(Rejected):
            parse_result(json.dumps(synthetic("normal"))[:-1] + ',"checks":102}', "normal")

    def test_status_quarantine_and_cost(self):
        for key, replacement in (("status", "FAIL"), ("quarantined", False),
                                 ("owner_bytes", 1023), ("owner_bytes", 1153),
                                 ("owner_bytes", True)):
            with self.subTest(key=key, replacement=replacement):
                value = synthetic("close_fault")
                value[key] = replacement
                with self.assertRaises(Rejected):
                    parse_result(json.dumps(value), "close_fault")


if __name__ == "__main__":
    unittest.main(verbosity=2)
