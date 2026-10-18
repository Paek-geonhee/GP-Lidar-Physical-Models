#!/usr/bin/env python3
"""Read-only Noise progress validator and self-contained HTML/SVG renderer."""
from __future__ import annotations

import argparse
import html
import json
import subprocess
import sys
from pathlib import Path
from typing import Any

SCRIPT_DIR = Path(__file__).resolve().parent
MODULE_ROOT = SCRIPT_DIR.parent.resolve()
WORKTREE_ROOT = MODULE_ROOT.parents[2].resolve()
DATA_FILE = MODULE_ROOT / "progress.json"
DESIGN_STATES = {"[계획]", "[구현]", "[검증]", "[측정]", "[보류]"}
TEST_STATES = {"not_run", "passed", "failed", "blocked"}
EVIDENCE_SCOPES = {"documentation", "tool", "physical_model", "integration", "measurement"}
REQUIRED_TOP = {"schemaVersion", "policyId", "module", "worktree", "branch", "updatedAt", "stages"}
REQUIRED_STAGE = {"id", "title", "dependsOn", "status", "evidence", "tests"}
COLORS = {
    "[계획]": "#e8f0fe",
    "[구현]": "#e6f4ea",
    "[검증]": "#fff4ce",
    "[측정]": "#d8f3f0",
    "[보류]": "#fce8e6",
}


class ProgressError(Exception):
    pass


def inside(path: Path, root: Path) -> bool:
    try:
        path.resolve().relative_to(root.resolve())
        return True
    except (OSError, ValueError):
        return False


def output_path(value: str) -> Path:
    candidate = Path(value)
    if not candidate.is_absolute():
        candidate = MODULE_ROOT / candidate
    resolved = candidate.resolve()
    if not inside(resolved, MODULE_ROOT):
        raise ProgressError(f"출력 경로가 Noise 소유 폴더 밖입니다: {resolved}")
    return resolved


def read_progress(path: Path = DATA_FILE) -> tuple[dict[str, Any] | None, str | None]:
    try:
        with path.open("r", encoding="utf-8-sig") as handle:
            data = json.load(handle)
    except FileNotFoundError:
        return None, f"진척 JSON이 없습니다: {path}"
    except (OSError, json.JSONDecodeError) as exc:
        return None, f"진척 JSON을 읽을 수 없어 상태를 미확인으로 표시합니다: {exc}"
    if not isinstance(data, dict):
        return None, "진척 JSON 최상위 값이 객체가 아니어서 상태를 미확인으로 표시합니다."
    return data, None


def checkout_context(
    root: Path = WORKTREE_ROOT, git_branch_override: str | None = None
) -> dict[str, Any]:
    errors: list[str] = []
    try:
        policy_path = root / ".codex" / "parallel-worktree.json"
        policy = json.loads(policy_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        policy = {}
        errors.append(f"현재 checkout policy를 확인할 수 없습니다: {exc}")
    if git_branch_override is None:
        try:
            result = subprocess.run(
                ["git", "-C", str(root), "branch", "--show-current"],
                capture_output=True, text=True, timeout=3, check=False,
            )
            git_branch = result.stdout.strip() if result.returncode == 0 else ""
        except (OSError, subprocess.SubprocessError):
            git_branch = ""
    else:
        git_branch = git_branch_override
    if not git_branch:
        errors.append(f"현재 checkout의 Git branch를 확인할 수 없습니다: {root}")
    policy_branch = policy.get("branch")
    if git_branch and policy_branch and git_branch != policy_branch:
        errors.append(f"Git branch {git_branch!r}와 checkout policy branch {policy_branch!r}가 다릅니다.")
    return {
        "root": str(root.resolve()),
        "policyId": policy.get("policyId"),
        "role": policy.get("role"),
        "module": policy.get("module"),
        "ownedPaths": policy.get("ownedPaths", []),
        "policyBranch": policy_branch,
        "gitBranch": git_branch or "미확인",
        "errors": errors,
    }


def validate(
    data: dict[str, Any], checkout: dict[str, Any] | None = None
) -> tuple[list[str], list[str]]:
    errors: list[str] = []
    warnings: list[str] = []
    checkout = checkout or checkout_context()
    errors.extend(checkout.get("errors", []))
    missing_top = REQUIRED_TOP - set(data)
    if missing_top:
        errors.append("필수 최상위 필드 누락: " + ", ".join(sorted(missing_top)))
    if data.get("schemaVersion") != 1:
        errors.append("schemaVersion은 1이어야 합니다.")
    if data.get("policyId") != "GP-PARALLEL-1":
        errors.append("policyId가 GP-PARALLEL-1과 다릅니다.")
    if data.get("module") != "noise":
        errors.append("진척 자료 module은 noise여야 합니다.")
    if data.get("branch") != "feature/noise-preprocessing":
        errors.append("기록된 source branch가 Noise 담당 branch와 다릅니다.")
    source_root = str(data.get("worktree", "")).replace(chr(92), "/").rstrip("/")
    if source_root.rsplit("/", 1)[-1].lower() != "gp-noise":
        errors.append("기록된 source worktree가 GP-noise가 아닙니다.")

    if checkout.get("policyId") != "GP-PARALLEL-1":
        errors.append("현재 checkout policy가 GP-PARALLEL-1이 아닙니다.")
    role = checkout.get("role")
    if role == "noise":
        if checkout.get("module") != "noise":
            errors.append("Noise checkout policy의 module이 noise가 아닙니다.")
        if checkout.get("policyBranch") != "feature/noise-preprocessing":
            errors.append("Noise checkout policy branch가 담당 branch와 다릅니다.")
        owned = checkout.get("ownedPaths", [])
        if not any(isinstance(item, str) and item.replace(chr(92), "/").rstrip("/").lower() == "docs/physicalmodels/noise" for item in owned):
            errors.append("Noise checkout policy가 Noise 문서 소유 경로를 포함하지 않습니다.")
    elif role == "main":
        if checkout.get("module") not in (None, "main"):
            errors.append("main checkout policy의 module 값이 올바르지 않습니다.")
        if checkout.get("policyBranch") != "main":
            errors.append("main checkout policy branch가 main이 아닙니다.")
    else:
        errors.append(f"현재 checkout role {role!r}은 Noise 진척 보기에서 허용되지 않습니다.")
    stages = data.get("stages")
    if not isinstance(stages, list):
        errors.append("stages는 배열이어야 합니다.")
        return errors, warnings

    ids: list[str] = []
    by_id: dict[str, dict[str, Any]] = {}
    for index, stage in enumerate(stages):
        label = f"stages[{index}]"
        if not isinstance(stage, dict):
            errors.append(f"{label}은 객체가 아닙니다.")
            continue
        missing = REQUIRED_STAGE - set(stage)
        if missing:
            errors.append(f"{label} 필수 필드 누락: {', '.join(sorted(missing))}")
            continue
        stage_id = stage.get("id")
        if not isinstance(stage_id, str) or not stage_id:
            errors.append(f"{label}.id가 비었습니다.")
            continue
        if stage_id in by_id:
            errors.append(f"중복 stage id: {stage_id}")
        ids.append(stage_id)
        by_id[stage_id] = stage
        if stage.get("status") not in DESIGN_STATES:
            errors.append(f"{stage_id}: 알 수 없는 설계 상태 {stage.get('status')!r}")
        if not isinstance(stage.get("dependsOn"), list):
            errors.append(f"{stage_id}: dependsOn은 배열이어야 합니다.")
        if not isinstance(stage.get("evidence"), list):
            errors.append(f"{stage_id}: evidence는 배열이어야 합니다.")
        if not isinstance(stage.get("tests"), list):
            errors.append(f"{stage_id}: tests는 배열이어야 합니다.")

    for stage_id, stage in by_id.items():
        for dependency in stage.get("dependsOn", []):
            if dependency not in by_id:
                errors.append(f"{stage_id}: 존재하지 않는 선행 단계 {dependency!r}")
        evidence = stage.get("evidence", [])
        if not evidence:
            warnings.append(f"{stage_id}: 근거가 없어 상태를 미확인으로 표시합니다.")
        physical_evidence = []
        for item in evidence:
            if not isinstance(item, dict):
                errors.append(f"{stage_id}: evidence 항목은 객체여야 합니다.")
                continue
            if item.get("scope") not in EVIDENCE_SCOPES:
                errors.append(f"{stage_id}: 알 수 없는 evidence scope {item.get('scope')!r}")
            path_value = item.get("path")
            if not isinstance(path_value, str) or not path_value:
                errors.append(f"{stage_id}: evidence path가 비었습니다.")
                continue
            path = Path(path_value)
            resolved = (WORKTREE_ROOT / path).resolve() if not path.is_absolute() else path.resolve()
            if not inside(resolved, WORKTREE_ROOT):
                errors.append(f"{stage_id}: evidence가 worktree 밖을 가리킵니다: {path_value}")
            elif not resolved.exists():
                warnings.append(f"{stage_id}: 근거 파일이 없어 상태를 미확인으로 표시합니다: {path_value}")
            scope = item.get("scope")
            if scope in {"physical_model", "integration", "measurement"}:
                physical_evidence.append(item)
                if not item.get("runId") or not item.get("rawPath"):
                    errors.append(f"{stage_id}: {scope} evidence에는 runId와 rawPath가 필요합니다.")
        tests = stage.get("tests", [])
        if not tests:
            warnings.append(f"{stage_id}: test 기록이 없어 실행 상태를 미확인으로 표시합니다.")
        seen_tests: set[str] = set()
        for test in tests:
            if not isinstance(test, dict):
                errors.append(f"{stage_id}: test 항목은 객체여야 합니다.")
                continue
            test_id = test.get("id")
            if not isinstance(test_id, str) or not test_id:
                errors.append(f"{stage_id}: test id가 비었습니다.")
            elif test_id in seen_tests:
                errors.append(f"{stage_id}: 중복 test id {test_id}")
            else:
                seen_tests.add(test_id)
            state = test.get("state")
            if state not in TEST_STATES:
                errors.append(f"{stage_id}/{test_id}: 알 수 없는 test state {state!r}")
            if state == "passed" and not test.get("implemented", False):
                errors.append(f"{stage_id}/{test_id}: 미구현 시험을 passed로 표시할 수 없습니다.")
        if stage.get("status") in {"[검증]", "[측정]"}:
            required_scopes = {"measurement"} if stage["status"] == "[측정]" else {"physical_model", "integration"}
            if not any(item.get("scope") in required_scopes for item in physical_evidence):
                errors.append(f"{stage_id}: {stage['status']} 승격에 필요한 실행 증거가 없습니다.")
            if not any(test.get("state") == "passed" for test in tests if isinstance(test, dict)):
                errors.append(f"{stage_id}: {stage['status']} 승격에 통과 시험 기록이 없습니다.")

    visiting: set[str] = set()
    visited: set[str] = set()

    def visit(node: str) -> None:
        if node in visiting:
            errors.append(f"의존 순환이 있습니다: {node}")
            return
        if node in visited:
            return
        visiting.add(node)
        stage = by_id.get(node, {})
        for dependency in stage.get("dependsOn", []):
            if dependency in by_id:
                visit(dependency)
        visiting.remove(node)
        visited.add(node)

    for stage_id in ids:
        visit(stage_id)
    return errors, warnings


def unknown_data(reason: str) -> dict[str, Any]:
    return {
        "schemaVersion": 1,
        "policyId": "GP-PARALLEL-1",
        "module": "noise",
        "worktree": "미확인",
        "branch": "미확인",
        "updatedAt": "미확인",
        "stages": [],
        "_unknown": reason,
    }


def render_html(data: dict[str, Any], errors: list[str] | None = None, warnings: list[str] | None = None, checkout: dict[str, Any] | None = None) -> str:
    errors = errors or []
    warnings = warnings or []
    checkout = checkout or checkout_context()
    stages = data.get("stages") if isinstance(data.get("stages"), list) else []
    title = html.escape(str(data.get("module", "미확인")))
    branch = html.escape(str(data.get("branch", "미확인")))
    policy = html.escape(str(data.get("policyId", "미확인")))
    current_root = html.escape(str(checkout.get("root", "미확인")))
    current_role = html.escape(str(checkout.get("role", "미확인")))
    current_module = html.escape(str(checkout.get("module") or "공통/main"))
    current_branch = html.escape(str(checkout.get("gitBranch", "미확인")))
    unknown = data.get("_unknown")
    height = max(180, 105 * len(stages) + 50)
    node_y = {str(stage.get("id", i)): 35 + i * 105 for i, stage in enumerate(stages) if isinstance(stage, dict)}
    svg: list[str] = [f'<svg role="img" aria-label="단계 의존성" viewBox="0 0 920 {height}" width="100%" height="{height}">']
    for i, stage in enumerate(stages):
        if not isinstance(stage, dict):
            continue
        stage_id = str(stage.get("id", i))
        for dep in stage.get("dependsOn", []):
            if dep in node_y:
                y1 = node_y[dep] + 68
                y2 = node_y[stage_id]
                svg.append(f'<path d="M 250 {y1} C 360 {y1}, 360 {y2}, 450 {y2}" fill="none" stroke="#64748b" stroke-width="2" marker-end="url(#arrow)"/>')
    svg.append('<defs><marker id="arrow" markerWidth="8" markerHeight="8" refX="7" refY="3" orient="auto"><path d="M0,0 L0,6 L7,3 z" fill="#64748b"/></marker></defs>')
    for i, stage in enumerate(stages):
        if not isinstance(stage, dict):
            continue
        stage_id = str(stage.get("id", i))
        y = node_y[stage_id]
        status = str(stage.get("status", "미확인"))
        color = COLORS.get(status, "#f1f3f4")
        label = html.escape(stage_id + " · " + str(stage.get("title", "제목 미확인")))
        state = html.escape(status)
        svg.append(f'<rect x="450" y="{y}" width="420" height="68" rx="12" fill="{color}" stroke="#475569"/>')
        svg.append(f'<text x="465" y="{y+28}" font-size="16" font-weight="700" fill="#1f2937">{label}</text>')
        svg.append(f'<text x="465" y="{y+51}" font-size="13" fill="#334155">{state}</text>')
    svg.append("</svg>")
    messages = []
    if unknown:
        messages.append(f'<div class="notice">{html.escape(str(unknown))}</div>')
    messages.extend(f'<div class="error">오류: {html.escape(item)}</div>' for item in errors)
    messages.extend(f'<div class="notice">미확인: {html.escape(item)}</div>' for item in warnings)
    cards: list[str] = []
    for stage in stages:
        if not isinstance(stage, dict):
            continue
        stage_id = html.escape(str(stage.get("id", "미확인")))
        status = html.escape(str(stage.get("status", "미확인")))
        tests = []
        for test in stage.get("tests", []) if isinstance(stage.get("tests"), list) else []:
            if not isinstance(test, dict):
                continue
            state = html.escape(str(test.get("state", "미확인")))
            command = html.escape(str(test.get("command") or "명령 미정"))
            tests.append(
                "<li><strong>" + html.escape(str(test.get("id", "ID 미확인"))) + "</strong> — "
                + html.escape(str(test.get("title", ""))) + f' <span class="badge">{state}</span>'
                + f'<p>환경: {html.escape(str(test.get("environment", "미확인")))}</p>'
                + f'<p>명령: <code>{command}</code></p>'
                + f'<p>통과: {html.escape(str(test.get("passCriteria", "미확인")))}</p>'
                + f'<p>실패: {html.escape(str(test.get("failCriteria", "미확인")))}</p>'
                + f'<p>tolerance: {html.escape(str(test.get("tolerance", "미확인")))}</p>'
                + f'<p>run ID: {html.escape(str(test.get("runId") or "미확인"))}; raw path: {html.escape(str(test.get("rawPath") or "미확인"))}</p></li>'
            )
        evidence_html = []
        for item in stage.get("evidence", []) if isinstance(stage.get("evidence"), list) else []:
            if isinstance(item, dict):
                evidence_html.append(
                    "<li>" + html.escape(str(item.get("scope", "미확인"))) + ": "
                    + html.escape(str(item.get("path", "경로 미확인"))) + " — "
                    + html.escape(str(item.get("claim", "주장 미확인")))
                    + "; run ID/raw: " + html.escape(str(item.get("runId") or "미확인"))
                    + " / " + html.escape(str(item.get("rawPath") or "미확인")) + "</li>"
                )
        cards.append(
            f'<article><h2>{stage_id} · {html.escape(str(stage.get("title", "제목 미확인")))} '
            f'<span class="badge">{status}</span></h2>'
            f'<p><b>담당:</b> {html.escape(str(stage.get("owner", "미확인")))}</p>'
            f'<p><b>선행:</b> {html.escape(", ".join(map(str, stage.get("dependsOn", []))) or "없음")}</p>'
            f'<p><b>입력/산출물:</b> {html.escape("; ".join(map(str, stage.get("outputs", []))))}</p>'
            f'<p><b>허용 경로:</b> {html.escape("; ".join(map(str, stage.get("allowedPaths", []))))}</p>'
            f'<p><b>차단 사유:</b> {html.escape(str(stage.get("blocker") or "없음"))}</p>'
            f'<p><b>남은 작업:</b> {html.escape("; ".join(map(str, stage.get("remaining", []))) or "없음")}</p>'
            f'<h3>시험 결과</h3><ul>{"".join(tests) or "<li>시험 기록 없음 — 미확인</li>"}</ul>'
            f'<h3>근거</h3><ul>{"".join(evidence_html) or "<li>근거 없음 — 미확인</li>"}</ul></article>'
        )
    if not cards:
        cards.append("<article><h2>단계 기록을 확인할 수 없습니다.</h2><p>파일 누락/손상 시 완료율을 추정하지 않습니다.</p></article>")
    messages_html = "".join(messages)
    return (
        "<!doctype html><html lang=\"ko\"><head><meta charset=\"utf-8\">"
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
        "<title>Noise 진척 보기</title><style>"
        "body{font:15px/1.55 system-ui,sans-serif;max-width:1100px;margin:2rem auto;padding:0 1rem;background:#f8fafc;color:#1f2937}"
        "header,article{background:white;border:1px solid #cbd5e1;border-radius:14px;padding:1rem 1.2rem;margin:1rem 0}"
        "svg{background:white;border:1px solid #e2e8f0;border-radius:12px;margin-top:1rem}"
        ".badge{display:inline-block;border-radius:999px;background:#e2e8f0;padding:.15rem .6rem;font-size:.85rem}"
        ".notice{background:#fff7d6;padding:.7rem;margin:.4rem 0}.error{background:#fee2e2;padding:.7rem;margin:.4rem 0}"
        "code{white-space:pre-wrap;overflow-wrap:anywhere;background:#f1f5f9;padding:.15rem .3rem}"
        "li{margin:.6rem 0}h1{margin:.2rem 0}"
        "</style></head><body><header><h1>Noise 진척 보기</h1>"
        f"<p>모듈: {title} · 기록 당시 source branch: {branch} · 규약: {policy}</p>"
        f"<p>기록 당시 source worktree: {html.escape(str(data.get('worktree', '미확인')))} · 갱신: {html.escape(str(data.get('updatedAt', '미확인')))}</p>"
        f"<p>현재 실행 checkout: {current_root} · role/module: {current_role}/{current_module} · Git branch: {current_branch}</p>"
        "<p>설계 상태와 시험 실행 상태는 별도입니다. 자동 완료율은 없습니다. 문서/도구 근거는 물리 검증으로 승격되지 않습니다.</p>"
        f"{messages_html}</header><section><h2>단계 의존성</h2>{''.join(svg)}</section>"
        f"<section><h2>단계별 상세</h2>{''.join(cards)}</section>"
        "<footer>HTML은 진척 JSON의 읽기 전용 보기입니다. 값을 바꾸려면 원본 JSON의 근거와 함께 검토하세요.</footer>"
        "</body></html>"
    )


def self_test() -> None:
    base = {
        "schemaVersion": 1, "policyId": "GP-PARALLEL-1", "module": "noise",
        "worktree": "C:/Users/user/Desktop/GP-noise", "branch": "feature/noise-preprocessing",
        "updatedAt": "test", "stages": [
            {"id": "A", "title": "<escaped>", "dependsOn": [], "status": "[계획]", "evidence": [], "tests": []}
        ],
    }
    checkout = checkout_context()
    assert checkout.get("role") in {"noise", "main"}, "viewer must run only in the module or main checkout"
    errors, warnings = validate(base, checkout)
    assert not errors and warnings, "missing evidence should warn and remain unknown"
    mocked_main = {"root": str(WORKTREE_ROOT), "policyId": "GP-PARALLEL-1", "role": "main", "module": None, "policyBranch": "main", "gitBranch": "main", "ownedPaths": [], "errors": []}
    assert not validate(base, mocked_main)[0], "main must accept Noise source provenance"
    main_page = render_html(base, checkout=mocked_main)
    assert "Git branch: main" in main_page and "source branch: feature/noise-preprocessing" in main_page, "source and checkout branches must stay distinct"
    assert "lt;escaped&gt;" in render_html(base, errors, warnings), "HTML content must be escaped"
    bad = json.loads(json.dumps(base))
    bad["stages"][0]["status"] = "done"
    assert validate(bad)[0], "invalid design status must fail"
    cycle = json.loads(json.dumps(base))
    cycle["stages"][0]["dependsOn"] = ["A"]
    assert any("순환" in issue for issue in validate(cycle)[0]), "dependency cycle must fail"
    false_done = json.loads(json.dumps(base))
    false_done["stages"][0]["status"] = "[측정]"
    false_done["stages"][0]["evidence"] = [
        {"path": "Docs/PhysicalModels/noise/04_noise_integrated-implementation-plan.md",
         "scope": "documentation", "claim": "docs only", "runId": None, "rawPath": None}
    ]
    false_done["stages"][0]["tests"] = [{"id": "T", "state": "passed", "implemented": True}]
    assert validate(false_done)[0], "documentation cannot prove measurement"
    assert "<svg" in render_html(base), "normal render must contain inline SVG"
    try:
        output_path("../outside.html")
    except ProgressError:
        pass
    else:
        raise AssertionError("output must remain inside Noise root")
    round_trip = json.loads(json.dumps(base, ensure_ascii=False))
    assert round_trip == base, "JSON serializer round-trip must preserve the schema"
    print("SELF_TEST_OK: schema states, cycle, missing evidence, no auto-promotion, SVG, escape, output fence, JSON round-trip")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Noise progress validator and local HTML/SVG viewer")
    parser.add_argument("--check", action="store_true", help="validate progress.json without modifying it")
    parser.add_argument("--self-test", action="store_true", help="run built-in synthetic checks")
    parser.add_argument("--output", metavar="PATH", help="write standalone HTML inside the Noise module folder")
    args = parser.parse_args(argv)
    if not any((args.check, args.self_test, args.output)):
        parser.error("one of --check, --self-test, or --output is required")

    if args.self_test:
        self_test()
    if args.check or args.output:
        checkout = checkout_context()
        data, read_error = read_progress()
        if data is None:
            data = unknown_data(read_error or "진척 상태 미확인")
            errors, warnings = [read_error or "진척 자료 없음"], []
        else:
            errors, warnings = validate(data, checkout)
        if args.check:
            for item in warnings:
                print("UNKNOWN: " + item)
            for item in errors:
                print("ERROR: " + item)
            if errors:
                return 2
            print(f"CHECK_OK: {len(data.get('stages', []))} stages; physical status is not auto-promoted")
        if args.output:
            try:
                target = output_path(args.output)
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_text(render_html(data, errors, warnings, checkout), encoding="utf-8")
                print(f"HTML_WRITTEN: {target}")
            except (OSError, ProgressError) as exc:
                print(f"OUTPUT_ERROR: {exc}", file=sys.stderr)
                return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
