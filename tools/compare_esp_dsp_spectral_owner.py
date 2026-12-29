#!/usr/bin/env python3
"""Compare direct and owner-gated actual isolated ANSI spectral receipts.

Equality is a receipt comparison, not source authenticity by itself. Run both
pinned qualification tools on the same clean checkout/runner before comparing.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

sys.dont_write_bytecode = True
from qualify_esp_dsp_spectral import KIND, OWNER_KIND, parse_result
from audit_qualification import Rejected, require

IDENTITIES = ("source_checkout", "dsp_checkout", "host", "first_party_inputs",
              "vendor_headers", "host_shim_sha256")
MAX_RECEIPT = 2 * 1024 * 1024


def compare_receipts(direct, owned):
    require(isinstance(direct, dict) and isinstance(owned, dict), "receipt objects required")
    for value, kind, mode in ((direct, KIND, "HOST_ANSI_ONLY"),
                              (owned, OWNER_KIND, "HOST_ANSI_THROUGH_PORTABLE_TABLE_OWNER")):
        require(value.get("status") == "PASS" and value.get("kind") == kind and
                value.get("actual_backend_execution") == mode and value.get("checkout_unchanged") is True and
                value.get("sanitizers") == ["address", "undefined"] and value.get("leak_detection_enabled") is True and
                value.get("physical") == value.get("ae32_execution") == value.get("product_composition") == "NOT_RUN" and
                value.get("flash_authorized") is False, "invalid direct/owned scope")
        for key in IDENTITIES:
            require(isinstance(value.get(key), dict) and bool(value[key]), "missing comparison identity: " + key)
        for key in ("source_checkout", "dsp_checkout"):
            for field in ("commit", "tree"):
                require(isinstance(value[key].get(field), str) and re.fullmatch(r"[0-9a-f]{40}", value[key][field]),
                        "invalid commit/tree identity")
    require(all(direct[k] == owned[k] for k in IDENTITIES), "direct/owned identity differs")
    before = parse_result(json.dumps(direct.get("harness_result")), False)
    after = parse_result(json.dumps(owned.get("harness_result")), True)
    lifecycle = after.pop("owner_lifecycle")
    # Full parsed numeric/vector equality, not merely the tolerance threshold.
    require(before == after, "direct/owned spectral result differs")
    admitted = [row for row in before["vectors"] if row["admitted"]]
    return {"schema": 1, "kind": "esp-dsp-host-direct-owned-spectral-comparison", "status": "PASS",
            "source_checkout": direct["source_checkout"], "dsp_checkout": direct["dsp_checkout"],
            "host": direct["host"], "full_harness_result_equal_except_owner_metadata": True,
            "admitted": before["admitted"], "rejected": before["rejected"],
            "compared_bins": before["compared_bins"], "vendor_calls_per_mode": before["vendor_calls"],
            "admitted_vector_digests": {r["name"]: r["output_fnv1a64"] for r in admitted},
            "max_error_lsb": max(r["max_error_lsb"] for r in admitted),
            "owner_lifecycle": lifecycle, "physical": "NOT_RUN", "ae32_execution": "NOT_RUN",
            "product_composition": "NOT_RUN", "flash_authorized": False}


def load_receipt(path):
    require(path.is_file() and not path.is_symlink() and 0 < path.stat().st_size <= MAX_RECEIPT,
            "bounded regular receipt required")
    raw = path.read_bytes()
    def unique(pairs):
        data = {}
        for key, value in pairs:
            require(key not in data, "duplicate comparison receipt key")
            data[key] = value
        return data
    return json.loads(raw, object_pairs_hook=unique), hashlib.sha256(raw).hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--direct", required=True, type=Path)
    p.add_argument("--owned", required=True, type=Path)
    p.add_argument("--output", required=True, type=Path)
    args = p.parse_args()
    try:
        require(args.output.is_absolute() and not args.output.is_symlink(), "fresh absolute output required")
        direct, d_hash = load_receipt(args.direct)
        owned, o_hash = load_receipt(args.owned)
        result = compare_receipts(direct, owned)
        result["receipt_sha256"] = {"direct": d_hash, "owned": o_hash}
        with args.output.open("x", encoding="utf-8", newline="\n") as stream:
            json.dump(result, stream, indent=2, sort_keys=True, allow_nan=False)
            stream.write("\n")
    except (Rejected, ValueError, OSError) as exc:
        print("ESP-DSP owner spectral comparison rejected:", exc, file=sys.stderr)
        return 1
    print("ESP-DSP direct vs gate-owned actual host ANSI parity PASS (same entire numerical receipt)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
