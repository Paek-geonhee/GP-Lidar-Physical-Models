#!/usr/bin/env python3
"""Offline Divergence progress validator and self-contained HTML/SVG dashboard."""
from __future__ import annotations

import argparse
import html
import json
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[4]
DATA_PATH = ROOT / "Docs" / "PhysicalModels" / "divergence" / "progress.json"
PLAN_PATH = ROOT / "Docs" / "PhysicalModels" / "divergence" / "04_divergence_integrated-implementation-plan.md"
STATUSES = {"[계획]", "[구현]", "[검증]", "[측정]", "[보류]"}
TEST_STATUSES = {"not_run", "passed", "failed", "blocked"}
REQUIRED_STAGE = {
    "id", "title", "dependsOn", "status", "evidence", "tests",
    "owner", "preconditions", "inputs", "outputs", "allowedPaths",
    "acceptance", "toleranceGate",
}
REQUIRED_TEST = {
    "id", "status", "content", "runCommand", "environment",
    "passCriteria", "failCriteria", "toleranceDecision",
}

def now_iso() -> str:
    return datetime.now(timezone.utc).astimezone().isoformat(timespec="seconds")

def default_data() -> dict[str, Any]:
    updated = now_iso()
    return {
        "schemaVersion": 1,
        "policyId": "GP-PARALLEL-1",
        "module": "divergence",
        "worktree": "C:/Users/user/Desktop/GP-divergence",
        "branch": "feature/divergence-preprocessing",
        "updatedAt": updated,
        "featurePath": ["zero", "common-native", "sensor-cpu"],
        "runId": None,
        "rawPath": None,
        "physicalModelValidation": "not_run",
        "stages": [
            {
                "id": "DVG-S0", "title": "공통 key·field·adapter handoff",
                "dependsOn": [], "status": "[보류]", "owner": "main",
                "preconditions": ["GP-PARALLEL-1 소비자/생산자 합의"],
                "inputs": ["CaptureKey, RayKey, ReturnKey, ReturnOccurrence, FeaturePath"],
                "outputs": ["승인된 sidecar/field/publisher interface"],
                "allowedPaths": ["main: Docs 공통 계약, RGLUnifiedLidarSubsystem.*, shared tests"],
                "acceptance": ["공통 owner와 versioned interface 합의"],
                "toleranceGate": "API·key 의미를 테스트 등록 전에 동결",
                "evidence": ["Docs/PARALLEL_DEVELOPMENT_CONVENTION.md:48-57"],
                "tests": [{
                    "id": "DVG.Contract.Handoff", "status": "blocked",
                    "content": "main이 compact sidecar 소비자와 raw/publisher fields를 승인했는지 확인",
                    "runCommand": "수동 review 후 승인된 interface test ID 실행",
                    "environment": "main branch review",
                    "passCriteria": "key·단위·owner·수명·failure semantics가 버전과 함께 승인됨",
                    "failCriteria": "Divergence가 공통 adapter/field를 임의 변경하거나 계약이 불완전함",
                    "toleranceDecision": "수치 허용오차 없음; key exactness를 계약으로 고정",
                    "blockedReason": "Divergence는 공통 adapter와 shared fields를 수정할 수 없음"
                }]
            },
            {
                "id": "DVG-REF", "title": "참조 타입 선언의 현재 근거",
                "dependsOn": [], "status": "[구현]", "owner": "Divergence",
                "preconditions": ["기존 FRGLPhysicalRay/settings 계약 읽기"],
                "inputs": ["FRGLDivergencePreprocessSettings", "FRGLPhysicalRay"],
                "outputs": ["현재 공개 선언 확인; sample 계산/연결 완료로 간주하지 않음"],
                "allowedPaths": ["Docs/PhysicalModels/divergence/**"],
                "acceptance": ["source와 tests를 확인해 실제 구현 범위를 분리 기록"],
                "toleranceGate": "해당 없음: 문서화된 타입/선언만 확인",
                "evidence": [
                    "Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLDivergencePreprocessor.h",
                    "Docs/PROJECT_STATUS.md:47-51; 대응 Private .cpp는 없음"
                ],
                "tests": [{
                    "id": "DVG.Ref.DeclarationAudit", "status": "not_run",
                    "content": "헤더 선언·실제 구현 파일·등록 자동화 test를 대조",
                    "runCommand": "Get-Content Public/RGLDivergencePreprocessor.h; Test-Path Private/RGLDivergencePreprocessor.cpp",
                    "environment": "정적 source inspection",
                    "passCriteria": "선언·구현·검증 범위를 별도 보고",
                    "failCriteria": "선언만으로 실행 가능한 구현/검증을 주장",
                    "toleranceDecision": "수치 tolerance 적용 안 함"
                }]
            },
            {
                "id": "DVG-S1", "title": "center + supplemental reference samples",
                "dependsOn": ["DVG-S0"], "status": "[계획]", "owner": "Divergence",
                "preconditions": ["S0 key/unit 합의", "angle convention과 sampling policy freeze"],
                "inputs": ["sensor-local base ray, capture settings, stable ID/seed"],
                "outputs": ["center index 0, supplemental rays, RayKey sidecar"],
                "allowedPaths": ["Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLDivergencePreprocessor.h", "Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergencePreprocessor.cpp", "Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLDivergence/**"],
                "acceptance": ["zero identity exact", "동일 입력/key/seed 결정론", "실제 query 외 hit 생성 없음"],
                "toleranceGate": "test registration 전 방향 norm/float tolerance freeze; zero identity count/key exact",
                "evidence": ["Docs/PhysicalModels/divergence/01_divergence_research-plan.md:86-115", "Docs/PhysicalModels/divergence/02_divergence_core-concepts.md:13-46"],
                "tests": [
                    {"id":"DVG.Ref.ZeroIdentity","status":"not_run","content":"disabled 또는 H=V=0에서 한 center ray와 metadata 보존","runCommand":"Automation RunTests RGL.Divergence.Ref.ZeroIdentity","environment":"UE 5.8 Editor automation; 아직 test 미등록","passCriteria":"sample count=1, sample index=0, 입력 ray/key/range 유지","failCriteria":"sample 누락/증가 또는 입력/key 변경","toleranceDecision":"count/key exact; 방향 float tolerance는 등록 전 수치 고정"},
                    {"id":"DVG.Ref.Determinism","status":"not_run","content":"같은 key/seed 입력의 sample directions/sidecar 반복 동일","runCommand":"Automation RunTests RGL.Divergence.Ref.Determinism","environment":"순수 CPU automation; 아직 test 미등록","passCriteria":"고정 seed 결과가 byte/value 동일","failCriteria":"순서·방향·metadata 차이","toleranceDecision":"동일 seed 재실행 exact"}
                ]
            },
            {
                "id": "DVG-S2", "title": "emitted ray sidecar와 compact remap",
                "dependsOn": ["DVG-S1"], "status": "[계획]", "owner": "Divergence",
                "preconditions": ["S1 sample key 확정", "main이 immutable sidecar consumer 제공"],
                "inputs": ["emitted ray list, RayKey sidecar, compact fields"],
                "outputs": ["RGL_FIELD_RAY_IDX_U32 기반 RayKey와 ReturnOccurrence remap"],
                "allowedPaths": ["Divergence 전용 public/private/test 경로"],
                "acceptance": ["배열 위치 추정 금지", "누락/잘못된 sensor mapping 0건", "동일 ray index 복수 occurrence 구분"],
                "toleranceGate": "key와 occurrence exact; occurrence ordering fixture를 test 전 확정",
                "evidence": ["Docs/PARALLEL_DEVELOPMENT_CONVENTION.md:49-57", "Docs/PhysicalModels/divergence/02_divergence_core-concepts.md:48-62"],
                "tests": [{
                    "id":"DVG.Remap.Compact","status":"not_run","content":"compact 순서를 섞고 동일 ray index 반복을 넣어 sidecar remap 확인","runCommand":"Automation RunTests RGL.Divergence.Remap.Compact","environment":"UE/RGL integration; 제안 test ID, 미등록","passCriteria":"모든 결과 key가 원 capture/sample로 복원되고 occurrence가 유일","failCriteria":"offset 추정, key 충돌/누락, sensor 오귀속","toleranceDecision":"정수 key 및 occurrence exact"}
                ]
            },
            {
                "id": "DVG-S3", "title": "실제 Scene candidates와 수명",
                "dependsOn": ["DVG-S2"], "status": "[계획]", "owner": "Divergence + main Scene owner",
                "preconditions": ["S2 remap", "process-global Scene update/run/release 순서와 drain 확정"],
                "inputs": ["emitted rays, stable sidecar, shared Scene"],
                "outputs": ["실제 intersection hit/miss, distance/entity/raw fields"],
                "allowedPaths": ["Divergence 전용 source/tests; shared Scene은 main만"],
                "acceptance": ["복제 hit 금지", "pending drain 뒤 handle 안전", "miss→hit 승격 금지"],
                "toleranceGate": "distance/position/entity tolerance를 baseline 반복정밀도와 RGL field precision 측정 후 fixture 전에 기록",
                "evidence": ["Docs/PROJECT_STATUS.md:81-84", "Docs/PhysicalModels/divergence/01_divergence_research-plan.md:72-84"],
                "tests": [{
                    "id":"DVG.Scene.RealCandidates","status":"blocked","content":"얇은 전경과 후면 표적을 두어 supplemental rays의 실제 entity/distance 후보 확인","runCommand":"Automation RunTests RGL.Divergence.Scene.RealCandidates","environment":"UE 5.8, RGL 0.21, GPU scene query; 제안 test ID, 미등록","passCriteria":"실제 Scene hit만 보존하고 geometry tolerance 내 entity/distance 일치","failCriteria":"한 hit 복제, 숨은 표면 합성, 잘못된 entity 또는 허용오차 초과","toleranceDecision":"실측 baseline/floating precision에서 fixture 작성 전 확정",
                    "blockedReason":"S1/S2 미구현; numeric geometry tolerance 미확정"}
                ]
            },
            {
                "id": "DVG-S4", "title": "candidate grouping과 return policy",
                "dependsOn": ["DVG-S3"], "status": "[보류]", "owner": "Divergence; Strongest handoff to main + Intensity",
                "preconditions": ["실제 candidate 집합", "ReturnKey/ReturnOccurrence 계약", "duplicate/tie 규칙 합의"],
                "inputs": ["RayKey별 실제 hit candidates, distance/entity, 필요한 raw fields"],
                "outputs": ["First/Last/Second/dual 후보 선택, 각 ReturnKey, FeaturePath"],
                "allowedPaths": ["Divergence 전용 source/tests; shared ReturnMode/field은 main"],
                "acceptance": ["출력 수 ≤ 실제 후보 수", "후보 부족 시 synthetic return 없음", "stable deterministic tie"],
                "toleranceGate": "key/type/count exact; float 거리 동률 epsilon과 duplicate priority를 test 전에 결정",
                "evidence": ["Docs/PhysicalModels/divergence/02_divergence_core-concepts.md:62-72", "Docs/PARALLEL_DEVELOPMENT_CONVENTION.md:54-58"],
                "tests": [
                    {"id":"DVG.Return.Grouping","status":"blocked","content":"후보 수가 다른 원 ray에서 First/Last/dual과 occurrence identity 확인","runCommand":"Automation RunTests RGL.Divergence.Return.Grouping","environment":"UE/RGL candidate integration; 제안 test ID","passCriteria":"존재 후보만 선택하고 key/type deterministic","failCriteria":"숨은 return 합성 또는 duplicate/tie 불안정","toleranceDecision":"exact identity; tie epsilon은 합의 이후",
                     "blockedReason":"duplicate/tie policy 미결정"},
                    {"id":"DVG.Return.Strongest","status":"blocked","content":"authoritative intensity field로 Strongest 선택 우선순위 확인","runCommand":"Automation RunTests RGL.Divergence.Return.Strongest","environment":"main + Intensity integration; 제안 test ID","passCriteria":"같은 후보 집합에서 합의한 intensity field로 안정 선택","failCriteria":"미정 field 또는 winner 불일치","toleranceDecision":"field/quantization rule을 fixture 전에 결정",
                     "blockedReason":"Strongest field ownership, material/reflection 우선순위와 선택 시점 handoff 필요"}
                ]
            },
            {
                "id": "DVG-S5", "title": "unified adapter와 raw/publisher fields",
                "dependsOn": ["DVG-S0", "DVG-S4"], "status": "[보류]", "owner": "main",
                "preconditions": ["S0/S4 handoff", "Noise angular-ray→Divergence ordering", "Intensity after candidate selection"],
                "inputs": ["sensor captures, FeaturePath, candidate records and fields"],
                "outputs": ["unified graph result, PointCloud and ROS2 fields, per-sensor topic/frame"],
                "allowedPaths": ["main unified subsystem/adapter/config/tests only"],
                "acceptance": ["native와 CPU 특성 배타", "sensor/ray/output field 재분배 오류 0건", "DropNewest depth1"],
                "toleranceGate": "field/key exact; publisher count/frame/timestamp protocol을 integration run 전에 freeze",
                "evidence": ["Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md:50-65", "Docs/PARALLEL_DEVELOPMENT_CONVENTION.md:60-85"],
                "tests": [{
                    "id":"DVG.Unified.PublisherFields","status":"blocked","content":"raw ray/return field에서 PointCloud 및 ROS2 publisher까지 key/point count/frame/topic 분리 확인","runCommand":"main이 승인한 RGL unified automation filter 실행","environment":"UE Editor + ROS2 Jazzy subscriber; 미구현","passCriteria":"capture/run ID와 frame/timestamp/count/topic이 일치","failCriteria":"field 소실, sensor mixing, FeaturePath 중복","toleranceDecision":"key/count/topic exact; timestamp tolerance는 protocol에 명시",
                    "blockedReason":"main 단일 adapter 소유권과 publisher field handoff 대기"}
                ]
            },
            {
                "id": "DVG-S6", "title": "I-C/U-C 정확도·순차 GPU 성능",
                "dependsOn": ["DVG-S5"], "status": "[보류]", "owner": "main + module owners",
                "preconditions": ["S5 feature tests passed", "test scene and numeric tolerance frozen", "GPU scheduling policy agreed"],
                "inputs": ["I-N, I-C, U-Z, U-C outputs; run manifest"],
                "outputs": ["accuracy/performance summaries and immutable raw data by run ID"],
                "allowedPaths": ["run-ID scoped report/raw data path; never overwrite"],
                "acceptance": ["key mapping error 0", "protocol geometry/scan-drop gates pass", "median/p95/p99 and variance reported"],
                "toleranceGate": "fixed-target numeric tolerance and allowed scan-drop rate before run ID creation",
                "evidence": ["Docs/EXPERIMENT_PROTOCOL.md:34-46, 81-102, 141-148", "Docs/PhysicalModels/divergence/02_divergence_core-concepts.md:174-176"],
                "tests": [
                    {"id":"DVG.AB.I-C-U-C","status":"blocked","content":"independent CPU candidate path versus unified CPU candidate path under identical scene/profile","runCommand":"approved run-specific experiment command; not yet defined","environment":"UE 5.8, RGL 0.21, CUDA 12.8, OptiX 7.2, ROS2 Jazzy; 10s warm-up, 30-60s, >=3 repeats per condition","passCriteria":"pre-registered geometric/key/scan-drop tolerance passes; raw and manifest preserved","failCriteria":"any key remap error or threshold miss","toleranceDecision":"numeric tolerances and dropped-scan rate freeze before run",
                     "blockedReason":"unified adapter, I-C/U-C conditions, tolerance, GPU sequential scheduling remain undecided"},
                    {"id":"DVG.AB.SequentialGPU","status":"blocked","content":"sequential GPU completion/readback and CPU preprocessing/postprocessing timings; never treat graph enqueue as GPU completion","runCommand":"run-specific Unreal Insights + readback capture; command awaits main measurement plan","environment":"same hardware/software manifest; GPU jobs serialized","passCriteria":"separate queue/run/yield/readback/CPU timings and raw trace share run ID","failCriteria":"enqueue-only timing reported as completed GPU time or raw data missing","toleranceDecision":"performance gate/scan-drop allowance freeze in protocol before capture",
                     "blockedReason":"main must decide GPU serialization policy, batching and timing instrumentation"}
                ]
            }
        ]
    }

def validate(data: Any) -> list[str]:
    errors: list[str] = []
    if not isinstance(data, dict):
        return ["root must be an object"]
    for key in ("schemaVersion", "policyId", "module", "worktree", "branch", "updatedAt", "stages"):
        if key not in data:
            errors.append(f"missing root field: {key}")
    if data.get("schemaVersion") != 1:
        errors.append("schemaVersion must equal 1")
    if data.get("policyId") != "GP-PARALLEL-1":
        errors.append("policyId must be GP-PARALLEL-1")
    if data.get("module") != "divergence":
        errors.append("module must be divergence")
    stages = data.get("stages")
    if not isinstance(stages, list) or not stages:
        return errors + ["stages must be a non-empty array"]
    ids: list[str] = []
    for index, stage in enumerate(stages):
        if not isinstance(stage, dict):
            errors.append(f"stage[{index}] must be an object")
            continue
        missing = REQUIRED_STAGE - set(stage)
        if missing:
            errors.append(f"stage[{index}] missing fields: {', '.join(sorted(missing))}")
            continue
        sid = stage.get("id")
        if not isinstance(sid, str) or not sid:
            errors.append(f"stage[{index}] id must be non-empty")
        else:
            ids.append(sid)
        if stage.get("status") not in STATUSES:
            errors.append(f"{sid}: invalid model status {stage.get('status')!r}")
        if not isinstance(stage.get("evidence"), list) or not stage["evidence"] or any(not isinstance(item, str) or not item.strip() for item in stage["evidence"]):
            errors.append(f"{sid}: missing evidence")
        if not isinstance(stage.get("dependsOn"), list):
            errors.append(f"{sid}: dependsOn must be an array")
        if not isinstance(stage.get("tests"), list):
            errors.append(f"{sid}: tests must be an array")
        else:
            for test in stage["tests"]:
                if not isinstance(test, dict) or REQUIRED_TEST - set(test):
                    errors.append(f"{sid}: test missing required fields")
                    continue
                if test.get("status") not in TEST_STATUSES:
                    errors.append(f"{sid}/{test.get('id')}: invalid test status")
                if not test.get("id") or not test.get("content"):
                    errors.append(f"{sid}: test id/content must be non-empty")
    if len(ids) != len(set(ids)):
        errors.append("stage IDs must be unique")
    id_set = set(ids)
    for stage in stages:
        if isinstance(stage, dict):
            for dependency in stage.get("dependsOn", []):
                if dependency not in id_set:
                    errors.append(f"{stage.get('id')}: missing dependency {dependency}")
    graph = {stage.get("id"): stage.get("dependsOn", []) for stage in stages if isinstance(stage, dict) and isinstance(stage.get("id"), str)}
    visiting: set[str] = set()
    visited: set[str] = set()
    def visit(node: str) -> bool:
        if node in visiting:
            return False
        if node in visited:
            return True
        visiting.add(node)
        for dependency in graph.get(node, []):
            if dependency in graph and not visit(dependency):
                return False
        visiting.remove(node)
        visited.add(node)
        return True
    for node in graph:
        if not visit(node):
            errors.append("dependency graph contains a cycle")
            break
    return errors

def json_round_trip(data: dict[str, Any]) -> dict[str, Any]:
    encoded = json.dumps(data, ensure_ascii=False, sort_keys=True, indent=2)
    decoded = json.loads(encoded)
    if decoded != data:
        raise ValueError("JSON serializer round-trip changed progress data")
    return decoded

def render_html(data: dict[str, Any]) -> str:
    errors = validate(data)
    if errors:
        raise ValueError("invalid progress data: " + "; ".join(errors))
    stages = data["stages"]
    tests = [test for stage in stages for test in stage["tests"]]
    counts = {status: sum(stage["status"] == status for stage in stages) for status in sorted(STATUSES)}
    test_counts = {status: sum(test["status"] == status for test in tests) for status in sorted(TEST_STATUSES)}
    esc = lambda value: html.escape(str(value), quote=True)
    cards = []
    for stage in stages:
        details = []
        for key, label in (
            ("owner", "담당"), ("preconditions", "선행조건"), ("inputs", "입력"),
            ("outputs", "출력"), ("allowedPaths", "허용 경로"),
            ("acceptance", "성공 기준"), ("toleranceGate", "tolerance 확정 시점"),
            ("evidence", "근거")
        ):
            value = stage[key]
            items = value if isinstance(value, list) else [value]
            details.append(f'<dt>{esc(label)}</dt><dd>{"<br>".join(esc(item) for item in items)}</dd>')
        test_rows = []
        for test in stage["tests"]:
            blocked = test.get("blockedReason", "")
            test_rows.append(
                "<tr>"
                f"<td>{esc(test['id'])}</td><td><span class='test {esc(test['status'])}'>{esc(test['status'])}</span></td>"
                f"<td>{esc(test['content'])}</td><td><code>{esc(test['runCommand'])}</code></td>"
                f"<td>{esc(test['environment'])}</td><td>{esc(test['passCriteria'])}</td>"
                f"<td>{esc(test['failCriteria'])}</td><td>{esc(test['toleranceDecision'])}</td>"
                f"<td>{esc(blocked)}</td></tr>"
            )
        cards.append(
            f"<section class='stage'><h2>{esc(stage['id'])} · {esc(stage['title'])} "
            f"<span class='model {esc(stage['status'])}'>{esc(stage['status'])}</span></h2>"
            f"<p class='deps'>dependsOn: {esc(', '.join(stage['dependsOn']) or '없음')}</p>"
            f"<dl>{''.join(details)}</dl><h3>자동화 시험 상태(물리 상태와 독립)</h3>"
            "<div class='table-wrap'><table><thead><tr><th>ID</th><th>시험</th><th>내용</th><th>실행 명령</th>"
            "<th>환경</th><th>성공 기준</th><th>실패 기준</th><th>tolerance</th><th>차단 원인</th></tr></thead>"
            f"<tbody>{''.join(test_rows)}</tbody></table></div></section>"
        )
    model_summary = " · ".join(f"{esc(key)} {value}" for key, value in counts.items())
    test_summary = " · ".join(f"{esc(key)} {value}" for key, value in test_counts.items())
    return f"""<!doctype html>
<html lang="ko"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Divergence 진척 — {esc(data['branch'])}</title>
<style>
:root{{color-scheme:light dark;font:15px/1.5 system-ui,sans-serif;--line:#7776}}
body{{margin:0;background:Canvas;color:CanvasText}}header,main{{max-width:1500px;margin:auto;padding:20px}}
header{{border-bottom:1px solid var(--line)}}h1{{margin:0}}.meta,.summary{{display:flex;gap:1rem;flex-wrap:wrap}}
.pill,.model,.test{{border:1px solid var(--line);border-radius:999px;padding:.12rem .6rem}}
.stage{{margin:1.2rem 0;padding:1rem;border:1px solid var(--line);border-radius:12px}}
dl{{display:grid;grid-template-columns:minmax(150px,220px) 1fr;gap:.35rem 1rem}}dt{{font-weight:700}}dd{{margin:0;overflow-wrap:anywhere}}
.table-wrap{{overflow:auto}}table{{border-collapse:collapse;min-width:1100px;width:100%}}th,td{{border:1px solid var(--line);padding:.5rem;text-align:left;vertical-align:top}}
code{{white-space:pre-wrap;overflow-wrap:anywhere}}.foot{{opacity:.8;border-top:1px solid var(--line);padding-top:1rem}}
@media(max-width:700px){{dl{{grid-template-columns:1fr}}}}
</style></head><body>
<header><h1>Divergence 작업 진척</h1><div class="meta">
<span class="pill">규약 {esc(data['policyId'])}</span><span class="pill">모듈 {esc(data['module'])}</span>
<span class="pill">branch {esc(data['branch'])}</span><span class="pill">갱신 {esc(data['updatedAt'])}</span>
<span class="pill">물리 모델 검증 {esc(data.get('physicalModelValidation','not_run'))}</span></div>
<p>모델 상태: {model_summary}</p><p>시험 상태: {test_summary}</p>
<p>run ID: {esc(data.get('runId') or '없음')} · raw path: {esc(data.get('rawPath') or '없음')}</p>
<p>FeaturePath: {esc(', '.join(data.get('featurePath', [])))}. 문서·GUI 상태는 물리 모델 검증을 승격하지 않습니다.</p></header>
<main>{''.join(cards)}<p class="foot">생성기: standard-library Python. 네트워크, Unreal Engine, GPU를 호출하지 않습니다.</p></main>
</body></html>"""

def write_json(path: Path, data: dict[str, Any]) -> None:
    normalized = json_round_trip(data)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(normalized, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="validate existing progress JSON")
    parser.add_argument("--self-test", action="store_true", help="run offline semantic self-tests")
    parser.add_argument("--output", metavar="PATH", help="write self-contained HTML/SVG dashboard")
    parser.add_argument("--init", action="store_true", help="create initial progress JSON; fails if it already exists")
    args = parser.parse_args(argv)
    if args.init:
        if DATA_PATH.exists():
            print(f"refusing to overwrite existing progress: {DATA_PATH}", file=sys.stderr)
            return 2
        write_json(DATA_PATH, default_data())
        print(f"created {DATA_PATH}")
    if args.check:
        if not DATA_PATH.is_file():
            print(f"missing progress file: {DATA_PATH}", file=sys.stderr)
            return 2
        try:
            data = json.loads(DATA_PATH.read_text(encoding="utf-8-sig"))
        except (OSError, json.JSONDecodeError) as exc:
            print(f"invalid JSON: {exc}", file=sys.stderr)
            return 2
        errors = validate(data)
        if errors:
            print("invalid progress: " + "; ".join(errors), file=sys.stderr)
            return 1
        print(f"valid: {len(data['stages'])} stages, {sum(len(s['tests']) for s in data['stages'])} tests")
    if args.self_test:
        from test_divergence_progress import run_self_tests
        run_self_tests()
        print("self-test passed: JSON round-trip, schema, cycle, missing evidence, semantic HTML")
    if args.output:
        if not DATA_PATH.is_file():
            print(f"missing progress file: {DATA_PATH}", file=sys.stderr)
            return 2
        data = json.loads(DATA_PATH.read_text(encoding="utf-8-sig"))
        target = Path(args.output)
        if not target.is_absolute():
            target = ROOT / target
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(render_html(data) + "\n", encoding="utf-8")
        print(f"wrote {target.resolve()}")
    if not any((args.check, args.self_test, args.output, args.init)):
        parser.print_help()
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
