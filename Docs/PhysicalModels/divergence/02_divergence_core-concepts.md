# Divergence 핵심 개념 요약

**[공통 시각화 규약 — 2026-10-27, 신규 실행별 적용]** 무렌더링 실제 PIE에서 개별 RGL·통합 RGL·통합 전처리 3케이스×4센서의 유효성을 먼저 확인하고, 같은 profile을 10센서 실제 씬으로 확대해 시각 자료를 확보한다. live ROS 2 수신 확인 후 RViz2를 직접 구독하며 replay하지 않는다. [공통 규약 §10](../../PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [실험 프로토콜 §3.5](../../EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)의 실행/산출물·게이트를 따르며 기존 stage/test 상태는 이 문서 추가로 변경하지 않는다.

- 상태: **[계획·설계 입력]**
- 선행 문서: [`01_divergence_research-plan.md`](01_divergence_research-plan.md)
- 이 문서는 구현·측정 완료 보고서가 아니다. 확정된 S0 인터페이스와 아직 결정할 S1 설계값을 구분한다.

## 공통 경로 선택·비교 계약 [계획] — 2026-10-24

Divergence 전처리기를 개발·검증할 때 Noise·Intensity는 기존 RGL API로 적용한다. 제안 선택 플래그 `bUseDivergencePreprocessor`는 특성 자체가 활성일 때 `false=RGL API`, `true=CPU 전처리기`를 뜻하며, 물리 특성의 활성/비활성과 분리한다. 전처리기는 문서의 전·후처리 전체를 포함하며 적용 stage를 바꾸지 않는다. 현재 설정·실행 구현이 있다는 뜻은 아니다.

API 기준선과 이 플래그만 전환한 조건의 정확도·성능 비교를 필수로 수행하고, 다른 특성의 API 설정은 고정한다. 동일 특성의 native/CPU 효과만 상호 배타적이며 서로 다른 특성의 병용은 허용한다. `FeaturePath`는 특성별로 기록하도록 확장할 계획이다. 복수 전처리기 조합과 동일 CPU 모델의 독립/통합 비교는 별도 조건으로 둔다.

플래그·snapshot·중립화·지원 불가 조합은 [공통 구현 계획 §5.1–5.2](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), 비교 행렬·측정·판정은 [실험 프로토콜 §2.3](../../EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다. 이 계약을 기존 계약/handoff·통합·A/B 단계에 반영하며, 미지원 조합은 사유와 함께 보류하고 다른 특성을 임의로 끄거나 CPU로 대체하지 않는다. 감쇠 확장은 기존 보류 범위를 유지한다.

**[추가·수정 — 공통 B 구조]** 센서별 CaptureSequence·측정 이력은 World 센서 관리자가 보관·발급하고, 개별 센서와 통합 연산 subsystem은 공통 요청 정보를 사용한다. 전체 센서 등록과 통합 참여 목록을 분리하며 busy 판정 전 번호 발급, snapshot/result의 관리 ID·실험 키·sequence 전달, 안전한 담당 전환·공유 Scene 수명 검증을 추가한다. 기존 연산·ray 재분배·publisher는 유지한다. 정확한 변경 표와 순서는 [공통 구현 계획 §1.6](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따르며 main 소유 구현 과제다. 이 설계 확정으로 현재 stage/test 상태를 승격하지 않는다.

## 1. 근거 경계

저장소의 `RGLPhysicalFeatureTypes.h`, `RGLDivergencePreprocessor.h`, `RGLUnifiedLidarSubsystem.h/.cpp`, `RGLidarSensorComponent.h/.cpp`, `RGLLidarReturnMode.h`, `RGLReturnModeTests.cpp`, `RGL_Multi_Lidar_Initial_Testbed.md`, `PROJECT_ROADMAP.md`, `Config/DefaultRGLUnified.ini`를 조사했다. native API의 직접 근거는 `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h:901-911, 932-942`이다. 이 주석은 divergence가 hit 거리의 beam width 계산에 쓰이고 radians를 받으며, 0이면 multi-return을 끄고 양수여야 multi-return query를 사용할 수 있다고 말한다.

공식 온라인 문서 조회는 시도했으나 이 환경에서 URL fetch가 404로 실패했다. 따라서 확인되지 않은 URL/접근일/섹션은 인용하지 않는다. 공통 기준 문서 `Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`는 현재 worktree에 존재하지만 사실·측정·완료 상태를 이 설계 문서에서 임의로 만들지 않는다.

## 2. Beam footprint 모델(제안)

원 ray 방향을 \(d\), hit 거리 \(r\), CPU reference의 수평·수직 divergence 전각을 \(H,V\)라 둔다. CPU footprint는 \(\alpha_h=H/2,\alpha_v=V/2\)에서 계산한다. native API 결과는 별도 기준선이며 동일한 beam-width 의미라고 가정하지 않는다. API-independent 후보 경로에서는 중심선에 수직인 직교기저 \(u,v\)를 만들고 footprint 내부 정규 좌표 \((a,b)\)를 이용해 sample 방향을 생성한다.

- 샘플 domain: \(a^2+b^2\le1\)인 타원 또는 명시한 deterministic lattice.
- 각도 오프셋은 대략 \(a\theta_h/2, b\theta_v/2\)로 제한하고, 최종 방향을 정규화한다.
- `DivergenceSampleIndex=0`은 원 중심 ray를 보존한다. supplemental은 1 이상이다.
- 보조 ray 수 `N`은 center 외에 추가할 ray 수다. `N`, 배치 알고리즘, 경계 포함 규칙은 S1 fixture를 만들기 전에 정하며, 측정 전 기본값이나 최적값으로 주장하지 않는다.
- H/V가 모두 0이면 footprint를 만들지 않고 입력 ray를 byte-level이 아닌 의미적으로 동일하게 한 개만 전달한다(원점·방향·range·metadata identity).

이 모델은 단순히 하나의 hit point를 옆으로 복사하지 않는다. 각 샘플은 RGL Scene에 별도 ray로 제출되어 실제 geometry 교차 후보를 생성해야 한다.

## 3. 샘플 생성 의사코드

```text
BuildSamples(base, settings):
  assert base.SensorId, base.LocalRayIndex, base.CaptureSequence are captured
  out = []
  if !settings.enabled or (H == 0 and V == 0):
      out.add(base with sampleIndex=0)
      return out
  basisU, basisV = stable_perpendicular_basis(base.DirectionSensorLocal)
  out.add(base with sampleIndex=0)  // center is never dropped
  for (sampleIndex, (a,b)) in deterministic_footprint_points(N, seed):
      if a == 0 and b == 0: continue
      offset = a * tan(H/2) * basisU + b * tan(V/2) * basisV
      candidate = base
      candidate.DirectionSensorLocal = normalize(base.Direction + offset)
      candidate.DivergenceSampleIndex = sampleIndex
      out.add(candidate)
  return out
```

Sample count `N`, seed derivation details, near/far clipping, and whether the boundary is circular/elliptical remain open decisions for S1. The CPU angle convention is fixed to full-angle. Candidate order must not be used as identity.

## 4. Stable metadata 계약

각 emitted ray와 hit sidecar는 다음 키를 갖는다.

| 필드 | 계약 |
|---|---|
| `StableSensorId` | 설정에 저장하는 capture 간 안정적인 실험 식별 GUID. 관리용 runtime `SensorId`와 구분한다. |
| `SensorId` | World 관리자가 발급하는 runtime 관리 식별자. `StableSensorId`와 연결해 sidecar에 보존한다. |
| `LocalRayIndex` | 센서의 원래 ray index. 모든 supplemental이 동일 값을 공유한다. |
| `CaptureSequence` | 한 capture의 불변 sequence. stale async 결과를 거부할 때도 사용한다. |
| `DivergenceSampleIndex` | 0=center, 1..N=supplemental. provenance 용도이며 output ray identity가 아니다. |
| `RGL_FIELD_RAY_IDX_U32` | RGL 결과에서 emitted ray index를 sidecar에 연결하는 field. compact 후에도 이 field를 읽어 재매핑한다. |

실제 hit가 없는 후보도 내부 grouping 통계에서 구별할 수 있도록 hit flag를 유지한다. 최종 point에는 선택된 후보의 거리·position·entity·intensity와 원 ray key를 함께 둔다. 동일 원 ray에 dual/multiple 후보가 나오는 것은 정상이다.

## 5. 후보 grouping과 return-selection 경계

1. emitted ray index로 sidecar를 찾는다.
2. `(SensorId, LocalRayIndex, CaptureSequence)`로 후보를 묶는다.
3. 각 후보의 실제 hit 거리, entity, intensity, sample index를 정렬/분석한다.
4. `First`, `Second`, `Last`, `Strongest` 또는 dual 정책을 **그룹 내부 실제 후보**에 적용한다.
5. 선택된 후보를 sensor output으로 재분배하고 sample index는 provenance로 보존한다.

RGL native return mode는 기준선 또는 공통 정책으로 사용할 수 있으나 센서별 정책을 한 unified node에 몰아 API-independent 계약을 위반하지 않는다. 한 hit point를 복제해서 “last”나 hidden return을 합성하는 후처리는 금지한다. intensity가 선택 기준이면 native intensity/reflectivity 계약과 후보 측정 시점을 별도로 고정해야 한다.

## 6. 좌표·스레드·수명 불변식

- 생성 전 ray는 sensor-local UE(X forward, Y right, Z up), native 입력은 `FRGLCoordinateConverter`를 통해 RGL m/right-handed로 변환한다.
- sensor pose/config/UObject 조회는 Game Thread snapshot; worker는 복사된 POD/배열만 사용한다.
- shared process-global Scene의 update/run/release 순서를 보장하고 pending graph 실행 중 handle을 수정·파괴하지 않는다.
- emitted 배열의 순서, compact 결과의 위치는 identity가 아니다. sidecar와 `RGL_FIELD_RAY_IDX_U32`만 authoritative mapping이다.
- 모든 randomization은 stable SensorId + capture + original ray + sample + model tag에 의해 재현 가능해야 한다.

## 7. Zero-divergence identity와 기타 invariants

- H=V=0 또는 disabled이면 출력 샘플 수=1, sample index=0, 방향/원점/range/metadata가 입력과 의미적으로 동일하다.
- H/V 중 하나만 0이면 해당 축 오프셋은 0이며 다른 축만 변한다.
- center ray는 항상 존재하고 supplemental index는 중복되지 않는다.
- 후보는 실제 Scene query 결과만 반환한다. miss를 hit로 바꾸지 않는다.
- grouping 후 sensor ownership, local ray, capture sequence, 좌표 변환 방향이 보존된다.
- dual 정책은 후보 부족 시 존재하지 않는 return을 만들어내지 않는다.
- 동일 seed·입력·scene은 같은 sample directions와 mapping을 내야 한다.

## 8. 시험 매트릭스(제안)

| 차원 | 조건 |
|---|---|
| Divergence | (0,0), (0.5°,0.5° 기본 설정), H-only, V-only, 큰 값 경계 |
| Samples | N=0/1/3/5/9 및 후속 선택값 |
| Geometry | 큰 평면, 얇은 기둥, 모서리/가림, 두 깊이 판, 빈 공간 |
| Return | First, Last, Strongest, FirstLast, FirstStrongest |
| Execution | 독립 native(A), 공통 단순 unified(B), 후보 unified(C) |
| Sensor count | 1, 2, 다중; 센서별 서로 다른 H/V와 ray pattern |
| Assertions | hit/miss, 거리/entity, 원 ray별 개수, footprint 분산, CPU/GPU/readback 시간 |

반복 횟수, warm-up, 허용오차, 장비·RGL 버전은 `Docs/EXPERIMENT_PROTOCOL.md`에 정의된 조건을 따른다. 이 문서에는 측정값을 기입하지 않는다.

## 9. 열린 결정

- footprint 샘플 lattice(원형/타원), N별 정확도-비용 trade-off
- sample boundary 포함 규칙과 배치 알고리즘
- native RGL divergence 설정과 CPU 전각 설정의 수치 대응 관계
- 후보 중 return 선택을 CPU 후처리로 할지, native return mode를 공통 기준선으로만 둘지
- strongest 비교에 필요한 intensity/reflectivity field의 authoritative source
- non-hit 후보를 언제 compact하고 sidecar를 어떻게 저장할지
- sensor별 divergent profile을 한 graph에 batching하는 API 경계
- GPU 후보 생성으로 확장할 시점(현재 필수 선행 아님)

## 10. 후속 구현자가 만질 수 있는 정확한 표면

구현 승인 후 변경 후보는 다음으로 제한한다.

- `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h`: settings/metadata contract
- `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLDivergencePreprocessor.h` 및 대응 `Private` 구현 파일: 샘플 생성 reference
- `RGLUnifiedLidarSubsystem.h/.cpp`: unified work의 emitted-ray sidecar, grouping, lifecycle 경계
- `RGLidarSensorComponent.h/.cpp`: 개별 센서 snapshot과 profile 전달 경계
- `RGLCoordinateConverter.h/.cpp`: 기존 변환 계약 재사용(새 좌표계 금지)
- 관련 `Private/Tests/RGL*` 자동화 테스트: zero identity, metadata remap, 실제 교차/return 선택

이 목록은 현재 작업에서 수정하지 않는다. 생성된 Content/assets, native third-party binary, `AGENTS.md`, 공통 config는 이 계획의 변경 대상이 아니다. 구현과 검증이 끝날 때까지 본 문서와 `01_divergence_research-plan.md`는 설계 입력으로 인용되어야 한다.

## [계획] 추가 조사: 식·샘플·계약 보강 (2026-10-17)

### 출처 경계와 citation map

아래 출처는 2026-10-17(Asia/Seoul)에 Crossref 초록/서지 또는 원문 기술서를 실제 확인했다. 출처 사실은 제안 API를 검증하지 않으며, 구현·측정 완료 사실이 아니다. 상세 요약은 [`03_divergence_literature-summary.md`](03_divergence_literature-summary.md), 연구 단계와 source-to-decision 표는 [`01_divergence_research-plan.md`](01_divergence_research-plan.md)에 있다.

| refinement | 연결 출처 | 적용 범위와 한계 |
|---|---|---|
| CPU full-angle 명시 | Morozov (2006), DOI 10.1117/12.723042; RGL 고정 헤더 | CPU H/V는 사용자 결정에 따라 전각으로 정하고 내부 반각 H/2,V/2를 사용한다. 이는 프로젝트 계약이다. RGL header는 radians 및 native beam-width 주석의 근거이며 CPU/native 수치 대응은 별도 검증한다. |
| 타원 footprint·거리 스케일 | Harding & Carabajal (2005), DOI 10.1029/2005GL023471 | footprint 내부 구조와 instrument model 비교를 지지한다. 아래 식은 API-independent 설계 제안이며 실제 광학 profile/수신 감도는 모델링하지 않는다. |
| center+supplemental coverage | Pharr, Jakob, Humphreys (2023), pbr-book 4e URL | stratified sampling의 clumping 완화 원리만 적용한다. ray return 확률의 unbiasedness나 최적 N은 주장하지 않는다. |
| 실제 다중 후보·시뮬레이션 | Hofton et al. (2000), DOI 10.1109/36.851780; Luo et al. (2023), DOI 10.3390/rs15184529 | waveform decomposition/ray-tracing simulator의 문헌 사실을 후보 grouping 동기로 사용한다. RGL의 return semantics·성능을 대신 검증하지 않는다. |

### footprint 식과 샘플 의사코드 보정(제안)

설정 `H,V`는 **전각**이며 `α_h=H/2`, `α_v=V/2`로 둔다. 중심 ray에 수직인 정규기저 `u,v`, range `r`에서의 footprint 반축은

```text
A(r) = r * tan(α_h)
B(r) = r * tan(α_v)
q(a,b) = a*A(r)*u + b*B(r)*v,  a²+b² <= 1
direction = normalize(baseDirection + q(a,b)/r)
```

로 정의한다. 이는 원뿔 경계의 소각 근사 대신 tan을 쓰는 **프로젝트 제안식**이며, native beam width나 실제 송수신 감도를 재현한다고 말하지 않는다. H/V 중 하나가 0이면 해당 축 `A` 또는 `B`가 0인 선형 domain으로 퇴화한다.

```text
BuildSamples(base, settings):
  out <- [base with sampleIndex=0]       // center 고정
  if disabled or H==0 and V==0: return out
  points <- deterministic_domain_points(N, seed, stable_sample_key)
  for (i, (a,b)) in points:
    if a==0 and b==0: continue
    d <- normalize(base.direction + a*tan(α_h)*u + b*tan(α_v)*v)
    out.append(base with direction=d, sampleIndex=i+1)
  return out
```

`deterministic_domain_points`의 실제 배치 알고리즘과 경계 포함 여부, N 값은 **[S1에서 결정]**이다. 선택 시 domain 면적 coverage, 방향 중복, 얇은 표적 miss율, 후보 수와 비용을 함께 기록한다. center를 supplemental과 동일 확률로 가중한다는 주장은 하지 않는다.

### 후보·grouping·한계 계약

- 각 emitted ray는 `(StableSensorId, SensorId, CaptureSequence, LocalRayIndex, DivergenceSampleIndex, seed/model tag)` sidecar를 가진다. compact 위치나 배열 순서는 identity가 아니다. provenance를 복원할 수 없으면 capture 전체를 실패 처리하고 오류를 기록한다.
- `RGL_FIELD_RAY_IDX_U32`로 sidecar를 재매핑한 뒤 원 ray key `(StableSensorId, CaptureSequence, LocalRayIndex)`로 그룹화한다. 그룹 내부 실제 hit만 First/Second/Last/Strongest에 입력한다.
- miss 후보는 내부 coverage 통계에 남길 수 있으나 output hit로 변환하지 않는다. 한 hit에서 hidden return을 복제·합성하지 않는 기존 규칙을 유지한다.
- Luo의 simulator가 single-ray/multi-ray을 비교했다는 사실은 샘플 수 trade-off의 조사 근거일 뿐이며, 그 수치·모델을 RGL 또는 이 구현으로 일반화하지 않는다. intensity/reflectivity 선택 기준과 수신 waveform은 이 문서 범위 밖이며 `[보류]`다.

### 측정 수용 기준(계획)

native 결과를 정답으로 간주하지 않고, 큰 평면·얇은 기둥·두 깊이 판·모서리/가림·빈 공간에서 hit/miss, entity·거리 일치율, 원 ray별 return 개수, footprint coverage를 기록한다. 비용은 preprocess/graph/readback/postprocess의 중앙값·p95·표준편차와 ray 배수로 분해한다. 반복 횟수·warm-up·허용오차는 `Docs/EXPERIMENT_PROTOCOL.md`를 따르며 측정값을 이 문서에 미리 쓰지 않는다.
