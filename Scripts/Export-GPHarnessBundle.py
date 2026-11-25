"""Build an offline, relocatable harness inspection bundle from the working tree."""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import re
import shutil
import subprocess
import sys
import zipfile
from datetime import datetime, timedelta, timezone
from pathlib import Path


SCRIPT_DIR = Path(__file__).resolve().parent
CORE_FILES = (
    "AGENTS.md", "GP.uproject", ".gitignore", ".codex/config.toml", ".codex/hooks.json",
    ".codex/hooks/gp_tactics_harness_hook.py", ".codex/parallel-worktree.json",
    ".githooks/pre-commit", ".githooks/post-commit", "Scripts/GPHarnessVisualizer.py",
    "Scripts/Run-GPHarnessVisualizer.cmd", "Scripts/test_gp_harness_visualizer.py",
    "Scripts/test_gp_tactics_harness_hook.py", "Scripts/Export-GPHarnessBundle.py",
    "Scripts/GPHarnessBundleViewer.html", "Scripts/test_gp_harness_bundle.py",
    "Scripts/Sync-GPHarnessLive.py", "Scripts/test_gp_harness_live.py",
    "Config/DefaultRGLUnified.ini", "Plugins/RGLUnreal/README.md",
)
CORE_DOCS = (
    "README.md", "MATERIAL_ARCHIVE.md", "PROJECT_STATUS.md", "PROJECT_ROADMAP.md",
    "SENSOR_MODEL_IMPLEMENTATION_PLAN.md", "EXPERIMENT_PROTOCOL.md",
    "PARALLEL_DEVELOPMENT_CONVENTION.md", "PROJECT_TACTICS_SOURCE.md",
    "GJC_HARNESS_HOOK_VALIDATION.md", "HARNESS_SHARE_GUIDE.md", "ROS2_RVIZ2_ENVIRONMENT.md",
    "INITIAL_STAGE_REPORT_DRAFT.md", "RGL_LIDAR_SENSOR_COMPONENT.md",
    "RGLSceneMeshRegistration.md", "RGL_Multi_Lidar_Initial_Testbed.md",
)


def git_text(root: Path, *args: str) -> str:
    try:
        result = subprocess.run(["git", "-C", str(root), *args], capture_output=True,
                                text=True, encoding="utf-8", errors="replace", timeout=8)
        return result.stdout.strip() if result.returncode == 0 else ""
    except (OSError, subprocess.SubprocessError):
        return ""


def category(path: str) -> str:
    if path.startswith((".codex/hooks", ".githooks/")):
        return "훅"
    if path.startswith(".codex/skills/"):
        return "스킬"
    if path.startswith("Docs/References/"):
        return "논문·인용"
    if path.startswith("Docs/PhysicalModels/"):
        return "모듈·진척"
    if path.startswith("Scripts/"):
        return "시각화·검사"
    if path.startswith("Plugins/"):
        return "연결 소스"
    return "공통 계약·설정"


def collect_files(root: Path) -> list[Path]:
    paths = {root / name for name in CORE_FILES}
    paths.update(root / "Docs" / name for name in CORE_DOCS)
    paths.add(root / "Docs/Reports/WORKTREE_INTEGRATION_2026-10-18.md")
    paths.add(root / "Docs/Reports/BEAM_DIVERGENCE_CHECKPOINT_2026-11-22.md")
    for directory, extensions in (
        (".codex/skills", {".md", ".yaml", ".yml"}),
        ("Docs/PhysicalModels", {".md", ".json", ".py", ".html"}),
        ("Docs/References/Papers", {".md", ".json", ".bib"}),
    ):
        paths.update(path for path in (root / directory).rglob("*")
                     if path.is_file() and path.suffix.lower() in extensions
                     and "__pycache__" not in path.parts)
    missing = [str(path.relative_to(root)) for path in paths if not path.is_file()]
    if missing:
        raise ValueError("Required harness files missing: " + ", ".join(sorted(missing)))
    return sorted(paths, key=lambda path: path.relative_to(root).as_posix())


def load_visualizer(root: Path):
    spec = importlib.util.spec_from_file_location("gp_bundle_visualizer", root / "Scripts/GPHarnessVisualizer.py")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


def make_payload(root: Path, files: list[Path]) -> dict:
    visualizer = load_visualizer(root)
    model = visualizer.load_model(root)
    documents = []
    for path in files:
        relative = path.relative_to(root).as_posix()
        content = path.read_text(encoding="utf-8-sig", errors="replace")
        heading = next((line.lstrip("# ") for line in content.splitlines() if line.startswith("# ")), path.name)
        documents.append({"path": relative, "title": heading, "category": category(relative), "content": content})
    modules = []
    for module in model.physical_modules:
        path = root / "Docs/PhysicalModels" / module.key / "progress.json"
        progress = json.loads(path.read_text(encoding="utf-8"))
        modules.append({"id": module.key, "title": module.title, "progressPath": path.relative_to(root).as_posix(),
                        "stages": progress["stages"], "stageSummary": module.stage_summary,
                        "testSummary": module.test_summary,
                        "plans": [item.path.relative_to(root).as_posix() for item in module.documents]})
    hooks = json.loads((root / ".codex/hooks.json").read_text(encoding="utf-8"))
    papers = json.loads((root / "Docs/References/Papers/catalog.json").read_text(encoding="utf-8"))
    citations = json.loads((root / "Docs/References/Papers/implementation-citation-map.json").read_text(encoding="utf-8"))
    changed = git_text(root, "status", "--porcelain=v1")
    return {
        "title": "GP Harness Explorer", "schemaVersion": 1,
        "createdAt": datetime.now(timezone(timedelta(hours=9), "Asia/Seoul")).isoformat(timespec="seconds"),
        "commit": git_text(root, "rev-parse", "HEAD") or "unknown",
        "branch": git_text(root, "branch", "--show-current") or "unknown",
        "snapshotKind": "working-tree", "hasUncommittedChanges": bool(changed),
        "files": documents, "modules": modules, "hookEvents": hooks.get("hooks", {}),
        "skills": [{"title": item.title, "summary": item.summary, "path": item.path.relative_to(root).as_posix()}
                   for item in model.skills],
        "protectedPaths": model.protected_paths,
        "policy": json.loads((root / ".codex/parallel-worktree.json").read_text(encoding="utf-8")),
        "worktrees": [{"branch": item.branch, "role": item.role, "head": item.head,
                        "location": "원본 프로젝트" if item.path == root else "출처 worktree"}
                       for item in model.worktrees],
        "papers": papers["papers"], "citations": citations["entries"],
        "limitations": [
            "조회 화면은 내보낸 작업 트리의 스냅샷입니다. 현재 PC에서 Codex 훅이 연결·실행됐다는 판정이 아닙니다.",
            "훅은 명령·경로 분석에 기반합니다. 변수·별칭·복합 명령을 완전히 해석하는 보안 경계가 아닙니다.",
            "단계 커밋 게이트는 기록된 상태를 검사하며 UE/GPU/ROS 시험을 자동 실행하지 않습니다.",
            "현재 검사기에는 Git 인덱스 조회 시 경로를 소문자로 만드는 문제와 변경 파일 전체의 stage 연결을 검사하지 못하는 한계가 있습니다.",
            "논문 PDF·native 바이너리·Unreal asset·Git 이력·개인 런타임/대화 로그는 포함하지 않았습니다. 논문 서지·인용 추적 기록은 포함합니다.",
        ],
    }


def render_html(payload: dict, template: Path) -> str:
    # JSON is data, never markup; escaping '<' prevents embedded closing script tags.
    serialized = json.dumps(payload, ensure_ascii=False).replace("<", "\\u003c").replace("\u2028", "\\u2028").replace("\u2029", "\\u2029")
    text = template.read_text(encoding="utf-8")
    if text.count("__GP_HARNESS_PAYLOAD__") != 1:
        raise ValueError("Viewer template must contain exactly one payload marker")
    return text.replace("__GP_HARNESS_PAYLOAD__", serialized)


def build_bundle(root: Path, output: Path) -> dict:
    root, output = root.resolve(), output.resolve()
    if output.exists():
        raise ValueError("Refusing to overwrite bundle directory: " + str(output))
    files = collect_files(root)
    payload = make_payload(root, files)
    output.mkdir(parents=True)
    records = []
    for source in files:
        relative = source.relative_to(root)
        destination = output / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, destination)
        content = destination.read_bytes()
        records.append({"path": relative.as_posix(), "sizeBytes": len(content), "sha256": hashlib.sha256(content).hexdigest()})
    (output / "HarnessViewer.html").write_text(render_html(payload, root / "Scripts/GPHarnessBundleViewer.html"), encoding="utf-8")
    (output / "START_HARNESS.cmd").write_bytes(b'@echo off\r\nstart "" "%~dp0HarnessViewer.html"\r\n')
    readme = """GP 하네스 공유 패키지

1. ZIP을 원하는 폴더에 모두 압축 해제합니다.
2. START_HARNESS.cmd를 더블클릭합니다. 또는 HarnessViewer.html을 직접 엽니다.
3. 첫 화면에서 구조를 확인하고, 카드를 눌러 실제 설정·훅·스킬 원문을 읽습니다.
   모듈 탭은 단계·의존성·시험, 논문 탭은 계획으로 연결한 근거를 보여줍니다.

기본 뷰어는 브라우저만 필요합니다. Python, Git, Codex, Unreal, 인터넷, 서버가 필요하지 않습니다.
파일이 HTML에 함께 들어 있으므로 로컬 파일 보안 정책에 의존하는 fetch 요청도 없습니다.
원문 파일을 바꿔도 HTML은 자동 갱신되지 않습니다. 원본 프로젝트에서 exporter를 다시 실행하세요.

기존 Python 시각화 도구도 Scripts/GPHarnessVisualizer.py와 Run-GPHarnessVisualizer.cmd에 포함했습니다.
Python 3.10 이상과 Tkinter가 있는 환경에서 실행하며 Git이 없어도 포함한 자료를 조회할 수 있습니다.
기본 브라우저 뷰어의 모듈·문서 보기는 해당 Python 도구가 읽는 동일한 실제 파일로 구성했습니다.

이 패키지는 작업 트리의 미커밋 변경을 포함한 조회용 스냅샷입니다.
manifest.json에 원본 commit·branch, 생성 시각, 포함 파일별 SHA-256과 제외 범위를 기록했습니다.
Codex 훅 설치, Git hooksPath 설정, MCP 접속 또는 센서 실험을 자동 실행하지 않습니다.
설정에 기록된 로컬 MCP 주소·경로는 원본 프로젝트의 기록이며 공유 PC에서 작동한다는 뜻이 아닙니다.
현재 구현의 제한과 과거 검증 기록은 뷰어의 '구조' 탭과 실제 기준 문서에서 구분해 확인하세요.

포함: 실제 하네스 설정·훅·7개 스킬, AGENTS와 공통 문서, 세 모듈 01/02/03/04·progress·도구,
      문헌 서지·구현 인용 추적, 원래 시각화 프로그램·검사 코드, 오프라인 뷰어·내보내기 소스.
제외: .git 이력·Git 개인 설정, Codex/GJC 런타임·대화 로그, asset·native DLL, 논문 원문 PDF,
      센서 런타임 전체 소스·빌드/실험 생성물. 원문 논문 PDF는 각 서지 카드의 외부 출처로 안내합니다.
문서에 기록된 미포함 소스·원문 PDF 경로는 원본 프로젝트의 참조 경로로 보존했습니다.

원본에서 재생성:
  python -B Scripts/Export-GPHarnessBundle.py --output <새_폴더> --zip <새_ZIP_경로>
"""
    (output / "README_FIRST.txt").write_text(readme, encoding="utf-8-sig")
    manifest = {"schemaVersion": 1, "createdAt": payload["createdAt"], "sourceCommit": payload["commit"],
                "sourceBranch": payload["branch"], "snapshotKind": payload["snapshotKind"],
                "hasUncommittedChanges": payload["hasUncommittedChanges"], "files": records,
                "excluded": ["Git history/config", "Codex/GJC runtime and chat logs", "assets and native binaries",
                             "paper full-text PDFs", "full sensor runtime source", "build/experiment outputs"],
                "entryPoint": "START_HARNESS.cmd", "viewer": "HarnessViewer.html"}
    for name in ("HarnessViewer.html", "START_HARNESS.cmd", "README_FIRST.txt"):
        content = (output / name).read_bytes()
        manifest["files"].append({"path": name, "sizeBytes": len(content), "sha256": hashlib.sha256(content).hexdigest(), "generated": True})
    (output / "manifest.json").write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    return manifest


def make_zip(directory: Path, destination: Path) -> None:
    if destination.exists():
        raise ValueError("Refusing to overwrite ZIP: " + str(destination))
    with zipfile.ZipFile(destination, "x", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for path in sorted(directory.rglob("*")):
            if path.is_file():
                archive.write(path, (Path(directory.name) / path.relative_to(directory)).as_posix())


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=SCRIPT_DIR.parent)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--zip", type=Path)
    args = parser.parse_args()
    manifest = build_bundle(args.root, args.output)
    if args.zip:
        make_zip(args.output, args.zip)
    print(json.dumps({"files": len(manifest["files"]), "output": str(args.output), "zip": str(args.zip)}, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
