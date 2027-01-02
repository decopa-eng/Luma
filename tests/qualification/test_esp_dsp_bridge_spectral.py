#!/usr/bin/env python3
"""Synthetic parser/comparison fixtures only; no vendor or compiler evidence."""
import copy
import json
from pathlib import Path
import sys
import unittest

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from qualify_esp_dsp_bridge_spectral import (BRIDGE_KIND, BRIDGE_MODE, CONTROL_FIRST,
                                             EXTRA_FIRST, FIRST, compare_receipts,
                                             parse_bridge_result, Rejected)
import test_esp_dsp_spectral as legacy


def lifecycle():
    return {"generation": 1, "initializations": 1, "retirements": 1, "observations": 52,
            "bridge_attempts": 36, "idle_scratch_checks": 36, "bridge_payload_bytes": 2048,
            "canonical_workspace_bytes": 2048, "bridge_alignment": 16, "bridge_bytes": 2064,
            "stale_token_rejected": True, "typed_workspace_canaries": True,
            "bridge_object_canaries": True, "raw_scalar_canaries": False,
            "embedded_table_canary": False, "owner_bytes": 1072, "qualification_stream_bytes": 2632}


def body():
    return dict(core(), bridge_lifecycle=lifecycle())


def core():
    result = legacy.synthetic()
    del result["canaries"]
    return result


def receipts():
    direct, owned = legacy.SpectralFixtures().receipts()
    first = {name: {"git_blob": "a" * 40, "sha256": "b" * 64} for name in CONTROL_FIRST}
    direct["first_party_inputs"] = copy.deepcopy(first)
    owned["first_party_inputs"] = copy.deepcopy(first)
    bridge = copy.deepcopy(direct)
    bridge.update(schema=1, kind=BRIDGE_KIND, actual_backend_execution=BRIDGE_MODE,
                  bridge_lifecycle=lifecycle(), hardware_performance="NOT_RUN",
                  sdk_config_native_abi="NOT_RUN", network_used=False,
                  harness_result=core())
    bridge["first_party_inputs"].update({name: {"git_blob": "c" * 40, "sha256": "d" * 64}
                                         for name in EXTRA_FIRST})
    return direct, owned, bridge


class BridgeFixtures(unittest.TestCase):
    def test_parse_positive(self):
        observed_core, observed = parse_bridge_result(json.dumps(body()))
        self.assertEqual(observed_core, core())
        self.assertEqual(observed, lifecycle())
        self.assertEqual(len(FIRST), len(set(FIRST)))

    def test_missing_extra_duplicate_and_nonfinite(self):
        result = body()
        del result["bridge_lifecycle"]
        with self.assertRaises(Rejected):
            parse_bridge_result(json.dumps(result))
        result = body()
        result["bridge_lifecycle"]["workspace_canaries"] = True
        with self.assertRaises(Rejected):
            parse_bridge_result(json.dumps(result))
        result = body()
        result["canaries"] = True
        with self.assertRaises(Rejected):
            parse_bridge_result(json.dumps(result))
        raw = json.dumps(body()).replace('"generation": 1', '"generation": 1, "generation": 1')
        with self.assertRaises(Rejected):
            parse_bridge_result(raw)
        result = body()
        result["vectors"][0]["max_error_lsb"] = float("inf")
        with self.assertRaises(Rejected):
            parse_bridge_result(json.dumps(result))

    def test_exact_counters_and_guard_scope(self):
        for key, value in (("generation", True), ("initializations", 0), ("retirements", 2),
                           ("observations", 51), ("bridge_attempts", 35), ("idle_scratch_checks", 37),
                           ("stale_token_rejected", False), ("typed_workspace_canaries", False),
                           ("bridge_object_canaries", False), ("raw_scalar_canaries", True),
                           ("embedded_table_canary", True), ("bridge_bytes", 2048),
                           ("bridge_alignment", 8), ("bridge_payload_bytes", 1024),
                           ("canonical_workspace_bytes", 2049), ("owner_bytes", True),
                           ("qualification_stream_bytes", 1)):
            with self.subTest(key=key), self.assertRaises(Rejected):
                result = body()
                result["bridge_lifecycle"][key] = value
                parse_bridge_result(json.dumps(result))

    def test_three_way_comparison_positive(self):
        result = compare_receipts(*receipts())
        self.assertEqual(result["compared_bins"], 4096)
        self.assertEqual(result["vendor_calls_per_mode"], 24)
        self.assertEqual(len(result["admitted_vector_digests"]), 8)
        self.assertEqual(result["bridge_lifecycle"], lifecycle())
        self.assertTrue(result["full_common_numeric_harness_result_equal_all_three_modes"])

    def test_bridge_scope_and_identity_mutants(self):
        for key, value in (("kind", "different"), ("actual_backend_execution", "HOST_ANSI_ONLY"),
                           ("checkout_unchanged", False), ("leak_detection_enabled", False),
                           ("flash_authorized", True), ("product_composition", "PASS"),
                           ("sdk_config_native_abi", "PASS"), ("network_used", True),
                           ("source_checkout", {"commit": "f" * 40, "tree": "b" * 40}),
                           ("host", {"system": "different"}), ("host_shim_sha256", {})):
            direct, owned, bridge = receipts()
            bridge[key] = value
            with self.subTest(key=key), self.assertRaises(Rejected):
                compare_receipts(direct, owned, bridge)
        direct, owned, bridge = receipts()
        del bridge["first_party_inputs"][EXTRA_FIRST[0]]
        with self.assertRaises(Rejected):
            compare_receipts(direct, owned, bridge)
        direct, owned, bridge = receipts()
        bridge["first_party_inputs"][CONTROL_FIRST[0]]["git_blob"] = "e" * 40
        with self.assertRaises(Rejected):
            compare_receipts(direct, owned, bridge)
        direct, owned, bridge = receipts()
        bridge["first_party_inputs"][EXTRA_FIRST[0]]["sha256"] = "wrong"
        with self.assertRaises(Rejected):
            compare_receipts(direct, owned, bridge)

    def test_legacy_control_and_bridge_numeric_drift(self):
        for which in ("owned", "bridge"):
            direct, owned, bridge = receipts()
            target = owned if which == "owned" else bridge
            target["harness_result"]["vectors"][0]["output_fnv1a64"] = "1" * 16
            with self.subTest(which=which), self.assertRaises(Rejected):
                compare_receipts(direct, owned, bridge)
        direct, owned, bridge = receipts()
        bridge["harness_result"]["vectors"][0]["max_error_lsb"] = 1
        with self.assertRaises(Rejected):
            compare_receipts(direct, owned, bridge)
        direct, owned, bridge = receipts()
        bridge["bridge_lifecycle"]["owner_bytes"] = 1088
        with self.assertRaises(Rejected):
            compare_receipts(direct, owned, bridge)


if __name__ == "__main__":
    unittest.main()
