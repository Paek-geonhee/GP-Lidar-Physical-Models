import importlib.util
import io
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch


HOOK_PATH = Path(__file__).resolve().parents[1] / ".codex" / "hooks" / "gp_tactics_harness_hook.py"
spec = importlib.util.spec_from_file_location("gp_tactics_harness_hook", HOOK_PATH)
hook = importlib.util.module_from_spec(spec)
assert spec.loader is not None
spec.loader.exec_module(hook)


class HarnessTargetParsingTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp())
        (self.root / "GP.uproject").write_text("{}", encoding="utf-8")
        self.policy = {
            "role": "noise",
            "module": "noise",
            "ownedPaths": ["Docs/PhysicalModels/noise"],
            "sharedPaths": ["Docs/PARALLEL_DEVELOPMENT_CONVENTION.md"],
            "forbiddenPaths": ["Docs/PhysicalModels/divergence"],
        }

    def test_payload_words_are_not_targets(self):
        command = """python -c \"html='<div content=\\\"Content/asset output schema >\\\">'; print(html)\""""
        self.assertEqual(hook.command_targets(command), [])
        self.assertIsNone(hook.path_token_present(command))
        self.assertIsNone(hook.policy_command_violation(self.policy, command))

        redirected = 'echo "Content/asset output schema" > Docs/PhysicalModels/noise/result.md'
        self.assertEqual(hook.command_targets(redirected), ["Docs/PhysicalModels/noise/result.md"])
        self.assertIsNone(hook.policy_command_violation(self.policy, redirected))

    def test_direct_power_shell_target_is_checked(self):
        command = 'Set-Content -Path "Docs/PhysicalModels/noise/result.md" -Value \'Content/asset\''
        self.assertEqual(hook.command_targets(command), ["Docs/PhysicalModels/noise/result.md"])
        self.assertIsNone(hook.policy_command_violation(self.policy, command))

        here_string = 'Set-Content -Path Docs/PhysicalModels/noise/result.md -Value @" Content/asset output schema "@'
        self.assertEqual(hook.command_targets(here_string), ["Docs/PhysicalModels/noise/result.md"])

    def test_protected_and_cross_module_targets_are_blocked(self):
        protected = "Set-Content -Path Content/asset.txt -Value ok"
        other_module = "Set-Content -Path Docs/PhysicalModels/divergence/result.md -Value ok"
        self.assertEqual(hook.policy_command_violation(self.policy, protected), "Content/asset.txt")
        self.assertEqual(hook.policy_command_violation(self.policy, other_module), "Docs/PhysicalModels/divergence/result.md")
        self.assertEqual(hook.path_token_present(protected), "Content/asset.txt")

    def test_git_destructive_target_remains_protected(self):
        command = "git checkout -- Content/asset.txt"
        self.assertEqual(hook.command_targets(command), ["Content/asset.txt"])
        self.assertEqual(hook.path_token_present(command), "Content/asset.txt")

        restore = "git restore --source HEAD -- Docs/PhysicalModels/noise/result.md"
        self.assertEqual(hook.command_targets(restore), ["Docs/PhysicalModels/noise/result.md"])

    def test_absolute_owned_path_has_same_policy_result(self):
        relative = "Docs/PhysicalModels/noise/result.md"
        absolute = str(self.root / "Docs" / "PhysicalModels" / "noise" / "result.md")
        self.assertIsNone(hook.policy_path_violation(self.root, self.policy, relative))
        self.assertIsNone(hook.policy_path_violation(self.root, self.policy, absolute))
        outside = str(self.root.parent / "outside.md")
        self.assertEqual(hook.policy_path_violation(self.root, self.policy, outside), outside)

    def test_python_literal_write_target_is_checked(self):
        command = "python -c \"from pathlib import Path; Path('Content/asset.txt').write_text('ok')\""
        self.assertEqual(hook.command_targets(command), ["Content/asset.txt"])
        self.assertEqual(hook.policy_command_violation(self.policy, command), "Content/asset.txt")

    def test_copy_checks_destination_not_payload_source(self):
        command = "Copy-Item source.txt -Destination Docs/PhysicalModels/noise/result.md"
        self.assertEqual(hook.command_targets(command), ["Docs/PhysicalModels/noise/result.md"])
        self.assertIsNone(hook.policy_command_violation(self.policy, command))

    def test_structured_deny_keeps_permission_envelope(self):
        event = {
            "hook_event_name": "PreToolUse",
            "tool_name": "Bash",
            "cwd": str(self.root),
            "tool_input": {"command": "Set-Content -Path Content/asset.txt -Value ok"},
        }
        output = io.StringIO()
        with patch("sys.stdout", output):
            hook.inspect(event)
        payload = json.loads(output.getvalue())
        specific = payload["hookSpecificOutput"]
        self.assertEqual(specific["permissionDecision"], "deny")
        diagnostic = specific["gpHarnessDiagnostic"]
        self.assertEqual(diagnostic["ruleId"], "GP-PROTECTED-TARGET")
        self.assertEqual(diagnostic["targetPath"], "Content/asset.txt")
        self.assertEqual(diagnostic["normalizedRelativePath"], "content/asset.txt")

    def test_stage_commit_gate_requires_progress_update_and_passed_tests(self):
        source = "Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLNoisePreprocessor.cpp"
        progress_path = "docs/physicalmodels/noise/progress.json"
        staged = [
            source,
            "Docs/PhysicalModels/noise/progress.json",
            "Docs/PhysicalModels/noise/stage-records/N-02.md",
        ]

        def reader(path):
            self.assertEqual(path, progress_path)
            return json.dumps({
                "stages": [{
                    "id": "N-02",
                    "status": "[구현]",
                    "allowedPaths": ["Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLNoisePreprocessor.cpp"],
                    "tests": [{"id": "N-UT-01", "state": "not_run"}],
                }]
            })

        violation = hook.stage_commit_violation(self.root, staged, reader)
        self.assertIn("검증 후", violation)

        def verified_reader(_path):
            if _path == "docs/physicalmodels/noise/stage-records/n-02.md":
                return """# N-02 구현 기록

## 핵심 개념과 설계
RGL Noise 02 설계와 공통 좌표 계약을 적용했다.

## 트러블슈팅
입력 metadata 경계를 확인하고 수정했다.

## 자동화 테스트 결과
N-UT-01 passed, Python fixture 실행 결과를 확인했다.

## 커밋 확정 근거
stage 구현과 검증 결과가 일치한다.
"""
            return json.dumps({
                "stages": [{
                    "id": "N-02",
                    "status": "[검증]",
                    "allowedPaths": ["Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLNoisePreprocessor.cpp"],
                    "tests": [{"id": "N-UT-01", "state": "passed"}],
                    "documentation": {
                        "path": "Docs/PhysicalModels/noise/stage-records/N-02.md",
                        "coreConcepts": "Noise 02",
                        "design": "좌표·metadata 계약",
                        "troubleshooting": "metadata 경계 수정",
                        "testResults": "N-UT-01 passed",
                        "commitRationale": "검증 통과",
                    },
                }]
            })

        self.assertIsNone(hook.stage_commit_violation(self.root, staged, verified_reader))

    def test_stage_commit_gate_requires_progress_file_for_module_source(self):
        source = "Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLIntensityPreprocessor.cpp"
        violation = hook.stage_commit_violation(self.root, [source], lambda _path: None)
        self.assertIn("progress.json 갱신", violation)

    def test_staged_commit_gate_reads_mixed_case_utf8_git_paths(self):
        relative = {
            "Plugins/RGLUnreal/Private/RGLDivergenceFixture.cpp": "// fixture",
            "Docs/PhysicalModels/divergence/progress.json": json.dumps({
                "stages": [{
                    "id": "DVG-TEST",
                    "status": "[검증]",
                    "allowedPaths": ["Plugins/RGLUnreal/Private/RGLDivergenceFixture.cpp"],
                    "tests": [{"id": "Fixture", "status": "passed"}],
                    "documentation": {
                        "path": "Docs/PhysicalModels/divergence/stage-records/DVG-TEST.md",
                        "coreConcepts": "핵심 개념",
                        "design": "설계",
                        "troubleshooting": "트러블슈팅",
                        "testResults": "자동화 테스트 결과",
                        "commitRationale": "커밋 확정 근거",
                    },
                }],
            }, ensure_ascii=False),
            "Docs/PhysicalModels/divergence/stage-records/DVG-TEST.md": (
                "## 핵심 개념과 설계\n입력과 출력을 보존하는 설계를 확인했다.\n\n"
                "## 트러블슈팅\n같은 데이터를 사용해 재실행 조건을 확인했다.\n\n"
                "## 자동화 테스트 결과\n모든 기능 회귀가 통과했다.\n\n"
                "## 커밋 확정 근거\n검증 결과를 단계 기록에 연결했다.\n"
            ),
        }
        subprocess.run(["git", "init", "-q"], cwd=self.root, check=True)
        for path, content in relative.items():
            target = self.root / path
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(content, encoding="utf-8")
        subprocess.run(["git", "add", "--", *relative], cwd=self.root, check=True)

        self.assertIsNone(hook.staged_commit_gate_violation(self.root))

        progress = "Docs/PhysicalModels/divergence/progress.json"
        change = relative[progress].replace('"passed"', '"blocked"')
        (self.root / progress).write_text(change, encoding="utf-8")
        self.assertIsNone(hook.staged_commit_gate_violation(self.root))
        subprocess.run(["git", "add", "--", progress], cwd=self.root, check=True)
        self.assertIn("blocked", hook.staged_commit_gate_violation(self.root))

    def test_commit_command_detection_handles_worktree_selector(self):
        self.assertTrue(hook.is_git_commit_command("git commit -m implementation"))
        self.assertTrue(hook.is_git_commit_command("git -C C:/Users/user/Desktop/GP-noise commit -m stage"))
        self.assertTrue(hook.is_git_commit_command("git add file && git commit -m stage"))
        self.assertFalse(hook.is_git_commit_command("git status --short"))


if __name__ == "__main__":
    unittest.main()
