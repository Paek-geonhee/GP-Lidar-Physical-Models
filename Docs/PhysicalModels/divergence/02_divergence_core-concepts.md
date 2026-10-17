# Divergence 핵심 개념 요약

- 상태: **[계획·설계 입력]**
- 선행 문서: [`01_divergence_research-plan.md`](01_divergence_research-plan.md)
- 이 문서는 구현·측정 완료 보고서가 아니다. 아래 계약은 후속 설계 검토와 실험으로 확정해야 한다.

## 1. 근거 경계

저장소의 `RGLPhysicalFeatureTypes.h`, `RGLDivergencePreprocessor.h`, `RGLUnifiedLidarSubsystem.h/.cpp`, `RGLidarSensorComponent.h/.cpp`, `RGLLidarReturnMode.h`, `RGLReturnModeTests.cpp`, `RGL_Multi_Lidar_Initial_Testbed.md`, `PROJECT_ROADMAP.md`, `Config/DefaultRGLUnified.ini`를 조사했다. native API의 직접 근거는 `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h:901-911, 932-942`이다. 이 주석은 divergence가 hit 거리의 beam width 계산에 쓰이고 radians를 받으며, 0이면 multi-return을 끄고 양수여야 multi-return query를 사용할 수 있다고 말한다.

공식 온라인 문서 조회는 시도했으나 이 환경에서 URL fetch가 404로 실패했다. 따라서 확인되지 않은 URL/접근일/섹션은 인용하지 않는다. 공통 기준 문서 `Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`는 현재 worktree에 존재하지만 사실·측정·완료 상태를 이 설계 문서에서 임의로 만들지 않는다.

## 2. Beam footprint 모델(제안)

원 ray 방향을 \(d\), hit 거리 \(r\), 수평·수직 divergence 전각을 \(\theta_h,\theta_v\)라 할 때 native API가 정의하는 beam width 의미를 기준선으로 삼는다. API-independent 후보 경로에서는 중심선에 수직인 직교기저 \(u,v\)를 만들고, footprint 내부 정규 좌표 \((a,b)\)를 이용해 작은 각도 방향을 생성한다.

- 샘플 domain: \(a^2+b^2\le1\)인 타원 또는 명시한 deterministic lattice.
- 각도 오프셋은 대략 \(a\theta_h/2, b\theta_v/2\)로 제한하고, 최종 방향을 정규화한다.
- `DivergenceSampleIndex=0`은 원 중심 ray를 보존한다. supplemental은 1 이상이다.
- 샘플 수와 lattice/저분산 규칙은 구현 전 실험에서 선택하며, 아직 기본 수치를 확정하지 않는다.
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

`N`, seed derivation, angular convention, near/far clipping, and whether the boundary is circular/elliptical remain open decisions. Candidate order must not be used as identity.

## 4. Stable metadata 계약

각 emitted ray와 hit sidecar는 다음 키를 갖는다.

| 필드 | 계약 |
|---|---|
| `SensorId` | capture 간 안정적인 실험/센서 식별자. 배열 위치·Actor runtime name만으로 만들지 않는다. |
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

반복 횟수, warm-up, 허용오차, 장비·RGL 버전은 누락된 `EXPERIMENT_PROTOCOL.md` 복구 후 고정한다. 이 문서에는 측정값을 기입하지 않는다.

## 9. 열린 결정

- footprint 샘플 lattice(원형/타원), N별 정확도-비용 trade-off
- angle이 전각인지 반각으로 해석할지와 boundary sampling 규칙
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
| full-angle/half-angle 명시 | Morozov (2006), DOI 10.1117/12.723042; RGL 고정 헤더 | Morozov는 divergence 계측을 다루고 RGL은 radians/beam width를 주석으로 정의하지만, 어느 쪽도 이 프로젝트 설정의 전각 의미를 결정하지 않는다. `[보류]`로 두고 설정 문서에 선택을 고정한다. |
| 타원 footprint·거리 스케일 | Harding & Carabajal (2005), DOI 10.1029/2005GL023471 | footprint 내부 구조와 instrument model 비교를 지지한다. 아래 식은 API-independent 설계 제안이며 실제 광학 profile/수신 감도는 모델링하지 않는다. |
| center+supplemental coverage | Pharr, Jakob, Humphreys (2023), pbr-book 4e URL | stratified sampling의 clumping 완화 원리만 적용한다. ray return 확률의 unbiasedness나 최적 N은 주장하지 않는다. |
| 실제 다중 후보·시뮬레이션 | Hofton et al. (2000), DOI 10.1109/36.851780; Luo et al. (2023), DOI 10.3390/rs15184529 | waveform decomposition/ray-tracing simulator의 문헌 사실을 후보 grouping 동기로 사용한다. RGL의 return semantics·성능을 대신 검증하지 않는다. |

### footprint 식과 샘플 의사코드 보정(제안)

설정 `H,V`를 **full-angle이라고 선택한 경우에만** `α_h=H/2`, `α_v=V/2`로 둔다. 중심 ray에 수직인 정규기저 `u,v`, range `r`에서의 footprint 반축은

```text
A(r) = r * tan(α_h)
B(r) = r * tan(α_v)
q(a,b) = a*A(r)*u + b*B(r)*v,  a²+b² <= 1
direction = normalize(baseDirection + q(a,b)/r)
```

로 정의한다. 이는 원뿔 경계의 소각 근사 대신 tan을 쓰는 **프로젝트 제안식**이며, native beam width나 실제 송수신 감도를 재현한다고 말하지 않는다. H/V 중 하나가 0이면 해당 축 `A` 또는 `B`가 0인 선형 domain으로 퇴화한다. 반각 입력을 선택하면 `α_h=H`, `α_v=V`로 바꾸고 문서·metadata에 convention을 남긴다(`[보류]`).

```text
BuildSamples(base, settings):
  out <- [base with sampleIndex=0]       // center 고정
  if disabled or H==0 and V==0: return out
  points <- deterministic_domain_points(N, seed, convention)
  for (i, (a,b)) in points:
    if a==0 and b==0: continue
    d <- normalize(base.direction + a*tan(α_h)*u + b*tan(α_v)*v)
    out.append(base with direction=d, sampleIndex=i+1)
  return out
```

`deterministic_domain_points`는 stratified/저분산/경계 포함 여부와 N을 선택하는 자리표시자가 아니라 **[보류] 결정**이다. 선택 시 domain 면적 coverage, 방향 중복, 얇은 표적 miss율, 후보 수와 비용을 함께 기록한다. center를 supplemental과 동일 확률로 가중한다는 주장은 하지 않는다.

### 후보·grouping·한계 계약

- 각 emitted ray는 `(SensorId, LocalRayIndex, CaptureSequence, DivergenceSampleIndex, seed/model tag)` sidecar를 가진다. compact 위치나 배열 순서는 identity가 아니다.
- `RGL_FIELD_RAY_IDX_U32`로 sidecar를 재매핑한 뒤 원 ray key `(SensorId, LocalRayIndex, CaptureSequence)`로 그룹화한다. 그룹 내부 실제 hit만 First/Second/Last/Strongest에 입력한다.
- miss 후보는 내부 coverage 통계에 남길 수 있으나 output hit로 변환하지 않는다. 한 hit에서 hidden return을 복제·합성하지 않는 기존 규칙을 유지한다.
- Luo의 simulator가 single-ray/multi-ray을 비교했다는 사실은 샘플 수 trade-off의 조사 근거일 뿐이며, 그 수치·모델을 RGL 또는 이 구현으로 일반화하지 않는다. intensity/reflectivity 선택 기준과 수신 waveform은 이 문서 범위 밖이며 `[보류]`다.

### 측정 수용 기준(계획)

native 결과를 정답으로 간주하지 않고, 큰 평면·얇은 기둥·두 깊이 판·모서리/가림·빈 공간에서 hit/miss, entity·거리 일치율, 원 ray별 return 개수, footprint coverage를 기록한다. 비용은 preprocess/graph/readback/postprocess의 중앙값·p95·표준편차와 ray 배수로 분해한다. 반복 횟수·warm-up·허용오차는 누락된 `Docs/EXPERIMENT_PROTOCOL.md`를 복구하기 전 `[보류]`이며 측정값을 이 문서에 미리 쓰지 않는다.
