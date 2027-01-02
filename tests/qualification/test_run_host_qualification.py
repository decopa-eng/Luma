"""Inert fixtures for host batch evidence accounting; no host/native build."""
from contextlib import redirect_stdout, redirect_stderr
import hashlib
import importlib.util
import io
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import zipfile

TOOLS = Path(__file__).resolve().parents[2] / "tools"
spec = importlib.util.spec_from_file_location("host_batch", TOOLS / "run_host_qualification.py")
batch = importlib.util.module_from_spec(spec)
spec.loader.exec_module(batch)


def blob(data):
    return hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest()


def record(path, data=b"fixture", mode="100644", kind="blob"):
    return f"{mode} {kind} {blob(data)}\t{path}".encode() + b"\0"


class HostEvidenceTests(unittest.TestCase):
    def test_tree_snapshot_exact_identity(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d).resolve()
            source = root / "source"
            target = root / "target"
            source.mkdir()
            target.mkdir()
            (source / "a").mkdir()
            data = b"fixture\n"
            (source / "a" / "input.txt").write_bytes(data)
            rows = batch.tree_rows(record("a/input.txt", data))
            batch.copy_verified(source, target, rows)
            self.assertEqual((target / "a" / "input.txt").read_bytes(), data)
            (source / "a" / "input.txt").write_bytes(b"changed")
            with self.assertRaisesRegex(batch.Rejected, "tracked blob mismatch"):
                batch.copy_verified(source, None, rows)

    def test_bad_tree_records_rejected(self):
        cases = [record("../escape"), record("a/../escape"), record("/absolute"),
                 record("a\\b"), record(".git/config"), record("a//b"),
                 record("a", mode="120000"), record("a", mode="160000", kind="commit"),
                 record("again") + record("again"), record("a")[:-1]]
        for raw in cases:
            with self.subTest(raw=raw), self.assertRaises(batch.Rejected):
                batch.tree_rows(raw)

    def test_registry_partition_is_disjoint_complete(self):
        names = ["render_test", "guard_fixture", "effect_mutants", "guard_mutants", "core_test"]
        registry = {"kind": "ctestInfo", "tests": [{"name": n} for n in names]}
        selected = batch.registry_names(registry)
        groups = batch.group_names(selected)
        self.assertEqual(groups, {"normal": ["render_test", "core_test"], "guard": ["guard_fixture"],
                                  "mutation": ["effect_mutants", "guard_mutants"]})
        self.assertCountEqual([n for group in groups.values() for n in group], names)

    def test_registry_invalid_names_and_duplicates(self):
        for rows in ([{"name": "name"}, {"name": "name"}], [{"name": "x|y"}], [], [{"name": 8}]):
            with self.subTest(rows=rows), self.assertRaises(batch.Rejected):
                batch.registry_names({"kind": "ctestInfo", "tests": rows})

    def junit(self, xml, expected):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "results.xml"
            p.write_text(xml, encoding="utf-8")
            return batch.junit_check(p, expected)

    def test_junit_exact_success(self):
        proof = self.junit('<testsuite><testcase name="a" status="run"/><testcase name="b"/></testsuite>',
                           ["b", "a"])
        self.assertEqual(proof, {"expected": 2, "observed": 2, "passed": 2, "not_passed": []})

    def test_junit_fail_and_skip_not_pass(self):
        proof = self.junit('<testsuite><testcase name="a"><failure/></testcase>'
                           '<testcase name="b" status="notrun"/><testcase name="c"><skipped/>'
                           '</testcase><testcase name="d"/></testsuite>', ["a", "b", "c", "d"])
        self.assertEqual(proof["passed"], 1)
        self.assertEqual(proof["not_passed"], ["a", "b", "c"])

    def test_junit_missing_unexpected_duplicate_and_invalid(self):
        for text in ('<testsuite/>', '<testsuite><testcase name="other"/></testsuite>',
                     '<testsuite><testcase name="a"/><testcase name="a"/></testsuite>', 'not XML'):
            with self.subTest(text=text), self.assertRaises(batch.Rejected):
                self.junit(text, ["a"])

    def test_environment_keeps_host_path_drops_target_flags(self):
        with patch.dict(os.environ, {"PATH": "inert", "IDF_PATH": "x", "CC": "target", "CXXFLAGS": "bad",
                                     "ASAN_OPTIONS": "hide", "CPATH": "target"}, clear=True):
            env = batch.environment()
            self.assertEqual(env, {"PATH": "inert", "PYTHONDONTWRITEBYTECODE": "1", "LC_ALL": "C"})

    def test_zip_contains_only_evidence_and_exact_hashes(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            evidence = root / "evidence"
            evidence.mkdir()
            files = {"status.json": json.dumps({"kind": "inert"}).encode(), "run.log": b"fixture"}
            for name, data in files.items():
                (evidence / name).write_bytes(data)
            archive = root / "evidence.zip"
            batch.evidence_zip(evidence, archive)
            with zipfile.ZipFile(archive) as z:
                self.assertEqual(set(z.namelist()), set(files) | {"SHA256SUMS"})
                self.assertIsNone(z.testzip())
                manifest = z.read("SHA256SUMS").decode()
                for name, data in files.items():
                    self.assertIn(f"{hashlib.sha256(data).hexdigest()}  {name}\n", manifest)
                    self.assertEqual(z.read(name), data)

    def test_scope_pass_requires_selected_compiler_and_unchanged_source(self):
        cases = [
            ("all", "PASS", "PASS", True, "PASS"),
            ("all", "PASS", "NOT RUN", True, "PASS"),
            ("all", "PASS", "FAIL", True, "FAIL"),
            ("all", "NOT RUN", "PASS", True, "FAIL"),
            ("gcc", "PASS", "NOT RUN", True, "PASS"),
            ("gcc", "PASS", "PASS", True, "FAIL"),
            ("clang", "NOT RUN", "PASS", True, "PASS"),
            ("clang", "NOT RUN", "NOT RUN", True, "FAIL"),
            ("clang", "PASS", "PASS", True, "FAIL"),
            ("clang", "NOT RUN", "PASS", False, "FAIL"),
        ]
        for scope, gcc, clang, unchanged, expected in cases:
            with self.subTest(scope=scope, gcc=gcc, clang=clang, unchanged=unchanged):
                self.assertEqual(batch.qualification_status({"compiler_selection": scope, "gcc": gcc,
                                 "clang": clang, "source_unchanged": unchanged}), expected)

    def fixture_main(self, options, unavailable=(), fail_suite=None):
        """Run real CLI selection, receipt construction and ZIP, mock all external work."""
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            output = root / "out"
            commit, tree = "1" * 40, "2" * 40
            tools = {name: str(root / name) for name in ("cmake", "ctest", "ninja", "g++", "clang++")
                     if name not in unavailable}
            def fake_run(argv, cwd, env, log, timeout):
                log.write_text("x86_64-linux-gnu\n" if argv[-1] == "-dumpmachine" else "fixture\n")
                return {"status": "PASS"}
            def fake_suite(name, suite, source, work, evidence, compiler, tools, env, jobs, bound, test_timeout):
                return {"status": "FAIL" if (name, suite) == fail_suite else "PASS", "suite": suite,
                        "compiler": compiler}
            with patch.object(batch.sys, "platform", "linux"), \
                    patch.object(batch.platform, "machine", return_value="x86_64"), \
                    patch.object(batch, "checkout", return_value=({"a": ("100644", "3" * 40)}, tree)), \
                    patch.object(batch, "copy_verified"), \
                    patch.object(batch.shutil, "which", side_effect=tools.get), \
                    patch.object(batch, "run", side_effect=fake_run) as run, \
                    patch.object(batch, "host_suite", side_effect=fake_suite) as suite, \
                    redirect_stdout(io.StringIO()):
                rc = batch.main(["--source-commit", commit, "--output", str(output), *options])
            with zipfile.ZipFile(output / "host-evidence.zip") as archive:
                self.assertIsNone(archive.testzip())
                receipt = json.loads(archive.read("host_qualification.json"))
            self.assertEqual(receipt["source_unchanged"], True)
            self.assertEqual([receipt[key] for key in ("native", "physical", "product")], ["NOT RUN"] * 3)
            self.assertFalse(receipt["flash_authorized"])
            return rc, receipt, [call.args[:2] for call in suite.call_args_list], run.call_count

    def test_clang_only_does_not_require_or_execute_gcc(self):
        rc, receipt, actual, calls = self.fixture_main(["--compiler", "clang"], unavailable=("g++",))
        self.assertEqual((rc, receipt["status"], receipt["gcc"], receipt["clang"]), (0, "PASS", "NOT RUN", "PASS"))
        self.assertEqual(receipt["selected_compilers"], ["clang"])
        self.assertEqual(receipt["required_compilers"], ["clang"])
        self.assertEqual(actual, [("clang", "unit"), ("clang", "qualification")])
        self.assertEqual(calls, 2)

    def test_gcc_only_and_legacy_alias_same_scope(self):
        for options in (["--compiler", "gcc"], ["--gcc-only"]):
            with self.subTest(options=options):
                rc, receipt, actual, calls = self.fixture_main(options)
                self.assertEqual((rc, receipt["status"], receipt["gcc"], receipt["clang"]), (0, "PASS", "PASS", "NOT RUN"))
                self.assertEqual(receipt["selected_compilers"], ["gcc"])
                self.assertEqual(receipt["required_compilers"], ["gcc"])
                self.assertEqual(actual, [("gcc", "unit"), ("gcc", "qualification")])
                self.assertEqual(calls, 2)

    def test_default_all_and_optional_clang_absent(self):
        for unavailable in ((), ("clang++",)):
            with self.subTest(unavailable=unavailable):
                rc, receipt, actual, calls = self.fixture_main([], unavailable=unavailable)
                self.assertEqual((rc, receipt["status"], receipt["gcc"]), (0, "PASS", "PASS"))
                self.assertEqual(receipt["compiler_selection"], "all")
                self.assertEqual(receipt["selected_compilers"], ["gcc", "clang"])
                self.assertEqual(receipt["required_compilers"], ["gcc"])
                self.assertEqual(receipt["clang"], "NOT RUN" if unavailable else "PASS")
                self.assertEqual(len(actual), 2 if unavailable else 4)
                self.assertEqual(calls, 2 if unavailable else 4)

    def test_missing_required_compiler_is_not_pass(self):
        for options, unavailable in ((["--compiler", "clang"], ("clang++",)), ([], ("g++",))):
            with self.subTest(options=options, unavailable=unavailable):
                rc, receipt, actual, calls = self.fixture_main(options, unavailable=unavailable)
                self.assertEqual((rc, receipt["status"], receipt["gcc"], receipt["clang"]), (1, "FAIL", "NOT RUN", "NOT RUN"))
                self.assertIn(unavailable[0], receipt["reason"])
                self.assertEqual(actual, [])
                self.assertEqual(calls, 0)

    def test_explicit_selected_compiler_suite_failure_is_not_pass(self):
        rc, receipt, actual, calls = self.fixture_main(["--compiler", "clang"], fail_suite=("clang", "qualification"))
        self.assertEqual((rc, receipt["status"], receipt["gcc"], receipt["clang"]), (1, "FAIL", "NOT RUN", "FAIL"))
        self.assertEqual(len(actual), 2)
        self.assertEqual(calls, 2)

    def test_conflicting_compiler_options_rejected(self):
        with redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as error:
            batch.main(["--source-commit", "1" * 40, "--output", "unused", "--compiler", "clang", "--gcc-only"])
        self.assertEqual(error.exception.code, 2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
