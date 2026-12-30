"""Static classification fixtures; no actual vendor parse or SDK execution."""
import json
from pathlib import Path
import sys
import unittest

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import qualify_esp_mqtt_parser as q


def enc(*records):
    return ("\n".join(json.dumps(row) for row in records) + "\n").encode("utf-8")


OK = {"exit_code": 0, "timed_out": False}
REJECT = {"kind": "header", "case": "header-incomplete-empty", "oracle": "incomplete",
          "policy": "reject", "fixed": 0, "remaining": 0, "extent": 1}
NUMERIC = {"kind": "vendor_header", "case": "header-incomplete-empty", "numeric_total": 1,
           "fixed": 1, "canonical_match": False}


class ClassifierTest(unittest.TestCase):
    def test_rejected_numeric_is_fail_not_wire_claim(self):
        result = q.classify("header-incomplete-empty", OK, enc(REJECT, NUMERIC), b"")
        self.assertEqual(result["status"], "FAIL")
        self.assertEqual(result["disposition"], "ORACLE_REJECT_UNVALIDATED_NUMERIC")

    def test_overlay_exact_rejection_and_default_unchanged(self):
        zero = dict(NUMERIC, numeric_total=0, fixed=0)
        self.assertEqual(q.classify("header-incomplete-empty", OK, enc(REJECT, zero), b"")["status"], "FAIL")
        good = q.classify("header-incomplete-empty", OK, enc(REJECT, zero), b"", overlay=True)
        self.assertEqual(good["disposition"], "ORACLE_REJECT_EXPLICIT_ZERO_SENTINEL")
        self.assertEqual(good["status"], "PASS")
        for wrong in (dict(zero, fixed=1), dict(zero, numeric_total=1), dict(zero, numeric_total=True)):
            self.assertEqual(q.classify("header-incomplete-empty", OK, enc(REJECT, wrong), b"", overlay=True)["status"], "FAIL")
        self.assertEqual(q.classify("header-incomplete-empty", OK, enc(REJECT, zero),
                                    b"runtime error: synthetic diagnostic", overlay=True)["status"], "FAIL")

    def test_overlay_rejects_unpinned_source(self):
        with self.assertRaises(q.Rejected):
            q.make_overlay(b"not pinned", b"not replacement")

    def test_sanitizer_not_masked_as_expected_rejection(self):
        result = q.classify("header-incomplete-empty", {"exit_code": 1, "timed_out": False},
                            enc(REJECT), b"runtime error: synthetic fixture observation")
        self.assertEqual(result["status"], "FAIL")
        self.assertEqual(result["disposition"], "ORACLE_REJECT_SANITIZER_DIAGNOSTIC")
        self.assertTrue(result["sanitizer_diagnostic"])

    def test_policy_budget_not_vendor_protocol_failure(self):
        case = "header-policy-limit"
        fixed, value = 3, 1025
        oracle = {"kind":"header","case":case,"oracle":"canonical","policy":"reject",
                  "fixed":fixed,"remaining":value,"extent":fixed}
        vendor = {"kind":"vendor_header","case":case,"numeric_total":fixed+value,"fixed":fixed,
                  "canonical_match":True}
        self.assertEqual(q.classify(case, OK, enc(oracle, vendor), b"")["disposition"],
                         "POLICY_REJECT_CANONICAL_MATCH")
        self.assertEqual(q.classify(case, OK, enc(oracle, vendor), b"")["status"], "PASS")
        oracle["policy"] = "admit"
        self.assertEqual(q.classify(case, OK, enc(oracle, vendor), b"")["status"], "FAIL")

    def test_failed_control_never_passes(self):
        case = "publish-qos0"
        row = {"kind":"publish","case":case,"topic_extent_ok":True,"payload_extent_ok":True,
               "header_complete":True,"id_ok":True}
        self.assertEqual(q.classify(case, OK, enc(row), b"")["status"], "PASS")
        row["payload_extent_ok"] = False
        self.assertEqual(q.classify(case, OK, enc(row), b"")["status"], "FAIL")
        self.assertEqual(q.classify(case, OK, b"not JSON", b"")["status"], "FAIL")
        self.assertEqual(q.classify(case, {"exit_code":1,"timed_out":False}, enc(row), b"")["status"], "FAIL")

    def test_timeout_and_extra_records_fail(self):
        self.assertEqual(q.classify("header-incomplete-empty", {"exit_code":None,"timed_out":True},
                                    enc(REJECT), b"")["disposition"], "TIMEOUT")
        self.assertEqual(q.classify("header-incomplete-empty", OK, enc(REJECT, NUMERIC, NUMERIC), b"")["disposition"],
                         "ORACLE_OR_OBSERVATION_INVALID")

    def test_unique_fixed_inventory(self):
        self.assertEqual(len(set(q.CASES)), len(q.CASES))
        self.assertEqual(len(q.CASES), 22)
        self.assertEqual([q.compile_width(v) for v in [0, 127, 128, 16383, 16384, 2097151, 2097152, 268435455]],
                         [2, 2, 3, 3, 4, 4, 5, 5])


if __name__ == "__main__":
    unittest.main()

