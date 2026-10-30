"""GP 하네스·훅·worktree·물리 모듈 계획을 읽어 시각화하는 표준 라이브러리 GUI.

실행:
    python Scripts/GPHarnessVisualizer.py
    python Scripts/GPHarnessVisualizer.py --self-test

화면에 표시하는 내용은 실행 시점의 .codex 설정, 훅 소스, Git worktree,
스킬 파일, 공통 문서와 세 물리 모듈의 01/02/03/04 계획 및 progress.json에서 직접 읽는다.
계획·도구 상태는 물리 모델 검증 완료를 의미하지 않는다.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Iterable

import tkinter as tk
from tkinter import filedialog, messagebox, ttk


APP_TITLE = "GP Harness Visualizer"
PROJECT_MARKERS = ("GP.uproject", ".codex")
PHYSICAL_MODULES = {
    "noise": "Noise",
    "divergence": "Divergence",
    "intensity": "Intensity",
}
PLAN_FILES = (
    ("01", "research-plan", "자료조사·초기 계획"),
    ("02", "core-concepts", "핵심 개념·설계"),
    ("03", "literature-summary", "문헌 요약"),
    ("04", "integrated-implementation-plan", "통합 구현 계획"),
)
STATUS_LABELS = {
    "ok": "정상",
    "warning": "확인 필요",
    "missing": "없음",
    "unknown": "미확인",
}
STATUS_COLORS = {"ok": "#16803c", "warning": "#a15c00", "missing": "#b42318"}
DESIGN_STATUS_COLORS = {
    "[계획]": "#dbeafe",
    "[구현]": "#dcfce7",
    "[검증]": "#fef3c7",
    "[측정]": "#ccfbf1",
    "[보류]": "#fee2e2",
    "미확인": "#f3f4f6",
}


@dataclass
class Item:
    key: str
    title: str
    kind: str
    path: Path | None = None
    status: str = "ok"
    summary: str = ""
    content: str = ""
    metadata: dict[str, Any] = field(default_factory=dict)


@dataclass
class Worktree:
    path: Path
    branch: str = "unknown"
    head: str = "unknown"
    role: str = "unknown"
    module: str = ""
    policy_status: str = "missing"


@dataclass
class StageProgress:
    stage_id: str
    title: str
    status: str = "미확인"
    depends_on: list[str] = field(default_factory=list)
    owner: str = ""
    evidence_count: int = 0
    test_counts: dict[str, int] = field(default_factory=dict)
    blocker: str = ""
    record_path: Path | None = None
    focus: str = ""
    input_output: str = ""
    preconditions: list[str] = field(default_factory=list)
    outputs: list[str] = field(default_factory=list)
    acceptance: list[str] = field(default_factory=list)
    next_step: str = ""
    tolerance_gate: str = ""
    evidence: list[str] = field(default_factory=list)
    test_details: list[dict[str, str]] = field(default_factory=list)

    @property
    def test_total(self) -> int:
        return sum(self.test_counts.values())

    @property
    def test_label(self) -> str:
        if not self.test_counts:
            return "시험 없음"
        return ", ".join(f"{key} {value}" for key, value in self.test_counts.items())


@dataclass
class PhysicalModule:
    key: str
    title: str
    documents: list[Item] = field(default_factory=list)
    stage_records: list[Item] = field(default_factory=list)
    source_path: Path | None = None
    source_branch: str = "unknown"
    status: str = "missing"
    plan_status: str = "미확인"
    missing_files: list[str] = field(default_factory=list)
    coverage: list[str] = field(default_factory=list)
    stages: list[StageProgress] = field(default_factory=list)
    stage_summary: str = ""
    test_summary: str = ""
    progress_status: str = "missing"
    progress_path: Path | None = None


@dataclass
class ProjectModel:
    root: Path
    hooks: list[Item] = field(default_factory=list)
    skills: list[Item] = field(default_factory=list)
    documents: list[Item] = field(default_factory=list)
    physical_modules: list[PhysicalModule] = field(default_factory=list)
    worktrees: list[Worktree] = field(default_factory=list)
    protected_paths: list[str] = field(default_factory=list)
    hook_events: list[str] = field(default_factory=list)
    config_status: str = "missing"
    hook_status: str = "missing"
    policy_status: str = "missing"
    worktree_role: str = "unknown"
    validation_status: str = "missing"
    errors: list[str] = field(default_factory=list)

    @property
    def all_items(self) -> list[Item]:
        plan_items = [document for module in self.physical_modules for document in module.documents]
        record_items = [record for module in self.physical_modules for record in module.stage_records]
        return self.hooks + self.skills + self.documents + plan_items + record_items

    @property
    def stats(self) -> dict[str, int]:
        return {
            "hooks": len(self.hooks),
            "skills": len(self.skills),
            "documents": len(self.documents),
            "modules": len(self.physical_modules),
            "plans": sum(len(module.documents) for module in self.physical_modules),
            "stage_records": sum(len(module.stage_records) for module in self.physical_modules),
            "worktrees": len(self.worktrees),
            "protected": len(self.protected_paths),
        }


def find_root(start: Path | None = None) -> Path | None:
    candidate = (start or Path(__file__).resolve().parent).resolve()
    candidates = (candidate, *candidate.parents)
    for directory in candidates:
        if (directory / "GP.uproject").is_file() or (directory / ".codex").is_dir():
            return directory
    return None


def read_text(path: Path) -> str:
    try:
        return path.read_text(encoding="utf-8")
    except UnicodeDecodeError:
        return path.read_text(encoding="utf-8-sig")


def relative(root: Path, path: Path | None) -> str:
    if path is None:
        return ""
    try:
        return str(path.resolve().relative_to(root.resolve())).replace("\\", "/")
    except ValueError:
        return str(path)


def parse_frontmatter(text: str) -> dict[str, str]:
    if not text.startswith("---"):
        return {}
    lines = text.splitlines()
    values: dict[str, str] = {}
    for line in lines[1:]:
        if line.strip() == "---":
            break
        if ":" in line:
            key, value = line.split(":", 1)
            values[key.strip()] = value.strip().strip("\"'")
    return values


def extract_protected_paths(hook_text: str) -> list[str]:
    paths: list[str] = []
    match = re.search(r"PROTECTED_ROOTS\s*=\s*\((.*?)\)\s*\n", hook_text, re.S)
    if match:
        paths.extend(re.findall(r"['\"]([^'\"]+)['\"]", match.group(1)))
    if ".codex/config.toml" in hook_text:
        paths.append(".codex/config.toml")
    if "plugins/rglunreal/source/thirdparty/rgl" in hook_text.lower():
        paths.append("Plugins/RGLUnreal/Source/ThirdParty/RGL")
    return list(dict.fromkeys(paths))


def extract_plan_status(text: str) -> str:
    match = re.search(r"(?:상태|status)\s*:\s*(?:\*\*)?\s*\[([^\]]+)\]", text[:4000], re.I)
    return f"[{match.group(1).strip()}]" if match else "미확인"


def extract_headings(text: str) -> list[str]:
    return [match.group(2).strip() for match in re.finditer(r"^(#{1,6})\s+(.+?)\s*$", text, re.M)]


def extract_plan_stage_ids(text: str) -> list[str]:
    pattern = r"\b(?:N-\d{2}|DVG-[A-Z0-9-]*\d+|INT-[A-Z0-9-]*\d+)\b"
    return list(dict.fromkeys(re.findall(pattern, text)))


def _string_list(value: Any) -> list[str]:
    if isinstance(value, str):
        return [value] if value.strip() else []
    if isinstance(value, list):
        return [str(item) for item in value if isinstance(item, (str, int, float)) and str(item).strip()]
    return []


def _stage_focus(stage: dict[str, Any]) -> str:
    outputs = _string_list(stage.get("outputs"))
    if outputs:
        return outputs[0]
    input_output = str(stage.get("inputOutput", "")).strip()
    if input_output:
        return input_output
    deliverable = str(stage.get("deliverable", "")).strip()
    return deliverable or "단계 산출물과 검증 조건을 확인"


def parse_worktree_porcelain(text: str) -> list[Worktree]:
    worktrees: list[Worktree] = []
    for block in re.split(r"\n\s*\n", text.strip()):
        values: dict[str, str] = {}
        for line in block.splitlines():
            key, separator, value = line.partition(" ")
            if separator:
                values[key] = value.strip()
        path = values.get("worktree")
        if not path:
            continue
        branch = values.get("branch", "")
        if branch.startswith("refs/heads/"):
            branch = branch.removeprefix("refs/heads/")
        worktrees.append(Worktree(path=Path(path), branch=branch or "detached", head=values.get("HEAD", "unknown")))
    return worktrees


def load_worktrees(root: Path) -> list[Worktree]:
    try:
        result = subprocess.run(
            ["git", "-C", str(root), "worktree", "list", "--porcelain"],
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=3,
        )
        worktrees = parse_worktree_porcelain(result.stdout) if result.returncode == 0 else []
    except (OSError, subprocess.SubprocessError):
        worktrees = []

    root = root.resolve()
    if not any(item.path.resolve() == root for item in worktrees):
        worktrees.insert(0, Worktree(path=root, branch="current", head="unknown"))
    for worktree in worktrees:
        worktree.path = worktree.path.resolve()
        policy_path = worktree.path / ".codex" / "parallel-worktree.json"
        try:
            policy = json.loads(read_text(policy_path))
        except (OSError, json.JSONDecodeError):
            continue
        if isinstance(policy, dict) and policy.get("policyId") == "GP-PARALLEL-1":
            worktree.role = str(policy.get("role", "unknown"))
            worktree.module = str(policy.get("module") or "")
            worktree.policy_status = "ok"
    return worktrees


def parse_progress(path: Path) -> tuple[list[StageProgress], str, str, str, str]:
    try:
        data = json.loads(read_text(path))
    except (OSError, json.JSONDecodeError):
        return [], "미확인", "미확인", "warning", ""
    if not isinstance(data, dict):
        return [], "미확인", "미확인", "warning", ""
    stages = data.get("stages", [])
    parsed_stages: list[StageProgress] = []
    stage_states: list[str] = []
    test_states: list[str] = []
    for stage in stages if isinstance(stages, list) else []:
        if not isinstance(stage, dict):
            continue
        stage_status = str(stage.get("status", "미확인"))
        stage_states.append(stage_status)
        tests = stage.get("tests", []) if isinstance(stage, dict) else []
        counts: dict[str, int] = {}
        for test in tests if isinstance(tests, list) else []:
            if not isinstance(test, dict):
                continue
            state = test.get("state", test.get("status"))
            if isinstance(state, str):
                test_states.append(state)
                counts[state] = counts.get(state, 0) + 1
        evidence = stage.get("evidence", [])
        evidence_labels: list[str] = []
        if isinstance(evidence, list):
            for evidence_item in evidence:
                if isinstance(evidence_item, str):
                    evidence_labels.append(evidence_item)
                elif isinstance(evidence_item, dict):
                    path_value = evidence_item.get("path")
                    evidence_labels.append(str(path_value or evidence_item.get("claim") or evidence_item.get("note") or "근거 기록"))
        blocker = stage.get("blocker") or stage.get("blockedReason") or ""
        if not blocker:
            blocker = next(
                (str(test.get("blocker") or test.get("blockedReason")) for test in tests
                 if isinstance(test, dict) and (test.get("blocker") or test.get("blockedReason"))),
                "",
            )
        test_details: list[dict[str, str]] = []
        for test in tests if isinstance(tests, list) else []:
            if not isinstance(test, dict):
                continue
            test_details.append({
                "id": str(test.get("id", "미지정 test")),
                "status": str(test.get("state", test.get("status", "미확인"))),
                "pass": str(test.get("passCriteria", test.get("content", ""))),
                "command": str(test.get("command", test.get("runCommand", ""))),
            })
        next_items = _string_list(stage.get("next")) or _string_list(stage.get("remaining"))
        parsed_stages.append(
            StageProgress(
                stage_id=str(stage.get("id", "미확인")),
                title=str(stage.get("title", "제목 미확인")),
                status=stage_status,
                depends_on=[str(item) for item in stage.get("dependsOn", []) if isinstance(item, str)],
                owner=str(stage.get("owner", "")),
                evidence_count=len(evidence_labels),
                test_counts=counts,
                blocker=str(blocker),
                focus=_stage_focus(stage),
                input_output=str(stage.get("inputOutput", "")).strip(),
                preconditions=_string_list(stage.get("preconditions")),
                outputs=_string_list(stage.get("outputs")) or _string_list(stage.get("deliverable")),
                acceptance=_string_list(stage.get("acceptance")),
                next_step=" · ".join(next_items),
                tolerance_gate=str(stage.get("toleranceGate", stage.get("tolerance", ""))).strip(),
                evidence=evidence_labels,
                test_details=test_details,
            )
        )
    stage_text = ", ".join(f"{state} {stage_states.count(state)}" for state in dict.fromkeys(stage_states)) or "없음"
    test_text = ", ".join(f"{state} {test_states.count(state)}" for state in dict.fromkeys(test_states)) or "없음"
    physical_status = str(data.get("physicalModelValidation", ""))
    return parsed_stages, stage_text, test_text, "ok", physical_status


def progress_summary(path: Path) -> tuple[str, str, str, str]:
    _, stage_text, test_text, status, physical_status = parse_progress(path)
    return stage_text, test_text, status, physical_status


def load_physical_modules(model: ProjectModel) -> None:
    roots: list[tuple[Path, Worktree | None]] = [(model.root, next((item for item in model.worktrees if item.path == model.root), None))]
    roots.extend((item.path, item) for item in model.worktrees if item.path != model.root)
    for key, title in PHYSICAL_MODULES.items():
        candidates: list[tuple[int, int, Path, Worktree | None, list[Item]]] = []
        for source_root, worktree in roots:
            module_root = source_root / "Docs" / "PhysicalModels" / key
            documents: list[Item] = []
            for number, suffix, label in PLAN_FILES:
                path = module_root / f"{number}_{key}_{suffix}.md"
                if not path.is_file():
                    continue
                try:
                    content = read_text(path)
                except OSError as exc:
                    model.errors.append(f"{relative(model.root, path)}: {exc}")
                    continue
                state = extract_plan_status(content)
                headings = extract_headings(content)
                documents.append(
                    Item(
                        key=f"plan:{key}:{number}:{source_root}",
                        title=f"{number} · {label}",
                        kind="physical-plan",
                        path=path,
                        summary=f"{state} · {len(content.splitlines())}줄",
                        content=content,
                        metadata={
                            "module": key,
                            "plan_number": number,
                            "plan_label": label,
                            "state": state,
                            "headings": headings,
                            "stages": extract_plan_stage_ids(content),
                            "source_branch": worktree.branch if worktree else "main",
                        },
                    )
                )
            score = (len(documents), 1 if source_root == model.root else 0)
            if documents:
                candidates.append((score[0], score[1], source_root, worktree, documents))

        module = PhysicalModule(key=key, title=title)
        if candidates:
            _, _, source_root, worktree, documents = max(candidates, key=lambda item: (item[0], item[1]))
            module.documents = documents
            module.source_path = source_root
            module.source_branch = worktree.branch if worktree else "main"
            present = {item.metadata["plan_number"] for item in documents}
            module.missing_files = [number for number, _, _ in PLAN_FILES if number not in present]
            module.status = "ok" if not module.missing_files else "warning"
            states = [item.metadata["state"] for item in documents]
            module.plan_status = next((state for state in states if state not in {"[계획]", "미확인"}), states[0] if states else "미확인")
            all_stages = [stage for item in documents for stage in item.metadata.get("stages", [])]
            for item in model.worktrees:
                count = sum(1 for number, suffix, _ in PLAN_FILES if (item.path / "Docs" / "PhysicalModels" / key / f"{number}_{key}_{suffix}.md").is_file())
                module.coverage.append(f"{item.role or 'unknown'} / {item.branch}: {count}/{len(PLAN_FILES)}")
            progress_path = source_root / "Docs" / "PhysicalModels" / key / "progress.json"
            if progress_path.is_file():
                module.progress_path = progress_path
                module.stages, module.stage_summary, module.test_summary, module.progress_status, _ = parse_progress(progress_path)
            if not module.stages and all_stages:
                module.stages = [
                    StageProgress(stage_id=stage, title="문서에서 식별된 단계")
                    for stage in dict.fromkeys(all_stages)
                ]
            for stage in module.stages:
                record_path = source_root / "Docs" / "PhysicalModels" / key / "stage-records" / f"{stage.stage_id}.md"
                if not record_path.is_file():
                    continue
                try:
                    record_content = read_text(record_path)
                except OSError as exc:
                    model.errors.append(f"{relative(model.root, record_path)}: {exc}")
                    continue
                stage.record_path = record_path
                module.stage_records.append(
                    Item(
                        key=f"stage-record:{key}:{stage.stage_id}:{source_root}",
                        title=f"{stage.stage_id} · 구현 기록",
                        kind="stage-record",
                        path=record_path,
                        status="ok",
                        summary="핵심 개념·설계 / 트러블슈팅 / 테스트 / 커밋 근거",
                        content=record_content,
                        metadata={"module": key, "stage_id": stage.stage_id, "source_branch": module.source_branch},
                    )
                )
        model.physical_modules.append(module)


def load_model(root: Path) -> ProjectModel:
    model = ProjectModel(root=root.resolve())
    model.worktrees = load_worktrees(model.root)
    codex = model.root / ".codex"
    hooks_path = codex / "hooks.json"
    hook_path = codex / "hooks" / "gp_tactics_harness_hook.py"
    git_hook_path = model.root / ".githooks" / "pre-commit"
    policy_path = codex / "parallel-worktree.json"
    validation_path = model.root / "Docs" / "GJC_HARNESS_HOOK_VALIDATION.md"

    if policy_path.is_file():
        try:
            policy = json.loads(read_text(policy_path))
            if policy.get("policyId") == "GP-PARALLEL-1":
                model.policy_status = "ok"
                model.worktree_role = str(policy.get("role", "unknown"))
                model.hooks.append(
                    Item(
                        key="hook:parallel-policy",
                        title="parallel-worktree.json",
                        kind="worktree-policy",
                        path=policy_path,
                        summary=f"역할 {model.worktree_role} · 소유 경로 {len(policy.get('ownedPaths', []))}개",
                        content=json.dumps(policy, ensure_ascii=False, indent=2),
                        metadata=policy,
                    )
                )
        except (OSError, json.JSONDecodeError) as exc:
            model.policy_status = "warning"
            model.errors.append(f"parallel-worktree.json: {exc}")

    if hooks_path.is_file():
        try:
            config = json.loads(read_text(hooks_path))
            hook_groups = config.get("hooks", {})
            model.hook_events = list(hook_groups)
            model.config_status = "ok"
            for event_name, entries in hook_groups.items():
                command_count = sum(len(entry.get("hooks", [])) for entry in entries)
                model.hooks.append(
                    Item(
                        key=f"event:{event_name}",
                        title=event_name,
                        kind="hook-event",
                        path=hooks_path,
                        summary=f"{command_count}개 명령 훅 등록",
                        content=json.dumps(entries, ensure_ascii=False, indent=2),
                        metadata={"commands": command_count, "matcher": ", ".join(
                            str(entry.get("matcher", "")) for entry in entries
                        )},
                    )
                )
        except (OSError, json.JSONDecodeError) as exc:
            model.config_status = "warning"
            model.errors.append(f"hooks.json: {exc}")
    else:
        model.errors.append(".codex/hooks.json을 찾지 못했습니다.")

    if hook_path.is_file():
        try:
            hook_text = read_text(hook_path)
            model.protected_paths = extract_protected_paths(hook_text)
            model.hook_status = "ok"
            model.hooks.append(
                Item(
                    key="hook:implementation",
                    title="gp_tactics_harness_hook.py",
                    kind="hook-implementation",
                    path=hook_path,
                    summary=f"보호 경로 {len(model.protected_paths)}개 검사",
                    content=hook_text,
                    metadata={"protected": model.protected_paths},
                )
            )
        except OSError as exc:
            model.hook_status = "warning"
            model.errors.append(f"훅 소스: {exc}")
    else:
        model.errors.append("하네스 훅 소스를 찾지 못했습니다.")

    if git_hook_path.is_file():
        try:
            git_hook_text = read_text(git_hook_path)
            model.hooks.append(
                Item(
                    key="hook:git-pre-commit",
                    title=".githooks/pre-commit",
                    kind="hook-implementation",
                    path=git_hook_path,
                    summary="Git commit 직전 단계·검증 게이트 실행",
                    content=git_hook_text,
                    metadata={"gate": "GP-STAGE-COMMIT-GATE"},
                )
            )
        except OSError as exc:
            model.errors.append(f"Git pre-commit 훅: {exc}")

    post_commit_path = model.root / ".githooks" / "post-commit"
    if post_commit_path.is_file():
        model.hooks.append(
            Item(
                key="hook:git-post-commit",
                title=".githooks/post-commit",
                kind="hook-implementation",
                path=post_commit_path,
                summary="완료 커밋·하네스 데이터를 로컬 뷰어 경로에 게시",
                content=read_text(post_commit_path),
                metadata={"state_path": "Artifacts/HarnessLive/state.json"},
            )
        )

    skills_dir = codex / "skills"
    if skills_dir.is_dir():
        for skill_path in sorted(skills_dir.glob("*/SKILL.md")):
            try:
                text = read_text(skill_path)
            except OSError as exc:
                model.errors.append(f"{relative(model.root, skill_path)}: {exc}")
                continue
            metadata = parse_frontmatter(text)
            first_heading = next(
                (line.lstrip("# ").strip() for line in text.splitlines() if line.startswith("#")),
                skill_path.parent.name,
            )
            model.skills.append(
                Item(
                    key=f"skill:{skill_path.parent.name}",
                    title=metadata.get("name", skill_path.parent.name),
                    kind="skill",
                    path=skill_path,
                    summary=metadata.get("description", first_heading),
                    content=text,
                    metadata=metadata,
                )
            )

    document_paths = [
        model.root / "AGENTS.md",
        model.root / "Docs" / "README.md",
        model.root / "Docs" / "PROJECT_STATUS.md",
        model.root / "Docs" / "PROJECT_ROADMAP.md",
        model.root / "Docs" / "SENSOR_MODEL_IMPLEMENTATION_PLAN.md",
        model.root / "Docs" / "EXPERIMENT_PROTOCOL.md",
        model.root / "Docs" / "PARALLEL_DEVELOPMENT_CONVENTION.md",
        model.root / "Docs" / "Reports" / "WORKTREE_INTEGRATION_2026-10-18.md",
        validation_path,
    ]
    for document_path in document_paths:
        if not document_path.is_file():
            continue
        try:
            text = read_text(document_path)
        except OSError as exc:
            model.errors.append(f"{relative(model.root, document_path)}: {exc}")
            continue
        title = document_path.stem
        model.documents.append(
            Item(
                key=f"document:{relative(model.root, document_path)}",
                title=title,
                kind="document",
                path=document_path,
                summary=f"{len(text.splitlines())}줄",
                content=text,
            )
        )
    model.validation_status = "ok" if validation_path.is_file() else "missing"
    load_physical_modules(model)
    return model


class Visualizer(tk.Tk):
    def __init__(self, root: Path):
        super().__init__()
        self.root_path = root.resolve()
        self.model = load_model(self.root_path)
        self.item_by_id: dict[str, Item] = {}
        self.selected: Item | None = None
        self.search_var = tk.StringVar()
        self.status_var = tk.StringVar()
        self._configure_window()
        self._build_ui()
        self.refresh()

    def _configure_window(self) -> None:
        self.title(APP_TITLE)
        self.geometry("1360x820")
        self.minsize(1000, 650)
        self.configure(bg="#f5f7fa")
        self.bind("<Control-r>", lambda _event: self.refresh())
        self.bind("<Control-f>", lambda _event: self.search_entry.focus_set())

    def _build_ui(self) -> None:
        style = ttk.Style(self)
        try:
            style.theme_use("vista")
        except tk.TclError:
            pass
        style.configure("Title.TLabel", font=("Segoe UI", 18, "bold"))
        style.configure("Section.TLabel", font=("Segoe UI", 11, "bold"))
        style.configure("Status.TLabel", foreground="#475467")

        header = ttk.Frame(self, padding=(18, 14, 18, 8))
        header.pack(fill="x")
        ttk.Label(header, text="GP 하네스 시각화", style="Title.TLabel").pack(side="left")
        ttk.Label(header, text="훅·worktree·기준 문서·세 물리 모듈 계획의 현재 파일 상태를 읽어 표시합니다", style="Status.TLabel").pack(
            side="left", padx=(16, 0), pady=(5, 0)
        )
        ttk.Button(header, text="프로젝트 선택", command=self.choose_project).pack(side="right")
        ttk.Button(header, text="새로고침", command=self.refresh).pack(side="right", padx=(0, 8))

        toolbar = ttk.Frame(self, padding=(18, 0, 18, 8))
        toolbar.pack(fill="x")
        ttk.Label(toolbar, text="검색").pack(side="left")
        self.search_entry = ttk.Entry(toolbar, textvariable=self.search_var, width=42)
        self.search_entry.pack(side="left", padx=(8, 10))
        self.search_entry.bind("<KeyRelease>", lambda _event: self.refresh_inventory())
        ttk.Label(toolbar, textvariable=self.status_var, style="Status.TLabel").pack(side="right")

        self.notebook = ttk.Notebook(self)
        self.notebook.pack(fill="both", expand=True, padx=18, pady=(0, 12))
        self.graph_tab = ttk.Frame(self.notebook)
        self.module_tab = ttk.Frame(self.notebook)
        self.inventory_tab = ttk.Frame(self.notebook)
        self.notebook.add(self.graph_tab, text="관계 그래프")
        self.notebook.add(self.module_tab, text="물리 모듈 계획")
        self.notebook.add(self.inventory_tab, text="구성 요소")
        self._build_graph_tab()
        self._build_module_tab()
        self._build_inventory_tab()

        footer = ttk.Frame(self, padding=(18, 0, 18, 12))
        footer.pack(fill="x")
        ttk.Label(footer, text="Ctrl+R 새로고침 · Ctrl+F 검색 · 항목을 선택하면 원문을 확인합니다", style="Status.TLabel").pack(
            side="left"
        )

    def _build_graph_tab(self) -> None:
        frame = ttk.Frame(self.graph_tab)
        frame.pack(fill="both", expand=True)
        self.graph_canvas = tk.Canvas(frame, bg="#fbfcfe", highlightthickness=0)
        self.graph_canvas.pack(side="left", fill="both", expand=True)
        scrollbar = ttk.Scrollbar(frame, orient="vertical", command=self.graph_canvas.yview)
        scrollbar.pack(side="right", fill="y")
        self.graph_canvas.configure(yscrollcommand=scrollbar.set)
        self.graph_canvas.bind("<Button-1>", self.graph_click)

    def _build_module_tab(self) -> None:
        top = ttk.Frame(self.module_tab, padding=(10, 10, 10, 4))
        top.pack(fill="x")
        self.module_summary = ttk.Label(top, text="Noise · Divergence · Intensity 계획 문서와 진척 JSON을 함께 표시합니다", style="Status.TLabel")
        self.module_summary.pack(anchor="w")
        paned = ttk.PanedWindow(self.module_tab, orient="horizontal")
        paned.pack(fill="both", expand=True)
        left = ttk.Frame(paned, padding=(8, 8, 4, 8))
        right = ttk.Frame(paned, padding=(4, 8, 8, 8))
        paned.add(left, weight=1)
        paned.add(right, weight=2)
        self.module_tree = ttk.Treeview(left, columns=("status", "progress", "source", "plans"), show="tree headings", selectmode="browse")
        self.module_tree.heading("#0", text="모듈")
        self.module_tree.heading("status", text="상태")
        self.module_tree.heading("progress", text="진척")
        self.module_tree.heading("source", text="출처")
        self.module_tree.heading("plans", text="문서")
        self.module_tree.column("#0", width=150, minwidth=120)
        self.module_tree.column("status", width=85, minwidth=70)
        self.module_tree.column("progress", width=105, minwidth=85)
        self.module_tree.column("source", width=170, minwidth=120)
        self.module_tree.column("plans", width=60, minwidth=50)
        self.module_tree.pack(side="left", fill="both", expand=True)
        module_scroll = ttk.Scrollbar(left, orient="vertical", command=self.module_tree.yview)
        module_scroll.pack(side="right", fill="y")
        self.module_tree.configure(yscrollcommand=module_scroll.set)
        self.module_tree.bind("<<TreeviewSelect>>", self.module_selected)

        detail_header = ttk.Frame(right)
        detail_header.pack(fill="x")
        self.module_detail_title = ttk.Label(detail_header, text="모듈을 선택하세요", style="Section.TLabel")
        self.module_detail_title.pack(side="left")
        self.module_summary_button = ttk.Button(detail_header, text="모듈 요약", command=self.show_selected_module_summary, state="disabled")
        self.module_summary_button.pack(side="right", padx=(0, 6))
        self.module_open_button = ttk.Button(detail_header, text="04 계획 열기", command=self.open_module_plan, state="disabled")
        self.module_open_button.pack(side="right")
        ttk.Label(right, text="단계 의존성·진척 · 색상은 [계획]/[구현]/[검증]/[측정]/[보류] 상태를 나타냅니다", style="Status.TLabel").pack(anchor="w", pady=(8, 0))
        stage_frame = ttk.Frame(right)
        stage_frame.pack(fill="x", pady=(4, 0))
        self.stage_canvas = tk.Canvas(stage_frame, height=270, bg="#fbfcfe", highlightthickness=0)
        self.stage_canvas.pack(side="left", fill="x", expand=True)
        stage_scroll = ttk.Scrollbar(stage_frame, orient="vertical", command=self.stage_canvas.yview)
        stage_scroll.pack(side="right", fill="y")
        self.stage_canvas.configure(yscrollcommand=stage_scroll.set)
        self.module_detail = tk.Text(right, wrap="word", state="disabled", font=("Consolas", 10), padx=10, pady=10)
        self.module_detail.pack(fill="both", expand=True, pady=(8, 0))

    def _build_inventory_tab(self) -> None:
        paned = ttk.PanedWindow(self.inventory_tab, orient="horizontal")
        paned.pack(fill="both", expand=True)
        left = ttk.Frame(paned, padding=(8, 8, 4, 8))
        right = ttk.Frame(paned, padding=(4, 8, 8, 8))
        paned.add(left, weight=1)
        paned.add(right, weight=2)
        self.inventory = ttk.Treeview(left, columns=("type", "status"), show="tree headings", selectmode="browse")
        self.inventory.heading("#0", text="항목")
        self.inventory.heading("type", text="종류")
        self.inventory.heading("status", text="상태")
        self.inventory.column("#0", width=270, minwidth=180)
        self.inventory.column("type", width=110, minwidth=80)
        self.inventory.column("status", width=85, minwidth=70)
        self.inventory.pack(side="left", fill="both", expand=True)
        tree_scroll = ttk.Scrollbar(left, orient="vertical", command=self.inventory.yview)
        tree_scroll.pack(side="right", fill="y")
        self.inventory.configure(yscrollcommand=tree_scroll.set)
        self.inventory.bind("<<TreeviewSelect>>", self.inventory_selected)

        detail_header = ttk.Frame(right)
        detail_header.pack(fill="x")
        self.detail_title = ttk.Label(detail_header, text="항목을 선택하세요", style="Section.TLabel")
        self.detail_title.pack(side="left")
        self.open_button = ttk.Button(detail_header, text="파일 열기", command=self.open_selected, state="disabled")
        self.open_button.pack(side="right")
        self.detail_meta = ttk.Label(right, text="", style="Status.TLabel", wraplength=620)
        self.detail_meta.pack(fill="x", pady=(8, 8))
        self.detail_text = tk.Text(right, wrap="word", state="disabled", font=("Consolas", 10), padx=10, pady=10)
        self.detail_text.pack(fill="both", expand=True)

    def refresh(self) -> None:
        self.model = load_model(self.root_path)
        self.draw_graph()
        self.refresh_modules()
        self.refresh_inventory()
        stats = self.model.stats
        self.status_var.set(
            f"{self.root_path}  |  훅 {stats['hooks']} · 스킬 {stats['skills']} · 기준 문서 {stats['documents']} · "
            f"모듈 {stats['modules']} · 계획 {stats['plans']} · worktree {stats['worktrees']} · 보호 경로 {stats['protected']}"
        )

    def choose_project(self) -> None:
        selected = filedialog.askdirectory(initialdir=str(self.root_path), title="GP 프로젝트 폴더 선택")
        if selected:
            candidate = Path(selected)
            if not any((candidate / marker).exists() for marker in PROJECT_MARKERS):
                messagebox.showwarning(APP_TITLE, "GP.uproject 또는 .codex 폴더가 없는 경로입니다.")
                return
            self.root_path = candidate.resolve()
            self.refresh()

    def draw_graph(self) -> None:
        canvas = self.graph_canvas
        canvas.delete("all")
        width = max(canvas.winfo_width(), 900)
        center = width // 2
        nodes: dict[str, tuple[int, int, int, int, str]] = {}

        def node(key: str, label: str, subtitle: str, x: int, y: int, status: str = "ok", w: int = 220) -> None:
            h = 72
            color = STATUS_COLORS.get(status, STATUS_COLORS["warning"])
            canvas.create_rectangle(x - w // 2, y, x + w // 2, y + h, fill="#ffffff", outline=color, width=2, tags=("node", key))
            canvas.create_rectangle(x - w // 2, y, x - w // 2 + 7, y + h, fill=color, outline=color, tags=("node", key))
            canvas.create_text(x - w // 2 + 20, y + 23, text=label, anchor="w", font=("Segoe UI", 11, "bold"), fill="#101828", tags=("node", key))
            canvas.create_text(x - w // 2 + 20, y + 49, text=subtitle, anchor="w", font=("Segoe UI", 9), fill="#667085", tags=("node", key))
            nodes[key] = (x - w // 2, y, x + w // 2, y + h, key)

        def link(source: str, target: str) -> None:
            sx = (nodes[source][0] + nodes[source][2]) // 2
            sy = nodes[source][3]
            tx = (nodes[target][0] + nodes[target][2]) // 2
            ty = nodes[target][1]
            canvas.create_line(sx, sy, tx, ty, fill="#98a2b3", width=2, arrow=tk.LAST)

        node("project", "GP 프로젝트", relative(self.root_path, self.root_path), center, 30, "ok", 250)
        node("harness", "전술 하네스", f"{self.model.worktree_role} · SessionStart + PreToolUse", center, 155, self.model.config_status, 250)
        node("hook", "보호 훅 구현", f"보호 경로 {len(self.model.protected_paths)}개", center, 280, self.model.hook_status, 250)
        node("worktrees", "워크트리·역할", f"{len(self.model.worktrees)}개 checkout", center - 250, 420, "ok" if self.model.worktrees else "missing")
        node("modules", "물리 모듈 계획", f"{len(self.model.physical_modules)}개 · {sum(len(item.documents) for item in self.model.physical_modules)}개 문서", center + 250, 420, "ok" if self.model.physical_modules else "missing")
        node("skills", "스킬 모음", f"{len(self.model.skills)}개 SKILL.md", center - 250, 555, "ok" if self.model.skills else "missing")
        node("docs", "기준 문서", f"{len(self.model.documents)}개 문서", center + 250, 555, "ok" if self.model.documents else "missing")
        node("validation", "검증 기록", "GJC_HARNESS_HOOK_VALIDATION.md", center, 690, self.model.validation_status, 300)
        link("project", "harness")
        link("harness", "hook")
        link("hook", "worktrees")
        link("hook", "modules")
        link("worktrees", "skills")
        link("modules", "docs")
        link("docs", "validation")
        link("skills", "validation")

        canvas.create_text(20, 20, text="실행 시점 파일 관계", anchor="nw", fill="#475467", font=("Segoe UI", 10, "bold"))
        canvas.configure(scrollregion=(0, 0, width, 830))
        self.graph_nodes = nodes

    def graph_click(self, event: tk.Event) -> None:
        for key, (x1, y1, x2, y2, _) in getattr(self, "graph_nodes", {}).items():
            if x1 <= event.x <= x2 and y1 <= event.y <= y2:
                if key == "modules":
                    self.notebook.select(self.module_tab)
                    if self.model.physical_modules:
                        self.show_module(self.model.physical_modules[0])
                    return
                item = self._graph_item(key)
                if item:
                    self.notebook.select(self.inventory_tab)
                    self.show_item(item)
                return

    def _graph_item(self, key: str) -> Item | None:
        if key == "project":
            return Item("project", "GP 프로젝트", "project", self.root_path, summary=str(self.root_path), content="프로젝트 루트")
        if key == "harness":
            return next((item for item in self.model.hooks if item.kind == "hook-event"), None)
        if key == "hook":
            return next((item for item in self.model.hooks if item.kind == "hook-implementation"), None)
        if key == "worktrees":
            return Item(
                "worktrees",
                "워크트리·역할",
                "worktree",
                summary=f"{len(self.model.worktrees)}개 checkout",
                content="\n".join(
                    f"{item.role or 'unknown'} · {item.branch} · {item.path} · policy={item.policy_status}"
                    for item in self.model.worktrees
                ),
            )
        if key == "modules":
            return None
        if key == "skills":
            return self.model.skills[0] if self.model.skills else None
        if key == "docs":
            return self.model.documents[0] if self.model.documents else None
        if key == "validation":
            return next((item for item in self.model.documents if "HARNESS_HOOK" in item.title), None)
        return None

    def refresh_modules(self) -> None:
        if not hasattr(self, "module_tree"):
            return
        self.module_tree.delete(*self.module_tree.get_children())
        self.module_by_id: dict[str, PhysicalModule] = {}
        for module in self.model.physical_modules:
            item_id = f"module:{module.key}"
            self.module_by_id[item_id] = module
            source = module.source_branch
            status = STATUS_LABELS.get(module.status, module.status)
            plans = f"{len(module.documents)}/{len(PLAN_FILES)}"
            self.module_tree.insert(
                "", "end", iid=item_id, text=module.title,
                values=(status, self._module_progress_label(module), source, plans),
            )
        self.module_summary.configure(
            text=(
                f"계획 문서 {sum(len(item.documents) for item in self.model.physical_modules)}개 · "
                f"worktree coverage는 각 모듈 상세에서 확인 · progress.json의 test 상태는 물리 검증 완료로 승격하지 않음"
            )
        )

    @staticmethod
    def _module_progress_label(module: PhysicalModule) -> str:
        if not module.stages:
            return "미확인"
        settled = sum(stage.status in {"[검증]", "[측정]"} for stage in module.stages)
        passed = sum(stage.test_counts.get("passed", 0) for stage in module.stages)
        total = sum(stage.test_total for stage in module.stages)
        return f"단계 {settled}/{len(module.stages)} · 시험 {passed}/{total}"

    def module_selected(self, _event: tk.Event) -> None:
        selection = self.module_tree.selection()
        if selection and selection[0] in self.module_by_id:
            self.show_module(self.module_by_id[selection[0]])

    def show_module(self, module: PhysicalModule) -> None:
        self.module_detail_title.configure(text=f"{module.title} · {module.plan_status}")
        self.draw_stage_graph(module)
        lines = [
            f"상태: {STATUS_LABELS.get(module.status, module.status)}",
            f"선택한 문서 출처: {module.source_branch} ({module.source_path or '없음'})",
            f"계획 파일: {len(module.documents)}/{len(PLAN_FILES)}",
            f"표시 진척: {self._module_progress_label(module)}",
        ]
        if module.missing_files:
            lines.append(f"누락 번호: {', '.join(module.missing_files)}")
        lines.append("")
        lines.append("계획 문서")
        for document in module.documents:
            state = document.metadata.get("state", "미확인")
            lines.append(f"  {state} {document.title}: {relative(self.root_path, document.path)}")
        lines.extend(("", "워크트리별 문서 coverage"))
        lines.extend(f"  {entry}" for entry in module.coverage)
        lines.extend(("", f"단계 구현 기록: {len(module.stage_records)}/{len(module.stages)}"))
        lines.extend(f"  {relative(self.root_path, record.path)}" for record in module.stage_records)
        lines.extend(("", f"진척 단계: {module.stage_summary or '미확인'}", f"시험 상태: {module.test_summary or '미확인'}"))
        if module.stages:
            lines.extend(("", "단계별 세부 상태"))
            for stage in module.stages:
                lines.append(
                    f"  {stage.stage_id} · {stage.status} · 시험 {stage.test_label} · 근거 {stage.evidence_count}개"
                )
                if stage.blocker:
                    lines.append(f"    blocker: {stage.blocker}")
        lines.extend(("", "주의: 계획·도구 검사와 HTML 생성은 physical model 구현·통계·성능 검증이 아니다."))
        self.module_detail.configure(state="normal")
        self.module_detail.delete("1.0", "end")
        self.module_detail.insert("1.0", "\n".join(lines))
        self.module_detail.configure(state="disabled")
        plan = next((item for item in module.documents if item.metadata.get("plan_number") == "04"), None)
        self.selected_module = module
        self.module_summary_button.configure(state="normal")
        self.module_open_button.configure(state="normal" if plan and plan.path and plan.path.exists() else "disabled")

    def show_selected_module_summary(self) -> None:
        module = getattr(self, "selected_module", None)
        if module:
            self.show_module(module)

    def show_stage(self, module: PhysicalModule, stage: StageProgress) -> None:
        self.selected_module = module
        self.module_detail_title.configure(text=f"{module.title} · {stage.stage_id} · 작업 상세")
        lines = [
            f"상태: {stage.status}",
            f"담당: {stage.owner or '미기록'}",
            f"핵심 주제: {stage.focus}",
        ]
        if stage.input_output:
            lines.extend(("", "입력 → 출력", f"  {stage.input_output}"))
        if stage.preconditions:
            lines.extend(("", "선행 조건", *(f"  - {item}" for item in stage.preconditions)))
        if stage.outputs:
            lines.extend(("", "수행 후 산출물", *(f"  - {item}" for item in stage.outputs)))
        if stage.acceptance:
            lines.extend(("", "완료·수용 기준", *(f"  - {item}" for item in stage.acceptance)))
        lines.extend(("", "자동화 테스트", f"  {stage.test_label}"))
        for test in stage.test_details:
            lines.append(f"  - {test['id']} · {test['status']}")
            if test["pass"]:
                lines.append(f"    판정: {test['pass']}")
            if test["command"]:
                lines.append(f"    실행: {test['command']}")
        if stage.evidence:
            lines.extend(("", "근거", *(f"  - {item}" for item in stage.evidence)))
        if stage.tolerance_gate:
            lines.extend(("", "허용오차·판정 게이트", f"  {stage.tolerance_gate}"))
        if stage.next_step:
            lines.extend(("", "다음 작업", f"  {stage.next_step}"))
        if stage.blocker:
            lines.extend(("", "차단·미결정", f"  {stage.blocker}"))
        lines.extend(("", f"구현 기록: {relative(self.root_path, stage.record_path) if stage.record_path else '아직 없음'}"))
        self.module_detail.configure(state="normal")
        self.module_detail.delete("1.0", "end")
        self.module_detail.insert("1.0", "\n".join(lines))
        self.module_detail.configure(state="disabled")
        self.module_summary_button.configure(state="normal")
        plan = next((item for item in module.documents if item.metadata.get("plan_number") == "04"), None)
        self.module_open_button.configure(state="normal" if plan and plan.path and plan.path.exists() else "disabled")

    def draw_stage_graph(self, module: PhysicalModule) -> None:
        canvas = self.stage_canvas
        canvas.delete("all")
        stages = module.stages
        if not stages:
            canvas.create_text(16, 20, text="progress.json에서 단계 자료를 읽지 못했습니다.", anchor="nw", fill="#667085")
            canvas.configure(scrollregion=(0, 0, max(canvas.winfo_width(), 700), 60))
            return

        width = max(canvas.winfo_width(), 700)
        node_height = 54
        gap = 22
        left = 18
        right = width - 18
        positions: dict[str, tuple[int, int, int, int]] = {}
        for index, stage in enumerate(stages):
            top = 12 + index * (node_height + gap)
            bottom = top + node_height
            positions[stage.stage_id] = (left, top, right, bottom)

        for stage in stages:
            x1, y1, x2, y2 = positions[stage.stage_id]
            for dependency in stage.depends_on:
                if dependency not in positions:
                    continue
                dx1, dy1, dx2, dy2 = positions[dependency]
                canvas.create_line(
                    (dx1 + dx2) // 2, dy2, (x1 + x2) // 2, y1,
                    fill="#94a3b8", width=2, arrow=tk.LAST,
                )

        for stage in stages:
            x1, y1, x2, y2 = positions[stage.stage_id]
            fill = DESIGN_STATUS_COLORS.get(stage.status, DESIGN_STATUS_COLORS["미확인"])
            tag = f"stage-node:{module.key}:{stage.stage_id}"
            canvas.create_rectangle(x1, y1, x2, y2, fill=fill, outline="#64748b", width=1, tags=(tag,))
            canvas.create_text(x1 + 12, y1 + 17, text=f"{stage.stage_id} · {stage.title}", anchor="w", fill="#111827", font=("Segoe UI", 10, "bold"), tags=(tag,))
            canvas.create_text(
                x1 + 12, y1 + 39,
                text=f"핵심: {self._short_text(stage.focus, 72)} · {stage.status} · {stage.test_label}",
                anchor="w", fill="#475569", font=("Segoe UI", 9), tags=(tag,),
            )
            canvas.tag_bind(tag, "<Button-1>", lambda _event, selected=stage: self.show_stage(module, selected))
        canvas.configure(scrollregion=(0, 0, width, 12 + len(stages) * (node_height + gap)))

    @staticmethod
    def _short_text(value: str, limit: int) -> str:
        normalized = " ".join(value.split())
        return normalized if len(normalized) <= limit else normalized[: limit - 1] + "…"

    def open_module_plan(self) -> None:
        module = getattr(self, "selected_module", None)
        if not module:
            return
        plan = next((item for item in module.documents if item.metadata.get("plan_number") == "04"), None)
        if plan and plan.path and plan.path.exists():
            try:
                os.startfile(str(plan.path))  # type: ignore[attr-defined]
            except AttributeError:
                subprocess.Popen(["xdg-open", str(plan.path)])

    def refresh_inventory(self) -> None:
        if not hasattr(self, "inventory"):
            return
        query = self.search_var.get().strip().lower()
        self.inventory.delete(*self.inventory.get_children())
        self.item_by_id.clear()
        groups = [
            ("hooks", "훅", self.model.hooks),
            ("skills", "스킬", self.model.skills),
            ("documents", "기준 문서", self.model.documents),
            ("plans", "물리 모듈 계획", [document for module in self.model.physical_modules for document in module.documents]),
            ("stage-records", "단계 구현 기록", [record for module in self.model.physical_modules for record in module.stage_records]),
        ]
        for group_id, label, items in groups:
            visible = [item for item in items if not query or self._matches(item, query)]
            if not visible:
                continue
            parent = self.inventory.insert("", "end", iid=group_id, text=label, values=(f"{len(visible)}개", ""), open=True)
            for index, item in enumerate(visible):
                item_id = f"{group_id}:{index}"
                self.item_by_id[item_id] = item
                self.inventory.insert(parent, "end", iid=item_id, text=item.title, values=(self._kind_label(item.kind), STATUS_LABELS[item.status]))

    @staticmethod
    def _matches(item: Item, query: str) -> bool:
        haystack = " ".join((item.title, item.kind, item.summary, item.content)).lower()
        return query in haystack

    @staticmethod
    def _kind_label(kind: str) -> str:
        return {
            "hook-event": "이벤트",
            "hook-implementation": "구현",
            "skill": "SKILL.md",
            "document": "문서",
            "physical-plan": "물리 계획",
            "stage-record": "단계 기록",
            "worktree": "worktree",
        }.get(kind, kind)

    def inventory_selected(self, _event: tk.Event) -> None:
        selection = self.inventory.selection()
        if selection and selection[0] in self.item_by_id:
            self.show_item(self.item_by_id[selection[0]])

    def show_item(self, item: Item) -> None:
        self.selected = item
        self.detail_title.configure(text=item.title)
        path_text = relative(self.root_path, item.path) if item.path else "경로 없음"
        metadata = f"종류: {self._kind_label(item.kind)}  |  상태: {STATUS_LABELS[item.status]}  |  경로: {path_text}\n{item.summary}"
        if item.metadata.get("matcher"):
            metadata += f"\nmatcher: {item.metadata['matcher']}"
        self.detail_meta.configure(text=metadata)
        self.detail_text.configure(state="normal")
        self.detail_text.delete("1.0", "end")
        self.detail_text.insert("1.0", item.content or item.summary)
        self.detail_text.configure(state="disabled")
        self.open_button.configure(state="normal" if item.path and item.path.exists() else "disabled")

    def open_selected(self) -> None:
        if not self.selected or not self.selected.path or not self.selected.path.exists():
            return
        try:
            os.startfile(str(self.selected.path))  # type: ignore[attr-defined]
        except AttributeError:
            subprocess.Popen(["xdg-open", str(self.selected.path)])


def self_test(root: Path) -> None:
    model = load_model(root)
    assert model.config_status == "ok", "hooks.json 파싱 실패"
    assert model.hook_status == "ok", "하네스 훅 탐색 실패"
    assert any(item.title == ".githooks/pre-commit" for item in model.hooks), "Git pre-commit 훅 누락"
    assert model.policy_status == "ok", "worktree policy 파싱 실패"
    assert model.worktree_role != "unknown", "worktree role 누락"
    assert "SessionStart" in model.hook_events, "SessionStart 훅 누락"
    assert "PreToolUse" in model.hook_events, "PreToolUse 훅 누락"
    assert model.skills, "스킬을 찾지 못함"
    assert ".codex/config.toml" in model.protected_paths, "보호 경로 추출 실패"
    assert model.validation_status == "ok", "검증 문서 누락"
    assert len(model.worktrees) >= 1, "worktree 목록을 읽지 못함"
    assert {module.key for module in model.physical_modules} == set(PHYSICAL_MODULES), "물리 모듈 계획 누락"
    for module in model.physical_modules:
        assert len(module.documents) >= 3, f"{module.key} 계획 문서가 부족함"
        assert any(document.metadata.get("plan_number") == "04" for document in module.documents), f"{module.key} 통합 계획 누락"
    print(
        f"self-test passed: hooks={len(model.hooks)}, skills={len(model.skills)}, "
        f"documents={len(model.documents)}, modules={len(model.physical_modules)}, "
        f"plans={sum(len(module.documents) for module in model.physical_modules)}, "
        f"worktrees={len(model.worktrees)}, protected={len(model.protected_paths)}"
    )


def main(argv: Iterable[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=APP_TITLE)
    parser.add_argument("--root", type=Path, help="GP 프로젝트 루트")
    parser.add_argument("--self-test", action="store_true", help="GUI 없이 모델 로딩 검사")
    args = parser.parse_args(list(argv) if argv is not None else None)
    root = (args.root.resolve() if args.root else find_root())
    if root is None:
        parser.error("GP.uproject 또는 .codex 폴더를 찾지 못했습니다. --root를 지정하세요.")
    if args.self_test:
        self_test(root)
        return 0
    app = Visualizer(root)
    app.mainloop()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
