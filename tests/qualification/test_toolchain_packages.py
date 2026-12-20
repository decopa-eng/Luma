"""Inert package-audit fixtures. No vendor binary is executed or installed."""
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import stat
import tarfile
import tempfile
import unittest
from unittest import mock
import warnings
import zipfile


ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("audit_toolchain_packages", ROOT / "tools/audit_toolchain_packages.py")
audit = importlib.util.module_from_spec(spec)
spec.loader.exec_module(audit)


def tar_bytes(entries):
    stream = io.BytesIO()
    with tarfile.open(fileobj=stream, mode="w") as archive:
        for name, value in entries:
            member = tarfile.TarInfo(name)
            if isinstance(value, bytes):
                member.size = len(value)
                archive.addfile(member, io.BytesIO(value))
            else:
                member.type, member.linkname = value
                archive.addfile(member)
    return stream.getvalue()


def zip_bytes(entries):
    stream = io.BytesIO()
    with zipfile.ZipFile(stream, mode="w") as archive:
        for name, value in entries:
            with warnings.catch_warnings():
                warnings.simplefilter("ignore", UserWarning)  # intentional duplicate fixture
                archive.writestr(name, value)
    return stream.getvalue()


def fixture(root):
    tools = []
    active = {}
    for name in sorted(audit.REQUIRED | audit.OPTIONAL):
        version = "v1"
        strip = int(name == "cmake")
        wanted = audit.SELECTED_FILES.get(name, ())
        prefix = "container/" if strip else ""
        entries = [(prefix + path, (name + path).encode("ascii")) for path in wanted]
        if not entries:
            entries = [(prefix + "metadata", name.encode("ascii"))]
        filename = name + (".zip" if name == "ninja" else ".tar")
        content = (zip_bytes if name == "ninja" else tar_bytes)(entries)
        cache = root / "dist" / filename
        cache.parent.mkdir(parents=True, exist_ok=True)
        cache.write_bytes(content)
        installed = root / "tools" / name / version
        installed.mkdir(parents=True)
        for path, (_, data) in zip(wanted, entries):
            local = installed / path
            local.parent.mkdir(parents=True, exist_ok=True)
            local.write_bytes(data)
            active[Path(path).name] = str(local)
        release = {"status": "recommended", "name": version}
        platform = "any" if name == "esp-rom-elfs" else audit.PLATFORM
        release[platform] = {"sha256": hashlib.sha256(content).hexdigest(), "size": len(content),
                             "url": "https://example.invalid/" + ("ninja.zip" if name == "ninja" else filename)}
        if name == "ninja":
            release[platform]["rename_dist"] = filename
        tools.append({"name": name, "install": "always" if name in audit.REQUIRED else "on_request",
                      "supported_targets": ["esp32"], "versions": [release], "strip_container_dirs": strip})
    tools.append({"name": "unrelated", "install": "always", "supported_targets": ["esp32c3"], "versions": []})
    return {"version": 3, "tools": tools}, active


class PackageAuditTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name).resolve()
        self.manifest, self.active = fixture(self.root)
        self.raw = json.dumps(self.manifest).encode("utf-8")
        self.specs = audit.package_specs(self.manifest)

    def run_fixture(self, raw=None, active=None):
        raw = self.raw if raw is None else raw
        active = self.active if active is None else active
        # Explicitly substitute the expected pin for a synthetic manifest only.
        with mock.patch.object(audit, "MANIFEST_BLOB", audit.blob_id(raw)), \
                mock.patch.object(audit.shutil, "which", side_effect=lambda name: active.get(name)):
            return audit.audit(raw, self.root)

    def test_manifest_pin_and_specs(self):
        with self.assertRaisesRegex(audit.Rejected, "exact Git blob mismatch"):
            audit.validate_manifest(self.raw)
        self.assertEqual(set(self.specs), audit.REQUIRED | audit.OPTIONAL)
        self.assertEqual(self.specs["ninja"]["file"], "ninja.zip")
        self.assertEqual(self.specs["cmake"]["strip"], 1)
        self.assertTrue(self.specs["esp-rom-elfs"]["required"])

    def test_manifest_set_and_ambiguous_version_rejected(self):
        bad = json.loads(self.raw)
        bad["tools"] = [x for x in bad["tools"] if x["name"] != "xtensa-esp-elf"]
        with self.assertRaisesRegex(audit.Rejected, "package set"):
            audit.package_specs(bad)
        bad = json.loads(self.raw)
        bad["tools"][0]["versions"] *= 2
        with self.assertRaisesRegex(audit.Rejected, "ambiguous recommended"):
            audit.package_specs(bad)

    def test_all_partial_criteria_and_non_attestation(self):
        result = self.run_fixture()
        self.assertEqual(result["partial_candidate_result"], "PASS")
        self.assertEqual(result["required_archive_bytes"], "PASS")
        self.assertEqual(result["selected_compiler_driver_bytes_and_path"], "PASS")
        self.assertEqual(len(result["packages"]), 8)
        self.assertEqual(set(x["status"] for x in result["path_selected"].values()), {"ARCHIVE_MATCH"})
        self.assertEqual(result["toolchain_package_lock"], "NOT RUN")
        self.assertEqual(result["component_sbom_abi_release"], "NOT RUN")
        self.assertEqual(result["installed_complete_tree_authenticity"], "NOT ATTESTED")
        self.assertEqual(result["hardware_or_tool_execution"], "NOT RUN")

    def test_optional_missing_does_not_become_lock(self):
        (self.root / "dist" / self.specs["cmake"]["file"]).unlink()
        active = dict(self.active)
        active.pop("ninja")
        result = self.run_fixture(active=active)
        self.assertEqual(result["partial_candidate_result"], "PASS")
        self.assertEqual(result["path_selected"]["cmake"]["status"], "NOT BOUND")
        self.assertEqual(result["path_selected"]["ninja"]["status"], "MISSING")
        self.assertEqual(result["toolchain_package_lock"], "NOT RUN")

    def test_required_missing_archive(self):
        (self.root / "dist" / self.specs["esp-rom-elfs"]["file"]).unlink()
        result = self.run_fixture()
        self.assertEqual(result["partial_candidate_result"], "INCOMPLETE_OR_FAIL")
        self.assertEqual(result["packages"]["esp-rom-elfs"]["archive"]["status"], "MISSING")

    def test_wrong_size_and_equal_size_hash_mismatch_preclude_parse(self):
        spec = self.specs["xtensa-esp-elf"]
        cache = self.root / "dist" / spec["file"]
        original = cache.read_bytes()
        for data in (original + b"x", bytes([original[0] ^ 1]) + original[1:]):
            with self.subTest(size=len(data)):
                cache.write_bytes(data)
                record = audit.inspect_package(self.root, spec, audit.SELECTED_FILES["xtensa-esp-elf"])
                self.assertEqual(record["archive"]["status"], "MISMATCH")
                self.assertEqual(record["selected_archive_read"], "NOT RUN")
                self.assertEqual(set(x["status"] for x in record["selected_files"].values()), {"NOT COMPARED"})

    def test_missing_install_and_installed_bytes_mismatch(self):
        name = "xtensa-esp-elf"
        gcc = Path(self.active["xtensa-esp32-elf-gcc"])
        gcc.write_bytes(b"different")
        result = self.run_fixture()
        self.assertEqual(result["packages"][name]["selected_files"][audit.SELECTED_FILES[name][0]]["status"], "MISMATCH")
        self.assertEqual(result["partial_candidate_result"], "INCOMPLETE_OR_FAIL")
        spec = self.specs["esp-rom-elfs"]
        (self.root / "tools" / spec["name"] / spec["version"]).rmdir()
        self.assertEqual(audit.inspect_package(self.root, spec)["installed_version_directory"], "MISSING")

    def test_same_bytes_other_path_is_not_bound(self):
        name = "xtensa-esp32-elf-g++"
        outsider = self.root / "different" / name
        outsider.parent.mkdir()
        outsider.write_bytes(Path(self.active[name]).read_bytes())
        active = dict(self.active)
        active[name] = str(outsider)
        result = self.run_fixture(active=active)
        self.assertEqual(result["path_selected"][name]["status"], "NOT BOUND")
        self.assertEqual(result["partial_candidate_result"], "INCOMPLETE_OR_FAIL")

    def test_tar_selected_symlink_and_hardlink_with_container(self):
        stream = io.BytesIO(tar_bytes([
            ("root/bin/real", b"inert"),
            ("root/bin/sym", (tarfile.SYMTYPE, "real")),
            ("root/bin/hard", (tarfile.LNKTYPE, "root/bin/sym")),
        ]))
        found = audit.tar_selected(stream, ("bin/sym", "bin/hard"), 1)
        self.assertEqual(set(x["archive_member"] for x in found.values()), {"root/bin/real"})
        self.assertEqual(set(x["sha256"] for x in found.values()), {audit.digest_bytes(b"inert")})

    def test_tar_rejects_traversal_duplicate_cycle_and_escape(self):
        fixtures = (
            ([("../escape", b"x")], "bin/x", 0, "traversal"),
            ([("bin/x", b"x"), ("bin/x", b"y")], "bin/x", 0, "duplicate"),
            ([("bin/x", (tarfile.SYMTYPE, "y")), ("bin/y", (tarfile.SYMTYPE, "x"))], "bin/x", 0, "cycle"),
            ([("root/bin/x", (tarfile.SYMTYPE, "../../escape"))], "bin/x", 1, "escaped container"),
            ([("root/bin/x", (tarfile.SYMTYPE, "/escape"))], "bin/x", 1, "unsafe archive link"),
            ([("a/bin/x", b"x"), ("b/bin/x", b"x")], "bin/x", 1, "ambiguous archive container"),
        )
        for entries, selected, strip, reason in fixtures:
            with self.subTest(reason=reason), self.assertRaisesRegex(audit.Rejected, reason):
                audit.tar_selected(io.BytesIO(tar_bytes(entries)), (selected,), strip)

    def test_zip_rejects_duplicates_traversal_and_symlinks(self):
        for entries, reason in (([("../escape", b"x")], "traversal"),
                                ([("ninja", b"x"), ("ninja", b"y")], "duplicate")):
            with self.subTest(reason=reason), self.assertRaisesRegex(audit.Rejected, reason):
                audit.zip_selected(io.BytesIO(zip_bytes(entries)), ("ninja",), 0)
        info = zipfile.ZipInfo("ninja")
        info.create_system = 3
        info.external_attr = (stat.S_IFLNK | 0o777) << 16
        with self.assertRaisesRegex(audit.Rejected, "not a regular file"):
            audit.zip_selected(io.BytesIO(zip_bytes([(info, b"elsewhere")])), ("ninja",), 0)

    def test_archive_scan_and_selected_bounds(self):
        raw = tar_bytes([("x", b"1234"), ("y", b"5")])
        for patch, reason in (({"MAX_MEMBERS": 1}, "member limit"),
                              ({"MAX_ARCHIVE_EXPANDED_BYTES": 4}, "expanded size limit"),
                              ({"MAX_SELECTED_BYTES": 3}, "file too large")):
            with self.subTest(reason=reason), mock.patch.multiple(audit, **patch), self.assertRaisesRegex(audit.Rejected, reason):
                audit.tar_selected(io.BytesIO(raw), ("x",), 0)
        with mock.patch.object(audit, "MAX_ARCHIVE_EXPANDED_BYTES", 1), self.assertRaisesRegex(audit.Rejected, "expanded size limit"):
            audit.zip_selected(io.BytesIO(zip_bytes([("x", b"12")])), ("x",), 0)
        with self.assertRaisesRegex(audit.Rejected, "shorter"):
            audit.digest_stream(io.BytesIO(b"x"), 2)
        with self.assertRaisesRegex(audit.Rejected, "longer"):
            audit.digest_stream(io.BytesIO(b"xx"), 1)

    def test_archive_match_selected_member_absent(self):
        spec = self.specs["xtensa-esp-elf"]
        record = audit.inspect_package(self.root, spec, ("not-present",))
        self.assertEqual(record["archive"]["status"], "MATCH")
        self.assertEqual(record["selected_archive_read"], "REJECTED")
        self.assertEqual(record["selected_files"]["not-present"]["status"], "MISSING")

    def test_local_symlinks_reject_escape_and_cache_alias(self):
        path = self.root / "alias"
        target = self.root / "target"
        target.write_bytes(b"inert")
        try:
            path.symlink_to(target)
        except OSError:
            self.skipTest("local symlink creation unavailable")
        with self.assertRaisesRegex(audit.Rejected, "unexpected local symlink"):
            audit.local_path(self.root, "alias")
        self.assertEqual(audit.local_path(self.root, "alias", allow_leaf_symlink=True), target)
        nested = self.root / "nested"
        nested.mkdir()
        (nested / "escaped").symlink_to(target)
        with self.assertRaisesRegex(audit.Rejected, "escaped selected root"):
            audit.local_path(nested, "escaped", allow_leaf_symlink=True)


if __name__ == "__main__":
    unittest.main(verbosity=2)
