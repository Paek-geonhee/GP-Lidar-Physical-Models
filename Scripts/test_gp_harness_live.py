import importlib.util
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stderr
from pathlib import Path
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("gp_live_sync", ROOT / "Scripts/Sync-GPHarnessLive.py")
sync = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sync)
export_spec = importlib.util.spec_from_file_location("gp_live_test_exporter", ROOT / "Scripts/Export-GPHarnessBundle.py")
exporter = importlib.util.module_from_spec(export_spec)
export_spec.loader.exec_module(exporter)


class HarnessLiveTests(unittest.TestCase):
    def git(self, root, *args, success=True):
        result = subprocess.run(["git", "-C", str(root), *args], capture_output=True,
                                text=True, encoding="utf-8", errors="replace",
                                env={**os.environ, "PYTHONIOENCODING": "utf-8"}, timeout=45)
        if success:
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        return result

    def fixture(self, root):
        for source in exporter.collect_files(ROOT):
            target = root / source.relative_to(ROOT)
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, target)
        (root / ".gitignore").write_text("/Artifacts/HarnessLive/\n/HarnessViewer.html\n", encoding="utf-8")
        self.git(root, "init", "-b", "main")
        self.git(root, "config", "user.name", "Harness Test")
        self.git(root, "config", "user.email", "harness-test@example.invalid")
        self.git(root, "config", "commit.gpgsign", "false")
        self.git(root, "add", "AGENTS.md", "GP.uproject", ".gitignore")
        self.git(root, "commit", "-m", "fixture baseline")
        self.git(root, "config", "core.hooksPath", ".githooks")
        for name in ("pre-commit", "post-commit"):
            (root / ".githooks" / name).chmod(0o755)

    def test_real_hooks_publish_pass_denial_and_bypass_without_false_evidence(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "원본 프로젝트"
            root.mkdir()
            self.fixture(root)
            with (root / "AGENTS.md").open("a", encoding="utf-8") as stream:
                stream.write("\nHarness fixture document change.\n")
            self.git(root, "add", "AGENTS.md")
            committed = self.git(root, "commit", "-m", "verified hook fixture")
            state_path = root / sync.LIVE_DIRECTORY / "state.json"
            self.assertTrue(state_path.is_file(), committed.stdout + committed.stderr)
            state = json.loads(state_path.read_text(encoding="utf-8"))
            self.assertEqual(state["hookState"]["lastEvent"], "post-commit")
            self.assertEqual(state["hookState"]["lastGateCheck"]["verdict"], "passed")
            self.assertTrue(state["hookState"]["lastCommit"]["gateEvidenceMatches"])
            self.assertEqual(state["commit"], self.git(root, "rev-parse", "HEAD").stdout.strip())
            before = state["commit"]
            source = root / "Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLNoisePreprocessor.cpp"
            source.parent.mkdir(parents=True, exist_ok=True)
            source.write_text("// gate-denial fixture only\n", encoding="utf-8")
            self.git(root, "add", str(source.relative_to(root)))
            denied = self.git(root, "commit", "-m", "must be denied", success=False)
            self.assertNotEqual(denied.returncode, 0)
            state = json.loads(state_path.read_text(encoding="utf-8"))
            self.assertEqual(state["hookState"]["lastGateCheck"]["verdict"], "denied")
            self.assertEqual(self.git(root, "rev-parse", "HEAD").stdout.strip(), before)
            self.assertIn("progress.json", state["hookState"]["lastGateCheck"]["reason"])
            # Only this throwaway repository bypasses the gate to verify the viewer never invents a pass.
            self.git(root, "-c", "core.hooksPath=.githooks", "commit", "--no-verify", "-m", "bypass fixture")
            state = json.loads(state_path.read_text(encoding="utf-8"))
            self.assertEqual(state["hookState"]["lastEvent"], "post-commit")
            self.assertFalse(state["hookState"]["lastCommit"]["gateEvidenceMatches"])
            self.assertEqual(state["hookState"]["lastGateCheck"]["verdict"], "denied")

    def test_viewer_failure_preserves_original_gate_exit_code(self):
        for exit_code in (0, 1):
            with self.subTest(exit_code=exit_code), patch.object(sys, "argv", ["sync", "--event", "pre-commit"]), \
                 patch.object(sync, "run_gate", return_value={"exitCode": exit_code}), \
                 patch.object(sync, "publish", side_effect=OSError("viewer locked")), redirect_stderr(io.StringIO()):
                self.assertEqual(sync.main(), exit_code)

    def test_manual_refresh_does_not_invent_gate_result_and_writes_local_js(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.fixture(root)
            first = sync.publish(root, "manual", render_viewer=True)
            self.assertIsNone(first["hookState"]["lastGateCheck"])
            self.assertIsNone(first["hookState"]["lastCommit"])
            self.assertTrue((root / "HarnessViewer.html").is_file())
            script = (root / sync.LIVE_DIRECTORY / "state.js").read_text(encoding="utf-8")
            self.assertTrue(script.startswith("window.GP_HARNESS_UPDATE("))
            self.assertEqual(json.loads(script[len("window.GP_HARNESS_UPDATE("):-3])["revision"], first["revision"])
            progress = root / "Docs/PhysicalModels/noise/progress.json"
            data = json.loads(progress.read_text(encoding="utf-8"))
            data["stages"][0]["title"] = "live title fixture"
            progress.write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
            second = sync.publish(root, "manual")
            self.assertNotEqual(first["revision"], second["revision"])
            self.assertEqual(second["modules"][0]["stages"][0]["title"], "live title fixture")

    def test_failed_atomic_replace_preserves_previous_file(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "state.json"
            path.write_text("previous", encoding="utf-8")
            with patch.object(sync.os, "replace", side_effect=OSError("locked")):
                with self.assertRaises(OSError):
                    sync.atomic_write(path, "new")
            self.assertEqual(path.read_text(encoding="utf-8"), "previous")
            self.assertEqual(list(path.parent.iterdir()), [path])


if __name__ == "__main__":
    unittest.main()
