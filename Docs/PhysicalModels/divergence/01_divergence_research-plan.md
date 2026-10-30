# Divergence 물리 모듈 연구·초기 계획

**[공통 시각화 규약 — 2026-10-27, 신규 실행별 적용]** 무렌더링 실제 PIE에서 개별 RGL·통합 RGL·통합 전처리 3케이스×4센서의 유효성을 먼저 확인하고, 같은 profile을 10센서 실제 씬으로 확대해 시각 자료를 확보한다. live ROS 2 수신 확인 후 RViz2를 직접 구독하며 replay하지 않는다. [공통 규약 §10](../../PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [실험 프로토콜 §3.5](../../EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)의 실행/산출물·게이트를 따르며 기존 stage/test 상태는 이 문서 추가로 변경하지 않는다.

- 상태: **[계획]**
- 문서 성격: 설계·구현·측정 전에 고정하는 연구 입력이다. 구현 완료나 측정 결과를 의미하지 않는다.
- 짝 문서: [`02_divergence_core-concepts.md`](02_divergence_core-concepts.md)

## 공통 경로 선택·비교 계약 [계획] — 2026-10-24

Divergence 전처리기를 개발·검증할 때 Noise·Intensity는 기존 RGL API로 적용한다. 제안 선택 플래그 `bUseDivergencePreprocessor`는 특성 자체가 활성일 때 `false=RGL API`, `true=CPU 전처리기`를 뜻하며, 물리 특성의 활성/비활성과 분리한다. 전처리기는 문서의 전·후처리 전체를 포함하며 적용 stage를 바꾸지 않는다. 현재 설정·실행 구현이 있다는 뜻은 아니다.

API 기준선과 이 플래그만 전환한 조건의 정확도·성능 비교를 필수로 수행하고, 다른 특성의 API 설정은 고정한다. 동일 특성의 native/CPU 효과만 상호 배타적이며 서로 다른 특성의 병용은 허용한다. `FeaturePath`는 특성별로 기록하도록 확장할 계획이다. 복수 전처리기 조합과 동일 CPU 모델의 독립/통합 비교는 별도 조건으로 둔다.

플래그·snapshot·중립화·지원 불가 조합은 [공통 구현 계획 §5.1–5.2](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), 비교 행렬·측정·판정은 [실험 프로토콜 §2.3](../../EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다. 이 계약을 기존 계약/handoff·통합·A/B 단계에 반영하며, 미지원 조합은 사유와 함께 보류하고 다른 특성을 임의로 끄거나 CPU로 대체하지 않는다. 감쇠 확장은 기존 보류 범위를 유지한다.

**[추가·수정 — 공통 B 구조]** 센서별 CaptureSequence·측정 이력은 World 센서 관리자가 보관·발급하고, 개별 센서와 통합 연산 subsystem은 공통 요청 정보를 사용한다. 전체 센서 등록과 통합 참여 목록을 분리하며 busy 판정 전 번호 발급, snapshot/result의 관리 ID·실험 키·sequence 전달, 안전한 담당 전환·공유 Scene 수명 검증을 추가한다. 기존 연산·ray 재분배·publisher는 유지한다. 정확한 변경 표와 순서는 [공통 구현 계획 §1.6](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따르며 main 소유 구현 과제다. 이 설계 확정으로 현재 stage/test 상태를 승격하지 않는다.

## 1. 근거와 증거 목록

### 확인한 저장소 근거(현재 사실)

| 근거 | 확인한 사실 |
|---|---|
| `Docs/PROJECT_ROADMAP.md` | 후기 단계에서 Noise/Divergence 통합 방식을 연구하고, 대표 ray와 supplemental ray를 비교하도록 계획한다. 공통 조건·워밍업 제외·p95/표준편차 기록 원칙이 있다. |
| `Docs/RGL_Multi_Lidar_Initial_Testbed.md` | 하나의 공유 Scene/통합 graph와 센서별 ray index 재분배를 목표로 하며, divergence 후보와 metadata 필드를 제안한다. 이는 계획 문서이며 구현 증거가 아니다. |
| `Docs/RGL_LIDAR_SENSOR_COMPONENT.md` | 개별/통합 경로의 설정 이름과 return-mode 설명이 정리되어 있다. 문서 안에 과거의 “아직 적용하지 않음” 서술도 있어 소스와 충돌하는 부분은 미검증/오래된 기록으로 분리한다. |
| `Config/DefaultRGLUnified.ini` | 통합 기본값은 divergence H/V 각 0.5°, `ReturnMode=FirstLast`, noise 활성화다. |
| `RGLPhysicalFeatureTypes.h` | `SensorId`, `LocalRayIndex`, `CaptureSequence`, `DivergenceSampleIndex`가 ray/hit snapshot에 존재한다. `FRGLDivergencePreprocessSettings`는 각도, supplemental 수, seed를 담는다. 계획상 `StableSensorId`는 World 관리자의 runtime `SensorId`와 구분되는 설정 저장 GUID다. |
| `RGLDivergencePreprocessor.h` | CPU reference API `BuildSamples`가 원 ray와 supplemental 후보를 보존하도록 선언되어 있다. 구현·측정은 이 문서에서 주장하지 않는다. |
| `RGLUnifiedLidarSubsystem.*`, `RGLidarSensorComponent.*` | unified/개별 native raytrace가 `rgl_node_raytrace_configure_beam_divergence`와 `rgl_node_raytrace_configure_return_mode`를 사용하고, 결과에 `RGL_FIELD_RAY_IDX_U32`를 요청한다. compact 이후 재분배 경계를 확인해야 한다. |
| `RGLLidarReturnMode.h` | First/Second/Last/Strongest 및 다섯 dual 조합을 native enum으로 매핑한다. dual은 divergence가 양 축 모두 0이면 시작하지 않는다. |
| `RGLReturnModeTests.cpp` | 1° divergence로 return mode를 바꾸고 거리·return type·dual 개수를 관찰하는 자동화 테스트가 있다. 이 작업에서는 실행하지 않는다. |
| `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h` | native 선언은 divergence를 hit 거리에서의 beam width 계산에 사용하며, radians 입력이고 0이면 multi-return을 끈다. 0보다 큰 값이 multi-return query에 필요하다고 명시한다. |

`Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`는 이번 worktree에 동기화되어 있다. 상태·계약·측정값은 해당 기준 문서와 실제 소스를 대조하며, 이 계획 문서에 없는 사실을 보완해 쓰지 않는다.

공식 RGL 웹 문서 URL 조회는 시도했으나 이 환경에서 404로 실패했다. 따라서 외부 URL·접근일·섹션을 근거로 주장하지 않는다. 사용 가능한 공식 API 근거는 고정된 저장소 헤더의 경로/주석뿐이다.

### 사실과 제안의 구분

- **사실**: 위 표와 현재 헤더/구현에서 직접 확인한 선언·설정·주석.
- **제안**: 아래의 footprint 샘플링, metadata 계약, grouping 경계, A/B 실험과 완료 조건. 구현 전 검토·측정이 필요하다.
- **미확인**: 이 문서 작성 시 실제 supplemental 후보 수, GPU/CPU 비용, 출력 분포, 센서 실측 정합성은 측정하지 않았다.

## 2. 현재 native 구현과 API-independent 목표

현재 native 경로는 RGL Raytrace Node 하나에 divergence 각도와 return mode를 설정한다. 따라서 한 unified node에서 센서마다 다른 divergence/return 정책을 독립적으로 표현할 수 있는지는 아직 보장되지 않는다. compact 결과는 `RGL_FIELD_RAY_IDX_U32`를 통해 원 ray로 복원해야 하며, dual return에서 같은 ray index가 여러 번 나타날 수 있다.

목표는 RGL의 beam-divergence/return API에 센서별 결과를 직접 의존시키지 않고, 공통 raytrace 앞에 센서별 후보 ray를 생성하여 **실제 장면 교차 후보**를 얻는 것이다. 후보 중 선택은 native return selector 또는 명시적인 후처리 경계에서 수행하되, 한 hit을 복제해 숨은 return을 만드는 방식은 채택하지 않는다. native 경로는 비교 기준선으로 남긴다.

## 3. 범위

### 포함

- 센서별 수평·수직 divergence를 이용한 중심 ray + supplemental ray 후보 생성
- 각 후보의 안정적인 SensorId/원 ray/sample metadata 보존
- 후보 ray를 공유 Scene에 제출하고 실제 교차점·거리·entity를 회수
- 원 ray 단위 후보 grouping과 First/Last/Strongest 등 선택 경계 정의
- divergence 0에서 기존 단일 ray와 동일한 identity 보장
- 독립 native, 단순 통합, API-independent 후보 통합의 정확도·성능 A/B 설계

### 제외

- C++ 구현·빌드·자동화 테스트 실행, generated Content/assets·native binary 변경
- RGL fork/CUDA kernel·새 dependency·실제 센서 calibration
- intensity/감쇠의 신규 모델, motion distortion, ROS 2 발행 변경
- 측정되지 않은 정확도·성능 수치의 확정

## 4. 후보 생성안(제안)

1. **대표 ray 방향 변형**: 원 ray 하나를 footprint 내부 방향으로 결정론적으로 흔든다. ray 수는 유지하지만 footprint 내부의 다중 표면 교차를 볼 수 없어 multi-return 후보가 제한된다.
2. **supplemental rays(우선 연구 후보)**: 중심 ray를 항상 유지하고 타원형 footprint 안에 N개 보조 ray를 생성한다. 각 ray는 실제 RGL 교차를 만든다. N=0/1/3/5/9를 비교하고, H/V 각이 서로 다른 경우 타원 좌표로 비등방 샘플링한다.
3. **native RGL divergence 기준선**: 동일 장면에서 API를 켠 단일 ray 결과를 수집한다. 이것은 API-independent 구현이 아니다.

샘플 방향은 sensor-local UE basis(X forward, Y right, Z up)에서 계산한 뒤 기존 `FRGLCoordinateConverter`로 RGL(m, 오른손)로 변환한다. seed에는 안정 SensorId, capture sequence, local ray, sample index, 모델 tag를 포함한다. Actor runtime name나 등록 순서만 사용하지 않는다.

## 5. metadata·grouping·좌표·스레드 제약

- runtime `SensorId`는 World 관리 식별자이고 `StableSensorId`는 실험 재현용 설정 GUID다. 둘의 연결을 sidecar에 보존하며 compact 이후 배열 순서로 추측하지 않는다.
- `LocalRayIndex`는 원래 sensor ray, `DivergenceSampleIndex=0`은 representative/center, 양수는 supplemental이다. `CaptureSequence`는 capture 불변 키다.
- native 입력에는 별도 sidecar metadata 배열을 유지한다. 출력은 `RGL_FIELD_RAY_IDX_U32`와 capture sidecar로 후보를 원 ray에 연결한다. dual return은 동일 ray key의 여러 후보를 허용한다.
- grouping은 `(SensorId, LocalRayIndex, CaptureSequence)`로 먼저 묶고, 그 안에서 후보 거리·hit·intensity를 return 정책에 맞게 선택한다. 최종 point의 sample index는 provenance로 보존하되 sensor output은 원 ray 단위로 발행한다.
- Game Thread에서 UObject, 설정, pose를 snapshot한다. Worker에는 값·배열만 복사한다. shared process-global Scene의 갱신/실행/해제 순서를 보장하며 실행 중 graph를 수정·파괴하지 않는다.
- UE cm/왼손과 RGL m/오른손의 Y 부호·sensor origin을 `FRGLCoordinateConverter`로 일관되게 처리한다.

## 6. 위험과 완화

| 위험 | 완화/판정 |
|---|---|
| 후보 수 증가로 GPU·readback 비용 급증 | N별 total/preprocess/graph/readback/postprocess를 분리 기록하고 Pareto로 판단 |
| 얇은 표적에서 샘플 누락 | 기둥·모서리·틈 장면에서 footprint 대비 방향/거리와 miss율을 측정 |
| compact가 provenance를 잃음 | ray index field와 sidecar를 함께 검증; 직접 배열 위치 추정 금지 |
| 샘플 중복/비결정성 | 고정 seed와 capture key, zero-divergence identity 테스트 |
| native dual semantics와 후보 grouping 불일치 | 동일 장면의 First/Last/Strongest 기준선과 return type/거리 비교 |
| graph lifecycle race | pending 작업 drain, Scene 수명·world shutdown 테스트를 별도 판정 |

## 7. 단계별 작업 계획(제안)

1. **근거 고정**: 공통 기준 문서와 RGL 고정 헤더 버전을 확인하고 현재 native baseline을 재현한다.
2. **S0 계약 handoff**: [DVG-S0 계약 v1](DVG-S0-interface-v1.md)의 공통 key·sidecar·오류·publisher·Strongest 경계를 사용한다. S0는 문서 계약 산출물이며 adapter 구현이나 기능 검증 완료를 뜻하지 않는다.
3. **reference 후보 생성**: CPU에서 center+supplemental 배열과 zero-divergence identity를 검증한다(이 문서 작성 시 미구현).
4. **실제 교차 연결**: sidecar와 `RGL_FIELD_RAY_IDX_U32`를 사용해 통합 graph 결과를 원 ray 그룹으로 복원한다.
5. **선택 경계**: 그룹 내 실제 후보에 대해 return mode를 적용하고, representative output 규칙을 고정한다.
6. **A/B 측정·판정**: 아래 장면/조건으로 정확도와 성능을 반복 측정하고 결과를 별도 기록한다.

## 8. 시험 장면·A/B 조건·지표

시험 장면은 (a) 큰 평면, (b) 평면 앞 얇은 기둥/와이어, (c) 두 깊이의 평행판, (d) 모서리와 부분 가림, (e) 빈 공간/최대 range를 포함한다. 기존 benchmark map을 재사용하되 자산을 이 문서에서 변경하지 않는다.

- A: 독립 sensor graph + native divergence/return
- B: 단순 unified graph, divergence off 또는 동일 공통값
- C: API-independent center+supplemental unified 후보 + 명시적 grouping
- 각 조건에서 동일 pose, ray pattern, scene, capture 수, warm-up 제외, GPU/드라이버/RGL 버전을 고정한다.
- 정확도: hit/miss, 거리·entity 일치율, 후보 수, 원 ray별 return 개수, footprint 내 공간 분산, native 기준과의 차이.
- 성능: total, preprocess, graph execution, synchronization/readback, postprocess milliseconds; 평균·중앙값·p95·표준편차, frame drop/dropped scan, ray 배수와 메모리 사용량.
- 측정값이 없는 현재 문서에는 숫자를 채우지 않는다.

## 9. 완료 기준(후속 검증용)

- C가 실제 scene intersection 후보를 생성하며 단순 hit 복제가 아님을 trace/field로 입증한다.
- 모든 후보가 stable SensorId/original ray/sample/capture metadata로 원 ray에 재연결된다.
- zero divergence에서 center ray 결과와 candidate 경로가 동일하고, dual return에서 동일 ray의 복수 후보가 보존된다.
- First/Last/Strongest 선택 결과와 native 기준선의 차이, 한계, 허용오차가 장면별로 기록된다.
- A/B/C의 정확도·성능 지표와 N별 Pareto 결과가 재현 가능한 raw log와 함께 남는다.
- 구현·테스트가 완료되기 전까지 이 문서와 짝 문서는 계획/설계 입력으로 표시된다.

## [계획] 추가 조사 (2026-10-17)

아래 자료는 2026-10-17(Asia/Seoul)에 실제로 서지 정보와 초록/본문을 확인했다. 문헌의 사실과 이 프로젝트의 제안은 분리하며, 어느 자료도 현재 구현을 검증한 것으로 해석하지 않는다.

### 조사 자료와 source-to-decision 표

| 출처(저자·기관, 정확한 제목, 형식·연도, DOI/안정 URL, 접근일) | 확인한 출처 사실 | 이 계획에서의 설계 결정(제안) |
|---|---|---|
| A. N. Morozov, “Laser beam divergence meter for lidar systems based on integral optics elements”, SPIE Proceedings, 2006, [doi:10.1117/12.723042](https://doi.org/10.1117/12.723042), 2026-10-17 | Crossref 레코드는 lidar용 laser beam divergence를 계측하는 논문과 출판연도를 확인한다. | CPU reference 설정 H/V는 사용자 결정에 따라 전각으로 고정하고 내부 반각 `H/2,V/2`를 사용한다. 이는 프로젝트 설계 결정이며 문헌이 선택을 대신한 것이 아니다. native RGL과의 대응은 별도 검증 대상으로 둔다. |
| D. J. Harding, C. C. Carabajal, “ICESat waveform measurements of within-footprint topographic relief and vegetation vertical structure”, *Geophysical Research Letters*, 2005, [doi:10.1029/2005GL023471](https://doi.org/10.1029/2005GL023471), 2026-10-17 | 수신 waveform이 laser footprint 안의 지형·식생 구조를 포함하며, 고해상도 DEM과 instrument model로 비교할 수 있다고 초록에 명시한다. | footprint 크기는 거리와 각도에서 계산하고, 단일 hit 복사 대신 footprint를 가로지르는 실제 교차 후보를 수집한다. 얇은 표적/가림을 별도 장면으로 남긴다. |
| M. A. Hofton, J. B. Minster, J. B. Blair, “Decomposition of laser altimeter waveforms”, *IEEE Transactions on Geoscience and Remote Sensing*, 2000, [doi:10.1109/36.851780](https://doi.org/10.1109/36.851780), 2026-10-17 | waveform decomposition을 다루는 학술 논문이며, Crossref 레코드의 제목·저자·저널·연도를 확인했다. | 여러 return은 후보 waveform/교차의 관측 문제로 취급한다. 실제 후보가 하나면 Second/Last를 합성하지 않으며, 후보 그룹과 return 정책을 분리한다. |
| Y. Luo, D. Xie, J. Qi 외, “LESS LiDAR: A Full-Waveform and Discrete-Return Multispectral LiDAR Simulator Based on Ray Tracing Algorithm”, *Remote Sensing* 15, 4529, 2023, [doi:10.3390/rs15184529](https://doi.org/10.3390/rs15184529), 2026-10-17 | 초록은 위치·방향별 ray tracing, footprint·multiple scattering·discrete returns를 모델링하고 single-ray와 multi-ray 모드 및 속도/점 수 비교를 보고한다. 수치는 이 문헌의 시뮬레이터 비교에만 해당한다. | center+supplemental은 API-independent 후보 경로로 두고 N별 정확도·비용을 측정한다. 문헌의 수치를 이 프로젝트 성능 목표로 복사하지 않는다. |
| M. Pharr, W. Jakob, G. Humphreys, *Physically Based Rendering: From Theory to Implementation*, 4th ed., Monte Carlo/Improving Efficiency 장, 기술서, 2023, [https://www.pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency](https://www.pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency), 2026-10-17 | 기술서는 stratified sampling이 영역을 겹치지 않는 strata로 나누어 clumping과 분산을 줄이는 원리를 설명한다. | center는 고정하고 supplemental은 원형/타원 domain을 strata 또는 저분산 규칙으로 채운다. 균등한 return 확률을 주장하지 않고, coverage·miss율·분산을 측정해 bias를 판정한다. 저분산 종류와 N은 [보류]다. |
| RGL 저장소 고정 헤더 `rgl/api/core.h:901-911, 932-942`, 공식 API 주석, 문서형식, 현재 checkout, 2026-10-17 | 주석은 divergence가 hit 거리에서 beam width 계산에 쓰이고 radians 입력이며 0이면 multi-return을 끈다고 말한다. 온라인 공식 문서는 404로 확인하지 못했다. | 이 저장소 사실은 native 기준선과 단위 계약에만 사용한다. API-independent 경로의 full/half-angle, grouping, metadata를 RGL 동작의 증거로 과장하지 않는다. |

### 문헌에 따른 staged plan 보정

1. **각도·footprint 계약**: CPU reference 설정은 전각 `H,V`로 고정하고 `α_h=H/2`, `α_v=V/2`를 사용한다. 중심선으로부터 거리 `r`에서 타원 반축은 `A(r)=r·tan(α_h)`, `B(r)=r·tan(α_v)`로 계산하는 프로젝트 제안이며 native beam-width와 동일하다고 주장하지 않는다. native 대응 관계는 별도 검증한다.
2. **샘플링 reference**: center는 index 0이고 supplemental 수 `N`은 center 외 ray 수다. seed/key를 고정 입력에서 결정론적 재생이 가능하도록 하되, stratified/저분산 배치 규칙·경계 포함·기본 N은 S1에서 fixture를 등록하기 전에 선택한다. 각 선택에서 footprint coverage, 얇은 표적 hit/miss, 원 ray별 return 수를 측정한다.
3. **실제 교차·multi-return**: 각 샘플을 독립 Scene ray로 query하고 `(StableSensorId, CaptureSequence, LocalRayIndex)`로 식별해 그룹화한다. 관리용 `SensorId`도 sidecar에 연결한다. 한 hit에서 다른 깊이의 return을 만들지 않는다. waveform 문헌은 이 경계의 동기이지 구현 검증이 아니다.
4. **provenance**: emitted index가 아닌 sidecar와 `RGL_FIELD_RAY_IDX_U32`로 원 ray를 재연결하고 sample index·seed·모델 tag를 저장한다. 허용오차·반복횟수는 `Docs/EXPERIMENT_PROTOCOL.md`에 기록된 조건을 따른다.
5. **판정 지표**: 정확도는 native를 정답으로 단정하지 않고 장면별 hit/miss, entity·거리 일치율, return 개수, footprint 공간 coverage로 보고한다. 성능은 preprocess/graph/readback/postprocess 및 p50/p95/표준편차로 분리하며, 수치 목표는 측정 후에만 기록한다.

공통 기준 문서는 현재 worktree에 동기화되어 있다. 따라서 위 단계는 여전히 [계획]이며 구현·측정 완료를 뜻하지 않는다.
