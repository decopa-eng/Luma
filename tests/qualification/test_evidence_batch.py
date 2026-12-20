"""Inert fixture checks: no SDK, firmware, installation or board access."""
import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest
import zipfile

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import run_evidence_batch as batch


class EvidenceBatchTest(unittest.TestCase):
    def test_independent_failure_and_explicit_artifacts(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder).resolve()
            scratch = root / "scratch"
            scratch.mkdir()
            called = []

            def runner(name, command, path, env, limit):
                called.append(name)
                (path / (name + ".stdout.log")).write_text(name + "\n", encoding="utf-8")
                (path / (name + ".stderr.log")).write_bytes(b"diagnostic\n")
                if name == "host":
                    (path / "host").mkdir()
                    with zipfile.ZipFile(path / batch.HOST_ARCHIVE, "x") as archive:
                        archive.writestr("host_fixture.json", "{}")
                    (path / "host" / "test-executable").write_bytes(b"not evidence")
                return {"name": name, "status": "PASS" if name == "host" else "FAIL",
                        "returncode": 0 if name == "host" else 7}

            steps = batch.execute_steps(root, root / "sdk", "a" * 40, scratch, 3, {}, runner)
            self.assertEqual(called, ["toolchain", "native", "host"])
            self.assertEqual(steps["native_guard"]["status"], "NOT RUN")
            self.assertEqual(steps["host"]["status"], "PASS")
            self.assertEqual(steps["native"]["returncode"], 7)
            output = root / "evidence.zip"
            batch.write_evidence(scratch, output, {"status": "FAIL", "steps": steps})
            with zipfile.ZipFile(output) as archive:
                files = set(archive.namelist())
                self.assertIn(batch.HOST_ARCHIVE, files)
                self.assertNotIn(batch.NATIVE_RECEIPT, files)
                self.assertNotIn("host/test-executable", files)
                self.assertEqual(archive.read("native.stderr.log"), b"diagnostic\n")
                summary = json.loads(archive.read("summary.json"))
                self.assertEqual(summary["steps"]["native_guard"]["status"], "NOT RUN")
                hashes = json.loads(archive.read("sha256-manifest.json"))["files"]
                self.assertEqual(set(hashes), files - {"sha256-manifest.json"})
                for name, metadata in hashes.items():
                    raw = archive.read(name)
                    self.assertEqual(metadata["sha256"], hashlib.sha256(raw).hexdigest())
                    self.assertEqual(metadata["bytes"], len(raw))
            with self.assertRaises(batch.Rejected):
                batch.write_evidence(scratch, output, {})

    def test_no_guard_without_native_receipt(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder).resolve()
            def runner(name, *_):
                return {"name": name, "status": "PASS", "returncode": 0}
            steps = batch.execute_steps(root, root / "sdk", "b" * 40, root, 1, {}, runner)
            self.assertEqual(steps["native"]["status"], "FAIL")
            self.assertEqual(steps["native_guard"]["status"], "NOT RUN")
            self.assertEqual(steps["host"]["status"], "FAIL")

    @unittest.skipUnless(sys.platform == "linux", "Linux subprocess group test")
    def test_actual_stdout_and_stderr_exit_status(self):
        with tempfile.TemporaryDirectory() as folder:
            scratch = Path(folder).resolve()
            step = batch.run_step("fixture", [sys.executable, "-c",
                                  "import sys; print('out'); print('err', file=sys.stderr); sys.exit(7)"],
                                  scratch, {}, 10)
            self.assertEqual(step["status"], "FAIL")
            self.assertEqual(step["returncode"], 7)
            self.assertEqual((scratch / step["stdout"]).read_text(), "out\n")
            self.assertEqual((scratch / step["stderr"]).read_text(), "err\n")


if __name__ == "__main__":
    unittest.main()
