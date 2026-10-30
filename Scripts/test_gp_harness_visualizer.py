import importlib.util
import sys
import unittest
from pathlib import Path


SCRIPT_PATH = Path(__file__).resolve().parent / "GPHarnessVisualizer.py"
spec = importlib.util.spec_from_file_location("gp_harness_visualizer", SCRIPT_PATH)
visualizer = importlib.util.module_from_spec(spec)
assert spec.loader is not None
sys.modules[spec.name] = visualizer
spec.loader.exec_module(visualizer)


class HarnessVisualizerModelTests(unittest.TestCase):
    def setUp(self):
        self.root = SCRIPT_PATH.parents[1]

    def test_worktree_porcelain_parser_preserves_branch_and_head(self):
        text = """worktree C:/repo
HEAD abc123
branch refs/heads/main

worktree C:/repo-feature
HEAD def456
detached
"""
        worktrees = visualizer.parse_worktree_porcelain(text)
        self.assertEqual([(item.branch, item.head) for item in worktrees], [("main", "abc123"), ("detached", "def456")])

    def test_plan_helpers_extract_state_headings_and_stage_ids(self):
        text = """# Noise 통합 계획

- 상태: [계획]

## N-01 계약
## N-02 계산
"""
        self.assertEqual(visualizer.extract_plan_status(text), "[계획]")
        self.assertEqual(visualizer.extract_headings(text), ["Noise 통합 계획", "N-01 계약", "N-02 계산"])
        self.assertEqual(visualizer.extract_plan_stage_ids(text), ["N-01", "N-02"])

    def test_loaded_model_contains_merged_module_plans_and_worktrees(self):
        model = visualizer.load_model(self.root)
        self.assertTrue(any(item.title == ".githooks/post-commit" for item in model.hooks))
        self.assertEqual({module.key for module in model.physical_modules}, {"noise", "divergence", "intensity"})
        self.assertTrue(any(item.path == self.root for item in model.worktrees))
        self.assertTrue(any(item.branch == "main" and item.role == "main" for item in model.worktrees))
        for module in model.physical_modules:
            self.assertEqual(len(module.documents), 4)
            self.assertEqual(module.status, "ok")
            self.assertTrue(module.progress_path)
            self.assertTrue(module.stage_summary)
            self.assertTrue(module.test_summary)
            self.assertTrue(module.stages)
            self.assertTrue(all(stage.stage_id and stage.title for stage in module.stages))
            self.assertTrue(all(stage.focus for stage in module.stages))
            self.assertTrue(any(stage.outputs or stage.input_output for stage in module.stages))
            self.assertTrue(all(stage.test_total >= 0 for stage in module.stages))


if __name__ == "__main__":
    unittest.main()
