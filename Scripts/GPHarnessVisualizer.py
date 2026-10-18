"""GP 하네스·훅·스킬 구조를 읽어 시각화하는 표준 라이브러리 GUI.

실행:
    python Scripts/GPHarnessVisualizer.py
    python Scripts/GPHarnessVisualizer.py --self-test

외부 패키지 없이 tkinter로 동작하며, 화면에 표시하는 내용은 실행 시점의
.codex/hooks.json, 훅 소스, 스킬 파일과 주요 문서에서 직접 읽는다.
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
STATUS_LABELS = {
    "ok": "정상",
    "warning": "확인 필요",
    "missing": "없음",
}
STATUS_COLORS = {"ok": "#16803c", "warning": "#a15c00", "missing": "#b42318"}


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
class ProjectModel:
    root: Path
    hooks: list[Item] = field(default_factory=list)
    skills: list[Item] = field(default_factory=list)
    documents: list[Item] = field(default_factory=list)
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
        return self.hooks + self.skills + self.documents

    @property
    def stats(self) -> dict[str, int]:
        return {
            "hooks": len(self.hooks),
            "skills": len(self.skills),
            "documents": len(self.documents),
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


def load_model(root: Path) -> ProjectModel:
    model = ProjectModel(root=root.resolve())
    codex = model.root / ".codex"
    hooks_path = codex / "hooks.json"
    hook_path = codex / "hooks" / "gp_tactics_harness_hook.py"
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
        model.root / "Docs" / "PROJECT_STATUS.md",
        model.root / "Docs" / "PROJECT_ROADMAP.md",
        model.root / "Docs" / "SENSOR_MODEL_IMPLEMENTATION_PLAN.md",
        model.root / "Docs" / "EXPERIMENT_PROTOCOL.md",
        model.root / "Docs" / "PARALLEL_DEVELOPMENT_CONVENTION.md",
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
        ttk.Label(header, text="훅·스킬·기준 문서의 현재 파일 상태를 읽어 표시합니다", style="Status.TLabel").pack(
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
        self.inventory_tab = ttk.Frame(self.notebook)
        self.notebook.add(self.graph_tab, text="관계 그래프")
        self.notebook.add(self.inventory_tab, text="구성 요소")
        self._build_graph_tab()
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
        self.refresh_inventory()
        stats = self.model.stats
        self.status_var.set(
            f"{self.root_path}  |  훅 {stats['hooks']} · 스킬 {stats['skills']} · 문서 {stats['documents']} · 보호 경로 {stats['protected']}"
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
        node("skills", "스킬 모음", f"{len(self.model.skills)}개 SKILL.md", center - 250, 420, "ok" if self.model.skills else "missing")
        node("docs", "기준 문서", f"{len(self.model.documents)}개 문서", center + 250, 420, "ok" if self.model.documents else "missing")
        node("validation", "검증 기록", "GJC_HARNESS_HOOK_VALIDATION.md", center, 555, self.model.validation_status, 300)
        link("project", "harness")
        link("harness", "hook")
        link("hook", "skills")
        link("hook", "docs")
        link("docs", "validation")
        link("skills", "validation")

        canvas.create_text(20, 20, text="실행 시점 파일 관계", anchor="nw", fill="#475467", font=("Segoe UI", 10, "bold"))
        canvas.configure(scrollregion=(0, 0, width, 700))
        self.graph_nodes = nodes

    def graph_click(self, event: tk.Event) -> None:
        for key, (x1, y1, x2, y2, _) in getattr(self, "graph_nodes", {}).items():
            if x1 <= event.x <= x2 and y1 <= event.y <= y2:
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
        if key == "skills":
            return self.model.skills[0] if self.model.skills else None
        if key == "docs":
            return self.model.documents[0] if self.model.documents else None
        if key == "validation":
            return next((item for item in self.model.documents if "HARNESS_HOOK" in item.title), None)
        return None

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
        return {"hook-event": "이벤트", "hook-implementation": "구현", "skill": "SKILL.md", "document": "문서"}.get(kind, kind)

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
    assert model.policy_status == "ok", "worktree policy 파싱 실패"
    assert model.worktree_role != "unknown", "worktree role 누락"
    assert "SessionStart" in model.hook_events, "SessionStart 훅 누락"
    assert "PreToolUse" in model.hook_events, "PreToolUse 훅 누락"
    assert model.skills, "스킬을 찾지 못함"
    assert ".codex/config.toml" in model.protected_paths, "보호 경로 추출 실패"
    assert model.validation_status == "ok", "검증 문서 누락"
    print(
        f"self-test passed: hooks={len(model.hooks)}, skills={len(model.skills)}, "
        f"documents={len(model.documents)}, protected={len(model.protected_paths)}"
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
