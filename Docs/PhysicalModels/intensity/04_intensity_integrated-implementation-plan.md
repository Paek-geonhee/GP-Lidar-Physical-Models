# Intensity 통합 구현 계획

**[공통 시각화 규약 — 2026-10-27, 신규 실행별 적용]** 무렌더링 실제 PIE에서 개별 RGL·통합 RGL·통합 전처리 3케이스×4센서의 유효성을 먼저 확인하고, 같은 profile을 10센서 실제 씬으로 확대해 시각 자료를 확보한다. live ROS 2 수신 확인 후 RViz2를 직접 구독하며 replay하지 않는다. [공통 규약 §10](../../PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [실험 프로토콜 §3.5](../../EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)의 실행/산출물·게이트를 따르며 기존 stage/test 상태는 이 문서 추가로 변경하지 않는다.

2026-10-25 사용자 범위 결정: 재질·texture 입력을 제외하고 센서 `DefaultIntensity`에서 시작한다. 별도 지시 전까지 entity에 intensity texture가 있어도 무시한다. native RGL 결과는 비교용이며, 비교 fixture는 RGL도 default를 사용하도록 texture가 없는 조건이어야 한다. 사용자는 RGL GPU 로직을 따라 입사각 계수 `cos(theta)=abs(n·r)`를 쓰고, 자체 거리 계수 `f_d(d)=(1m/d)^2`를 곱한다. 따라서 초안은 `I = DefaultIntensity × cos(theta) × (1m/max(d_trace, MinimumRangeMeters))²`다. 1m 미만 증폭을 허용한다. 양수 sensor `MinimumRangeMeters`가 필요하지만 component metadata는 0도 허용해 positive validation이 남는다. 2026-10-25 답변으로 `d_trace`는 Noise 전 raytrace 물리 이동 거리이며 Noise는 출력 거리만 바꾼다. Noise 후 Intensity 평가까지 이를 전달할 sidecar는 main 공통 계약 handoff가 필요하다. 거리 항은 RGL intensity와 일치하지 않는 자체 확장이다. 고정본/DLL 동일성, Strongest·invalid 계약은 미정이므로 S1은 보류한다. 대기/투과/calibration 확대는 승인되지 않았다.

2026-10-25: [INT-S0 정적 조사 기록·S1 질문](stage-records/INT-S0.md)을 추가했다. 사용자는 자체 모델+초기 RGL 로직 참고, 재질 제외, 거리·입사각 감쇠, DefaultIntensity CPU 기준, native 비교, off 시 입력/native 보존, `f_d=(1m/d)^2`, 1m 미만 증폭, 양수 sensor MinimumRange 하한을 결정했다. 공개 RGL `develop` source는 default/texture 값에 `cos(incidentAngle)`을 곱하며 거리 항은 보이지 않는다. 사용자가 Noise 전 raytrace 물리 거리 사용도 선택했으므로 Noise 뒤 Intensity 계산까지 원거리 sidecar를 전달해야 한다. component 기본 min range는 0.1m이나 metadata는 0도 허용한다. positive validation, 고정 commit/DLL 동일성, Strongest 및 invalid 계약은 미정·미검증이다. 최종 Noise·Divergence 통합 검증을 목표로 한다. S1에서 경계·provenance·score/최종값·range sidecar·ReturnKey 계약을 검토하고 S6에서 단독·쌍별·세 모듈 결합 근거를 구분한다. 기존 stage/test 상태는 승격하지 않는다.

상태: **[계획]** — 아래 단계는 작업 설계이며 CPU Intensity의 구현·기능 검증·통계 검증·성능 측정을 뜻하지 않는다.
기준일: 2026-10-18 | 규약: `GP-PARALLEL-1` | owner: `feature/intensity-preprocessing`

## 공통 경로 선택·비교 계약 [계획] — 2026-10-24

Intensity 전처리기를 개발·검증할 때 Noise·Divergence/return는 기존 RGL API로 적용한다. 제안 선택 플래그 `bUseIntensityPreprocessor`는 특성 자체가 활성일 때 `false=RGL API`, `true=CPU 전처리기`를 뜻하며, 물리 특성의 활성/비활성과 분리한다. 전처리기는 문서의 전·후처리 전체를 포함하며 적용 stage를 바꾸지 않는다. 현재 설정·실행 구현이 있다는 뜻은 아니다.

API 기준선과 이 플래그만 전환한 조건의 정확도·성능 비교를 필수로 수행하고, 다른 특성의 API 설정은 고정한다. 동일 특성의 native/CPU 효과만 상호 배타적이며 서로 다른 특성의 병용은 허용한다. `FeaturePath`는 특성별로 기록하도록 확장할 계획이다. 복수 전처리기 조합과 동일 CPU 모델의 독립/통합 비교는 별도 조건으로 둔다.

플래그·snapshot·중립화·지원 불가 조합은 [공통 구현 계획 §5.1–5.2](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), 비교 행렬·측정·판정은 [실험 프로토콜 §2.3](../../EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다. 이 계약을 기존 계약/handoff·통합·A/B 단계에 반영하며, 미지원 조합은 사유와 함께 보류하고 다른 특성을 임의로 끄거나 CPU로 대체하지 않는다. 감쇠 확장은 기존 보류 범위를 유지한다.

**[추가·수정 — 공통 B 구조]** 센서별 CaptureSequence·측정 이력은 World 센서 관리자가 보관·발급하고, 개별 센서와 통합 연산 subsystem은 공통 요청 정보를 사용한다. 전체 센서 등록과 통합 참여 목록을 분리하며 busy 판정 전 번호 발급, snapshot/result의 관리 ID·실험 키·sequence 전달, 안전한 담당 전환·공유 Scene 수명 검증을 추가한다. 기존 연산·ray 재분배·publisher는 유지한다. 정확한 변경 표와 순서는 [공통 구현 계획 §1.6](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따르며 main 소유 구현 과제다. 이 설계 확정으로 현재 stage/test 상태를 승격하지 않는다.

## 1. 문제와 범위

통합 RGL 실행은 여러 센서의 ray를 공유 graph로 처리하지만 물리 특성 설정은 현재 subsystem 공통 값이다. `PROJECT_STATUS.md`는 센서별 CPU Noise·Divergence·Intensity 경로가 실행 graph에 연결되지 않았다고 기록한다. Intensity 헤더와 `FRGLPhysicalHit`/`FRGLIntensityInput` 설정 자료형은 존재하지만 `RGLIntensityPreprocessor.cpp`는 없고, `Apply`의 실행 구현이나 통합 adapter 연결을 확인하지 못했다. 그러므로 센서별 Intensity 보존은 아직 `[보류]`다.

이 계획의 목적은 선택된 실제 hit/return에서 센서 `DefaultIntensity`를 기준으로 거리·입사각 감쇠를 계산하고, 기존 `x,y,z,intensity` 결과에 연결하기 위한 계약·hand-off·검증 순서를 고정하는 것이다. native RGL 출력은 비교 기준으로 유지하며 CPU 모델의 입력으로 쓰지 않는다. Intensity owner는 순수 계산과 모듈 문서를 맡는다. 공통 candidate/return pipeline, capture sidecar, 통합 adapter, publisher 경계와 통합 회귀는 **main 단일 소유**다.

이번 사용자 결정에 따른 범위는 센서 `DefaultIntensity` 기준값, RGL `INCIDENT_ANGLE_F32`와 pre-Noise trace distance, 선택된 거리·입사각 감쇠식, 기존 field/topic/frame/count 보존, compact 후 sensor/ray/return 재매핑, zero/native/CPU 비교다. 재질·reflectivity·texture 입력은 별도 지시 전까지 제외한다. native intensity는 비교 기준으로 보존한다. 대기/투과 모델, calibration 확장, CUDA/RGL 수정은 범위 밖이다. 수식의 입력 전달, invalid/off, Strongest 순서는 S1에서 확정한다.

## 2. 핵심 개념과 현재 사실

- **비교 입력을 구분한다.** CPU 감쇠는 센서 snapshot `DefaultIntensity`에서 시작하고, entity intensity texture가 있어도 별도 지시 전에는 사용하지 않는다. `RGL_FIELD_INTENSITY_F32`는 native 비교 결과이며, native 값에 CPU 감쇠를 다시 적용하지 않는다. `REFLECTIVITY_F32`·재질·texture 입력은 이번 범위에서 제외한다. RGL native 비교에서 같은 시작값을 보장하려면 texture 없는 fixture를 사용한다.
- **같은 특성의 경로를 상호 배타적으로 기록한다.** `FeaturePath`는 출력의 특성별로 `zero`, `common-native`, `sensor-cpu` 중 하나를 기록하도록 확장할 계획이다. native Intensity 효과와 CPU Intensity 보정은 중복 적용하지 않으며, Intensity 단독 전처리기 비교에서는 Noise·Divergence의 API 적용을 유지한다.
- **계산은 선택된 hit/return 단위다.** Intensity는 geometry를 바꾸지 않는다. hit가 아닌 항목은 publish하지 않는다. Intensity 자체는 난수를 사용하지 않는다.
- **모델식 초안은 사용자 결정이다.** `I = DefaultIntensity × cos(theta) × (1m/max(d_trace, MinimumRangeMeters))²`이며, 공개 RGL GPU 로직의 입사각 항을 따르고 자체 거리 감쇠를 추가한다. `d_trace`는 Noise 전 raytrace 물리 거리다. `cos(theta)`는 RGL 각도 구현과의 호환 후보이고 거리 역제곱은 RGL과 다른 확장이다. disabled/off는 입력/native intensity 보존, zero는 별도 기준이다. 입력 오류·clamp 정책과 고정본/DLL 일치성은 미결정이다.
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
| hit geometry/range | `bIsHit`, `PositionSensorLocal`, `DirectionSensorLocal`, `DistanceMeters`, 별도 Noise 전 `TraceDistanceMeters`; Intensity는 geometry/보고 거리 수정 금지 | 거리 m. UE 좌표는 cm·왼손, RGL은 m·오른손이며 `FRGLCoordinateConverter`가 Y 부호를 바꾼다. sensor origin을 월드 원점으로 대체하지 않는다. `PositionSensorLocal` 단위와 pre-Noise range sidecar는 main hand-off 필요 [보류] |
| incident angle | `RGL_FIELD_INCIDENT_ANGLE_F32` 또는 동등한 hit normal/ray 입력 | rad, RGL 범위 `[0, PI/2)`; 0은 수직 입사. Unified yield로 전달하는 경로는 main hand-off [보류] |
| native intensity | API/native 비교 기준; CPU 계산 입력으로 소비하지 않음 | texture 없는 fixture에서 `DefaultIntensity × cos(theta)` 비교; reflectivity와 혼합하지 않음 |
| texture/material | texture가 설정되어도 별도 사용자 지시 전까지 무시; reflectivity/material 입력도 제외 | CPU 모델에서 읽거나 전달하지 않음. native 비교 fixture에도 intensity texture를 지정하지 않음 |
| settings | `bEnabled`, `DefaultIntensity`, positive `MinimumRangeMeters`; `ReflectivityAlpha`는 이번 CPU 식에서 미사용 | sensor snapshot 값; enabled/off 및 invalid semantics의 세부는 S1에서 확정 |
| output | 유한 intensity, input ReturnKey·FeaturePath; 기존 `x,y,z,intensity`, topic/frame/count 유지 | geometry 불변; publisher와 final field 작성 위치는 main 소유·확정 필요 |

```mermaid
sequenceDiagram
  participant GT as Game Thread
  participant Main as main capture/sidecar
  participant RGL as RGL Scene/graph
  participant W as Worker / CPU evaluator
  participant Pub as main publisher
  GT->>GT: sensor settings snapshot (DefaultIntensity, MinimumRangeMeters)
  GT->>Main: owned scalar/array copy + CaptureKey [계획]
  Main->>RGL: rays + immutable RayKey sidecar
  RGL-->>Main: compact hit, ray_idx, native intensity [일부 field yield 구현]
  Main->>Main: ReturnKey 복원·candidate 선택 [공통 계약]
  Note over Main: trace distance 보존, incident-angle yield, Strongest score 시점 [보류 handoff]
  Main->>W: selected hit + pre-Noise trace distance + incident angle + settings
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
| `INT-S1` 계약·main handoff | [보류] / main 계약, Intensity proposal | S0 | 거리·입사각 의미와 입력 시점, 감쇠식·기준거리/계수, invalid/off semantics, score/최종값 시점과 output schema 결정; Intensity proposal은 `Docs/PhysicalModels/intensity/**`만 |
| `INT-S2` 순수 계산·identity | [계획] / Intensity | S1 decisions | immutable hit/input/settings → finite scalar + unchanged XYZ/key; 전용 구현/테스트 후보 `RGLIntensityPreprocessor.cpp`, `Private/Tests/RGLIntensity/**` |
| `INT-S3` 공통 interface handoff | [보류] / main 생산, Intensity 소비 | S1, S2 pure contract | candidate per-return input/output schema, raw field/provenance, unit/lifetime/error contract와 test ID를 main에서 확정 |
| `INT-S4` main adapter·통합 | [계획] / main 단일 owner; Intensity 제공자는 pure API | S3, Noise/Divergence producer 계약 | compact mapping → selected ReturnKey → 특성별 one FeaturePath·선택 플래그 → publisher field; main 공통 adapter만 main 경로에서 수정 |
| `INT-S5` 기능 회귀 | [계획] / main 통합 회귀, Intensity 시험 지원 | S2–S4 | 다중 센서·dual return·invalid·identity·field parity, topic/frame/count; 시험은 main 공통 회귀 또는 Intensity 전용 test 경로 |
| `INT-S6` 통계·A/B·성능 | [계획] / main 실행 조정, 각 owner 분석 | S5 통과, tolerance 사전 확정 | zero/native/CPU 및 I/U 비교; 실행별 manifest·raw 보존, GPU 조건 순차 실행 |
| `INT-S7` 10센서 데모 | [계획] / main 통합·publisher, Intensity 설정 제공 | S5, S6 조건 안정 | 센서별 값/출력 분리와 10개 센서의 point/topic/frame/count 증거; scene/asset 생성 전 기존 환경 확인 |

**완료/실패 규칙.** 계획에서 구현으로는 실제 코드와 해당 단계 산출물이 생길 때만 이동한다. 기능 테스트가 모두 통과하고 기록이 연결될 때만 `[검증]`으로 올린다. 프로토콜 조건·반복·환경·실행 ID·원시 데이터가 있고 판정기준을 통과한 경우에만 `[측정]`을 쓴다. 불명확한 공통 계약은 `[보류]`; test `failed`는 실패 로그·재현 조건을 기록하고 stage를 자동 승격하지 않는다. 수정 후 재실행은 새 run ID를 쓰고 과거 raw를 덮어쓰지 않는다. 검증 이후 코드/계약이 바뀌면 영향을 받은 단계는 `[구현]` 또는 `[계획]`으로 되돌린다.

Tolerance는 `INT-S1`에서 input fields·선택 수식·실패 조건을 확정한 뒤, 첫 fixture/통계 실행 전에 사전 기록한다. 수치가 정해지지 않았으므로 이 문서에서 임의 tolerance를 넣지 않는다. 이후 tolerance 변경은 이유와 새 run ID를 남긴다.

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
| S1 `RGL.Intensity.Contract` | texture 무시/DefaultIntensity 고정, Noise 전 거리, 입사각, off/invalid semantics | main handoff review; UE 실행 아님 | 각 입력에 source·validity·단위가 단일하게 지정되고 `FeaturePath`가 배타적 | Strongest·invalid·position 단위 미합의면 blocked; 수치 tolerance 해당 없음 | not_run, run ID 없음 |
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
3. **Raw field/source:** CPU 모델에서 texture/material/reflectivity를 사용하지 않는다. native 비교 fixture에 texture가 없는지 확인하고, `DefaultIntensity`·입사각 결과를 고정 commit/DLL과 대조한다. `ReflectivityAlpha`는 이번 CPU 식에서 사용하지 않는다.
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

## 논문 근거와 구현 단계 연결

기록일: 2026-10-18. 기존 `01/02/03`에 적힌 source-to-decision을 아래 단계에 연결했다. **논문 내용, 프로젝트의 해석, 구현 계약을 구분한다.** 원문이 없는 항목은 제목·서지 또는 초록의 확인 범위 안에서만 인용한다. 이는 단계·수식·완료 기준을 새로 승인하는 변경이 아니다.

[전체 추적표](../../References/Papers/implementation-citation-map.md) · [기계 판독 목록](../../References/Papers/implementation-citation-map.json)

| 논문·확인 범위 | 기존 계획에서 채택한 내용 | 관련 단계 | 관련 기존 시험 ID |
|---|---|---|---|
| [I-P01 · Antero Kukko (2008)](../../References/Papers/intensity/2008_Kukko_Incidence_Angle_Intensity.md) / 출판사 초록 확인; 본문 미확보 | 입사각 효과를 native/material 입력과 구분되는 잠재 보정 요인으로 남기고, 법선·광선·센서 응답이 확인되기 전에는 별도 각도항을 기본 경로에 곱하지 않는다. | INT-S1, INT-S2, INT-S6 | RGL.Intensity.ContractReview, RGL.Intensity.SourcePrecedence, INT.AB.FeatureCombinations |
| [I-P02 · Franco Coren (2006)](../../References/Papers/intensity/2006_Coren_Sterzai_Radiometric_Correction.md) / 기존 제목·서지 범위; 본문 미확인 | raw/native intensity와 calibration·normalization 결과를 별도 provenance로 취급하고 보정 계수·기준 표적 없이 native 값을 calibrated reflectance라고 부르지 않는다. | INT-S1, INT-S2, INT-S6 | RGL.Intensity.ContractReview, RGL.Intensity.SourcePrecedence, INT.AB.I-Z-I-N-U-Z-I-C-U-C |
| [I-P03 · Nathan Sanchiz-Viel (2021)](../../References/Papers/intensity/2021_Sanchiz-Viel_TLS_Radiometric_Correction.md) / 원문 PDF의 관련 절·식 확인 | native intensity를 reflectivity와 동일시하지 않고 보정 여부·계수 버전·표적·단위를 구분한다. 입력·측정 근거가 없을 때 감쇠·정규화 모델을 1차 기본 경로에 추가하지 않는다. | INT-S1, INT-S3, INT-S6 | RGL.Intensity.ContractReview, RGL.Intensity.ReturnMapping, INT.AB.I-Z-I-N-U-Z-I-C-U-C |
| [I-P04 · Dario Carrea (2016)](../../References/Papers/intensity/2016_Carrea_Oren-Nayar_Intensity_Correction.md) / 기존 제목·서지 범위; 본문 미확인 | material 반응은 native field와 별도 입력으로 취급하고 Oren–Nayar는 MaterialModel의 조사 후보로만 남긴다. ReflectivityAlpha와 reflectivity를 곱하는 임의 결합식은 채택하지 않는다. | INT-S1, INT-S2, INT-S6 | RGL.Intensity.ContractReview, RGL.Intensity.SourcePrecedence, INT.AB.FeatureCombinations |

각 논문 카드에는 원문 위치(확보본의 PDF 쪽·절·식), 기존 `01/02`의 반영 절, 설계 해석, 직접 가져오지 않은 알고리즘·수치, 남은 공백을 기록했다. 시험 ID는 `progress.json`에 이미 있는 식별자를 사용하며 실제 Automation 등록·실행 여부와 구분한다. 논문이 해당 시험을 정의하거나 통과를 보장한다는 의미가 아니다.

**근거 경계:** 사용자 선택으로 거리·입사각 식은 계획상 확정됐지만 구현·검증되지 않았다. 거리 역제곱은 RGL native intensity에 없는 확장이고 cosine 입사각 호환은 고정 commit/DLL에서 아직 검증되지 않았다. off/identity 검사는 texture-free native 비교 baseline과 CPU 경로의 구분을 뜻한다. RGL default/alpha·ReturnKey·ROS schema는 논문만으로 정하지 않는다. calibration 계수 버전·target manifest의 구체 schema와 별도 calibration 시험은 아직 미정이다.

## 릴리스 유지 단계

`release`의 미사용 CPU Intensity 선언 정리 단계는 [INT-RELEASE](stage-records/INT-RELEASE.md)에서 관리한다. 위 단계는 연구 시점의 계획 및 이력이다.
