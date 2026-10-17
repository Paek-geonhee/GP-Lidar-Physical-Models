#!/usr/bin/env python3
"""Codex lifecycle hook for the GP project tactics.

The hook is deliberately small and fail-open for malformed lifecycle input.
It blocks only destructive operations that target paths explicitly protected by
AGENTS.md; ordinary source edits remain under the normal Codex approval flow.
"""

from __future__ import annotations

import json
import re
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
    r"\bmove-item\b|\bnew-item\b|\btee(?:-object)?\b|>>?)"
)

PATCH_PATH = re.compile(
    r"^\*\*\*\s+(?:Update File|Delete File|Move to|Add File):\s*(.+?)\s*$"
)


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


def path_token_present(command: str) -> str | None:
    normalized = command.replace("\\", "/").lower()
    boundary = r"(?:^|[\s\"'=:/])"
    for root in PROTECTED_ROOTS:
        if re.search(boundary + re.escape(root) + r"(?=$|[\s\"'=:/])", normalized):
            return root
    if re.search(r"(?:^|[\s\"'=:/])\.codex/config\.toml(?=$|[\s\"'=:/])", normalized):
        return ".codex/config.toml"
    if re.search(
        r"(?:^|[\s\"'=:/])plugins/rglunreal/source/thirdparty/rgl(?=$|[\s\"'=:/])",
        normalized,
    ):
        return "Plugins/RGLUnreal/Source/ThirdParty/RGL"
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


def deny(reason: str) -> None:
    print(
        json.dumps(
            {
                "hookSpecificOutput": {
                    "hookEventName": "PreToolUse",
                    "permissionDecision": "deny",
                    "permissionDecisionReason": reason,
                }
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
    ]
    existing = [path for path in docs if root and (root / path).is_file()]
    document_hint = ", ".join(existing) if existing else "AGENTS.md"
    context = (
        "GP 전술 하네스가 활성화되었습니다. 소스 변경 전 실제 현황·로드맵·설계·실험 문서를 "
        f"확인하세요: {document_hint}. "
        "센서별 노이즈·발산·리턴 특성 보존과 공통 native 경로의 중복 적용 방지를 우선하며, "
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
    root = find_project_root(event.get("cwd"))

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
        protected = path_token_present(command)
        if protected and (DESTRUCTIVE_COMMAND.search(command) or WRITE_COMMAND.search(command)):
            deny(f"GP 보호 정책: {protected} 경로를 변경하는 파괴적 명령을 차단했습니다.")
        return 0

    if tool_name in {"apply_patch", "Edit", "Write"}:
        patch = str(tool_input.get("command", ""))
        paths = patch_paths(patch)
        direct_path = tool_input.get("file_path") or tool_input.get("path")
        if isinstance(direct_path, str):
            paths.append(direct_path)
        for path in paths:
            protected = protected_patch_path(path)
            if protected:
                deny(f"GP 보호 정책: 보호된 경로의 파일 변경을 차단했습니다: {protected}")
                break
    return 0


def main() -> int:
    try:
        payload = json.load(sys.stdin)
    except (json.JSONDecodeError, OSError):
        return 0
    if not isinstance(payload, dict):
        return 0
    return inspect(payload)


if __name__ == "__main__":
    raise SystemExit(main())
