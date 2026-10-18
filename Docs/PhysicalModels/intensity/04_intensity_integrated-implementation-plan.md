# Intensity 통합 구현 계획

상태: **[계획]** — 아래 단계는 작업 설계이며 CPU Intensity의 구현·기능 검증·통계 검증·성능 측정을 뜻하지 않는다.
기준일: 2026-10-18 | 규약: `GP-PARALLEL-1` | owner: `feature/intensity-preprocessing`

## 1. 문제와 범위

통합 RGL 실행은 여러 센서의 ray를 공유 graph로 처리하지만 물리 특성 설정은 현재 subsystem 공통 값이다. `PROJECT_STATUS.md`는 센서별 CPU Noise·Divergence·Intensity 경로가 실행 graph에 연결되지 않았다고 기록한다. Intensity 헤더와 `FRGLPhysicalHit`/`FRGLIntensityInput` 설정 자료형은 존재하지만 `RGLIntensityPreprocessor.cpp`는 없고, `Apply`의 실행 구현이나 통합 adapter 연결을 확인하지 못했다. 그러므로 센서별 Intensity 보존은 아직 `[보류]`다.

이 계획의 목적은 선택된 실제 hit/return에 대해 native intensity와 material reflectivity의 출처를 구분하고, 센서 설정별 결정적 CPU 값을 기존 `x,y,z,intensity` 결과에 연결하기 위한 계약·hand-off·검증 순서를 고정하는 것이다. Intensity owner는 순수 계산과 모듈 문서를 맡는다. 공통 candidate/return pipeline, capture sidecar, 통합 adapter, publisher 경계와 통합 회귀는 **main 단일 소유**다.

범위에는 `DefaultIntensity`, `ReflectivityAlpha`, native/entity intensity, reflectivity 입력의 유효성·provenance, 기존 field/topic/frame/count 보존, compact 후 sensor/ray/return 재매핑, zero/native/CPU 기준선이 포함된다. 거리 감쇠·역제곱·대기 모델, 새 texture/material 자동 변환, CUDA/RGL 확장, 실센서 calibration은 범위 밖이다. 감쇠는 별도 설계·결정 전에는 추가하지 않는다.

## 2. 핵심 개념과 현재 사실

- **관측값을 구분한다.** `RGL_FIELD_INTENSITY_F32`는 native 출력 intensity, `RGL_FIELD_REFLECTIVITY_F32`는 material reflectivity, `DefaultIntensity`는 texture/input fallback 설정, `ReflectivityAlpha`는 RGL의 alpha 설정값이다. 같은 물리량으로 취급하거나 CPU 계산에서 출처를 지우지 않는다.
- **경로를 상호 배타적으로 기록한다.** 출력별 `FeaturePath`는 `zero`, `common-native`, `sensor-cpu` 중 하나다. native 특성과 CPU 보정을 같은 출력에 중복 적용하지 않는다.
- **계산은 선택된 hit/return 단위다.** Intensity는 geometry를 바꾸지 않는다. hit가 아닌 항목은 publish하지 않는다. Intensity 자체는 난수를 사용하지 않는다.
- **모델식은 아직 없다.** 후보 우선순위 `valid native/entity → valid reflectivity를 사용하는 material model → DefaultIntensity`는 검토안이다. material 결합식, native invalid fallback, clamp 상한, off/zero identity semantics는 main과 Intensity 계약에서 결정해야 하며 여기서 임의 수식을 채택하지 않는다.
- **현재 부분 구현은 자료형 선언이다.** `FRGLIntensityInput`, `FRGLIntensityPreprocessSettings`, `FRGLPhysicalHit`, `FRGLIntensityPreprocessor::Apply` 선언은 확인했지만 순수 함수 body, reflectivity yield, main adapter 연결을 확인하지 못했다. `RGL.Sensor.FiveSensorExecutionModes` 등 기존 테스트가 있다는 사실은 이 CPU Intensity 검증 결과가 아니다.

## 3. 처리 흐름과 소유 위치

아래 범례는 pipeline 설계 상태다. `구현`은 현재 확인된 기반 경로/선언, `계획`은 아직 연결되지 않은 제안, `보류`는 외부 결정 또는 공통 계약 hand-off가 필요한 경계다.

```mermaid
flowchart LR
  subgraph Main[main 소유 공통 pipeline / adapter]
    N[Noise angular-ray\n기반 경로 구현, CPU 연결 계획]
    D[Divergence samples + RGL raytrace\n기반 graph 구현, sensor별 후보 계획]
    C[compact + candidate/return selection\n공통 소유; 동률/중복 규칙 보류]
    H[Noise hitpoint/distance\n후처리 stage 계획]
    A[공통 adapter + publish schema\nmain 단일 소유]
  end
  subgraph Owner[Intensity owner: 이 worktree]
    I[Intensity input/proc declarations\n[구현]]
    P[순수 sensor CPU evaluator\n[계획]]
  end
  N --> D --> C --> H --> P --> A
  I -. 입력·provenance contract .-> P
  S[Strongest가 intensity score를 요구할 수 있음\nmain handoff [보류]] -. 선택 시점 결정 .-> C
```

**그림 1 설명.** 기존 native raytrace/publish 기반과 자료형 선언은 프로젝트 현황의 `[구현]` 근거다. CPU evaluator와 모듈별 통합 연결은 `[계획]`이며, candidate selection의 score와 최종 intensity 순서는 `[보류]`다. 회색/점선 hand-off를 Intensity owner가 공통 adapter로 임의 구현하지 않는다.

## 4. 데이터 입출력, 좌표·단위, thread 계약

공통 식별 키는 변경하지 않는다.

```text
CaptureKey = (StableSensorId, CaptureSequence)
RayKey     = (CaptureKey, LocalRayIndex, DivergenceSampleIndex)
ReturnKey  = (RayKey, ReturnOccurrence)
```

`DivergenceSampleIndex=0`은 center ray다. compact 뒤에는 배열 위치가 아니라 `RGL_FIELD_RAY_IDX_U32`와 capture별 immutable sidecar로 `RayKey`를 복원한다. 같은 ray에서 여러 return이 나오면 `ReturnOccurrence`를 유지한다. 어느 candidate가 strongest인지, 동점 정렬, duplicate 제거와 ReturnOccurrence 발급은 main/Divergence producer hand-off다.

| 데이터 | Intensity 입력·출력 계약 | 단위·좌표·owner |
|---|---|---|
| capture/ray key | `CaptureKey`, `RayKey`, `ReturnKey`; 입력 ID를 출력에 보존 | 안정된 실험 ID와 capture-local sequence; sidecar는 main 소유 |
| hit geometry | `bIsHit`, `PositionSensorLocal`, `DirectionSensorLocal`, `DistanceMeters`; Intensity는 수정 금지 | 거리 m. UE 좌표는 cm·왼손, RGL은 m·오른손이며 `FRGLCoordinateConverter`가 Y 부호를 바꾼다. sensor origin을 월드 원점으로 대체하지 않는다. `PositionSensorLocal`의 adapter 전달 단위는 main hand-off로 명시 필요 [보류] |
| native intensity | 존재 flag와 finite 값; 현재 `RGL_FIELD_INTENSITY_F32` yield의 per-return 연결 여부 확인 필요 | 원 native field scale; reflectivity와 혼합하지 않음 |
| reflectivity/material | 값과 별도 존재·유효성 의미가 필요. 현재 선언 자료형에는 `Reflectivity` 기본값이 있지만 존재 flag를 확인하지 못함 | 무차원 scalar 후보 `[0,1]`; material/entity source·raw field yield는 [보류] |
| settings | `bEnabled`, `DefaultIntensity`, `ReflectivityAlpha`; 감쇠 기본 경로 없음 | sensor snapshot 값; 실제 native/CPU precedence와 off semantics는 [보류] |
| output | 유한 intensity, input ReturnKey·FeaturePath; 기존 `x,y,z,intensity`, topic/frame/count 유지 | geometry 불변; publisher와 final field 작성 위치는 main 소유·확정 필요 |

```mermaid
sequenceDiagram
  participant GT as Game Thread
  participant Main as main capture/sidecar
  participant RGL as RGL Scene/graph
  participant W as Worker / CPU evaluator
  participant Pub as main publisher
  GT->>GT: UObject/material 조회, pose/settings snapshot
  GT->>Main: owned scalar/array copy + CaptureKey [계획]
  Main->>RGL: rays + immutable RayKey sidecar
  RGL-->>Main: compact hit, ray_idx, native intensity [일부 field yield 구현]
  Main->>Main: ReturnKey 복원·candidate 선택 [공통 계약]
  Note over Main: reflectivity raw yield와 Strongest score 시점 [보류 handoff]
  Main->>W: selected hit snapshot, 거리 m, material/native provenance
  W->>W: 순수 evaluator; XYZ/key 변경 없이 finite intensity
  W-->>Main: ReturnKey + intensity + FeaturePath
  Main->>Pub: 기존 schema, frame/topic/count 보존 [publisher main 소유]
```

**그림 2 설명.** UObject와 material 조회는 Game Thread에서만 한다. Worker는 복사된 값만 쓴다. 입력 snapshot의 sensor-local 위치 단위와 RGL raw field 구성은 main이 schema에 명시하기 전까지 소비자가 추정하지 않는다. 기본 Scene은 process-global이므로 graph 실행·갱신·해제와 worker 완료 순서를 관리하고, graph 작업 중 수정/파괴하지 않는다. mode 변경·센서 제거·World 종료 전에 pending 작업과 Scene 수명을 정리한다. 현재 busy 정책 `DropNewest`, depth 1을 유지하며 변경이 필요하면 dropped/completed scan과 latency 조건을 함께 갱신한다.

## 5. 구현 단계와 상태 전환

단계 상태는 `[계획]`, `[구현]`, `[검증]`, `[측정]`, `[보류]`다. 시험 상태는 별도 축 `not_run`, `passed`, `failed`, `blocked`다. 시험 ID가 문서에 제안되거나 파일이 존재해도 실행 결과가 되지 않는다.

| Stage | 현재 상태 / owner | 선행조건 | 입력 → 출력 / 산출물·허용경로 |
|---|---|---|---|
| `INT-S0` 기존 선언 inventory | [구현] / Intensity | none | 현 `FRGLIntensityInput`·settings·hit·Apply 선언을 문서화; 읽기 전용 근거만 |
| `INT-S1` 계약·main handoff | [보류] / main 계약, Intensity proposal | S0 | source precedence, existence flag, material 식, off/invalid semantics, position unit, selection timing과 output schema 결정; Intensity proposal은 `Docs/PhysicalModels/intensity/**`만 |
| `INT-S2` 순수 계산·identity | [계획] / Intensity | S1 decisions | immutable hit/input/settings → finite scalar + unchanged XYZ/key; 전용 구현/테스트 후보 `RGLIntensityPreprocessor.cpp`, `Private/Tests/RGLIntensity/**` |
| `INT-S3` 공통 interface handoff | [보류] / main 생산, Intensity 소비 | S1, S2 pure contract | candidate per-return input/output schema, raw field/provenance, unit/lifetime/error contract와 test ID를 main에서 확정 |
| `INT-S4` main adapter·통합 | [계획] / main 단일 owner; Intensity 제공자는 pure API | S3, Noise/Divergence producer 계약 | compact mapping → selected ReturnKey → one FeaturePath → publisher field; main 공통 adapter만 main 경로에서 수정 |
| `INT-S5` 기능 회귀 | [계획] / main 통합 회귀, Intensity 시험 지원 | S2–S4 | 다중 센서·dual return·invalid·identity·field parity, topic/frame/count; 시험은 main 공통 회귀 또는 Intensity 전용 test 경로 |
| `INT-S6` 통계·A/B·성능 | [계획] / main 실행 조정, 각 owner 분석 | S5 통과, tolerance 사전 확정 | zero/native/CPU 및 I/U 비교; 실행별 manifest·raw 보존, GPU 조건 순차 실행 |
| `INT-S7` 10센서 데모 | [계획] / main 통합·publisher, Intensity 설정 제공 | S5, S6 조건 안정 | 센서별 값/출력 분리와 10개 센서의 point/topic/frame/count 증거; scene/asset 생성 전 기존 환경 확인 |

**완료/실패 규칙.** 계획에서 구현으로는 실제 코드와 해당 단계 산출물이 생길 때만 이동한다. 기능 테스트가 모두 통과하고 기록이 연결될 때만 `[검증]`으로 올린다. 프로토콜 조건·반복·환경·실행 ID·원시 데이터가 있고 판정기준을 통과한 경우에만 `[측정]`을 쓴다. 불명확한 공통 계약은 `[보류]`; test `failed`는 실패 로그·재현 조건을 기록하고 stage를 자동 승격하지 않는다. 수정 후 재실행은 새 run ID를 쓰고 과거 raw를 덮어쓰지 않는다. 검증 이후 코드/계약이 바뀌면 영향을 받은 단계는 `[구현]` 또는 `[계획]`으로 되돌린다.

Tolerance는 `INT-S1`에서 입력 field·material model과 실패 조건을 확정한 뒤, 첫 fixture/통계 실행 전에 사전 기록한다. 수치가 정해지지 않았으므로 이 문서에서 임의 tolerance를 넣지 않는다. 이후 tolerance 변경은 이유와 새 run ID를 남긴다.

### 단계 의존성과 상태전환 도식

```mermaid
flowchart TD
  S0["INT-S0 기존 선언<br/>[구현]"] --> S1["INT-S1 계약·handoff<br/>[보류]"]
  S1 --> S2["INT-S2 순수 계산<br/>[계획]"]
  S2 --> S3["INT-S3 main interface<br/>[보류]"]
  S3 --> S4["INT-S4 main adapter·통합<br/>[보류]"]
  S4 --> S5["INT-S5 기능 회귀<br/>[계획]"]
  S5 --> S6["INT-S6 통계·A/B·성능<br/>[계획]"]
  S6 --> S7["INT-S7 10센서 demo<br/>[계획]"]
  S1 -. unresolved decisions .-> HOLD["[보류]: owner 결정 필요"]
  S5 -. any required test failed .-> FIX["수정 후 새 실행 ID"]
  FIX -. status returns to [구현] .-> S2
```

**그림 3 범례와 해석.** 실선은 선행 stage 의존성, 점선은 차단/수정 handoff다. 괄호 상태는 2026-10-18 현재 기록이며, test 상태 `not_run/passed/failed/blocked`와 별개다. stage는 실제 산출물로 `[계획]→[구현]`, 필수 자동화 gate 통과로 `[검증]`, 반복·환경·원시 데이터와 사전 판정 통과로 `[측정]`으로만 전환한다. 계약 미결정은 `[보류]`이며 통과한 문서·도구 검사만으로 물리 stage를 승격하지 않는다.
## 6. 자동화 시험·판정·실행 계획

아래 Intensity 전용 ID와 명령은 **제안이며 현재 등록/미구현·미실행**이다. 환경은 UE 5.8 Win64/프로젝트 RGL 0.21.0 기준으로 계획한다. `Scripts\Run-RGLSceneTests.cmd`는 전체 `RGL.*`와 FPS 경로를 포함하므로 실제 자동화 범위는 `-Inner.cmd`에서 확인한다. 이 문서 작업에서는 UE/GPU 시험을 실행하지 않는다.

| 단계 / 제안 ID | 시험 대상·입력 | 실행/환경 | 성공 기준 | 실패 판정 / tolerance 시점 | 현재 기록 |
|---|---|---|---|---|---|
| S1 `RGL.Intensity.Contract` | native/material/default 존재 조합, off/invalid precedence | main handoff review; UE 실행 아님 | 각 입력에 source·validity·단위가 단일하게 지정되고 `FeaturePath`가 배타적 | 선택 규칙·position 단위 미합의면 blocked; 수치 tolerance 해당 없음 | not_run, run ID 없음 |
| S2 `RGL.Intensity.Identity`, `.Finite`, `.GeometryInvariant` | enabled/off, hit/miss, NaN/Inf/음수 경계, 동일 입력 반복 | 제안 Editor automation: `Automation RunTests RGL.Intensity.*`; UE 5.8 Win64 Editor, 등록 필요 | off 계약 identity, finite/nonnegative 결과, XYZ/ReturnKey 불변, 결정적 같은 입력 결과 | 모델·fallback·상한 미결정 시 blocked; tolerance는 S1과 fixture 설계 때 사전 고정 | 미구현·not_run |
| S2 `RGL.Intensity.SourcePrecedence` | 유효/무효 native, reflectivity 존재/부재, default fallback | 위 전용 Editor filter; 시험 미등록 | 결정된 source만 한 번 적용, provenance 보존 | reflectivity existence와 식 미결정이면 blocked; 수치 tolerance S1 후 | 미구현·not_run |
| S3 `RGL.Intensity.ReturnMapping` | compact reorder, 동일 ray index의 ReturnOccurrence 여러 개, 두 센서 | main integration automation filter 제안 | 모든 출력의 SensorId/LocalRayIndex/sample/occurrence 오귀속 0건 | producer의 tie/dedup 미결정이면 blocked | 미구현·not_run |
| S4–S5 `RGL.Intensity.MultiSensorDualReturn` | 센서별 다른 입력, dual return, miss 포함 | main `RGL.*` automation 및 subscriber; GPU fixture | cross-sensor leak 0, selected return mapping 보존, 기존 count/frame/topic 일치 | Strongest/select stage 미확정이면 blocked; 허용률/tolerance는 사전 결정 | 미구현·not_run |
| S5 `RGL.Intensity.PointCloudRosParity` | output scalar와 ROS 2 raw `PointCloud2` | 제안 `Scripts\Check-RGLLidarTopic.cmd` + 수신 raw 검사; ROS 2 Jazzy/domain 42 환경 | `x,y,z,intensity` field datatype/offset/point_step, frame/stamp/count, finite 값 동일 | subscriber 수신 없으면 publisher 완료 판정 불가; schema tolerance 없음 | 미구현·not_run |
| S6 `I-Z`, `I-N`, `U-Z`, `I-C`, `U-C`, `I-N vs U-C` | 독립/통합, zero/native/CPU 비교 | 제안 `Scripts\Run-RGLFpsBenchmark.cmd` 또는 전용 harness; 같은 GPU에서 조건별 순차 실행 | accuracy와 CPU/GPU/yield/readback/publish/전체 latency 동시 기록, 조건별 manifest/raw 저장 | `I-N vs U-C`는 모델과 구조가 함께 달라 구조 단독 효과로 해석 금지; 정확도 허용차·scan drop 허용률은 실행 전에 기록 | 미실행, run ID/raw path 없음 |
| S6 조합 `Noise×Intensity`, `Divergence×Intensity` | 특성 조합에서 field/geometry/mapping 유지 | 공통 GPU에서 다른 조건 종료 뒤 순차 실행; 같은 장면·pose·ray·return·publish | 조합 원인 분리가 가능한 per-module baseline 및 raw | 한 GPU에 동시 실험 금지; upstream contract 없으면 blocked | 미실행, run ID/raw path 없음 |
| S7 `RGL.Intensity.TenSensorDemo` | 10개 안정된 sensor ID, 구별 설정, 통합 publisher | main demo/ROS subscriber; UE 5.8 Win64 + configured ROS 2 Jazzy | 10센서 mapping, topic/frame/count 분리와 모든 Intensity field finite | demo scene 저장 여부·topic grouping·publish mode 사전 확정; sensor별 tolerance는 S1/fixture 때 | 미구현·not_run |

`I-C`와 `U-C`가 같은 CPU reference·입력 조건일 때 실행 구조 차이를 비교한다. `I-N`과 `U-C`는 native/CPU와 independent/unified가 동시에 변하므로 종합 A/B로만 해석한다. 각 조건은 warm-up 10초, 측정 30–60초, 최소 3회 반복과 min/max/mean/median/p95/p99/stddev를 기록한다. GPU는 동일 장치에서 조건별 순차 수행한다. `rgl_graph_run()` 제출시간만 GPU 완료시간으로 보고하지 않고 terminal yield/readback 대기를 분리한다.

실행 전 manifest에 commit/worktree, 설정 hash, UE/RGL/CUDA/OptiX/GPU/driver/ROS 식별자, 장면/pose/ray/profile, publish mode, scan-drop 허용률과 tolerance를 기록한다. 실행별 run ID와 raw root는 [환경 문서](../../ROS2_RVIZ2_ENVIRONMENT.md)에서 실제 위치를 확인한 뒤 정하고, 기존 원시 데이터를 덮어쓰지 않는다. 현재 이 계획에 연결된 물리 실행 ID나 raw directory는 없다.

## 7. 남은 main handoff

1. **Strongest와 최종 intensity:** candidate 선택 전에 intensity score가 필요한지, selection score와 published final intensity가 별개인지, 최종 field 생성 시점을 main이 확정한다.
2. **Candidate ordering:** 동점 tie-break, duplicate 제거, 같은 ray에서 candidate/return group, capture-local `ReturnOccurrence` 할당과 실패/miss 계약을 main/Divergence producer가 제공한다.
3. **Raw field/source:** unified RGL yield가 reflectivity raw field를 반환하는지와 entity/material 입력을 어디서 읽는지, native intensity의 존재 flag와 invalid fallback, `ReflectivityAlpha` 의미를 확인한다.
4. **단위/sidecar:** `PositionSensorLocal`의 adapter 단위, `DistanceMeters` 변환 시점, `RGL_FIELD_RAY_IDX_U32`에서 `RayKey`/`ReturnKey`로 복원하는 sidecar 수명·worker ownership을 main이 명시한다.
5. **Adapter/publisher owner:** common adapter 단일 소유자 main, PointCloud/ROS publisher의 최종 intensity 작성 위치, 기존 field/frame/topic/count와 subscriber 검증 경계를 고정한다.
6. **Random correlation:** Intensity는 deterministic/no RNG. 다른 feature 또는 이후 stochastic return scoring이 ReturnKey별 난수를 요구하면 per-RayKey/per-ReturnKey 상관 정책은 해당 feature owner와 main이 결정한다.
7. **실험 조정:** I-C/U-C, 결합 조건, GPU 순차 실행 및 실행 ID/raw root를 main이 orchestration한다. 각 모듈의 실험은 같은 GPU에서 겹치지 않는다.

## 8. 상태·진척 보기

`progress.json`은 프로젝트 상태와 test result를 별도 필드로 기록한다. `status`는 모듈 단계 상태, `tests[].status`는 `not_run/passed/failed/blocked` 결과다. 증거 scope는 documentation/tool/physical_model/integration/measurement로 구분하며, 문서·대시보드 검사 결과는 physical_model 증거로 바꾸지 않는다. 기록이 손상되거나 evidence file이 사라지면 화면은 `미확인`을 표시하고 완료율을 계산하거나 자동 승격하지 않는다.

표준 라이브러리 도구: [`tools/intensity_progress.py`](tools/intensity_progress.py), 자체 테스트: [`tools/test_intensity_progress.py`](tools/test_intensity_progress.py), 입력: [`progress.json`](progress.json), 출력: [`tools/intensity-progress.html`](tools/intensity-progress.html).

```powershell
python -B Docs/PhysicalModels/intensity/tools/intensity_progress.py --check
python -B Docs/PhysicalModels/intensity/tools/intensity_progress.py --self-test
python -B Docs/PhysicalModels/intensity/tools/test_intensity_progress.py
python -B Docs/PhysicalModels/intensity/tools/intensity_progress.py --output Docs/PhysicalModels/intensity/tools/intensity-progress.html
```

`--check`/`--self-test`는 문서 자료와 도구 코드만 확인한다. Python 명령은 UE, RGL raytrace, GPU, ROS 2를 실행하지 않는다.

## 9. 근거와 한계

설계 근거: [01 조사·초기 계획](01_intensity_research-plan.md), [02 핵심 개념](02_intensity_core-concepts.md), [03 문헌 요약](03_intensity_literature-summary.md), [공용 병렬 규약](../../PARALLEL_DEVELOPMENT_CONVENTION.md), [프로젝트 현황](../../PROJECT_STATUS.md), [로드맵](../../PROJECT_ROADMAP.md), [데이터/좌표/thread 계약](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md), [실험 프로토콜](../../EXPERIMENT_PROTOCOL.md), `RGLPhysicalFeatureTypes.h`, `RGLIntensityPreprocessor.h`, `RGLUnifiedLidarSubsystem.cpp`.

현재 Intensity CPU evaluator·adapter·센서별 통계·독립/통합 A/B·10센서 demo 검증은 `[보류]` 또는 `[계획]`이다. 측정 실행 ID와 원시 데이터는 없다. 실센서 비교 전 Sim-to-Real 검증 완료라고 표현하지 않는다.
