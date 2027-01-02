#!/usr/bin/env python3
"""Pinned real mock inputs and negative fixture checks; no native execution."""
import argparse
import struct
from pathlib import Path
import tempfile
import unittest
import zlib

from prepare_assets import (HEADER, PINNED, MAX_RAW, bundle_digest, compress,
                            prepare, read_pinned, validate_member)


class Fixtures(unittest.TestCase):
    def test_header_and_roundtrip(self):
        raw = bytes(range(256)) * 16
        member = compress(raw)
        self.assertEqual(member[:10], HEADER)
        self.assertEqual(struct.unpack("<II", member[-8:]), (zlib.crc32(raw), len(raw)))
        validate_member(raw, member)

    def test_header_variants(self):
        raw = b"payload" * 128
        good = compress(raw)
        for offset in (0, 3, 4, 8, 9):
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                bad = bytearray(good)
                bad[offset] ^= 1
                validate_member(raw, bytes(bad))

    def test_bad_crc_and_isize(self):
        raw = b"payload" * 128
        good = compress(raw)
        for offset in (-8, -4):
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                bad = bytearray(good)
                bad[offset] ^= 1
                validate_member(raw, bytes(bad))

    def test_extra_member_and_raw_trailing(self):
        raw = b"payload" * 128
        good = compress(raw)
        for bad in (good + good, good[:-8] + b"\0" + good[-8:]):
            with self.assertRaises(ValueError):
                validate_member(raw, bad)

    def test_deflate_corruption(self):
        raw = b"payload" * 128
        good = compress(raw)
        with self.assertRaises((ValueError, zlib.error)):
            validate_member(raw, good[:10] + b"\xff" + good[11:])

    def test_wrong_content(self):
        raw = b"payload" * 128
        with self.assertRaises(ValueError):
            validate_member(raw, compress(b"PAYLOAD" * 128))

    def test_bounds(self):
        for raw in (b"", b"x" * (MAX_RAW + 1)):
            with self.assertRaises(ValueError):
                compress(raw)

    def test_wrong_bundle_order_or_missing(self):
        members = {name: b"not a member" for name in PINNED}
        with self.assertRaises(ValueError):
            bundle_digest(dict(reversed(list(members.items()))))
        members.pop(next(iter(PINNED)))
        with self.assertRaises(ValueError):
            bundle_digest(members)

    def test_missing_asset(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(ValueError):
                read_pinned(Path(tmp))

    def test_changed_pinned_asset(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            (p / next(iter(PINNED))).write_bytes(b"intentionally different")
            with self.assertRaises(ValueError):
                read_pinned(p)

    def test_symlink_asset(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            target = p / "data"
            target.write_bytes(b"x")
            try:
                (p / next(iter(PINNED))).symlink_to(target)
            except OSError:
                self.skipTest("symlink creation unavailable")
            with self.assertRaises(ValueError):
                read_pinned(p)

    def test_exact_real_blob_bundle_and_duplicate_output(self):
        assets = self.assets
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "generated"
            receipt = prepare(assets, out)
            self.assertEqual(receipt["raw_total_bytes"], 23387)
            self.assertEqual(receipt["asset_order"], list(PINNED))
            self.assertEqual(receipt["independent_emissions"], 2)
            self.assertTrue(receipt["all_seven_output_files_byte_equal"])
            self.assertLessEqual(receipt["gzip_total_bytes"], 48 * 1024)
            with self.assertRaises(ValueError):
                prepare(assets, out)
            raw = read_pinned(assets)
            for name in PINNED:
                validate_member(raw[name], (out / "first" / (name + ".gz")).read_bytes())


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--assets", required=True, type=Path)
    args = ap.parse_args()
    Fixtures.assets = args.assets
    unittest.main(argv=[__file__], verbosity=2)
