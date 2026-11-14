#!/usr/bin/env python3
"""Codex lifecycle hook for the GP project tactics.

The hook is deliberately small and fail-open for malformed lifecycle input.
It blocks only destructive operations that target paths explicitly protected by
AGENTS.md; ordinary source edits remain under the normal Codex approval flow.
"""

from __future__ import annotations

import json
import ast
import fnmatch
import re
import shlex
import subprocess
import sys
from pathlib import Path
from typing import Any


PROTECTED_ROOTS = (
    "binaries",
    "content",
    "deriveddatacache",
    "intermediate",
    "output",
    "saved",
    "tmp",
    ".vs",
)

DESTRUCTIVE_COMMAND = re.compile(
    r"(?i)(?:\bremove-item\b|\bdel\b|\berase\b|\brmdir\b|\brd\b|\brm\b|"
    r"\bgit\s+clean\b|\bgit\s+reset\s+--hard\b|\bgit\s+(?:checkout|restore)\b)"
)

WRITE_COMMAND = re.compile(
    r"(?i)(?:\bset-content\b|\bout-file\b|\badd-content\b|\bcopy-item\b|"
    r"\bmove-item\b|\bnew-item\b|\bnew-item\b|\btee(?:-object)?\b|"
    r"\becho\b|\bprintf\b|>>?)"
)

PATCH_PATH = re.compile(
    r"^\*\*\*\s+(?:Update File|Delete File|Move to|Add File):\s*(.+?)\s*$"
)

PARALLEL_POLICY_FILE = ".codex/parallel-worktree.json"
PARALLEL_CONVENTION = "Docs/PARALLEL_DEVELOPMENT_CONVENTION.md"
PHYSICAL_MODULES = ("noise", "divergence", "intensity")
IMPLEMENTATION_STATUSES = {"[검증]", "[측정]"}
REQUIRED_STAGE_RECORD_SECTIONS = (
    "## 핵심 개념과 설계",
    "## 트러블슈팅",
    "## 자동화 테스트 결과",
    "## 커밋 확정 근거",
)

PATH_OPTIONS = {
    "-path",
    "-literalpath",
    "-destination",
    "-targetpath",
    "-filepath",
    "--path",
    "--destination",
    "--target",
}

VALUE_OPTIONS = {
    "-value",
    "-encoding",
    "-filter",
    "-include",
    "-exclude",
    "-itemtype",
    "-name",
    "-attributes",
}

PAYLOAD_OPTIONS = {"-value", "-inputobject", "-body"}

WRITE_COMMANDS = {
    "set-content",
    "out-file",
    "add-content",
    "copy-item",
    "move-item",
    "new-item",
    "tee-object",
    "tee",
    "echo",
    "printf",
    "del",
    "erase",
    "remove-item",
    "rmdir",
    "rd",
    "rm",
}

DESTRUCTIVE_COMMANDS = {"del", "erase", "remove-item", "rmdir", "rd", "rm"}


def _unquote(value: str) -> str:
    value = value.strip()
    if len(value) >= 2 and value[0] == value[-1] and value[0] in {'"', "'"}:
        return value[1:-1]
    return value


def _shell_tokens(command: str) -> list[str]:
    try:
        return [_unquote(token) for token in shlex.split(command, posix=False)]
    except ValueError:
        # PowerShell here-strings intentionally contain unmatched quote markers
        # (`@"` / `"@`). Keep option/path tokens available without inspecting the
        # payload; malformed quoting must not turn a safe owned target invisible.
        return [_unquote(token) for token in re.findall(r'''"[^"]*"|'[^']*'|\S+''', command)]


def _command_name(tokens: list[str]) -> str:
    if not tokens:
        return ""
    return tokens[0].replace("\\", "/").rsplit("/", 1)[-1].lower()


def _literal_string(node: ast.AST) -> str | None:
    return node.value if isinstance(node, ast.Constant) and isinstance(node.value, str) else None


def _python_targets(tokens: list[str]) -> list[str]:
    if _command_name(tokens) not in {"python", "python3", "py"}:
        return []
    try:
        code_index = next(index for index, token in enumerate(tokens) if token in {"-c", "/c"})
    except StopIteration:
        return []
    if code_index + 1 >= len(tokens):
        return []
    try:
        tree = ast.parse(tokens[code_index + 1])
    except SyntaxError:
        return []

    targets: list[str] = []
    for node in ast.walk(tree):
        if not isinstance(node, ast.Call):
            continue
        if isinstance(node.func, ast.Name) and node.func.id == "open" and node.args:
            path = _literal_string(node.args[0])
            mode = _literal_string(node.args[1]) if len(node.args) > 1 else "r"
            if path and mode and any(flag in mode for flag in "wax+"):
                targets.append(path)
        if isinstance(node.func, ast.Attribute) and node.args:
            method = node.func.attr
            if method in {"write_text", "write_bytes", "unlink", "rename", "replace"}:
                path = _literal_string(node.func.value.args[0]) if (
                    isinstance(node.func.value, ast.Call)
                    and isinstance(node.func.value.func, ast.Name)
                    and node.func.value.func.id == "Path"
                    and node.func.value.args
                ) else None
                if path:
                    targets.append(path)
            if method in {"copy", "copy2", "copyfile", "move"}:
                source = _literal_string(node.args[0])
                destination = _literal_string(node.args[1]) if len(node.args) > 1 else None
                if source:
                    targets.append(source)
                if destination:
                    targets.append(destination)
    return targets


def command_targets(command: str) -> list[str]:
    """Extract actual mutation operands, never arbitrary command payload text."""
    tokens = _shell_tokens(command)
    if not tokens:
        return []

    targets = _python_targets(tokens)
    name = _command_name(tokens)
    if name == "git":
        try:
            subcommand_index = next(
                index
                for index, token in enumerate(tokens[1:], start=1)
                if token.lower() in {"clean", "reset", "checkout", "restore"}
            )
        except StopIteration:
            subcommand_index = -1
        if subcommand_index >= 0:
            skip_next = False
            for token in tokens[subcommand_index + 1 :]:
                if skip_next:
                    skip_next = False
                    continue
                if token in {"--source", "-s", "--pathspec-from-file"}:
                    skip_next = True
                    continue
                if token == "--":
                    continue
                if token.startswith("-"):
                    continue
                targets.append(token)
        return targets
    positional: list[str] = []
    option_targets: list[str] = []
    index = 1
    while index < len(tokens):
        token = tokens[index]
        lowered = token.lower()
        if token in {">", ">>"}:
            if index + 1 < len(tokens):
                targets.append(tokens[index + 1])
                index += 2
                continue
        if lowered in PATH_OPTIONS and index + 1 < len(tokens):
            option_targets.append(tokens[index + 1])
            index += 2
            continue
        if lowered in VALUE_OPTIONS and index + 1 < len(tokens):
            if lowered in PAYLOAD_OPTIONS:
                break
            index += 2
            continue
        if token == "--":
            positional.extend(tokens[index + 1 :])
            break
        if not token.startswith("-") and not token.startswith("/"):
            positional.append(token)
        index += 1

    if name in WRITE_COMMANDS:
        targets.extend(option_targets)
        if name in {"copy-item", "copy", "cp"}:
            if not option_targets and positional:
                targets.append(positional[-1])
        elif name in {"echo", "printf"}:
            pass
        elif name in {"move-item", "move", "mv"}:
            targets.extend(positional)
        else:
            targets.extend(positional[:1] if name not in DESTRUCTIVE_COMMANDS else positional)

    return [target for target in targets if target and target not in {"-", "/"}]


def command_is_mutating(command: str) -> bool:
    tokens = _shell_tokens(command)
    name = _command_name(tokens)
    if name == "git" and any(
        token.lower() in {"clean", "reset", "checkout", "restore"} for token in tokens[1:]
    ):
        return True
    return bool(command_targets(command)) or bool(WRITE_COMMAND.search(command) and name in WRITE_COMMANDS)


def is_git_commit_command(command: str) -> bool:
    return bool(re.search(r"(?i)(?:^|[;&|])\s*git(?:\.exe)?(?:\s+[^;&|]+)*?\s+commit\b", command))


def module_source_for_path(path: str) -> str | None:
    normalized = normalized_path(path)
    for module in PHYSICAL_MODULES:
        if f"rgl{module}" in normalized:
            return module
    return None


def _progress_path(module: str) -> str:
    return f"docs/physicalmodels/{module}/progress.json"


def _stage_record_path(module: str, stage_id: str) -> str:
    return f"docs/physicalmodels/{module}/stage-records/{stage_id}.md".lower()


def _stage_record_valid(content: str) -> bool:
    if not content.strip():
        return False
    for heading in REQUIRED_STAGE_RECORD_SECTIONS:
        match = re.search(rf"^{re.escape(heading)}\s*$", content, re.M)
        if not match:
            return False
        section = content[match.end():]
        next_heading = re.search(r"^##\s+", section, re.M)
        if next_heading:
            section = section[:next_heading.start()]
        if len(section.strip()) < 10:
            return False
    return True


def _documentation_metadata_valid(stage: dict[str, Any], record_path: str) -> bool:
    documentation = stage.get("documentation")
    if not isinstance(documentation, dict):
        return False
    if normalized_path(str(documentation.get("path", ""))) != record_path:
        return False
    required = ("coreConcepts", "design", "troubleshooting", "testResults", "commitRationale")
    return all(isinstance(documentation.get(key), str) and documentation[key].strip() for key in required)


def _path_matches_allowed(path: str, allowed: str) -> bool:
    value = normalized_path(path)
    pattern = normalized_path(allowed.split(":", 1)[-1].strip())
    if not pattern:
        return False
    if pattern.endswith("/**"):
        pattern = pattern[:-3].rstrip("/")
    return value == pattern or value.startswith(pattern + "/") or fnmatch.fnmatch(value, pattern)


def _index_progress_reader(root: Path, staged_paths: list[str]):
    index_paths = {normalized_path(path): path for path in staged_paths}

    def read_index(path: str) -> str | None:
        index_path = index_paths.get(normalized_path(path))
        if index_path is None:
            return None
        try:
            result = subprocess.run(
                ["git", "-C", str(root), "show", f":{index_path}"],
                check=False,
                capture_output=True,
                encoding="utf-8-sig",
                timeout=3,
            )
        except (OSError, subprocess.SubprocessError, UnicodeError):
            return None
        return result.stdout if result.returncode == 0 else None

    return read_index


def stage_commit_violation(
    root: Path, staged_paths: list[str], read_index_file
) -> str | None:
    """Require a verified progress stage when a physical-module implementation is committed."""
    source_paths: dict[str, list[str]] = {module: [] for module in PHYSICAL_MODULES}
    for path in staged_paths:
        module = module_source_for_path(path)
        if module:
            source_paths[module].append(path)

    for module, changed in source_paths.items():
        if not changed:
            continue
        progress_path = _progress_path(module)
        if not any(normalized_path(path) == progress_path for path in staged_paths):
            return (
                f"{module} 구현 변경은 {progress_path} 갱신과 함께 커밋해야 합니다. "
                "해당 stage의 검증 결과와 test 상태를 먼저 기록하세요."
            )
        raw = read_index_file(progress_path)
        if raw is None:
            return f"staged progress.json을 읽을 수 없습니다: {progress_path}"
        try:
            data = json.loads(raw)
        except json.JSONDecodeError as exc:
            return f"staged progress.json 형식이 올바르지 않습니다: {progress_path} ({exc})"
        stages = data.get("stages") if isinstance(data, dict) else None
        if not isinstance(stages, list):
            return f"staged progress.json에 stages 배열이 없습니다: {progress_path}"

        matched: list[dict[str, Any]] = []
        for stage in stages:
            if not isinstance(stage, dict):
                continue
            allowed_paths = stage.get("allowedPaths", [])
            if not isinstance(allowed_paths, list):
                continue
            if any(
                isinstance(allowed, str) and _path_matches_allowed(path, allowed)
                for path in changed
                for allowed in allowed_paths
            ):
                matched.append(stage)
        if not matched:
            return (
                f"{module} 구현 변경에 대응하는 progress stage를 찾을 수 없습니다: "
                + ", ".join(changed)
            )
        for stage in matched:
            stage_id = str(stage.get("id", "unknown"))
            status = str(stage.get("status", "미확인"))
            tests = stage.get("tests", [])
            states = [
                str(test.get("state", test.get("status", "미확인")))
                for test in tests
                if isinstance(test, dict)
            ] if isinstance(tests, list) else []
            if status not in IMPLEMENTATION_STATUSES:
                return f"{module} {stage_id}는 {status}입니다. 검증 후 [검증] 또는 [측정]으로 갱신해야 합니다."
            if not states or any(state != "passed" for state in states):
                return (
                    f"{module} {stage_id}의 모든 관련 test가 passed가 아닙니다: "
                    + (", ".join(states) if states else "test 없음")
                )
            record_path = _stage_record_path(module, stage_id)
            if not any(normalized_path(path) == record_path for path in staged_paths):
                return (
                    f"{module} {stage_id}의 구현 기록 문서가 없습니다: "
                    f"Docs/PhysicalModels/{module}/stage-records/{stage_id}.md"
                )
            record = read_index_file(record_path)
            if record is None or not _stage_record_valid(record):
                return (
                    f"{module} {stage_id} 구현 기록 문서에 필수 섹션이 없습니다: "
                    "핵심 개념과 설계, 트러블슈팅, 자동화 테스트 결과, 커밋 확정 근거"
                )
            if not _documentation_metadata_valid(stage, record_path):
                return f"{module} {stage_id} progress.json의 documentation 기록이 구현 기록 문서와 연결되지 않았습니다."
    return None


def commit_gate_violation(root: Path, command: str) -> str | None:
    if not is_git_commit_command(command):
        return None
    return staged_commit_gate_violation(root)


def staged_commit_gate_violation(root: Path) -> str | None:
    try:
        result = subprocess.run(
            ["git", "-C", str(root), "diff", "--cached", "--name-only", "-z", "--diff-filter=ACMRT"],
            check=False,
            capture_output=True,
            encoding="utf-8",
            timeout=3,
        )
    except (OSError, subprocess.SubprocessError, UnicodeError):
        return "staged 파일 목록을 확인할 수 없어 단계 커밋 게이트를 통과할 수 없습니다."
    if result.returncode != 0:
        return "staged 파일 목록을 확인할 수 없어 단계 커밋 게이트를 통과할 수 없습니다."
    staged_paths = [path for path in result.stdout.split("\0") if path]
    return stage_commit_violation(root, staged_paths, _index_progress_reader(root, staged_paths))


def find_project_root(cwd: str | None) -> Path | None:
    candidates: list[Path] = []
    if cwd:
        candidates.append(Path(cwd))
    candidates.append(Path(__file__).resolve().parents[2])

    for candidate in candidates:
        candidate = candidate.resolve()
        for directory in (candidate, *candidate.parents):
            if (directory / "GP.uproject").is_file():
                return directory
    return None


def load_parallel_policy(root: Path | None) -> dict[str, Any]:
    if not root:
        return {}
    try:
        policy = json.loads((root / PARALLEL_POLICY_FILE).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return {}
    return policy if isinstance(policy, dict) else {}


def current_branch(root: Path | None) -> str:
    if not root:
        return "unknown"
    try:
        result = subprocess.run(
            ["git", "-C", str(root), "branch", "--show-current"],
            check=False,
            capture_output=True,
            text=True,
            timeout=2,
        )
    except (OSError, subprocess.SubprocessError):
        return "unknown"
    return result.stdout.strip() or "detached"


def normalized_path(path: str) -> str:
    value = path.replace("\\", "/").strip().lower()
    while value.startswith("./"):
        value = value[2:]
    return value.rstrip("/")


def canonical_relative_path(root: Path | None, path: str) -> str | None:
    if not root or not isinstance(path, str) or not path.strip():
        return normalized_path(path) if isinstance(path, str) and path.strip() else None
    candidate = Path(_unquote(path))
    try:
        resolved = candidate.resolve() if candidate.is_absolute() else (root / candidate).resolve()
        relative = resolved.relative_to(root.resolve())
    except (OSError, ValueError):
        return None
    return normalized_path(relative.as_posix())


def policy_path_rule(
    root: Path | None, policy: dict[str, Any], path: str
) -> tuple[str | None, str | None]:
    normalized = canonical_relative_path(root, path)
    if not normalized:
        return "external_root", path

    role = str(policy.get("role", ""))
    if role == "main":
        return None, None

    protected_shared = {
        normalized_path(item)
        for item in policy.get("sharedPaths", [])
        if isinstance(item, str)
    }
    owned = [
        normalized_path(item)
        for item in policy.get("ownedPaths", [])
        if isinstance(item, str)
    ]
    forbidden = [
        normalized_path(item)
        for item in policy.get("forbiddenPaths", [])
        if isinstance(item, str)
    ]
    for prefix in protected_shared:
        if normalized == prefix or normalized.startswith(prefix + "/"):
            return "shared_path", path
    for prefix in forbidden:
        if normalized == prefix or normalized.startswith(prefix + "/"):
            return "forbidden_path", path
    if normalized == normalized_path(PARALLEL_POLICY_FILE):
        return "policy_file", path
    if owned and not any(normalized == prefix or normalized.startswith(prefix + "/") for prefix in owned):
        return "unowned_path", path
    return None, None


def policy_path_violation(root: Path | None, policy: dict[str, Any], path: str) -> str | None:
    return policy_path_rule(root, policy, path)[1]


def policy_command_violation(policy: dict[str, Any], command: str) -> str | None:
    for target in command_targets(command):
        normalized = normalized_path(target)
        if normalized == normalized_path(PARALLEL_POLICY_FILE):
            return target
        for item in policy.get("sharedPaths", []) + policy.get("forbiddenPaths", []):
            if isinstance(item, str):
                prefix = normalized_path(item)
                if normalized == prefix or normalized.startswith(prefix + "/"):
                    return target
        owned = [normalized_path(item) for item in policy.get("ownedPaths", []) if isinstance(item, str)]
        if str(policy.get("role", "")) != "main" and owned and not any(
            normalized == prefix or normalized.startswith(prefix + "/") for prefix in owned
        ):
            return target
    return None


def path_token_present(command: str) -> str | None:
    for target in command_targets(command):
        normalized = normalized_path(target)
        parts = [part for part in normalized.split("/") if part]
        if any(part in PROTECTED_ROOTS for part in parts):
            return target
        if ".codex/config.toml" in normalized:
            return target
        if "plugins/rglunreal/source/thirdparty/rgl/" in normalized:
            return target
    if command_is_mutating(command) and any(
        token.lower() in {"clean", "reset", "checkout", "restore"}
        for token in _shell_tokens(command)[1:]
    ):
        return "worktree"
    return None


def patch_paths(patch: str) -> list[str]:
    paths: list[str] = []
    for line in patch.splitlines():
        match = PATCH_PATH.match(line)
        if match:
            paths.append(match.group(1).strip().replace("\\", "/"))
    return paths


def protected_patch_path(path: str) -> str | None:
    normalized = path.replace("\\", "/").lower()
    while normalized.startswith("./"):
        normalized = normalized[2:]
    parts = [part for part in normalized.split("/") if part]
    if any(part in PROTECTED_ROOTS for part in parts):
        return path
    if ".codex/config.toml" in normalized:
        return path
    if "plugins/rglunreal/source/thirdparty/rgl/" in normalized:
        return path
    return None


def deny(
    reason: str,
    *,
    rule_id: str,
    tool_name: str,
    event_cwd: str | None,
    root: Path | None,
    policy: dict[str, Any],
    target_path: str | None = None,
    matched_rule: str | None = None,
    decision_stage: str = "PreToolUse",
) -> None:
    normalized_target = canonical_relative_path(root, target_path) if target_path else None
    print(
        json.dumps(
            {
                "hookSpecificOutput": {
                    "hookEventName": "PreToolUse",
                    "permissionDecision": "deny",
                    "permissionDecisionReason": reason,
                    "gpHarnessDiagnostic": {
                        "ruleId": rule_id,
                        "toolName": tool_name,
                        "eventCwd": event_cwd,
                        "resolvedRoot": str(root) if root else None,
                        "role": str(policy.get("role", "unknown")),
                        "module": str(policy.get("module", "unknown")),
                        "targetPath": target_path,
                        "normalizedRelativePath": normalized_target,
                        "matchedRule": matched_rule,
                        "reason": reason,
                        "decisionStage": decision_stage,
                    },
                },
            },
            ensure_ascii=False,
        )
    )


def session_context(root: Path | None) -> None:
    docs = [
        "AGENTS.md",
        "Docs/PROJECT_STATUS.md",
        "Docs/PROJECT_ROADMAP.md",
        "Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md",
        "Docs/EXPERIMENT_PROTOCOL.md",
        PARALLEL_CONVENTION,
    ]
    existing = [path for path in docs if root and (root / path).is_file()]
    document_hint = ", ".join(existing) if existing else "AGENTS.md"
    policy = load_parallel_policy(root)
    role = str(policy.get("role", "unknown"))
    branch = current_branch(root)
    context = (
        "GP 전술 하네스가 활성화되었습니다. 소스 변경 전 실제 현황·로드맵·설계·실험 문서를 "
        f"확인하세요: {document_hint}. "
        f"병렬 개발 역할={role}, branch={branch}; 공통 규약은 {PARALLEL_CONVENTION}을 따릅니다. "
        "센서별 노이즈·발산·리턴 특성 보존과 공통 native 경로의 중복 적용 방지를 우선하며, "
        "물리 모듈 구현 커밋은 progress.json의 해당 단계 검증과 모든 관련 test passed 기록을 요구하며, "
        "실센서 비교 전 Sim-to-Real 검증 완료라고 표현하지 마세요. "
        "Content, Binaries, Intermediate, DerivedDataCache, Saved, tmp, output, .vs와 "
        "native RGL 경로의 파괴적 변경은 훅이 차단합니다."
    )
    print(
        json.dumps(
            {
                "hookSpecificOutput": {
                    "hookEventName": "SessionStart",
                    "additionalContext": context,
                }
            },
            ensure_ascii=False,
        )
    )


def inspect(event: dict[str, Any]) -> int:
    event_name = event.get("hook_event_name")
    event_cwd = event.get("cwd") if isinstance(event.get("cwd"), str) else None
    root = find_project_root(event_cwd)
    policy = load_parallel_policy(root)

    if event_name == "SessionStart":
        session_context(root)
        return 0
    if event_name != "PreToolUse":
        return 0

    tool_name = str(event.get("tool_name", ""))
    tool_input = event.get("tool_input")
    if not isinstance(tool_input, dict):
        return 0

    if tool_name == "Bash":
        command = str(tool_input.get("command", ""))
        commit_violation = commit_gate_violation(root, command)
        if commit_violation:
            deny(
                f"GP 단계 커밋 정책: {commit_violation}",
                rule_id="GP-STAGE-COMMIT-GATE",
                tool_name=tool_name,
                event_cwd=event_cwd,
                root=root,
                policy=policy,
                target_path="git commit",
                matched_rule="verified_stage_required",
            )
            return 0
        targets = command_targets(command)
        mutating = command_is_mutating(command)
        if mutating and targets:
            for target in targets:
                matched_rule, policy_violation = policy_path_rule(root, policy, target)
                if policy_violation:
                    deny(
                        f"GP 병렬 개발 정책: 현재 worktree 역할 밖의 경로 변경을 차단했습니다: {policy_violation}",
                        rule_id="GP-POLICY-TARGET",
                        tool_name=tool_name,
                        event_cwd=event_cwd,
                        root=root,
                        policy=policy,
                        target_path=target,
                        matched_rule=matched_rule,
                    )
                    return 0
                protected = protected_patch_path(target)
                if protected:
                    deny(
                        f"GP 보호 정책: {protected} 경로를 변경하는 파괴적 명령을 차단했습니다.",
                        rule_id="GP-PROTECTED-TARGET",
                        tool_name=tool_name,
                        event_cwd=event_cwd,
                        root=root,
                        policy=policy,
                        target_path=target,
                        matched_rule="protected_root",
                    )
                    return 0
        elif path_token_present(command) and re.search(r"(?i)\bgit\s+(?:clean|reset\s+--hard)\b", command):
            deny(
                "GP 보호 정책: 전체 worktree를 파괴하는 명령은 대상 경로가 없어 차단했습니다.",
                rule_id="GP-PROTECTED-WORKTREE",
                tool_name=tool_name,
                event_cwd=event_cwd,
                root=root,
                policy=policy,
                target_path="worktree",
                matched_rule="destructive_worktree_command",
            )
        return 0

    if tool_name in {"apply_patch", "Edit", "Write"}:
        raw_patch = tool_input.get("command") or tool_input.get("patch") or tool_input.get("input") or ""
        patch = raw_patch if isinstance(raw_patch, str) else ""
        paths = patch_paths(patch)
        direct_path = tool_input.get("file_path") or tool_input.get("path")
        if isinstance(direct_path, str):
            paths.append(direct_path)
        for path in paths:
            matched_rule, policy_violation = policy_path_rule(root, policy, path)
            if policy_violation:
                deny(
                    f"GP 병렬 개발 정책: 현재 worktree 역할 밖의 파일 변경을 차단했습니다: {policy_violation}",
                    rule_id="GP-POLICY-PATCH",
                    tool_name=tool_name,
                    event_cwd=event_cwd,
                    root=root,
                    policy=policy,
                    target_path=path,
                    matched_rule=matched_rule,
                )
                break
            protected = protected_patch_path(path)
            if protected:
                deny(
                    f"GP 보호 정책: 보호된 경로의 파일 변경을 차단했습니다: {protected}",
                    rule_id="GP-PROTECTED-PATCH",
                    tool_name=tool_name,
                    event_cwd=event_cwd,
                    root=root,
                    policy=policy,
                    target_path=path,
                    matched_rule="protected_root",
                )
                break
    return 0


def main() -> int:
    if "--check-commit" in sys.argv[1:]:
        root = find_project_root(str(Path.cwd()))
        if not root:
            print("GP 단계 커밋 정책: GP.uproject를 찾을 수 없습니다.", file=sys.stderr)
            return 1
        violation = staged_commit_gate_violation(root)
        if violation:
            print(f"GP 단계 커밋 정책: {violation}", file=sys.stderr)
            return 1
        return 0
    try:
        payload = json.load(sys.stdin)
    except (json.JSONDecodeError, OSError):
        return 0
    if not isinstance(payload, dict):
        return 0
    return inspect(payload)


if __name__ == "__main__":
    raise SystemExit(main())
