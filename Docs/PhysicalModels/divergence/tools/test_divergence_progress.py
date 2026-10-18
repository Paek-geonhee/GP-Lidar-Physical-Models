"""Meaningful offline tests for the Divergence progress artifact."""
from __future__ import annotations

import copy
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import divergence_progress as progress

class DivergenceProgressTests(unittest.TestCase):
    def test_json_serializer_parse_round_trip(self):
        data = progress.default_data()
        encoded = json.dumps(data, ensure_ascii=False)
        self.assertEqual(json.loads(encoded), data)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "progress.json"
            progress.write_json(path, data)
            self.assertEqual(json.loads(path.read_text(encoding="utf-8")), data)

    def test_schema_accepts_compatibility_shape_and_rich_stage_contract(self):
        errors = progress.validate(progress.default_data())
        self.assertEqual(errors, [])
        stage = progress.default_data()["stages"][0]
        self.assertTrue({"id", "title", "dependsOn", "status", "evidence", "tests"} <= set(stage))

    def test_dependency_cycle_is_rejected(self):
        data = progress.default_data()
        data["stages"][0]["dependsOn"] = ["DVG-S6"]
        errors = progress.validate(data)
        self.assertTrue(any("cycle" in error for error in errors), errors)

    def test_missing_evidence_is_rejected(self):
        data = progress.default_data()
        data["stages"][1]["evidence"] = []
        errors = progress.validate(data)
        self.assertTrue(any("missing evidence" in error for error in errors), errors)

    def test_semantic_html_contains_states_blockers_evidence_and_commands(self):
        html_text = progress.render_html(progress.default_data())
        for expected in ("Divergence 작업 진척", "DVG-S0", "not_run", "blocked",
                         "CaptureKey", "tolerance", "RGL.Divergence"):
            self.assertIn(expected, html_text)
        self.assertIn("물리 모델 검증 not_run", html_text)
        self.assertIn("Strongest field ownership", html_text)
        self.assertIn("<table>", html_text)

def run_self_tests():
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(DivergenceProgressTests)
    result = unittest.TextTestRunner(stream=sys.stdout, verbosity=2).run(suite)
    if not result.wasSuccessful():
        raise SystemExit(1)

if __name__ == "__main__":
    unittest.main(verbosity=2)
