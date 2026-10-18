import importlib.util
import io
import json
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


if __name__ == "__main__":
    unittest.main()
