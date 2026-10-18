#!/usr/bin/env python3
"""Render and validate the GP Intensity worktree progress record using stdlib only."""
from __future__ import annotations

import argparse
import html
import json
import sys
import tempfile
import unittest
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

TOOL_DIR = Path(__file__).resolve().parent
MODULE_DIR = TOOL_DIR.parent
REPO_ROOT = MODULE_DIR.parents[2]
DATA_PATH = MODULE_DIR / "progress.json"
POLICY_ID = "GP-PARALLEL-1"
STAGE_STATUSES = {"[계획]", "[구현]", "[검증]", "[측정]", "[보류]"}
TEST_RESULTS = {"not_run", "passed", "failed", "blocked"}
EVIDENCE_SCOPES = {"documentation", "tool", "physical_model", "integration", "measurement"}


class ProgressError(ValueError):
    pass


def _inside(path: Path, root: Path) -> bool:
    try:
        path.resolve().relative_to(root.resolve())
        return True
    except (OSError, ValueError):
        return False


def validate_data(data: Any, evidence_root: Path = REPO_ROOT, require_evidence_files: bool = True) -> list[str]:
    errors: list[str] = []
    if not isinstance(data, dict):
        return ["root must be a JSON object"]
    for key in ("schemaVersion", "policyId", "module", "worktree", "branch", "updatedAt", "stages"):
        if key not in data:
            errors.append(f"missing root field: {key}")
    if data.get("schemaVersion") != 1:
        errors.append("schemaVersion must equal 1")
    if data.get("policyId") != POLICY_ID:
        errors.append(f"policyId must equal {POLICY_ID}")
    if data.get("module") != "intensity":
        errors.append("module must equal intensity")
    for key in ("worktree", "branch", "updatedAt"):
        if not isinstance(data.get(key), str) or not data[key].strip():
            errors.append(f"{key} must be a non-empty string")
    stages = data.get("stages")
    if not isinstance(stages, list) or not stages:
        errors.append("stages must be a non-empty array")
        return errors

    ids: set[str] = set()
    for index, stage in enumerate(stages):
        label = f"stages[{index}]"
        if not isinstance(stage, dict):
            errors.append(f"{label} must be an object")
            continue
        for key in ("id", "title", "dependsOn", "status", "evidence", "tests"):
            if key not in stage:
                errors.append(f"{label} missing field: {key}")
        sid = stage.get("id")
        if not isinstance(sid, str) or not sid.strip():
            errors.append(f"{label}.id must be a non-empty string")
        elif sid in ids:
            errors.append(f"duplicate stage id: {sid}")
        else:
            ids.add(sid)
        if not isinstance(stage.get("title"), str) or not stage["title"].strip():
            errors.append(f"{label}.title must be a non-empty string")
        if stage.get("status") not in STAGE_STATUSES:
            errors.append(f"{label}.status is invalid: {stage.get('status')!r}")
        if not isinstance(stage.get("dependsOn"), list) or not all(isinstance(x, str) for x in stage.get("dependsOn", [])):
            errors.append(f"{label}.dependsOn must be an array of stage ids")
        evidence = stage.get("evidence")
        if not isinstance(evidence, list) or not evidence:
            errors.append(f"{label}.evidence must contain at least one evidence record")
        else:
            for eidx, item in enumerate(evidence):
                elabel = f"{label}.evidence[{eidx}]"
                if not isinstance(item, dict) or not isinstance(item.get("path"), str) or not item.get("path", "").strip():
                    errors.append(f"{elabel}.path is required")
                    continue
                if item.get("scope") not in EVIDENCE_SCOPES:
                    errors.append(f"{elabel}.scope is invalid")
                evidence_path = evidence_root / item["path"]
                if not _inside(evidence_path, evidence_root):
                    errors.append(f"{elabel}.path escapes evidence root")
                elif require_evidence_files and not evidence_path.is_file():
                    errors.append(f"{elabel} missing evidence file: {item['path']}")
        tests = stage.get("tests")
        if not isinstance(tests, list):
            errors.append(f"{label}.tests must be an array")
        else:
            for tidx, test in enumerate(tests):
                tlabel = f"{label}.tests[{tidx}]"
                if not isinstance(test, dict):
                    errors.append(f"{tlabel} must be an object")
                    continue
                for key in ("id", "status", "implementationStatus", "command", "environment", "passCriteria", "failCriteria", "toleranceDecision", "runId", "rawPath"):
                    if key not in test:
                        errors.append(f"{tlabel} missing field: {key}")
                if not isinstance(test.get("id"), str) or not test["id"].strip():
                    errors.append(f"{tlabel}.id must be a non-empty string")
                if test.get("status") not in TEST_RESULTS:
                    errors.append(f"{tlabel}.status must be one of {sorted(TEST_RESULTS)}")
                if test.get("implementationStatus") not in {"registered", "proposed"}:
                    errors.append(f"{tlabel}.implementationStatus must be registered or proposed")
                for key in ("command", "environment", "passCriteria", "failCriteria", "toleranceDecision"):
                    if not isinstance(test.get(key), str):
                        errors.append(f"{tlabel}.{key} must be a string")
                for key in ("runId", "rawPath"):
                    if test.get(key) is not None and not isinstance(test.get(key), str):
                        errors.append(f"{tlabel}.{key} must be a string or null")

    for stage in stages:
        if not isinstance(stage, dict) or not isinstance(stage.get("id"), str):
            continue
        for dependency in stage.get("dependsOn", []) if isinstance(stage.get("dependsOn"), list) else []:
            if dependency not in ids:
                errors.append(f"{stage['id']} depends on unknown stage: {dependency}")

    graph = {s["id"]: s.get("dependsOn", []) for s in stages if isinstance(s, dict) and isinstance(s.get("id"), str)}
    visiting: set[str] = set()
    visited: set[str] = set()

    def visit(node: str) -> None:
        if node in visiting:
            errors.append(f"dependency cycle contains stage: {node}")
            return
        if node in visited:
            return
        visiting.add(node)
        for dependency in graph.get(node, []):
            if dependency in graph:
                visit(dependency)
        visiting.remove(node)
        visited.add(node)

    for node in graph:
        visit(node)
    return errors


def load_progress(path: Path = DATA_PATH) -> dict[str, Any]:
    try:
        raw = path.read_text(encoding="utf-8-sig")
        data = json.loads(raw)
    except FileNotFoundError as exc:
        raise ProgressError(f"progress record is missing: {path}") from exc
    except (OSError, json.JSONDecodeError) as exc:
        raise ProgressError(f"progress record is unreadable: {exc}") from exc
    try:
        round_trip = json.loads(json.dumps(data, ensure_ascii=False))
    except (TypeError, ValueError) as exc:
        raise ProgressError(f"JSON serializer round-trip failed: {exc}") from exc
    if round_trip != data:
        raise ProgressError("JSON serializer round-trip changed the data")
    errors = validate_data(data)
    if errors:
        raise ProgressError("; ".join(errors))
    return data


def _status_class(status: str) -> str:
    return {
        "[계획]": "planned", "[구현]": "implemented", "[검증]": "verified",
        "[측정]": "measured", "[보류]": "blocked",
    }.get(status, "unknown")


def render_html(data: dict[str, Any] | None, record_error: str | None = None) -> str:
    known = data is not None and record_error is None
    title = "GP Intensity 진행 현황"
    if not known:
        module, branch, policy = "intensity", "미확인", POLICY_ID
        stages: list[dict[str, Any]] = []
    else:
        module, branch, policy = data["module"], data["branch"], data["policyId"]
        stages = data["stages"]
    width = 860
    row_height = 112
    height = max(190, 95 + row_height * len(stages))
    positions = {stage["id"]: (width // 2, 80 + i * row_height) for i, stage in enumerate(stages)}
    edges: list[str] = []
    for stage in stages:
        x2, y2 = positions[stage["id"]]
        for dependency in stage.get("dependsOn", []):
            if dependency in positions:
                x1, y1 = positions[dependency]
                edges.append(f'<path class="edge" d="M{x1} {y1 + 30} C{x1} {y1 + 62}, {x2} {y2 - 26}, {x2} {y2 - 8}" marker-end="url(#arrow)"/>')
    nodes: list[str] = []
    for i, stage in enumerate(stages):
        x, y = positions[stage["id"]]
        cls = _status_class(stage["status"])
        nodes.append(f'<g class="node {cls}"><rect x="{x-300}" y="{y-24}" width="600" height="62" rx="12"/><text x="{x-280}" y="{y+1}" class="node-title">{html.escape(stage["id"])} · {html.escape(stage["title"])}</text><text x="{x+280}" y="{y+1}" text-anchor="end" class="node-status">{html.escape(stage["status"])}</text></g>')
    svg = f'<svg viewBox="0 0 {width} {height}" role="img" aria-label="단계 의존 그래프"><defs><marker id="arrow" markerWidth="8" markerHeight="8" refX="5" refY="3" orient="auto"><path d="M0,0 L0,6 L6,3 z" fill="#64748b"/></marker></defs>{"".join(edges)}{"".join(nodes)}</svg>'
    cards: list[str] = []
    for stage in stages:
        deps = ", ".join(stage.get("dependsOn", [])) or "없음"
        evidence_items = []
        for item in stage.get("evidence", []):
            path = html.escape(item["path"])
            href = html.escape("../../../../" + item["path"], quote=True)
            evidence_items.append(f'<li><span class="scope">{html.escape(item["scope"])}</span> <a href="{href}">{path}</a> — {html.escape(item.get("note", ""))}</li>')
        tests_html = []
        for test in stage.get("tests", []):
            blocker = test.get("blocker") or "없음"
            tests_html.append(
                f'<details><summary>{html.escape(test["id"])} — 시험 상태: <b>{html.escape(test["status"])}</b> / {html.escape(test["implementationStatus"])}</summary>'
                f'<p><b>명령:</b> <code>{html.escape(test["command"])}</code></p>'
                f'<p><b>환경:</b> {html.escape(test["environment"])}</p>'
                f'<p><b>성공:</b> {html.escape(test["passCriteria"])}</p>'
                f'<p><b>실패:</b> {html.escape(test["failCriteria"])}</p>'
                f'<p><b>허용차 결정:</b> {html.escape(test["toleranceDecision"])}</p>'
                f'<p><b>차단/미실행 사유:</b> {html.escape(blocker)}</p>'
                f'<p><b>근거:</b> runId={html.escape(str(test.get("runId") or "없음"))}; rawPath={html.escape(str(test.get("rawPath") or "없음"))}</p></details>'
            )
        cards.append(
            f'<article class="card {_status_class(stage["status"])}"><header><h3>{html.escape(stage["id"])} · {html.escape(stage["title"])}</h3><span class="pill">{html.escape(stage["status"])}</span></header>'
            f'<p><b>Owner:</b> {html.escape(stage.get("owner", "미기록"))} · <b>선행:</b> {html.escape(deps)}</p>'
            f'<p><b>입력 → 출력:</b> {html.escape(stage.get("inputOutput", "미기록"))}</p>'
            f'<p><b>산출물/허용 경로:</b> {html.escape(stage.get("deliverable", "미기록"))}</p>'
            f'<p><b>남은 작업:</b> {html.escape(stage.get("next", "미기록"))}</p>'
            f'<ul class="evidence">{"".join(evidence_items)}</ul>{"".join(tests_html)}</article>'
        )
    if not known:
        warning = f'<div class="warning"><b>진척자료 미확인</b><p>{html.escape(record_error or "progress.json을 읽을 수 없습니다.")}</p><p>물리 단계나 완료율을 추정하지 않습니다.</p></div>'
    else:
        warning = '<div class="warning"><b>상태 축 안내</b><p>단계 상태와 시험 결과는 별도입니다. 문서·도구 검사로 물리 모델을 [검증] 또는 [측정]으로 올리지 않습니다.</p></div>'
    content = "".join(cards) if cards else '<p>표시할 단계가 없습니다.</p>'
    return f'''<!doctype html>
<html lang="ko"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>{title}</title>
<style>
:root{{--ink:#172033;--muted:#526077;--line:#cbd5e1;--bg:#f5f7fb;--card:#fff;--blue:#2563eb;--amber:#b45309;--green:#15803d;--red:#b91c1c}}
*{{box-sizing:border-box}}body{{margin:0;background:var(--bg);color:var(--ink);font:15px/1.55 system-ui,"Segoe UI",sans-serif}}main{{max-width:1000px;margin:30px auto;padding:0 20px}}h1{{margin:0 0 8px}}.meta{{color:var(--muted);display:flex;gap:18px;flex-wrap:wrap}}.warning{{background:#fff7ed;border:1px solid #fdba74;border-radius:12px;padding:14px 18px;margin:18px 0}}.legend{{display:flex;gap:8px;flex-wrap:wrap;margin:16px 0}}.pill,.scope{{border-radius:999px;padding:2px 9px;background:#e2e8f0;font-size:.86em}}.legend span{{padding:3px 10px;border-radius:999px;background:#e2e8f0}}svg{{width:100%;height:auto;max-height:1050px;background:#fff;border:1px solid var(--line);border-radius:14px;margin:12px 0 20px}}.edge{{fill:none;stroke:#64748b;stroke-width:2}}.node rect{{fill:#f8fafc;stroke:#64748b;stroke-width:2}}.node-title{{font-size:15px;fill:var(--ink)}}.node-status{{font-size:13px;fill:var(--muted)}}.node.planned rect,.card.planned{{border-color:#93c5fd}}.node.implemented rect,.card.implemented{{border-color:#60a5fa}}.node.verified rect,.card.verified{{border-color:#86efac}}.node.measured rect,.card.measured{{border-color:#4ade80}}.node.blocked rect,.card.blocked{{border-color:#fdba74}}.card{{background:var(--card);border:1px solid var(--line);border-left:6px solid #94a3b8;border-radius:12px;padding:14px 18px;margin:14px 0;box-shadow:0 2px 8px #0f172a0a}}.card header{{display:flex;justify-content:space-between;align-items:start;gap:12px}}.card h3{{margin:0}}.scope{{color:#334155}}.evidence{{padding-left:20px;overflow-wrap:anywhere}}details{{border-top:1px solid #e2e8f0;padding:8px 0}}summary{{cursor:pointer}}code{{white-space:pre-wrap;overflow-wrap:anywhere}}a{{color:#1d4ed8}}footer{{color:var(--muted);margin:24px 0}}
</style></head><body><main><h1>{title}</h1><div class="meta"><span>모듈: <b>{html.escape(module)}</b></span><span>브랜치: <b>{html.escape(branch)}</b></span><span>규약: <b>{html.escape(policy)}</b></span><span>자료 상태: <b>{"확인됨" if known else "미확인"}</b></span></div>{warning}
<div class="legend"><span>[계획]</span><span>[구현]</span><span>[검증]</span><span>[측정]</span><span>[보류]</span><span>시험 결과: not_run / passed / failed / blocked</span></div><h2>단계 의존성</h2>{svg}<h2>단계와 근거</h2>{content}<footer>이 화면은 기록의 표시 도구입니다. 물리 모델 상태는 progress.json의 명시적 근거와 실행 기록만 반영합니다.</footer></main></body></html>\n'''


def _sample_data(root: Path) -> dict[str, Any]:
    (root / "evidence.md").write_text("tool evidence", encoding="utf-8")
    return {
        "schemaVersion": 1, "policyId": POLICY_ID, "module": "intensity",
        "worktree": "C:/work/GP-intensity", "branch": "feature/intensity-preprocessing",
        "updatedAt": "2026-10-18", "stages": [{
            "id": "T0", "title": "검증용 단계", "dependsOn": [], "status": "[계획]",
            "evidence": [{"scope": "documentation", "path": "evidence.md", "note": "self-test"}],
            "tests": [{"id": "T0.Check", "status": "not_run", "implementationStatus": "proposed",
                       "command": "python test.py", "environment": "Python 3", "passCriteria": "valid",
                       "failCriteria": "invalid", "toleranceDecision": "not applicable", "runId": None, "rawPath": None}]
        }]
    }


class ProgressTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.data = _sample_data(self.root)

    def tearDown(self) -> None:
        self.temp.cleanup()

    def test_json_serializer_round_trip_and_valid_schema(self) -> None:
        encoded = json.dumps(self.data, ensure_ascii=False)
        decoded = json.loads(encoded)
        self.assertEqual(decoded, self.data)
        self.assertEqual(validate_data(decoded, self.root), [])

    def test_invalid_status_is_rejected(self) -> None:
        self.data["stages"][0]["status"] = "done"
        self.assertTrue(any("status is invalid" in e for e in validate_data(self.data, self.root)))

    def test_dependency_cycle_is_rejected(self) -> None:
        second = dict(self.data["stages"][0], id="T1", title="두 번째")
        self.data["stages"][0]["dependsOn"] = ["T1"]
        second["dependsOn"] = ["T0"]
        self.data["stages"].append(second)
        self.assertTrue(any("dependency cycle" in e for e in validate_data(self.data, self.root)))

    def test_missing_evidence_is_rejected(self) -> None:
        (self.root / "evidence.md").unlink()
        self.assertTrue(any("missing evidence file" in e for e in validate_data(self.data, self.root)))

    def test_output_target_is_confined_to_tools(self) -> None:
        allowed = output_target("Docs/PhysicalModels/intensity/tools/sample.html")
        self.assertTrue(_inside(allowed, TOOL_DIR))
        with self.assertRaises(ProgressError):
            output_target("Docs/PhysicalModels/intensity/outside.html")

    def test_renderer_shows_unknown_and_valid_stage(self) -> None:
        valid = render_html(self.data)
        self.assertIn("T0 · 검증용 단계", valid)
        self.assertIn("not_run", valid)
        unknown = render_html(None, "bad JSON")
        self.assertIn("진척자료 미확인", unknown)
        self.assertNotIn("[측정] 완료", unknown)


def run_self_test() -> int:
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(ProgressTests)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    return 0 if result.wasSuccessful() else 1


def output_target(value: str) -> Path:
    candidate = Path(value)
    if not candidate.is_absolute():
        candidate = REPO_ROOT / candidate
    resolved = candidate.resolve()
    if not _inside(resolved, TOOL_DIR):
        raise ProgressError(f"HTML output must stay inside tools/: {resolved}")
    return resolved


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--check", action="store_true", help="validate progress.json and its evidence")
    group.add_argument("--self-test", action="store_true", help="run stdlib validation/render tests")
    group.add_argument("--output", metavar="PATH", help="write standalone HTML inside this tools directory")
    args = parser.parse_args(argv)
    if args.self_test:
        return run_self_test()
    if args.check:
        try:
            data = load_progress()
        except ProgressError as exc:
            print(f"ERROR: {exc}", file=sys.stderr)
            return 1
        print(f"OK schemaVersion=1 policyId={data['policyId']} module={data['module']} stages={len(data['stages'])}")
        print("Check status describes documentation data only; it does not validate physical-model behavior.")
        return 0
    try:
        target = output_target(args.output)
    except ProgressError as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2
    try:
        data = load_progress()
        page = render_html(data)
        valid = True
    except ProgressError as exc:
        data = None
        page = render_html(None, str(exc))
        valid = False
    try:
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(page, encoding="utf-8")
    except OSError as exc:
        print(f"ERROR writing HTML: {exc}", file=sys.stderr)
        return 2
    print(f"WROTE {target} ({'validated progress' if valid else 'unknown progress record'})")
    return 0 if valid else 1


if __name__ == "__main__":
    raise SystemExit(main())
