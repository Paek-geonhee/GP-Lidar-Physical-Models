#!/usr/bin/env python3
from __future__ import annotations

from unittest.mock import patch
import io
import contextlib
import importlib.util
import json
import re
import subprocess
import tempfile
import sys
import unittest
from html.parser import HTMLParser
from pathlib import Path

SCRIPT = Path(__file__).resolve().with_name("progress_visualizer.py")
SPEC = importlib.util.spec_from_file_location("progress_visualizer", SCRIPT)
assert SPEC and SPEC.loader
viewer = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = viewer
SPEC.loader.exec_module(viewer)


def sample() -> dict:
    return {
        "schemaVersion": 1,
        "policyId": "GP-PARALLEL-1",
        "module": "noise",
        "worktree": "C:/Users/user/Desktop/GP-noise",
        "branch": "feature/noise-preprocessing",
        "updatedAt": "test",
        "stages": [
            {"id": "A", "title": "alpha", "dependsOn": [], "status": "[계획]", "evidence": [], "tests": []},
            {"id": "B", "title": "beta", "dependsOn": ["A"], "status": "[보류]", "evidence": [], "tests": []},
        ],
    }


class ProgressViewerTests(unittest.TestCase):
    def test_real_json_serializer_round_trip_and_schema(self) -> None:
        data, error = viewer.read_progress()
        self.assertIsNone(error)
        self.assertIsNotNone(data)
        encoded = json.dumps(data, ensure_ascii=False)
        self.assertEqual(json.loads(encoded), data)
        checkout = viewer.checkout_context()
        self.assertIn(checkout["role"], {"noise", "main"})
        self.assertEqual(checkout["gitBranch"], checkout["policyBranch"])
        if checkout["role"] == "noise":
            self.assertEqual(checkout["module"], "noise")
            self.assertEqual(checkout["gitBranch"], "feature/noise-preprocessing")
        else:
            self.assertIsNone(checkout["module"])
            self.assertEqual(checkout["gitBranch"], "main")
        errors, _ = viewer.validate(data, checkout)
    def test_invalid_design_status_is_rejected(self) -> None:
        data = sample()
        data["stages"][0]["status"] = "complete"
        errors, _ = viewer.validate(data)
        self.assertTrue(any("알 수 없는 설계 상태" in item for item in errors))

    def test_dependency_cycle_is_rejected(self) -> None:
        data = sample()
        data["stages"][0]["dependsOn"] = ["B"]
        errors, _ = viewer.validate(data)
        self.assertTrue(any("순환" in item for item in errors))

    def test_missing_evidence_is_unknown_not_completion(self) -> None:
        data = sample()
        errors, warnings = viewer.validate(data)
        self.assertEqual(errors, [])
        self.assertTrue(any("근거가 없어" in item for item in warnings))
        self.assertEqual(data["stages"][0]["status"], "[계획]")

    def test_documentation_cannot_promote_measurement(self) -> None:
        data = sample()
        stage = data["stages"][0]
        stage["status"] = "[측정]"
        stage["evidence"] = [{
            "path": "Docs/PhysicalModels/noise/04_noise_integrated-implementation-plan.md",
            "scope": "documentation",
            "claim": "문서만 존재",
            "runId": None,
            "rawPath": None,
        }]
        stage["tests"] = [{"id": "T-1", "state": "passed", "implemented": True}]
        errors, _ = viewer.validate(data)
        self.assertTrue(any("실행 증거" in item for item in errors))

    def test_missing_and_damaged_files_are_unknown(self) -> None:
        missing, error = viewer.read_progress(viewer.MODULE_ROOT / "absent-progress-test.json")
        self.assertIsNone(missing)
        self.assertIn("없습니다", error)
        with tempfile.TemporaryDirectory() as folder:
            damaged = Path(folder) / "damaged.json"
            damaged.write_text("{ broken", encoding="utf-8")
            data, error = viewer.read_progress(damaged)
            self.assertIsNone(data)
            self.assertIn("미확인", error)

    def test_policy_identity_is_checked(self) -> None:
        data = sample()
        errors, _ = viewer.validate(data)
        self.assertEqual(errors, [])
        data["branch"] = "main"
        errors, _ = viewer.validate(data)
        self.assertTrue(any("branch" in item for item in errors))
    def test_main_checkout_views_noise_provenance_without_branch_confusion(self) -> None:
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            policy_dir = root / ".codex"
            policy_dir.mkdir()
            policy = {"schemaVersion": 1, "policyId": "GP-PARALLEL-1", "role": "main", "branch": "main", "module": None, "ownedPaths": ["Docs/PROJECT_STATUS.md"]}
            (policy_dir / "parallel-worktree.json").write_text(json.dumps(policy), encoding="utf-8")
            checkout = viewer.checkout_context(root, git_branch_override="main")
            errors, _ = viewer.validate(sample(), checkout)
            self.assertEqual(errors, [])
            self.assertEqual(sample()["branch"], "feature/noise-preprocessing")
            page = viewer.render_html(sample(), checkout=checkout)
            self.assertIn("기록 당시 source branch: feature/noise-preprocessing", page)
            self.assertIn("현재 실행 checkout:", page)
            self.assertIn("Git branch: main", page)
            with tempfile.TemporaryDirectory() as output_folder:
                output = Path(output_folder) / "main-view.html"
                with patch.object(viewer, "checkout_context", return_value=checkout), patch.object(viewer, "read_progress", return_value=(sample(), None)), patch.object(viewer, "output_path", return_value=output):
                    with contextlib.redirect_stdout(io.StringIO()):
                        result = viewer.main(["--check", "--output", str(output)])
                self.assertEqual(result, 0)
                generated = output.read_text(encoding="utf-8")
                self.assertIn("기록 당시 source branch: feature/noise-preprocessing", generated)
                self.assertIn("Git branch: main", generated)

    def test_other_module_checkout_is_rejected(self) -> None:
        checkout = {
            "root": "C:/mock/GP-intensity", "policyId": "GP-PARALLEL-1",
            "role": "intensity", "module": "intensity",
            "policyBranch": "feature/intensity-preprocessing",
            "gitBranch": "feature/intensity-preprocessing", "ownedPaths": [], "errors": [],
        }
        errors, _ = viewer.validate(sample(), checkout)
        self.assertTrue(any("허용되지 않습니다" in item for item in errors))


    def test_malformed_schema_is_rejected(self) -> None:
        errors, _ = viewer.validate({"schemaVersion": 1})
        self.assertTrue(any("필수 최상위 필드 누락" in item for item in errors))

    def test_render_escapes_content_and_contains_svg_and_test_state(self) -> None:
        data = sample()
        data["stages"][0]["title"] = "<script>alert(1)</script>"
        data["stages"][0]["tests"] = [{"id": "T-1", "title": "planned", "state": "not_run"}]
        page = viewer.render_html(data)
        self.assertIn("<svg", page)
        self.assertIn("&lt;script&gt;", page)
        self.assertNotIn("<script>alert", page)
        self.assertIn("not_run", page)

    def test_plan_links_stage_ids_and_mermaid_fences(self) -> None:
        plan_path = viewer.MODULE_ROOT / "04_noise_integrated-implementation-plan.md"
        text = plan_path.read_text(encoding="utf-8-sig")
        links = re.findall(r"\[[^\]]+\]\(([^)]+)\)", text)
        self.assertGreaterEqual(len(links), 10)
        for target in links:
            self.assertTrue((plan_path.parent / target).resolve().exists(), target)
        expected = {f"N-{index:02d}" for index in range(7)}
        declared = set(re.findall(r"^### (N-\d{2}) —", text, flags=re.MULTILINE))
        self.assertEqual(declared, expected)
        data, error = viewer.read_progress()
        self.assertIsNone(error)
        self.assertEqual({stage["id"] for stage in data["stages"]}, declared)
        mermaid = re.findall(r"^~~~mermaid\s*$", text, flags=re.MULTILINE)
        self.assertEqual(len(mermaid), 3)
        fences = re.findall(r"^~~~(?:[A-Za-z0-9_-]+)?\s*$", text, flags=re.MULTILINE)
        self.assertEqual(len(fences), 6)

    def test_html_parser_accepts_standalone_render(self) -> None:
        class Parser(HTMLParser):
            def __init__(self) -> None:
                super().__init__()
                self.tags: list[str] = []

            def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
                self.tags.append(tag)

        parser = Parser()
        parser.feed(viewer.render_html(sample()))
        parser.close()
        self.assertIn("html", parser.tags)
        self.assertIn("svg", parser.tags)
    def test_output_path_is_confined_to_noise_module(self) -> None:
        allowed = viewer.output_path("tools/test-output.html")
        self.assertTrue(viewer.inside(allowed, viewer.MODULE_ROOT))
        with self.assertRaises(viewer.ProgressError):
            viewer.output_path("../outside.html")

    def test_cli_finds_default_data_from_file_when_cwd_differs(self) -> None:
        completed = subprocess.run(
            [sys.executable, "-B", str(SCRIPT), "--check"],
            cwd=viewer.WORKTREE_ROOT,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=10,
            check=False,
        )
        self.assertEqual(completed.returncode, 0, completed.stdout + completed.stderr)
        self.assertIn("CHECK_OK:", completed.stdout)


if __name__ == "__main__":
    unittest.main(verbosity=2)
