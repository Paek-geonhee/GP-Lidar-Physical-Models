# Divergence 통합 구현 계획

- 상태: [계획]
- 규약: GP-PARALLEL-1
- 대상: worktree GP-divergence, branch feature/divergence-preprocessing
- 소유자: Divergence 모듈 owner. Capture/통합 adapter·공통 field·cross-module 경계는 main owner
- 근거: [01 연구 계획](01_divergence_research-plan.md), [02 핵심 개념](02_divergence_core-concepts.md), [03 문헌 요약](03_divergence_literature-summary.md)과 공통 계약 문서
- 이 문서는 계획·진척 도구다. 문서/HTML 검사, pure Python 도구 테스트, 기존 native return 회귀는 센서 물리 특성의 검증·측정 완료를 뜻하지 않는다.

## 1. 문제와 범위

현재 독립 graph는 RGL native beam divergence와 return mode를 기준선으로 사용한다. 참조 전처리 타입 FRGLDivergencePreprocessor는 선언되어 있으나, 소스 확인 시 대응 Private 구현 파일은 없고 통합 graph에 sample 생성·실제 후보 수집·compact 재매핑이 연결되어 있지 않다. PROJECT_STATUS의 판단처럼 센서별 Divergence 특성 보존은 미구현/미검증이다.

목표는 중심 ray와 센서별 보조 ray를 결정적으로 만들고, 각 ray를 실제 Scene 교차 query에 제출해 나온 후보만 원 ray로 묶는 것이다. 중심 hit의 위치를 옆으로 복사하거나 hit 하나에서 가려진 표면을 합성하지 않는다. Noise·Intensity 모델을 구현하지 않는다. native RGL 결과는 비교 기준선이며 한 출력에 native와 CPU 특성을 겹쳐 적용하지 않는다.

## 2. 핵심 개념과 공통 계약

공통 키는 GP-PARALLEL-1을 그대로 소비한다.

- CaptureKey = (StableSensorId, CaptureSequence)
- RayKey = (CaptureKey, LocalRayIndex, DivergenceSampleIndex)
- ReturnKey = (RayKey, ReturnOccurrence)
- DivergenceSampleIndex 0은 center다. ReturnOccurrence는 같은 RGL_FIELD_RAY_IDX_U32가 여러 번 나타나는 출력에서 각 실제 occurrence를 구분한다. 배열 위치는 identity가 아니다.
- FeaturePath는 zero, common-native, sensor-cpu 중 하나다. divergence가 있는 출력 경로를 capture별로 기록하고 native divergence와 CPU supplemental sample을 같은 결과에 중복 적용하지 않는다.
- compact 후 RGL_FIELD_RAY_IDX_U32와 capture별 immutable sidecar로 RayKey를 복원한다. miss는 miss 통계로만 유지한다.
- Unreal 좌표는 cm·왼손, RGL ray 입력은 m·오른손이다. FRGLCoordinateConverter와 센서 원점을 재사용하고 Y 부호 반전을 명시한다. 거리/range는 m, 내부 UE 위치는 cm다.
- UObject, 설정, pose는 Game Thread에서 snapshot한다. worker는 값·배열 복사본만 받는다. process-global Scene의 update/run/release 순서를 별도 보장하고 graph 실행 중 handle을 수정·파괴하지 않는다.
- 현재 busy 계약은 DropNewest, pending depth 1이다. 변경은 공통 owner 승인과 dropped/completed scan·latency 비교를 선행한다.

sample footprint 제안은 H/V가 full-angle로 확정된 경우에만 alpha_h=H/2, alpha_v=V/2, A(r)=r*tan(alpha_h), B(r)=r*tan(alpha_v)로 쓴다. H/V convention과 supplemental sampling 규칙은 아직 보류이므로 코드 상수나 문서 수치로 확정하지 않는다. 안정 seed/sample 식별에는 StableSensorId, CaptureSequence, LocalRayIndex, DivergenceSampleIndex와 model tag가 필요하다.

### 다이어그램 1 — 공통 pipeline과 소유 경계

설명: 세 모듈 순서는 공통 계약이다. Divergence owner는 sample/candidate 계약을 제공하고 main은 capture fan-in, 통합 adapter, publisher 경계를 소유한다. 점선은 미연결 계획 단계다.

~~~mermaid
flowchart LR
  N1["Noise angular-ray<br/>Noise owner"] --> D["Divergence sample + real raytrace<br/>Divergence owner"]
  D --> C["compact + ReturnKey remap<br/>Divergence candidate contract"]
  C --> N2["Noise hitpoint/distance<br/>Noise owner"]
  N2 --> I["Intensity evaluation<br/>Intensity owner"]
  I --> P["sensor-local transform + publish<br/>main adapter"]
  M["main: CaptureKey / unified adapter / shared fields"] -. "contract + integration handoff" .-> D
  M -. "publish and regression ownership" .-> P
  classDef impl fill:#d9ead3,stroke:#38761d,color:#111
  classDef plan fill:#fff2cc,stroke:#bf9000,color:#111
  classDef hold fill:#f4cccc,stroke:#990000,color:#111
  class N1,C,I impl
  class D,N2,P plan
  class M hold
~~~

범례: 녹색은 기준 문서에서 타입/현재 경로가 [구현]으로 기록됨, 노랑은 연결·검증 전 [계획], 빨강은 main의 인터페이스/통합 승인 대기 [보류]다. 색은 이 계획의 실제 실행 상태를 승격하지 않는다.

### 다이어그램 2 — Divergence 데이터·스레드·좌표 흐름

설명: GT에서 immutable capture와 sidecar를 만들고 Worker에는 값만 넘긴다. RGL m/RH 변환 후 얻은 compact ray index로 원 capture의 RayKey를 복원한다. 출력은 원 센서 기준으로 변환한다.

~~~mermaid
sequenceDiagram
  participant GT as Game Thread
  participant D as Divergence CPU reference
  participant W as Worker / RGL shared Scene
  participant R as Readback + candidate grouping
  GT->>GT: UObject/config/pose snapshot; CaptureKey
  GT->>D: cm, sensor-local ray values + settings copy
  D->>D: center index 0 + deterministic supplemental; sidecar RayKey
  D->>W: copied rays; UE cm/LH to RGL m/RH via FRGLCoordinateConverter
  W->>W: actual Scene intersections; no UObject access
  W->>R: compact fields + RGL_FIELD_RAY_IDX_U32
  R->>R: sidecar remap; actual hits only; ReturnOccurrence
  R->>GT: immutable candidate records / completion
  GT->>GT: preserve sensor origin; output fields and publisher handoff
~~~

범례: 실선은 현 계약/참조 경로, raytrace-to-candidate와 publisher 연결은 [계획]. Scene lock/lifetime, compact 시 occurrence 규칙은 통합 전 [보류] 경계다.

### 다이어그램 3 — 단계 의존성과 상태 전이

설명: S1-S4는 Divergence 구현 소유이며 S0/S5의 공통 field와 unified adapter는 main에 handoff한다. 상태와 시험 결과는 별도 축이다.

~~~mermaid
flowchart TD
  S0["S0 main contract handoff<br/>[보류]"] --> S1["S1 reference samples + zero identity<br/>[계획]"]
  S1 --> S2["S2 emitted-ray sidecar + compact map<br/>[계획]"]
  S2 --> S3["S3 Scene candidates + lifecycle<br/>[계획]"]
  S3 --> S4["S4 grouping + return policy<br/>[계획]"]
  S0 --> S5["S5 main unified adapter + publisher fields<br/>[보류]"]
  S4 --> S5
  S5 --> S6["S6 I-C/U-C + sequential GPU measurement<br/>[보류]"]
  T["test status: not_run / passed / failed / blocked"] -. "각 stage별 별도 기록" .-> S1
  classDef plan fill:#fff2cc,stroke:#bf9000,color:#111
  classDef hold fill:#f4cccc,stroke:#990000,color:#111
  class S1,S2,S3,S4 plan
  class S0,S5,S6,T hold
~~~

범례: [계획]은 구현 전, [구현]은 소스 존재, [검증]은 기능 기준 통과, [측정]은 프로토콜 실행 결과, [보류]는 선행 합의/증거 부족을 뜻한다. test status는 위 다섯 상태와 독립된 not_run/passed/failed/blocked 값이다.

## 3. 단계별 구현·검증 계약

모든 새 파일은 Divergence worktree의 Docs/PhysicalModels/divergence/**에 한정한다. 아래 C++/adapter 경로는 후속 구현 권한이 생길 때만 사용하며 이번 문서 작업에서 수정하지 않는다. 허용 module 경로는 policy의 소유 범위를 따른다. 공통 파일과 통합 adapter는 main에서만 수정한다.

| 단계 / owner | 선행조건·입력 | 처리와 출력 산출물 | 허용 경로 |
|---|---|---|---|
| S0 계약 handoff / main | GP-PARALLEL-1, key·FeaturePath·unit 계약 | Divergence input/output fields, sidecar lifetime, ReturnOccurrence와 publisher field consumer를 main에서 확정. 결과: versioned interface note와 승인된 test IDs | main: AGENTS.md, 공통 문서, RGLUnifiedLidarSubsystem.*, shared feature types/tests |
| S1 reference samples / Divergence | S0 key·unit 확정; FRGLPhysicalRay/settings | center + supplemental 결정 생성, zero identity, deterministic mapping; 결과: 전용 reference source 및 unit automation | Divergence public header, Private/RGLDivergencePreprocessor.cpp, Private/Tests/RGLDivergence/** |
| S2 emitted rays + sidecar / Divergence | S1 sample ID 확정, main이 sidecar consumer 계약 제공 | emitted index→RayKey immutable map; unique sample key; 결과: mapping test와 metadata fixture | 위 Divergence 코드/전용 tests |
| S3 Scene candidate lifecycle / Divergence와 main Scene owner | S2 remap, Scene serialization/lifetime 순서 확정 | 실제 query hit/miss, raw fields/Scene entity provenance, pending work drain; 결과: scene fixture와 candidate records | Divergence 전용 코드/tests; shared Scene 변경은 main handoff |
| S4 grouping + return / Divergence, Strongest는 Intensity owner와 main 협의 | S3 실제 후보, ReturnKey occurrence 계약 | RayKey별 실제 후보 grouping; First/Last/Second/dual은 후보 존재 수만큼만 반환. duplicate/tie deterministic rule 확정 | Divergence 전용 code/tests; shared ReturnMode enum는 main owner |
| S5 unified adapter/publisher / main | S0-S4 handoff 승인, Noise/Intensity interface와 ordering 고정 | FeaturePath 단일값, PointCloud raw fields와 ROS2 fields, sensor/topic/frame 분리; 결과: 통합 adapter와 cross-module tests | main 통합 source/config/tests만 |
| S6 정확도·성능 / main + module owners | S5 기능 회귀 통과, scene/conditions/tolerance frozen | I-N/native, I-C, U-Z, U-C와 조합 시험; sequential GPU complete/readback/CPU times; 결과: 새 run ID별 raw + manifest + 판정 | Docs/Reports run-ID 경로와 실험 raw output만, 덮어쓰기 금지 |

Divergence 단계 상태는 현재 S1의 참조 타입/설정 계약이 [구현]으로 문서화돼 있다는 근거만 있다. 대응 private .cpp 파일은 현재 없고, 새 테스트도 확인되지 않았다. 따라서 S1의 순수 계산 완료를 주장하지 않으며 S2-S6는 [계획]/[보류]다. 단계 상태는 Python 진척 자료의 evidence와 함께 갱신한다.

## 4. 자동화 test matrix와 판정

현재 확인된 자동화 test는 RGL.Sensor.ReturnModeCandidateSelection (Private/Tests/RGLReturnModeTests.cpp)이며 native RGL return 기준에 속한다. divergence 전용 test ID는 아직 등록되지 않았다. 제안 ID는 아래처럼 미실행으로 기록하고, 실제 IMPLEMENT_SIMPLE_AUTOMATION_TEST 등록 전에는 실행 가능한 테스트처럼 표시하지 않는다.

| 제안 ID / test status | 내용·성공 기준 | 실패 기준 | 실행 명령·환경 |
|---|---|---|---|
| DVG.Ref.ZeroIdentity / not_run | disabled 또는 H=V=0에서 sample 1개, index 0, input ray/key/range 보존 | 누락·추가 sample, key/값 변형 | 계획: Editor automation filter 추가 후 UnrealEditor-Cmd.exe GP.uproject -ExecCmds="Automation RunTests RGL.Divergence.Ref.ZeroIdentity;Quit"; UE 5.8 |
| DVG.Ref.Determinism / not_run | 동일 입력/key/seed에서 sample 방향·sidecar byte-equivalent | 순서/값/키 변동 | 위와 동일, pure CPU test |
| DVG.Remap.Compact / not_run | RGL_FIELD_RAY_IDX_U32 순서가 섞여도 original RayKey 복원, duplicate ray index는 별도 occurrence 보존 | array offset 추정, 누락/충돌/다른 센서 귀속 | 제안 filter RGL.Divergence.Remap.Compact; Scene integration |
| DVG.Scene.RealCandidates / not_run | 얇은 전경+후면 평면에서 서로 다른 sample의 실제 entity/distance candidate 회수 | hit 복제, 없는 Second 생성, wrong entity | 제안 filter RGL.Divergence.Scene.RealCandidates; Editor/RGL/GPU 환경 |
| DVG.Return.Grouping / not_run | First/Last/dual은 실제 candidate 수 이내, key별 안정 ordering; Strongest는 authoritative intensity field 합의 후 실행 | 존재하지 않는 candidate, 불안정 tie/duplicate 처리 | 제안 filter RGL.Divergence.Return.Grouping; main+Intensity handoff 후 |
| DVG.Lifecycle.DropNewest / not_run | pending depth1에서 신규 capture drop, drain/shutdown 뒤 Scene handle 사용 없음 | use-after-free/race, depth 증가, drop count 불일치 | 제안 filter RGL.Divergence.Lifecycle.DropNewest; Editor+shared Scene integration |
| DVG.AB.I-C-U-C / blocked | 독립 CPU candidate(I-C)와 unified CPU candidate(U-C) 정합·비용을 동일 조건에서 비교 | key/geometry mismatch 또는 실행 조건 불일치 | main unified adapter와 schedule 결정 후; GPU/CUDA/RGL/UE, 10초 warm-up, 30–60초 측정, 조건당 최소 3회 |
| DVG.Native.ReturnBaseline / not_run | 기존 RGL.Sensor.ReturnModeCandidateSelection native baseline | 기존 자동화 assertion 실패 | 현재 전체 RGL 범위: Scripts\\Run-RGLSceneTests.cmd; ROS2/CUDA/OptiX/UE 설치 필요, NullRHI 기능 시험 |
| DVG.Tool.Progress / passed (도구 전용; 물리 모델 시험 아님) | schema, DAG, evidence, HTML 정상 렌더 의미 검증 | 잘못된 schema/cycle/missing evidence/빈 UI | python Docs/PhysicalModels/divergence/tools/test_divergence_progress.py -v; 표준 Python, 네트워크 불필요 |

Run-RGLSceneTests.cmd는 이름과 달리 RGL.* 전체 테스트와 FPS 시험을 포함하는 장시간 실행 명령이다. 계획/도구 문서 작업에서는 실행하지 않는다. DVG native baseline 전용 filter는 현재 스크립트에서 바로 선택할 수 없으며, 위 전체 명령은 향후 통합 회귀용이다.

## 5. 허용오차 확정 시점과 성공/실패 게이트

PROJECT_STATUS는 Divergence 보조 ray/candidate/remap을 미검증으로 기록한다. EXPERIMENT_PROTOCOL은 fixed target tolerance를 요구하지만 numeric tolerance는 아직 없다. 수치를 임의로 넣지 않는다.

- S1 pure sample: zero identity의 sample count/key 보존은 exact equality. 방향 단위화 허용오차는 구현 및 float precision 확인 뒤 DVG.Ref 테스트 등록 전에 protocol/테스트 fixture에 확정한다.
- S2 mapping: CaptureKey/RayKey/ReturnKey와 FeaturePath는 exact match, 중복·누락 0건. occurrence 번호 안정 규칙은 test fixture 생성 전에 확정한다.
- S3 geometry: distance/position/entity tolerance는 baseline native와 동일 Scene의 반복 정밀도, RGL field precision, Scene scale을 측정해 본 test run 전에 기록한다. 그 전에는 test blocked.
- S4 return: 실제 후보 count/key/type exact; 동률 거리 epsilon과 duplicate sample 처리 우선순위는 구현 전 보류 상태를 해소한다.
- S6 accuracy: 조건별 tolerance, scan drop 상한, warm-up, 반복 수, 하드웨어/소프트웨어 manifest를 run ID 발급 전에 freeze한다. 미달이면 [검증]/[측정]으로 승격하지 않는다.
- 성공: miss가 hit로 바뀌지 않고, 같은 key에 실제 존재한 candidate만 출력되며, integration에서 sensor/ray 재분배 오류 0건. 실패: key mismatch/누락, 잘못된 candidate, hidden return 합성, non-finite point, 설정/경로 provenance 손실.

## 6. 상태와 진척 확인

모델 상태는 [계획]/[구현]/[검증]/[측정]/[보류], 자동화 시험 상태는 not_run/passed/failed/blocked로 독립 기록한다. 문서·GUI가 완성돼도 physical model status는 바뀌지 않는다.

- 진척 데이터: progress.json. 각 stage에 owner, preconditions, inputs, outputs, allowedPaths, acceptance, toleranceGate, evidence, tests를 둔다.
- 도구: tools/divergence_progress.py. 루트는 __file__ 위치 기준, 네트워크/UE/GPU 호출 없음.
- 재생성: python Docs/PhysicalModels/divergence/tools/divergence_progress.py --output Docs/PhysicalModels/divergence/divergence-progress.html
- 점검: python Docs/PhysicalModels/divergence/tools/divergence_progress.py --check; 자체 검증: 같은 경로에 --self-test; unittest: python Docs/PhysicalModels/divergence/tools/test_divergence_progress.py -v.
- 완료 근거는 구현 소스/test ID/실행 결과를 경로와 run ID로 연결한다. 현재 신규 run ID/raw path는 none이며 원시 실험 기록은 만들거나 덮어쓰지 않았다.

## 7. 미결정 handoff와 제한

1. main: unified adapter에서 CaptureKey/RayKey, candidate sidecar consumer, ReturnOccurrence, raw result fields, PointCloud/ROS2 publisher field mapping을 승인한다. Divergence branch는 shared subsystem/adapter를 수정하지 않는다.
2. main + Intensity owner: Strongest가 참조할 authoritative intensity/reflectivity field, material/entity 우선순위, 후보 selection 시점을 합의한다.
3. Divergence owner + main: duplicate sample, 같은 distance/entity 후보, float tie epsilon의 deterministic policy를 test 전에 정한다.
4. main Scene owner: process-global Scene update/run/release serialization, pending drain, World shutdown/lifecycle 책임을 확정한다.
5. main + Noise owner: fixed pipeline에서 Noise angular-ray가 sample 생성보다 앞에 오도록 interface 순서를 확인한다.
6. main + all owners: I-C/U-C definition, native/CPU exclusion and combination matrix, publish on/off, serial GPU completion/readback timing, sample N matrix, repeat schedule를 freeze한다. GPU batch concurrency 금지/순차 비교 정책을 main이 결정한다.
7. Docs/EXPERIMENT_PROTOCOL.md의 numeric geometric tolerances와 allowed scan-drop rate는 각 자동화 fixture/성능 run 이전에 protocol owner가 승인·기록한다.

이번 범위는 문서·진척 도구다. Divergence implementation source, Unreal build, physical-model automation, ROS2, GPU experiment, commit/merge는 수행하지 않았다. 실센서와 비교 전 Sim-to-Real 검증 완료라고 표현하지 않는다.
