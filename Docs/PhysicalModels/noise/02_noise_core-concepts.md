# Noise 핵심 개념·설계 입력 [계획]

[구현] CPU 발산이 선택한 각 리턴을 그 광선의 원점 상대 XYZ와 signed 거리로 변환한다. 센서별 native 계수가 동일한 입력을 한 분기에 넣고 분기를 병합해 한 번 실행한다. 임시 행 키는 같은 ray index의 서로 다른 리턴을 구별한다. CPU·native 혼합 시에도 각도(Y→X), 거리 순서를 지킨다. 상세 계약 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_POST_NOISE_BATCH_2026-11-22.md`)

## 2026-10-31 native 발산·신호 처리와의 경계 [계획: 최종 호환성; FIRST 부분 검증]

- CPU Angular-ray는 sensor-local pose를 수정한 뒤 기존 단위·좌표 변환으로 native 입력을 만든다. native 발산·교차·return 선택은 그 입력 ray에서 수행한다. 원래 zero-noise ray와 hit 집합이 달라질 수 있으며, 이 차이를 후처리 오류로 판정하지 않는다.
- CPU Angular-hitpoint·Distance는 native가 선택한 hit를 측정값으로 변형한다. native의 hit/miss·선택된 return 역할·entity 및 이미 계산한 intensity/reflectivity를 재평가하거나 다른 후보로 바꾸지 않는다. 후처리로 숨은 표면 return을 만들지 않는다. 현재 실제 yield하지 않는 field를 이미 보존·발행한다고 주장하지 않는다.
- Noise 전 `TraceDistanceMeters`·입사각 등 물리 입력과 Noise 후 signed `DistanceMeters`·XYZ를 구분한다. 이름은 제안이며 공통 필드 구현은 main 후속 작업이다. native 신호 출력은 그대로 전달하며, 별도 CPU Intensity가 선택될 때만 그 모듈의 계약으로 Noise 전 물리 입력을 사용한다. 측정 거리의 음수·0·양수 결과로 native 감쇠를 다시 적용하지 않는다.
- compact 이후에는 capture sidecar와 `RGL_FIELD_RAY_IDX_U32`, 정책·`RGL_FIELD_RETURN_TYPE_U8`를 대응시킨다. `ReturnOccurrence`는 기존 정책 출력 슬롯 계약을 유지하며 반복 ray index를 무조건 중복 오류로 버리거나 거리순·배열순으로 슬롯을 추측하지 않는다. native 내부 sample 식별자가 노출되지 않는 경우 CPU 생성 sample index를 지어내지 않고 해당 경계를 명시한다.
- 동일 Noise native/CPU 효과는 상호 배타적이다. native 발산·return·intensity API는 Noise CPU 선택 때문에 끄거나 다른 값으로 바꾸지 않는다. 기존 통합 native API의 센서 공통 설정 한계와 각 기능 간 호환성은 별개다.
- 현재 `FIRST` 제한, 슬롯 0 고정, 비영 native Distance와 CPU Angular-ray 병용 거부는 최종 호환성의 남은 공백이다. 다른 특성을 0으로 바꿔 시험을 통과시키는 것으로 해소하지 않는다. 최소 조합·원본 필드 보존·실제 return 재매핑·정확도/성능 시험은 공통 실험 규약의 2026-10-31 절을 따른다.
- [검증] `native-compat-functional-20261031-05`는 native 발산0.5°/FIRST/intensity100/alpha0.1을 유지한 N10/C10/U1에서405cells/405만고유표본과60원본ROS phase를 통과했다. U1은 동일 제출광선의 독립 native trace→scalar CPU 참조2582389점에서 최대XYZ0.030711mm/distance0였다. 전후 native 신호를 보존하며 Noise 후 거리로 intensity/reflectivity를 재평가하지 않는다. C10은 시험용10graph CPU 참조이며 독립 운영 후처리 adapter가 아니다. 성능·live 및 최종 전정책 완료는 [N-NATIVE-FIRST 기록](stage-records/N-NATIVE-FIRST.md)의 상태를 따른다.

**[공통 시각화 규약 — 2026-10-27, 신규 실행별 적용]** 무렌더링 실제 PIE에서 개별 RGL·통합 RGL·통합 전처리 3케이스×4센서의 유효성을 먼저 확인하고, 같은 profile을 10센서 실제 씬으로 확대해 시각 자료를 확보한다. live ROS 2 수신 확인 후 RViz2를 직접 구독하며 replay하지 않는다. [공통 규약 §10](../../PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [실험 프로토콜 §3.5](../../EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)의 실행/산출물·게이트를 따르며 기존 stage/test 상태는 이 문서 추가로 변경하지 않는다.

> 이 문서는 [`01_noise_research-plan.md`](01_noise_research-plan.md)의 계약을 구체화하는 설계 입력이다. 현재 구현이나 측정 결과가 아니며, 이후 설계·구현 agent가 두 문서를 함께 인용해야 한다.

## 2026-10-25 Angular-ray 프로토타입 구체화

[구현: 세 케이스 평가 계측] 입력·좌표·난수/물리 helper는 유지한다. 주기 전체 비용은 공통 dispatch 시작부터10센서 마지막 ready까지, native 비용은 개별10구간 합/통합1구간으로 정의한다. frame FPS는 D3D12 고정 scene capture가 있는 World tick의 wall interval에서 계산하고 기존 NullRHI 수치와 구분한다. 기존 공통 API의 profile/원점 손실을 수집 실패로 숨기지 않는다. [N-AR-04](stage-records/N-AR-04.md)에 근거·완료 범위를 기록한다.

[검증: 운영 adapter 후속] `FRGLRuntimeRays::Build`가 local CPU Noise·body·RGL float world 변환을 한 번 수행하고 I-C/U-C가 공유한다. 실제 센서의 저장 FGuid128bit·seed·capture sequence·local ray·sample0·model/axis tag가 key 입력이다. World 관리자에서 busy 이전 번호를 소비하며 Stop/Start·경로 전환은 등록을 유지한다. native angular node와 CPU는 배타적이며 통합 전체 noise 비활성도 존중한다. GT snapshot/worker 값 경계·공유 잠금/drain·publisher local frame/24byte schema는 [운영 계약](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)의 dated 절에 고정한다.

[검증] `runtime-accuracy-regression-20261025-07`: 실제 컴포넌트10개,180cells/1,982,880각, std오차최대1.94864%·평균.0262289σ, I-Z/U-Z와 같은키 I-C/U-C 324,523hit의 XYZ/distance0m, 전체9회귀·외부10topic passed. [N-AR-02](stage-records/N-AR-02.md). 기존 U-native의 원점/축 진단 실패와 CPU Angular-ray+비영 native Distance 조합의 명시적 거부는 남은 한계다. Angular-hitpoint/Distance CPU와 전체 Noise 완료로 확대하지 않는다. 성능은 [N-AR-03](stage-records/N-AR-03.md)에서 별도 판정한다. 아래 프로토타입 당시 운영 미구현 표현보다 이 dated 부분 범위를 우선한다.

[구현] [검증] 비영 pose·10센서 비교에서 local CPU noise 후 body pose를 적용해 RGL float world ray snapshot으로 한 번 양자화하고 개별/통합CPU가 같은 값을 사용한다. 개별은10graph, 통합은 sidecar 순서로 병합한1graph이며 native angular node는 없다. 기존 local-float/GPU-body 개별 경로와 world-double/CPU-body 통합 경로를 혼합한 초기 실제 씬 시험은1mm 초과를 재현했으므로 동등 입력으로 간주하지 않는다. Native 개별 기준선은 local native noise→body transform을 유지하고 설정 분포로 대응한다. 각 원점·norm(P-O)/distance·compact후 ray key·same-key replay·zero 대응을 검사했다. [수치 경계·실패·실행·시각화·남은 한계](stage-records/N-AR-01-posed-scenes.md)를 참조한다. 물리 회전/난수 helper와 운영 adapter의 미완료 상태는 바꾸지 않는다.

[구현] [검증] [01의 범위](01_noise_research-plan.md#2026-10-25-angular-ray-프로토타입-반영)를 `N-AR-01`에서 구현했다. 순수 API는 방향만 가진 snapshot 대신 전체 sensor-local rigid `FTransform`(translation cm)을 받으며 `Q=Quat(X,-v)*Quat(Y,h)`로 `C^-1 Rx(v) Ry(h) C`를 구성한다. quaternion과 내부 m translation에 같은 Q를 적용하고, body/world pose는 이후 호출자 단계다. scale=1만 지원한다. 비활성/all-zero exact bypass는 normalize·단위 왕복도 하지 않는다. 활성 invalid GUID/ray/sample, 음수·비유한 sigma/mean, 비유한·비정규 pose는 false로 반환해 입력을 보존한다. 비영 local offset은 순수 회전만 검사했으며 해당 offset의 native 거리 원점 지원은 여전히 보류다.

난수 v1: `version(u32=1), ExperimentSeed(u64), GUID A/B/C/D(each u32), CaptureSequence(u64), LocalRayIndex(u32), sample(u32=0), model(u32=0x41524159), AxisTag(u32 H=0/V=1)` 순서로 little-endian byte를 FNV-1a 64에 넣는다. 축별 hash에서 SplitMix64 두 draw의 상위 52비트를 `(bits+0.5)/2^52`로 변환하고 Box–Muller cosine branch를 사용한다. GUID·seed·sequence를 32비트로 줄이지 않는다. GUID/sequence는 명시적 값 입력이며 자동 발급·영속화는 아직 구현하지 않는다. Win64 UE5.8 동일 입력 Worker 재생과 고정 golden vector를 검사했다. 다른 플랫폼 libm 또는 native RNG와의 bitwise 동등성을 주장하지 않는다.

통계는 CPU가 주입한 H/V radian을 기록한다. Native는 다른 축을 zero로 둔 식별 가능한 단축 시험에서 raytrace 후 `RAY_POSE_MAT3x4_F32`를 **compact 전 전체 ray**로 회수해 회전각을 복원한다(H 입력 +X, V 입력 +Z). 따라서 miss 선택 편향과 최종 구면각의 혼동을 피한다. native seed는 공개 API로 제어하지 않는다. 축당 N=10,000·센서 10개·3반복에서 기존 평균/표준편차 5% 기준을 검사했다.

PIE fixture의 CPU graph에는 native angular node가 없으며, 나머지 특성은 native API(발산 0, FIRST, intensity default=100/alpha=.1)다. hitpoint/distance 효과는 단독 하위 모델 검증 조건으로 zero다. compact 결과는 불변 sidecar와 RAY_IDX로 원래 sensor/ray를 복원하고 ROS 출력에도 ray_idx·distance를 넣어 외부에서 대응한다. [실행·근거·완료 범위와 한계](stage-records/N-AR-01.md)를 참조한다. 아래 세 모델 전체/운영 연결 계획을 완료한 것으로 읽지 않는다.

[검증: 후속 양축 복원] `unified-extreme-20261025-02`는 회전이 양축 모두 활성인 전체 ray pose에서 `Q=R_out*R_base^T=Rx(v)Ry(h)`를 구해 `h=atan2(Q02,Q00)`, `v=atan2(Q21,Q11)`로 적용각을 복원한다. 같은 실행의 compact 전 전체 ray를 회수하므로 hit 선택 편향을 피한다. 각도 branch가 식별되는 이번0..5° Gaussian 시험 범위에 한정하며 임의 대회전 Euler 복원의 전역 유일성을 주장하지 않는다. CPU 주입각과 복원각 최대차이3.57477e-6°로 사전1e-4° 이내다. 동위치4센서의 서로 다른 sigma, 섞인 batch 순서·sidecar, I-C/U-C 대응·표시용 TF와 운영 미완료 범위는 [통합 시각화 기록](stage-records/N-AR-01-unified-visual.md)에 둔다. 물리 helper·난수 알고리즘·기본값은 변경하지 않았다.

## 공통 경로 선택·비교 계약 [계획] — 2026-10-24

Noise 전처리기를 개발·검증할 때 Divergence/return·Intensity는 기존 RGL API로 적용한다. 제안 선택 플래그 `bUseNoisePreprocessor`는 특성 자체가 활성일 때 `false=RGL API`, `true=CPU 전처리기`를 뜻하며, 물리 특성의 활성/비활성과 분리한다. 전처리기는 문서의 전·후처리 전체를 포함하며 적용 stage를 바꾸지 않는다. 현재 설정·실행 구현이 있다는 뜻은 아니다.

API 기준선과 이 플래그만 전환한 조건의 정확도·성능 비교를 필수로 수행하고, 다른 특성의 API 설정은 고정한다. 동일 특성의 native/CPU 효과만 상호 배타적이며 서로 다른 특성의 병용은 허용한다. `FeaturePath`는 특성별로 기록하도록 확장할 계획이다. 복수 전처리기 조합과 동일 CPU 모델의 독립/통합 비교는 별도 조건으로 둔다.

플래그·snapshot·중립화·지원 불가 조합은 [공통 구현 계획 §5.1–5.2](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), 비교 행렬·측정·판정은 [실험 프로토콜 §2.3](../../EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다. 이 계약을 기존 계약/handoff·통합·A/B 단계에 반영하며, 미지원 조합은 사유와 함께 보류하고 다른 특성을 임의로 끄거나 CPU로 대체하지 않는다. 감쇠 확장은 기존 보류 범위를 유지한다.

**[추가·수정 — 공통 B 구조]** 센서별 CaptureSequence·측정 이력은 World 센서 관리자가 보관·발급하고, 개별 센서와 통합 연산 subsystem은 공통 요청 정보를 사용한다. 전체 센서 등록과 통합 참여 목록을 분리하며 busy 판정 전 번호 발급, snapshot/result의 관리 ID·실험 키·sequence 전달, 안전한 담당 전환·공유 Scene 수명 검증을 추가한다. 기존 연산·ray 재분배·publisher는 유지한다. 정확한 변경 표와 순서는 [공통 구현 계획 §1.6](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따르며 main 소유 구현 과제다. 이 설계 확정으로 현재 stage/test 상태를 승격하지 않는다.

**[추가·수정 — 2026-10-25 검증 순서 확정, 미실행]** API 기준선의 센서 원점·축·거리 의미를 먼저 확인·정리하고 기존 U-native 결과는 진단용으로 보존한다. Noise 전처리기는 개별(I-C)과 통합(U-C)에서 각각 검증하며, 같은 입력·ExperimentSeed·논리적 키의 I-C/U-C 대응 검증도 필수다. API/CPU 비교는 I-N/I-C와 검증된 U-N/U-C로 나누고, I-N/U-C는 종합 비교로만 사용한다. 원점 문제가 해결되지 않은 기준선은 blocked로 남기며 pure/가능한 CPU 검증까지 중단하지 않는다. 비교 행렬·게이트·기존 수치 기준은 [실험 프로토콜 §2.5](../../EXPERIMENT_PROTOCOL.md#25-기준선-원점-검증과-개별통합-교차-검증-계획-설계-결정-확정-미실행)를 따른다. 현재 물리 시험·측정 완료를 뜻하지 않는다.

## 1. 모듈 dataflow

### 2026-10-25 그룹 시각화 계약 [검증]

후속 `separated-lines`는 실제 센서 위치를 그룹별UE x=-82.5/-7.5/67.5/127.5m 및 그룹내y=-6/0/6m,z2.5m, yaw90°로 고정한다. 기본 ray H/V±.1° 각72×17개로좁혀 동일 실제 facade에서 std에 따른 PCD footprint를 본다. 그룹 카메라는 가로40m동일축척·지름5cm표시구, RGL원시점은불변이다. Gaussian은unbounded이며노이즈적용후clamp하지않는다. 통계는camera범위와독립적인fullray/원시hit를사용한다.

`grouped331`에서 S0–2 σH/V=.1°, S3–5=3°, S6–8=10°, S9는 CPU `bEnabled=false` 및 native angular node 미연결이다. Gaussian 표준편차를 최대 기울기로 바꾸지 않는다. GT의 기존 local CPU Noise→canonical world snapshot→개별/통합 graph 경계를 유지한다. 그룹별 PIE 카메라는 실제 결과 component의 show-only만 바꾸며 원시 XYZ·교차 장면·pose를 이동하지 않는다. ROS group display는 같은 XYZ를 sensor metadata로 분리하고 flat color만 다르게 표시한다. 분포120cells/3반복·ray index 대응·zero/off·replay·외부30stream과 추가12그룹 발행을 검증한다. [N-AR-05](stage-records/N-AR-05.md).

최종 실행 `streetcanyon-grouped-lines-20261025-01`에서 위120cells와실제I-C/U-C660,960hit exact·Off54회 불변·외부30sensor streams/12groups를 통과했다. std최대오차1.140183%, 원시PCD의 그룹X범위최소간격53.91008m이며, 같은축척실제PIE/RViz와모든원시표본의공간통계를연결했다. 적용은Angular-ray prototype에한정하며전체Noise/운영비동기성능/실측검증은포함하지않는다.

### 2026-10-25 원래 360° 전체 배치 [부분 검증]

grid-360은 focused 진단을 대체하지 않고 기존360° pattern(72×17, range0.01–100m)을 보존한다. 위에서 본 A 노랑(.1°), B 빨강(3°), C 파랑(10°) 열의 각3센서와 별도 Off 검정 표식은 실제 pose다. camera-only 520×390m top-down pass가 전체 PIE PCD를 표시하며 source XYZ를 움직이지 않는다. 기존 zero-noise scan의 같은 sensor/local ray hit과 비교한 통합CPU PCD displacement median A/B/C=.0557/1.7646/5.2192m, p95=1.0004/19.2387/38.4755m, Off=0m다. 이 XYZ 거리차는 target surface hit 변화까지 포함하며 σ와 동일한 물리량이 아니다. RViz ROS output receipt는 통과했지만 replay 중 복원한 actual RViz window viewport는 회색 빈 화면이라 RViz 비교 캡처는 검증 가능한 형태로 확보되지 않았다. [N-AR-06](stage-records/N-AR-06.md)에서 수치·UI 한계·실행 ID를 분리 기록한다.

```text
Game Thread: 설정/pose/capture snapshot
  → sensor-local ray snapshot
  → [Noise: angular-ray CPU 전처리]
  → UE↔RGL 단위·좌표 변환
  → Divergence sample 생성 및 공통 RGL raytrace (native Noise 중립화)
  → hit compact + candidate/return 선택 + RGL_FIELD_RAY_IDX_U32 기반 재매핑
  → [Noise: angular-hitpoint CPU 후처리]
  → [Noise: distance CPU 후처리 — 선택된 return별 독립 표본]
  → Intensity 평가
  → sensor-local 변환·publish
```

현재 native 독립/unified graph는 angular-ray와 distance RGL node를 사용한다. RGL API에는 angular-hitpoint도 선언되어 있으나 현재 sensor 구현 연결은 확인하지 못했다. 위 CPU dataflow는 제안이며, native graph와 동일 출력에 중복 적용하지 않는다.

## 2. 좌표·필드·불변식

입력 snapshot은 `FRGLPhysicalRay`/`FRGLPhysicalHit`(`Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h`)의 센서-local UE basis(X forward, Y right, Z up)를 따른다. 외부 snapshot 위치·원점은 cm, 거리 파라미터와 `DistanceMeters`는 m다. **CPU Noise 내부는 위치·원점·거리를 모두 m로 통일하는 A 방식으로 결정했다.** 계산 진입에서 위치·원점에 `*0.01`, 외부 snapshot 반환에서 변경된 위치에 `*100`을 적용한다. 아래 수식·의사코드의 `P,O,d`는 내부 m 값이다. RGL 변환은 `FRGLCoordinateConverter`의 기존 cm/LH→m/RH 계약을 재사용하며 내부 m 값을 cm 입력 함수에 직접 넘기지 않는다. 단위 변환만으로 좌표축/Y 부호를 바꾸지 않고 출력 publish 전 센서 원점과 frame을 복원한다. 상세 구현 경계는 [공통 구현 계획 §2.1](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#21-cpu-noise-내부-길이-단위--a-방식-계획-설계-결정-확정-구현-전)을 따른다.

유효 hit 입력에 대해 `v=P-O`, `d=|v|`, `u=v/d`(d>0)로 둔다. **Distance 보정 결과 d′는 음수도 그대로 저장한다(2026-10-24 사용자 결정, 구현 전).** angular-hitpoint 이후 방향 u′를 보정축으로 `P′=O+d′u′`, `Distance′=d′`를 저장하며 `dot(P′-O,u′)=d′`, `norm(P′-O)=abs(d′)`를 만족한다. norm으로 Distance′를 덮어써 부호를 잃지 않는다. angular-hitpoint는 방향과 position을 함께 갱신한다. angular-ray는 센서-local ray pose를 선택 축 회전하고 교차 결과는 raytrace가 새로 계산한다(§4.1). hit=false는 위치·거리·metadata를 생성하거나 유효 hit로 바꾸지 않으며, 유효 hit의 음수 보정 결과도 miss로 바꾸지 않는다. NaN/inf는 입력 오류로 분리하고 정상 hit 출력에 전파하지 않는다. `SensorId`, `LocalRayIndex`, `CaptureSequence`, `DivergenceSampleIndex`, dual-return occurrence는 compact 전후 보존하며 배열 위치로 센서를 추정하지 않는다.

## 3. 결정론적 난수 계약

센서 ID 발급자는 센서 초기화 전에 해당 World에 준비한 센서 관리자 `UWorldSubsystem`으로 확정했다(2026-10-24 사용자 결정, 구현 전). 센서는 초기화 시 자신의 World 관리자에게 ID를 요청하고 관리자는 정상 센서에 단조 증가 ID를 부여한 뒤 `TWeakObjectPtr<URGLidarSensorComponent>`로 등록하여 World 안에서 전역 관리한다. 동일 등록 센서의 재요청에는 기존 ID를 반환하며 해제된 ID는 해당 World 수명 동안 재사용하지 않는다. 반복 실험에는 센서 설정에 저장한 고정 실험 키 `StableSensorId`를 사용하고 관리자는 관리용 `SensorId`와 연결한다. World 종료 시 registry를 정리하고 Worker에는 두 식별자와 snapshot 값만 전달한다. 키는 최초 구성 때 자동 생성·저장하는 GUID(FGuid, 128비트)로 결정했다. 전체 GUID를 seed 입력으로 전달하고 실행·World 재생성·반복에서도 유지한다. 직렬화·남은 복제/동적 생성 정책은 [구현 계획 §3.5](04_noise_integrated-implementation-plan.md#35-stablesensorid의-자동-생성-guid--a-방식-계획-설계-결정-확정-구현-전)를 따른다. 생성/저장 callback·복제/동적 생성/충돌 정책과 개별 해제/종료 정리는 [공통 구현 계획 §1.4](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#14-센서-관리자와-id-발급-계획-설계-결정-확정-구현-전)에서 후속 확정한다. 현재 참조 타입의 실험 키 필드·seed adapter 구현은 별도 과제다.

난수 key는 다음 튜플의 명시적 정수 직렬화와 `ModelTag`를 hash하여 만든다.

`CaptureSequence`는 센서별 유효 요청마다 증가하며 `DropNewest`로 버려진 요청도 번호를 소비한다(2026-10-24 사용자 결정, 구현 전). 성공한 결과의 번호 공백을 다시 채우지 않고 요청·수락·완료·busy-drop 사유를 기록한다. World 유지 중 경로 전환에서는 번호를 되감지 않으며, 번호 보관·발급은 센서 관리자 책임(B 구조)이며 같은 World의 동일 등록 센서는 반복/예열/경로 전환에도 번호를 유지하고 새 World에서 새 번호 체계를 시작하는 A 방식을 우선 채택했다. 예열 요청/drop도 번호를 소비하고 구간별 시작/끝 번호를 기록한다. 동일 노이즈 재생은 저장된 입력과 번호를 이용하는 별도 검사로 수행한다. 초기 숫자·오버플로·센서 제거/재등록 연결은 후속 결정이다. 반복 실험은 동일 World 전환과 World 재생성·매번 예열을 모두 수행하며 전환 직후·예열·정상 구간을 분리한다. [공통 구현 계획 §1.5](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#15-capturesequence와-반복-실행-경계-계획-설계-결정-확정-구현-전), [실험 프로토콜 §2.4](../../EXPERIMENT_PROTOCOL.md#24-world-유지재생성과-예열전환-비교-계획) 참조.

```text
rayKey = (StableSensorId, CaptureSequence, LocalRayIndex, DivergenceSampleIndex)
key = Hash(ExperimentSeed, rayKey, ModelTag)
distanceKey = Hash(ExperimentSeed, rayKey, ReturnOccurrence, "distance")
angularRayAxisKey = Hash(ExperimentSeed, baseRayKey, "angular-ray", AxisTag)
angularHitAxisKey = Hash(ExperimentSeed, rayKey, ReturnOccurrence, "angular-hitpoint", AxisTag)
```

`baseRayKey`는 Divergence 전 원래 ray(sample=0)의 rayKey다. `AxisTag`는 H/V draw를 분리하는 식별자이며 값·직렬화는 N-CON-02에서 고정한다. `ModelTag`는 `angular-ray`, `angular-hitpoint`, `distance`를 구분한다. Actor runtime name, pointer, 등록 순서, thread schedule은 key에 넣지 않는다. 동일 key·동일 입력·동일 파라미터는 동일 결과여야 하고 capture sequence 또는 model tag가 다르면 stream을 공유하지 않는다. 구현은 `FRandomStream`/검증된 Gaussian 변환을 후보로 하며 RGL native RNG와 bitwise 동일하다고 가정하지 않는다.

**[추가·수정 — 2026-10-24 거리 표본 A 방식, 구현 전]** Distance는 `ReturnKey=(rayKey, ReturnOccurrence)`마다 독립 표본을 생성한다. 센서별 mean/base/rise 공유와 난수 표본 공유를 구분한다. angular-ray는 return 이전 단계이므로 ReturnOccurrence를 쓰지 않는다. ReturnOccurrence는 compact 배열 순번이 아니며 같은 실제 return에 안정적으로 연결되어야 한다. 2026-10-24 사용자 결정으로 ReturnOccurrence는 정책 출력 슬롯(A)으로 부여한다. FIRST+LAST는 FIRST=0, LAST=1이며 누락 슬롯을 재번호하지 않는다. 같은 후보를 고른 다른 역할도 별도 슬롯과 Distance 표본을 유지한다. return type과 capture 정책으로 복원하며 거리순이나 compact 순번으로 추측하지 않는다. 정책 표·UNKNOWN/모호성·필드 연결·검증은 [구현 계획 §3.4](04_noise_integrated-implementation-plan.md#34-returnoccurrence의-정책-출력-슬롯--a-방식-계획-설계-결정-확정-구현-전)를 따른다. 후보 동률/중복 규칙·공통 sidecar/직렬화는 main + Divergence handoff의 남은 과제다. 2026-10-25 각도 A 결정으로 Angular-hitpoint에도 ReturnKey별·축별 독립 표본을 사용한다(§4.2). 측정 상태 `(az,el,d)` 내부 공분산과 추가 상관 판정 수치는 별도다.

## 4. 알고리즘 수식 및 pseudocode

### 4.1 Angular-ray

**[추가·수정 — 2026-10-25 A 방식, 구현 전]** RGL의 선택 축 회전을 sensor-local ray pose에 재현한다. 현재 native horizontal Y→vertical X 순서를 보존한다. H/V는 설정 이름이며 구면 azimuth/elevation 직접 가산을 뜻하지 않는다.

```text
e_h = radians(mean) + radians(std_h)*Gaussian(angularRayAxisKey_H)
e_v = radians(mean) + radians(std_v)*Gaussian(angularRayAxisKey_V)
R = RGL_Rotation_X(e_v) * RGL_Rotation_Y(e_h)  // 열벡터, Y 다음 X
C = diag(1,-1,1)
Q = inverse(C) * R * C                       // UE sensor-local basis
ray.direction' = Q * ray.direction
ray.originOffset' = Q * ray.originOffset     // 센서-local 원점 기준
// ray pose의 나머지 축도 같은 회전. 이후 센서 월드 pose 적용.
```

1차 ray의 발사 offset은 0이므로 그대로다. 비영 ray-local 발사 offset의 거리 원점 지원은 별도 보류이며 비영 월드 센서 위치와 구분한다. 센서 body pose를 회전하지 않는다. Angular-ray는 Divergence 전 base sample=0에서 한 번 수행하고 자손 sample/return은 교란한 ray를 물려받는다. H/V는 독립 draw로 구분하며 단위·축 부호·전체 pose adapter는 [구현 계획 §3.6](04_noise_integrated-implementation-plan.md#36-각도-노이즈의-rgl-축-회전-재현--a-방식-계획-설계-결정-확정-구현-전)을 따른다.

비활성 또는 평균·두 표준편차가 모두 0이면 변환/재정규화를 생략해 exact identity를 보존한다. elevation clamp를 추가하지 않는다. 적용 stage는 raytrace 전이며 변경된 ray의 실제 교차 결과에 따라 hit/miss가 결정된다. 통계 입력은 적용 회전각 e_h/e_v이고 최종 Δaz/Δel와 같다고 가정하지 않는다.

### 4.2 Angular-hitpoint

**[추가·수정 — 2026-10-25 A 방식, 구현 전]** 진입 시 d>0인 유효 hit마다 RGL Y→X 회전을 적용한다. native point별 난수 방향을 따라 ReturnKey별 H/V draw를 사용하고 angular-ray·Distance와 model tag를 분리한다. 같은 seed를 축마다 초기화해 표본을 공유하지 않는다.

```text
e_h/e_v = Gaussian angles(angularHitAxisKey_H/V)
Q = inverse(C) * RGL_Rotation_X(e_v) * RGL_Rotation_Y(e_h) * C
P' = O + Q*(P-O)
u' = normalize(P'-O)
Distance' = norm(P'-O)   // 회전 전 양수 거리 보존, 수치 오차 별도 검증
```

O는 같은 sensor-local frame의 센서 원점이다. 내부 P/O/d는 m, 외부 위치는 cm를 유지한다. 위치·방향·거리와 원래 ray/return metadata를 함께 전달하고 입력 0거리 예외는 §4.4를 따른다. 비활성/all-zero는 exact bypass다. raytrace 후 점을 회전하므로 표면에서 벗어날 수 있으며 재교차하지 않는다. 뒤의 Distance는 이 결과의 방향과 거리로 signed 보정을 수행한다. 현재 native graph에는 hitpoint 연결이 없고 비교용 두 축 node 연결·필드 회수는 구현 과제다. [구현 계획 §3.6](04_noise_integrated-implementation-plan.md#36-각도-노이즈의-rgl-축-회전-재현--a-방식-계획-설계-결정-확정-구현-전)의 출처·회귀·한계를 따른다.

### 4.3 Distance

**return별 독립 표본 A 방식으로 결정했다(2026-10-24, 구현 전).** `P_k`는 angular-hitpoint 처리 후의 선택된 유효 return이다. 유효한 d>0·비음수 sigma 입력에 대해 다음 계산을 수행하며 보정 결과의 부호를 제한하지 않는다.

```text
d_k = norm(P_k-O)
u_k = (P_k-O)/d_k                 // angular-hitpoint 이후 방향 유지
sigma_k = base + rise*d_k
z_k = Gaussian(distanceKey_k)     // return마다 별도 표본
d_raw_k = d_k + mean + sigma_k*z_k
P_out_k = O + d_raw_k*u_k
Hit.DistanceMeters = d_raw_k
Hit.PositionSensorLocal = 100*P_out_k  // 외부 snapshot 위치는 cm
```

d_raw<0도 RGL처럼 그대로 저장하며 clamp/drop/재추출/abs/원래 거리 복구를 하지 않는다. 보정축은 각 return의 angular-hitpoint 이후 방향이며 음수 결과에서는 점이 센서 원점을 지나 반대편에 놓인다. 원래 발사 방향으로 XYZ를 되돌리지 않고 signed distance와 XYZ를 같은 오차로 갱신한다. mean/base는 m, rise는 m/m이며 외부 cm·내부 m 경계와 zero/disabled bypass를 유지한다. d=0 입력은 native 유효성 판정 우선·잔여 유효 0거리 입력 exact bypass로 결정했다. invalid 설정·입력 정책은 N-01에서 별도 확정한다. 음수 출력만으로 IS_HIT·point count·metadata를 바꾸지 않는다. 근거·예제·회귀는 [통합 구현 계획 §3.2](04_noise_integrated-implementation-plan.md#32-음수-보정-거리의-native-방식-보존-계획-설계-결정-확정-구현-전)을 따른다.

공식 [Gaussian noise 문서(develop)](https://github.com/RobotecAI/RobotecGPULidar/blob/develop/docs/GaussianNoise.md)는 선형 sigma와 stage를 설명하지만 multi-return 난수 공유 여부는 명시하지 않는다(접근일 2026-10-24). 로컬 native는 point별 `curand_normal(&randomStates[tid])`와 sequence별 초기화를 사용하므로 독립 표본 방향을 선택했다. 소스 식별·한계·단계별 검증은 [통합 구현 계획 §3.1](04_noise_integrated-implementation-plan.md#31-거리-노이즈의-return별-독립-표본--a-방식-계획-설계-결정-확정-구현-전)을 따른다. 이는 로컬 소스 정적 분석에 근거한 설계이며 commit/DLL 일치 및 실행 통계는 미확인이다.

**[구현·부분 검증 — 2026-10-27 Hitpoint/Distance CPU prototype]** `FRGLNoisePreprocessor`는 `FRGLPhysicalHit` 값 snapshot만 받아 SensorLocal cm 좌표를 내부 m로 환산해 계산한다. Angular-hitpoint는 compact hit의 원점 중심 오차 회전 뒤 위치·방향·양수 거리를 동기화하고, Distance는 그 방향을 유지해 `sigma=base+rise*d`, `d_out=d+mean+sigma*z`를 적용한 signed 거리와 XYZ를 함께 갱신한다. 난수 key는 ExperimentSeed, StableSensorId GUID, capture sequence, local ray, divergence sample, return occurrence, 모델 tag를 포함한다. zero/disabled, miss, invalid 입력 불변식과 고정 key 재생을 Unreal automation으로 확인했다. 실제 transient PIE RGL 평면 hit 363개와 CPU 네 경로(zero/hitpoint/distance/combined)를 ROS 2 PointCloud2 네 topic에 발행했고 독립 subscriber가 각 topic 5회 수신과 CSV 좌표·거리·ray index 일치를 확인했다. 네 RViz2 프로세스의 OpenGL 초기화 로그와 PIE render-target 이미지도 확보했다. **RViz 실제 창 화면 캡처는 미완료**이므로 RViz viewport에서 점군 표시까지 육안 검증했다고 주장하지 않는다. 이는 모듈 전체 N-02 통계/10센서/운영 adapter 검증을 대신하지 않는다. 실행 ID `manual-run`, raw는 `Artifacts/NoiseVisuals/manual-run/`, 상세는 [N-HPD-PROTOTYPE 기록](stage-records/N-HPD-PROTOTYPE.md)이다.

**[검증 범위 추가 — 2026-10-30 Distance 3경로]** `hpd-threecase-20261030-04`에서 같은 4센서·561 ray fixture를 개별 RGL Distance API(센서별 sigma), 통합 공통 RGL API(.1 m), 통합 센서별 CPU 전처리로 각각 raytrace/publish했다. Editor automation 1/1, 12 direct ROS 2 topics × 5 messages, 각 363 points 및 map/fields/finite 값/local ray index 검사에 통과했다. 세 live RViz 창은 CUA 화면에서 확인했으나 export 가능한 RViz screenshot은 남기지 않았다. 저장 GIF/PNG는 offscreen PIE 출력만 합친 보조 그림이다. RGL native Angular-hitpoint API가 없으므로 이 결과는 Angular-hitpoint API 비교가 아니다. 원시 자료·manifest·수신 receipt는 [실행 폴더](../../../Artifacts/NoiseVisuals/hpd-threecase-20261030-04/)와 [stage record](stage-records/N-HPD-PROTOTYPE.md)에 있다. N-02 전체 통계·운영 연결·성능은 미완료다.

### 4.4 API 우선 판정과 0거리 입력 guard [계획: 설계 결정 확정, 구현 전]

2026-10-24 사용자 결정에 따라 native range/IS_HIT/compact를 재사용한다. CPU hit 후처리 진입 시 non-hit와 원점에 일치하며 입력 거리도 0인 유효 hit를 구분한다. 잔여 유효 0거리 입력은 angular-hitpoint/distance 정규화·계산 전에 입력 전체를 그대로 반환하고 생략 사유·건수를 기록한다. 방향 fallback이나 native Noise 재적용은 하지 않는다. 진입 시 0거리였는지 고정하며 정상 입력의 Noise 결과가 0 또는 음수라는 이유로 다시 생략/제거하지 않는다. 거리 필드와 geometry 불일치·NaN/inf는 별도 invalid 정책 대상이다. 임의 epsilon은 추가하지 않는다. hit count 0인 capture는 빈 결과의 정상 완료로 기록한다. 기존 intensity 보존·공통 CPU Intensity handoff·API 근거와 검증은 [구현 계획 §3.3](04_noise_integrated-implementation-plan.md#33-유효성-판정의-rgl-api-유지와-0거리-입력-계산-생략-계획-설계-결정-확정-구현-전)을 따른다.

## 5. 기준선과 적용 조건

- **zero baseline**: 세 submodel disabled 또는 모든 파라미터 0. ray/hit/metadata identity.
- **native baseline**: 현재 RGL angular-ray/distance node를 독립 graph에 적용. native angular-hitpoint는 별도 실험 조건으로 추가하며 CPU와 중복하지 않는다.
- **CPU baseline**: noise-free 공통 raytrace 전후에 센서별 CPU submodel을 적용. 각 submodel on/off를 독립 조건으로 기록한다.

동일 scene, sensor pose, ray pattern, range, capture sequence, return mode, RGL/UE/GPU 버전에서 A/B를 실행한다. point count, frame/timestamp, ray index, XYZ, distance를 함께 비교하고 실행 ID와 원시 데이터를 보존한다. 이 문서 작성 시점에는 구현·테스트·측정이 없다.

**[계획: 2026-10-24 성능 기준 확정, 미측정]** 동일 실행 구조의 Noise API/CPU 대응 비교에서 capture latency median·p95 각각의 signed 변화율을 +10% 이하로 판정한다. 음수 개선값을 보존하고 abs를 사용하지 않는다. 정확도·동일 작업량·완료/drop와 반복/World 조건, 유효 요청부터 GPU·후처리/출력 완료까지의 경계는 [실험 프로토콜 §7.1](../../EXPERIMENT_PROTOCOL.md#71-api-대비-cpu-처리시간-변화율-10-계획-판정-기준-확정-미측정)을 따른다. 물리 분포·좌표 허용치와 실제 통과 근거는 별도이며 현재 미실행이다.

**[계획: 2026-10-24 Noise 표준편차 5% 확정, 미측정]** 센서·하위 모델·각도 축·거리 조건별 노이즈 잔차의 표준편차 상대오차를 설정 sigma 대비 5% 이하로 판정한다. Distance는 sigma_i=base+rise*d_before_i로 정규화한 잔차의 표본 표준편차를 0.95–1.05로 검사한다. sigma=0에는 비율을 쓰지 않고 mean도 0이면 identity, mean이 있으면 결정론적 편향을 검사한다. 단위·N-1 분모·stage별 수집·signed 표본 보존과 API/CPU 대응 범위는 [실험 프로토콜 §7.2](../../EXPERIMENT_PROTOCOL.md#72-noise-표준편차-상대오차-5-계획-판정-기준-확정-미측정)를 따른다. 평균 편향 허용치는 §7.3의 설정 sigma 5%로 확정했다. 표본 수는 §7.4의 평가 단위/반복별 최소 10,000개로 확정했다. 경로 대응 좌표 허용치는 §7.7의 1 mm, Distance return 간 상관은 §7.6의 abs(r)<=0.05로 확정했다. 다른 수치/상관 허용치는 별도로 고정하며 본 기준만으로 전체 정확도를 통과 처리하지 않는다.

**[계획: 2026-10-24 평균 편향 허용치 확정, 미측정]** sigma>0에서 abs(mean_observed-mean_configured)<=0.05*sigma_configured를 사용한다. 가변 sigma는 z_i=(epsilon_i-mean_i)/sigma_i를 계산하고 abs(mean(z_i))<=0.05로 검사한다. 정규화에는 관측 sigma나 mean을 분모로 사용하지 않는다. sigma=0은 결정론적 편향/성분 identity를 구분하고 전체 identity는 모든 활성 mean/sigma가 0인 경우다. 수집 조건·signed 표본 보존·남은 기준은 [실험 프로토콜 §7.3](../../EXPERIMENT_PROTOCOL.md#73-noise-평균-편향-오차는-설정-표준편차의-5-계획-판정-기준-확정-미측정)을 따른다.

**[계획: 2026-10-24 유효 표본 수 확정, 미측정]** sigma>0 분포 시험은 각 반복의 센서·하위 모델·평가 축·사전 정의 거리 구간별 최소 10,000개 유효 표본을 수집하고 조건당 최소 3회 반복한다. 동일 키 재생이나 같은 오차를 공유한 sample/return으로 독립 표본 수를 늘리지 않는다. signed 0/음수 출력은 포함하고 non-hit/입력 0거리 bypass는 사유를 기록한다. 부족한 평가 단위는 보류하며 통계 추가 수집과 성능 측정 창을 구분한다. [실험 프로토콜 §7.4](../../EXPERIMENT_PROTOCOL.md#74-noise-분포-시험의-유효-표본-최소-10000개-계획-판정-기준-확정-미측정)의 집계·원시 기록·남은 반복 seed 조건을 따르며 실제 수집/검증 결과는 없다.

**[계획: 2026-10-24 반복 seed 운용 확정, 미실행]** CPU 분포 시험은 반복별 서로 다른 고정 ExperimentSeed를 사용하고 동일 seed·입력·키의 재현성 검사는 별도로 수행한다. ExperimentSeed를 Noise 난수 hash에 포함해 capture snapshot/Worker 값과 raw 기록으로 전달한다. 같은 비교의 대응 CPU 조건은 반복 index별 seed를 맞추되 같은 World의 sequence를 되감거나 GUID를 재생성하지 않는다. 실제 native seed 제어를 가정하지 않고 API/CPU는 분포로 비교한다. seed 목록·키/재생 구분·검증은 [실험 프로토콜 §7.5](../../EXPERIMENT_PROTOCOL.md#75-반복별-고정-cpu-seed와-별도-재현성-검사-계획-설계-결정-확정-미실행)를 따르며 필드/직렬화 연결과 실제 시험은 남아 있다.

**[계획: 2026-10-24 Distance return 간 상관 허용치 확정, 미측정]** 같은 원래 광선의 다른 정책 슬롯에서 생성한 정규화 거리 오차의 Pearson 상관계수는 abs(r)<=0.05로 판정한다. 실행/반복·센서·정책 슬롯 쌍·거리 조건별 고유 유효 짝 최소 10,000개를 사용하고 원래 광선으로 대응시킨다. 선택된 Divergence sample이 다른 return도 짝이 될 수 있으며 배열 이웃/같은 sample 조건으로 추측하지 않는다. sigma=0·관측 분산 0·single-return·짝 부족은 별도 판정하고 signed 0/음수 결과는 보존한다. [실험 프로토콜 §7.6](../../EXPERIMENT_PROTOCOL.md#76-distance-return-간-pearson-상관계수-절댓값-005-이하-계획-판정-기준-확정-미측정)의 짝짓기·제외 기록·구조/통계 검증을 따른다. XYZ/측정축 공분산의 허용치나 모든 형태의 독립성 증명으로 확대하지 않는다. 현재 미실행이다.

**[계획: 2026-10-24 경로 대응 오차 1 mm 확정, 미측정]** zero-noise 또는 완전히 같은 CPU 입력/seed/키를 맞춘 독립/통합 비교에서 각 대응 점의 XYZ 유클리드 차이와 signed distance 차이는 각각 0.001 m 이하여야 한다. 같은 sensor-local frame/단위로 맞추고 StableSensorId·capture·원래 ray/sample·정책 슬롯/ReturnKey와 point count는 정확히 대응시킨다. 배열/최근접 XYZ로 짝을 추측하지 않으며 World 관리 ID·native global ray offset은 원래 귀속으로 복원한다. pure disabled/zero identity는 기존대로 유지하고 다른 native/CPU 난수 실현은 분포로 비교한다. [실험 프로토콜 §7.7](../../EXPERIMENT_PROTOCOL.md#77-독립통합-경로의-xyz거리-차이-1-mm-이하-계획-판정-기준-확정-미측정)의 범위·raw 초과 점 기록·미검증 처리를 따르며 실제 측정은 없다.

**[계획: 2026-10-25 추가 busy-drop 없음 확정, 미측정]** 같은 실행 구조·요청 계획·작업 조건의 Noise API/CPU 비교에서 CPU의 센서별 busy-drop/유효 요청 비율이 API보다 증가하지 않아야 한다. API 0%이면 CPU 0%, API 5%이면 CPU 5% 이하를 목표로 한다. latency median·p95 변화율 각각 +10% 이하와 함께 판정하며 빈 hit 정상 완료·처리 실패·미완료·ROS 2 외부 수신 누락은 구분한다. [실험 프로토콜 §7.8](../../EXPERIMENT_PROTOCOL.md#78-cpu-경로의-센서별-추가-busy-drop-없음-계획-판정-기준-확정-미측정)의 요청 구간·drain 집계·센서/반복/World별 raw count와 측정 조건을 따르며 현재 실제 실행은 없다.

## 6. 테스트 불변식

1. zero 입력은 모든 수치와 metadata를 보존한다.
2. 고정 seed 반복은 bitwise 또는 허용된 부동소수점 오차 내 동일하다.
3. seed tuple의 sensor/capture/ray/model 변경은 다른 stream을 사용한다.
4. 내부 m 값은 `dot(position-origin,u_before_distance)==distance`, `norm(position-origin)==abs(distance)`를 만족한다. 외부 cm snapshot에는 `*0.01`을 적용한다. 유한한 음수 거리도 저장하며 비음수 조건을 요구하지 않는다. 음수/0/양수 출력 모두 point count·IS_HIT·metadata를 보존하고 clamp/drop/abs가 없어야 한다. zero/disabled는 불필요한 변환 왕복을 생략하며, cm↔m·Y 부호·nonzero 원점과 native adapter의 이중 스케일 방지를 검사한다.
5. invalid hit는 새 점을 만들지 않고 ray index/센서 metadata를 보존한다.
6. angular-ray 결과는 raytrace 재교차 후 표면 hit를 만들며 angular-hitpoint 결과는 표면 밖일 수 있다.
7. compact 및 dual return 뒤에도 동일 local ray의 return을 ReturnOccurrence로 구분하여 Distance의 별도 stream을 사용한다. compact 배열 재정렬에도 ReturnKey별 결과를 보존한다. sigma>0의 유효 입력에서 음수 출력도 포함한 표준화 잔차의 return 간 상관이 사전 허용치 내 0과 부합하는지 검사하며 표본 수는 protocol §7.4를 따르고 Distance return 간 Pearson 허용치는 protocol §7.6의 abs(r)<=0.05를 따른다. 다른 상관 허용치는 별도 범위다. 개별 표본 값이 우연히 같은 것을 독립성 실패로 단정하지 않는다.
8. 독립/통합 CPU 경로는 같은 snapshot에서 같은 seed면 같은 결과를 낸다.
9. native와 CPU 분포 비교는 평균·표준편차·분위수로 하며 bitwise equality를 요구하지 않는다.

## 7. 정확한 후속 구현 surface

후속 agent가 touch할 후보는 다음으로 한정한다(현재 문서 작업에서는 수정하지 않음).

- `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLNoisePreprocessor.h`: 선언된 CPU reference API와 seed/입력 계약.
- 새 구현이 필요할 경우 대응 `Private/RGLNoisePreprocessor.cpp` 및 `RGLUnreal.Build.cs`의 기존 모듈 관례 범위.
- `Public/RGLPhysicalFeatureTypes.h`: 이미 정의된 snapshot/settings와의 호환 여부(필요할 때만).
- `Private/RGLidarSensorComponent.cpp`, `Private/RGLUnifiedLidarSubsystem.cpp`: graph stage adapter와 native/CPU 선택 wiring.
- `Public/RGLidarSensorComponent.h`, `Public/RGLUnifiedLidarSubsystem.h`, `Public/RGLUnifiedLidarSettings.h`, `Config/DefaultRGLUnified.ini`: 설정·snapshot 전달 표면.
- 관련 `Private/Tests/RGL*.cpp`: zero, seed, invariant, 독립/unified A/B 테스트.

native DLL/header, Content/assets, AGENTS.md, shared config의 무관한 부분은 수정하지 않는다. 좌표 변환은 `RGLCoordinateConverter`를 재구현하지 않고 기존 표면을 사용한다. worker에서 UObject를 직접 접근하지 않는다.

## 8. 미결정·한계 및 출처

**[추가·수정 — 2026-10-25 구현 단계 결정 원칙]** 남은 native 기준선 연결·난수 생성/키 직렬화·snapshot/재매핑·공유 Scene 수명은 실제 구현에서 필요한 단계에 소스와 테스트 근거로 구체화한다. 지금 사용자 선택을 추가로 요구하는 항목으로 두지 않는다. 이미 확정한 물리 연산·단위·식별자·zero/native/CPU 분리·검증 순서·판정 기준은 유지한다. 연구 범위·물리 동작·비교 조건/판정 기준을 바꿔야 할 때는 변경 근거와 영향을 제시하고 다시 협의한다. 구현 결정을 나중에 한다는 것은 필수 검증이나 완료 게이트를 면제한다는 뜻이 아니다.

항목별 적용은 [구현 계획 §6](04_noise_integrated-implementation-plan.md#main-구현-단계에서-구체화할-기술-항목)을 따른다.

- d=0 입력은 §4.4의 API 우선·잔여 예외 bypass로 결정했으며 연결·회귀는 미구현이다. Gaussian stream 구현(Box–Muller와 엔진 stream의 선택)은 실제 구현 단계에서 결정하고 검증한다. angular mean은 §4.1–4.2의 RGL 재현 계약대로 H/V 두 축에 공통 적용한다.
- native seed 제어 가능 여부는 실제 API/현재 DLL 조사로 확인할 항목이며, 동일 제어를 가정하지 않는다. native/CPU 통계 판정은 이미 확정한 실험 프로토콜 §7.2–7.6을 따른다. 잔차 수집 adapter와 나머지 단위 시험의 수치 허용치는 해당 구현/시험 전에 구체화한다. 보정 거리의 음수 보존은 결정했으며 clamp 허용 여부를 미결정으로 남기지 않는다. 실제 센서의 음수 출력 해석·calibration은 별도 검증 범위다.
- 공통 기준 문서 `Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`는 현재 worktree에 존재한다. 이 문서에는 구현·측정 완료를 추가하지 않고 기준 문서의 `[계획]`·`[보류]` 경계를 따른다.
- 프로젝트: `AGENTS.md`, `Docs/PROJECT_ROADMAP.md`, `Docs/RGL_Multi_Lidar_Initial_Testbed.md`, `Docs/RGL_LIDAR_SENSOR_COMPONENT.md` (접근일 2026-10-17).
- 코드/설정: `Config/DefaultRGLUnified.ini`, `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h`, `RGLNoisePreprocessor.h`, `RGLCoordinateConverter.h`, 관련 sensor/unified `.cpp` (접근일 2026-10-17).
- API: `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h`, angular-ray/hitpoint/distance 선언 (접근일 2026-10-17).
- 공식 자료: https://github.com/RobotecAI/RobotecGPULidar/blob/main/docs/GaussianNoise.md (접근일 2026-10-17), “Ray-based angular noise”, “Hitpoint-based angular noise”, “Distance noise”. 공식 문서는 raytrace 전/후 적용 위치, hitpoint의 XYZ·distance 영향, 거리 표준편차가 base + 거리×rise임을 설명한다.

## 9. [계획] 추가 조사: 근거 기반 정제

### 9.1 출처 기록과 설계 연결

| 출처(실제 열람) | 확인한 source fact | 이 문서에 반영한 제안(프로젝트 사실·출처 검증과 구분) |
|---|---|---|
| Derek D. Lichti, “Error modelling, calibration and analysis of an AM–CW terrestrial laser scanner system”, *ISPRS Journal of Photogrammetry and Remote Sensing* 61(5), 307–324 (2007), DOI https://doi.org/10.1016/j.isprsjprs.2006.10.004 (접근일 2026-10-17) | TLS의 거리·각도 측정 오차를 모델링하고 calibration/분석하는 peer-reviewed 연구다. | 센서 오차 상태를 `(az, el, d)`로 유지하고, 보정 파라미터와 무작위 noise를 별도 필드로 둔다. 특정 장비 수치나 상관계수는 이 프로젝트에 이식하지 않는다. |
| C. Mezian, Bruno Vallet, Bahman Soheilian, Nicolas Paparoditis, “UNCERTAINTY PROPAGATION FOR TERRESTRIAL MOBILE LASER SCANNER”, *The International Archives of the Photogrammetry, Remote Sensing and Spatial Information Sciences* XLI-B3, 331–335 (2016), DOI https://doi.org/10.5194/isprs-archives-xli-b3-331-2016 (접근일 2026-10-17) | 초록은 두 각도·거리의 Gaussian 분산과 calibration 잔차에서 covariance를 추정하고 3D point covariance로 전파한다고 설명한다. | XYZ 오차를 독립 축 Gaussian으로 단정하지 않고 Jacobian 전파를 기준식으로 둔다. 입력 covariance의 비대각 원소는 `[보류]`; 미제공 시 0이라는 명시적 가정을 사용한다. |
| RobotecAI, “Gaussian noise”, Robotec GPU Lidar 공식 문서, https://github.com/RobotecAI/RobotecGPULidar/blob/main/docs/GaussianNoise.md (접근일 2026-10-17) | ray angular는 raycast 전, hitpoint angular는 raycast 후 원점 회전이며 표면 보존 여부가 다르다. distance sigma는 base와 거리×rise의 합이다. | angular-ray와 angular-hitpoint의 stage·표면 의미를 분리하고, distance 후처리는 동일 방향으로 `d'`와 `P'`를 함께 갱신한다. |

### 9.2 개선된 계약·수식(제안)

측정 상태를 `q=(az, el, d)`로 둔다. 각도 noise와 거리 noise의 기본 covariance는

```text
Σ_q = [[σaz², ρaz,el σaz σel, ρaz,d σaz σd],
       [ρaz,el σaz σel, σel², ρel,d σel σd],
       [ρaz,d σaz σd, ρel,d σel σd, σd²]]
σd(d) = base + rise * d  // 유효한 비음수 파라미터의 정상 구간
```

로 표현할 수 있다. **[수정 — 2026-10-25]** 이 q는 측정 좌표의 보조 분석 상태이며 채택한 Gaussian 회전 입력 `(e_h,e_v,d)`와 동일하지 않다. 설정 회전각 sigma를 `σaz/σel`로 바로 대입하지 않는다. 필요한 경우 `P(e_h,e_v,d)`의 Jacobian으로 전파하거나 실제 측정 좌표 잔차를 별도로 구한다. 아래 구면식은 회전 입력에 직접 각도를 가산하는 구현 지시가 아니다. `ρ*`는 현재 프로젝트에서 관측되지 않았으므로 기본값 0을 **제안**하고 `[보류]`로 남긴다. `p(q)=O+d(cos(el)cos(az), cos(el)sin(az), sin(el))`에 대해 검증용 covariance는 `Σp≈JΣqJᵀ`로 계산한다. 이 식은 구현이 covariance를 반드시 생성한다는 뜻이 아니라, 독립 축 가정이 XYZ에서 어떤 상관을 유도하는지 측정·검토하는 기준이다.

return별 distance pseudocode는 §4.3을 따른다. 아래는 동일한 정상 구간을 요약한 식이다.

```text
d = norm(P-O); u = normalize(P-O)  // angular-hitpoint 이후 점, d>0
sigma = base + rise*d
d2 = d + mean + sigma*Gaussian(distanceKey)  // return별 독립; 음수도 보존
P2 = O + d2*u
Distance2 = d2              // norm으로 다시 계산해 부호를 지우지 않음
```

`d=0` 입력은 §4.4의 API 우선·잔여 예외 bypass를 따른다. 비유한 입력 처리는 `[보류]`다. Distance에는 clamp를 적용하지 않으며 음수 발생 건수·비율·최솟값을 기록하고 통계에서도 부호를 유지한다. angular-ray는 §4.1의 RGL 축 회전으로 ray pose를 교란한 뒤 raytrace가 새 교차점을 계산하고, angular-hitpoint는 기존 `d`를 유지한 회전 `u'`로 `P'=O+d u'`를 만든다. 후자는 표면 밖 결과를 허용하며 raytrace를 재실행하지 않는다. 두 단계 모두 native graph와 CPU 경로에 중복 적용하지 않는다.

### 9.3 calibration·측정·수용 기준(계획)

- **Calibration**: 고정 거리/각도와 복수 pose에서 반복 snapshot을 수집하고, 평균·잔차 covariance를 추정한다. calibration 잔차와 random noise를 같은 항으로 합치지 않는다. 실제 파라미터가 없어 현재는 미실행이다.
- **Parameter fit**: 거리 bin별 `d_measured-d_reference`의 평균과 분산을 기록하고 `σd(d)`의 base/rise를 회귀한다. 회귀 적합도와 표본 수를 함께 보존하며 문헌 수치를 기본값으로 사용하지 않는다.
- **Acceptance**: zero identity, finite signed distance, `P_out=O+Distance*u_before_distance`, `norm(P_out-O)=abs(Distance)`, hit/point count·metadata 및 compact/dual-return ray-index 보존을 필수 불변식으로 한다. 음수 출력도 제거하지 않고 bias·표준편차·분위수·상관과 XYZ covariance/error-ellipse를 보고하며 음수 건수·비율·최솟값을 별도로 남긴다. 허용 임계값과 native/CPU 통계 차이는 시험 전에 확정한다(`[보류]`).

### 9.4 refinement → source citation map

| 정제 항목 | 근거 |
|---|---|
| angular-ray와 angular-hitpoint의 stage·표면 차이 | RobotecAI 공식 RGL Gaussian noise 문서 |
| 거리 의존 `base + rise*d` 및 radial XYZ/distance 동기화 | RGL 공식 문서; radial 일관성은 프로젝트 계약 |
| `(az,el,d)`에서 XYZ covariance 전파와 상관 가능성 | Mezian et al. (2016) |
| calibration 파라미터와 측정 오차 분리 | Lichti (2007); Mezian et al. (2016) |
| 거리 bin·bias·분산·error-ellipse 수용 지표 | Mezian et al. (2016)의 covariance/error-ellipse 서술을 참고한 프로젝트 측정 제안 |

위 자료는 설계 방향을 보강할 뿐 현재 구현을 검증하지 않는다. 공통 기준 문서는 현재 worktree에 동기화되어 있지만, 이 문서에는 구현·테스트·측정 완료를 의미하는 `[검증]` 주장을 추가하지 않았다.

## 2026-10-30 순수 Hitpoint/Distance 계산 보충 [구현·검증 범위 한정]

N-HPD-CALC는 기존 helper의 입력 거리 0을 false 대신 exact bypass로 수정했다. 비활성/all-zero, miss, 입력 0의 생략 순서를 보존한다. 출력 signed 0/음수는 유지한다. sensor-local 외부 위치·원점 cm → 내부 m → 외부 cm이며 현재 positive 입력의 계산 range는 위치 offset 길이다. native XYZ와 distance가 불일치하는 운영 입력의 정책은 공통 adapter에서 별도 확인한다.

hit key v1은 version(uint32), ExperimentSeed(uint64), GUID A/B/C/D(uint32 각각), CaptureSequence(uint64), local ray/sample/return(uint32 각각), model/axis(uint32 각각)를 little-endian FNV-1a64로 hash하고 SplitMix64/52bit open-uniform Box-Muller를 사용한다. H/V·모델·슬롯을 구분하며 전체 GUID와 sequence/seed 상위 비트를 포함한다. 독립 기준 vector, 단축/190도 mean-only 회전, value-only worker 재생, invalid 불변 및 0/음수/양수 signed 기하를 검증했다. 전체 GUID 저장/등록·실제 return slot/compact 연결은 미검증이다.

실행 `hpd-calculation-20261030-01`: 4개 합성 센서 × .02/50 m × 3개 고정 seed × 고유 ray 10,000개. H/V와 Distance 두 슬롯의 96개 평가 단위가 각각 N=10,000으로 평균·std·pair 기준을 통과했다. 실제 return 생성/선택, native API A/B, 운영 adapter, 10센서 실제 씬, 시각·성능·Sim-to-Real 판정은 포함하지 않는다. [단계 기록](stage-records/N-HPD-CALC.md)과 [raw/manifest](../../../Artifacts/NoisePrototype/hpd-calculation-20261030-01/)를 따른다. N-01 전체 승인 및 N-02의 runtime GUID/등록순서 항목은 남아 있다.

## 2026-10-30 통합 async hit 후처리 연결 [구현, 범위 한정]

N-HPD-RUNTIME은 공통 계약의 GT sensor snapshot과 compact RAY_IDX sidecar로 Angular-hitpoint→Distance를 실제 통합 worker에 연결한다. 별도 센서별 hitpoint mean/H/V sigma를 사용하며 Distance CPU 선택은 native Distance를 zero로 만들어 중복 적용을 막는다. 기본 두 route는 false다. CPU 계산 동안 native lock을 풀고 publish 전에 capture 시각을 복원하며 pending graph 변경은 drain한다. FIRST sample/slot=0만 지원하며 다른 return 정책은 거부한다. 01/02의 순수 key·단위·signed 거리·zero 의미는 유지한다.

구현·검증·측정 기록은 [N-HPD-RUNTIME](stage-records/N-HPD-RUNTIME.md), 공통 데이터 계약은 [구현 계획](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)의 2026-10-30 절, 4조건 고정 비교는 [실험 규약](../../EXPERIMENT_PROTOCOL.md)의 2026-10-30 절을 따른다. 실제 4/10센서 기능 시험과 CPU 후처리 증분 측정은 full Noise·독립 경로·native A/B·RViz 시각 완료를 뜻하지 않는다.

## 2026-10-30 API 재현성 및 AR 결합 보충 [검증 범위 한정]

정상 양수·XYZ/distance 일관 입력의 pinned API 동작은 direct geometry/분포와 실제 sensor-transform graph로 비교했다. sigma0의 실제 Scene native/CPU max XYZ .505661mm, distance .495911mm로1mm 기준 통과했다. 무작위분포216개 단위의 기존 mean/std/N/반복 기준을 통과했으며 RNG 표본별 bitwise 동일성은 보장하지 않는다.

native Distance는 입력 distance field, CPU는 기하 거리를 사용한다. 정상 field에서는 float 차이지만, zero/음수/불일치 입력과 zero identity 정책은 완전한 API 복제가 아니다. zero 입력 native XYZ 비유한/CPU exact bypass 등 경계 차이를 실제 DLL로 기록했다. 기존 CPU 계약을 바꾸지 않았다.

AR sigma .1/3/10deg와 post4조건의 실제4/10센서 통합 출력은 같은 key·canonical rays의 독립 trace+CPU reference 약287만점에서 XYZ/distance와 ray pose 차이0이었다. AR의 표면/hit 변화와 zero 대비 측정점 변위를 수치 재현 오류와 구분한다. 상세 수치·한계는 [N-API-RAY-ACCURACY](stage-records/N-API-RAY-ACCURACY.md)다. 이는 운영 independent CPU 후처리 완료/dual return/실센서 검증을 뜻하지 않는다.

8조건 성능의 초기 GPU95–98% 실패와 branch/stash·Git CPU 포화·Chrome 부하 시도는 보존했다. 이후 새 완전 실행 keep-09/recreate-02를 각각8조건×3회 측정했다. 이전4조건이나 Angular-ray 단독 수치를 합산하지 않는다.

## 2026-10-30 모든 Noise CPU 활성 결합 성능 [측정: FIRST/10센서 범위]

실제 unified async에서 AR OFF/ON×post OFF/HP/D/both8조건을 두 World 방식으로 각각10초예열+30초×3회 측정했다. 정상144000요청이 모두 완료됐고 실패/drop0, 직접 원본 ROS48phase와 source/key/World 감사를 통과했다. 세 Noise 모두 CPU인 ray1_both의 지연 median 반복평균은 World 유지45.867ms/재생성48.717ms, worker 후처리는3.420/3.574ms다. OFF 대비 paired median 변화는 평균+8.013%/+17.053%, 반복 범위+5.140~10.047%/+3.517~26.017%다. GT ray 비용과 worker 후처리·발행·지연을 분리했으며 native API 대비 +10% gate나 실센서 정확도 완료로 해석하지 않는다. [전체 조건·원시 근거·한계](stage-records/N-AR-HPD-MATRIX.md). 기존 pending 단계는 그대로 유지한다.

## 2026-10-30 CPU 최적화 순차 구현 [계획]

공통키 byte 순서/난수 stream을 유지한다. A=기존, B=공통 prefix 캐싱, C=B+중복 기하 제거. native graph/profile/반환 정책/발행은 동일하다. 불변 snapshot을 전달하고 Worker의 UObject 접근은 추가하지 않는다. 세부 stage는 N-OPT-HASH와 N-OPT-GEOMETRY이며 실험 프로토콜의 CPU Noise 최적화 절을 따른다. scalar reference와 miss/zero/invalid/signed 거리 계약은 유지한다. 실제 측정 전 완료·개선율을 주장하지 않는다.

## 2026-10-30 공통 hash 캐싱·중복 기하 제거 [측정: FIRST/10센서]

N-OPT-HASH 뒤 N-OPT-GEOMETRY를 구현했다. capture별 불변36byte prefix를 저장해 v1 suffix/RNG 순서를 유지하며, HP direction의 중복 정규화와 Worker 초기 방향 계산을 제거했다. scalar 각360000케이스와 실제4674328점에서 난수/XYZ/signed distance bit 동일, C direction 오차 최대4.44e-16, 원본ROS192phase/기존회귀7개 및 Editor/Game 빌드를 통과했다. 같은 바이너리의 A/B/C를 새로 측정했다. 순수 계산4.9366→3.4573→3.1795ms로 합산35.60% 감소(95%구간32.32–38.72%). 실제 postprocess는 keep3.5402→2.9444→2.6039ms, recreate3.9810→2.9909→2.6428ms로 감소했다. 정상54000요청 completed54000/drop0, source58파일/World/key 감사 passed. 전체지연은 keep50.5167→54.1833→53.0500ms, recreate56.5833→53.0167→53.3000ms이며 감소율 구간이0을 포함해 개선을 입증하지 못했다. 수치는 반복별 median 평균이며 paired 감소율은 별도log-ratio로 계산했다. [hash](stage-records/N-OPT-HASH.md), [geometry](stage-records/N-OPT-GEOMETRY.md). native API/고밀도/전체 Noise/Sim-to-Real 완료는 아니다.

### FIRST 결합 측정·whole live 결과 (2026-10-31)

[측정] N10/C10/U1의 두World×3반복18조건과 원본각9phase·raw 감사를 완료했다. U1 p95는 native 대비42.17%/42.56% 감소하고 drop0이었으나 평균지연 개선은95%구간으로 입증되지 않았다. 동일10graph CPU/native의 World유지 +10% 상한·drop gate는 충족하지 못했다. 새4→10센서3케이스 whole RViz48frame/PNG/GIF/MP4와 갱신/디코딩QA는 통과했지만 그룹별분리PNG는 없다. N-NATIVE-FIRST stage는 `[구현]`으로 유지한다. 최종 조건·근거·한계 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NOISE_NATIVE_COMPATIBILITY_2026-10-31.md`).


## N-AR-PREFETCH-01 — 발행과 다음 Angular-ray 준비 중첩 [계획·구현 중]

사용자 요청(2026-11-08)에 따라 현재 capture 발행 시작 시 다음 sequence용 sensor-local noisy pose를 값 전용 Worker에서 준비한다. 이 추측은 관리자의 Request/Accept/Drop/Finish를 호출하거나 번호를 예약하지 않는다. 다음 실제 요청은 기존 DropNewest depth1 판정 뒤 GUID·World·관리ID·sequence·seed·Angular 설정·패턴·최적화 수준이 모두 일치하는 완료 캐시만 소비하고 현재 Body transform으로 월드 pose를 만든다. 준비 미완료·키 불일치는 대기 없이 원래 Build로 fallback한다. 요청 횟수와 sequence 공백은 유지한다. 모드·센서 수명 변경 및 World 종료는 capture drain 후 native lock 밖에서 준비 task를 정리한다. 캐시는 기본 OFF, SetAngularNoisePrefetch 또는 RGLAngularNoisePrefetch=0/1로 선택한다. 기존 계산·난수 키·native 경로는 유지한다.

기능 검증은 scalar bit exact(최적화3종·zero/off·변경pose), 키/설정/패턴/World 불일치, busy-drop 번호 소모 및 관리자 요청 수, 실제 async PIE와 teardown을 먼저 수행한다. 이후 동일 바이너리에서 기존 FrustumMask110·Noise ON·FIRST·보조예산57을 고정하고 cache OFF/ON의4센서 원본ROS 게이트 후10센서 World 재생성 각3회(예열10초·측정30초), ON종료 후OFF 순으로 비교한다. relaxed-v2 유휴(10초 평균CPU≤30%,GPU≤10%)를 통과해야 성능 측정을 시작하며 중간GPU부하 차이는 성능 판정에서 구분한다. 준비/lookup/hit/miss와 실제 발행·준비 task 중첩, request→ready·p95·최대·100ms 이상·busy-drop·미발급을 기록한다. 원시는 고유 run ID에 보존한다.


## 2026-11-08 Angular-ray 선계산 캐시 [구현·검증·측정]

`-RGLAngularNoisePrefetch=2`는 메인 스레드가 현재 capture를 제출한 뒤 다음 sequence의 값 전용 입력을 Angular-ray 전용 스레드에 넘긴다. 이 스레드는 센서 로컬 광선에 CPU 노이즈를 적용한다. 다음 실제 capture에 일치하는 완료 값이 있으면 현재 센서 자세를 결합하고, 첫 요청·키 불일치·미완료에서는 동기 계산으로 처리한다. `0`은 선계산 OFF, `1`은 발행 시점의 기존 공용 스레드 풀 경로다.

[N-AR-PREFETCH-01](stage-records/N-AR-PREFETCH-01.md)의 FRGLAngularRayPrefetchCache를 main 공통 통합 경로에 연결했다. DropNewest depth1·관리자 Request/sequence 발급·busy-drop 공백은 그대로이며, 발행 중 예상 다음 sequence의 local noisy pose를 값 전용 Worker로 준비한다. 현재 요청의 World/관리ID/GUID/seed/sequence/Angular 설정/원 패턴/최적화 수준이 모두 맞고 준비가 끝난 경우 한 번 소비해 현재 Body pose를 적용한다. 불일치·미완료는 future를 기다리지 않고 원래 Build로 돌아간다. Native Angular·replay 경로는 캐시를 사용하지 않는다. 기본OFF이며 -RGLAngularNoisePrefetch=1 또는 SetAngularNoisePrefetch(true)로 선택한다.

Editor/Game 및 관련 기능26/26·4센서 원본ROS 게이트·10센서 원본수신/회계가 통과했다. 동일 코드로 Noise ON 새World 각3회 A/B를 두 세트 수집했다. 두 번째 세트의 GT Angular 준비 평균은1.670→0.765ms, 전체GT준비6.104→5.225ms, 적중률80.29%였으며751개 정상완료batch 모두에서 평균1.593ms의 실제 발행 중첩을 관측했다. 첫 세트 적중률은98.99%다. busy-drop으로 예상 번호가 소모되면 적중률이 낮아지지만 다른 번호의 값을 재사용하지 않는다. 전체 지연도 ON에서 낮게 관측됐으나 두 세트 모두 OFF의 시스템GPU사용률이 높아 순수한 전체지연 개선 폭은 확정하지 않는다. 기본OFF·전체Noise/발산 완료 미승격을 유지한다. 조건·반복별 수치·한계 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/ANGULAR_NOISE_PREFETCH_2026-11-08.md`).


### 2026-11-08 Angular cache 교차 실행 재측정 [계획]

사용자 요청에 따라 같은 Noise ON·FrustumMask110·10센서×1224ray·FIRST·보조57·전각0.5° 조건에서 ON→OFF / OFF→ON / ON→OFF로 총6조건을 직렬 실행한다. 각 조건마다 Editor 재시작과 새World·10초예열·30초계측을 적용하고 반복별 seed104729/130363/155921을 쌍 안에서 동일하게 사용한다. 단일 반복 index를 하네스의 명시적 옵션으로 전달하되 센서계산코드·DropNewest·capture키는 바꾸지 않는다. 기존 cache ON/OFF4센서원본 게이트를 새 측정 바이너리로 다시 통과한 뒤 진행한다. 매 조건 시작10초 평균CPU≤30%·GPU≤10%를 요구하며 유휴 미달은 계측하지 않는다. 계측중 시스템GPU·clock·전력·Windows프로세스별GPU엔진을 원본기록하고 자원불균형을 숨기지 않는다. 전체 latency·p95·최대·≥100ms batch·busy-drop·미발급·완료율과GT준비/캐시적중/발행중첩을 반복별로 비교한다. 원시자료는 새실행ID별 보존하고 기존 세트와 합치지 않는다.


## 2026-11-08 Angular cache 교차 재측정 [측정]

[N-AR-PREFETCH-CROSS-01](stage-records/N-AR-PREFETCH-CROSS-01.md)에서ON→OFF/OFF→ON/ON→OFF의3쌍을새Editor·World·같은반복seed·10초예열/30초계측으로실행했다. 전체평균은OFF86.25/ON86.29ms, p95 95.21/97.70ms, 최대110.93/141.53ms, ≥100ms11/33batch, busy-drop25/40batch였다. 전체평균과busy-drop 개선을확인하지못했다. GT준비약0.98ms감소는Worker약1.10ms증가로상쇄됐고paired평균차이95%구간은[-0.770,+0.875]ms다. GPU이슈를무시하라는사용자진단허용을기록했지만실제6시작은모두유휴통과였고runtime NVIDIA평균5.21–6.90%, clock1605MHz였다. 기본OFF유지,전체모듈미승격이다. 전체표·순서·원시자료 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/ANGULAR_NOISE_PREFETCH_CROSS_2026-11-08.md`).


### 2026-11-08 Unreal Insights 스레드 계측 [계획]

사용자 요청으로 CPU/task/frame/bookmark/contextswitch trace와 RGL 준비·Worker·mesh chunk·선계산·query·발행 구간을 계측한다. Noise ON·FrustumMask110·10센서·같은seed104729의cacheOFF/ON을각1회새Editor/World·10초예열/30초진단으로직렬수집한다. 이미허용된GPU부하진단을유지하고원본ROS와회계도검사한다. .utrace와Unreal Insights의threads/timers/events CSV를보존한다. trace구간의관측스레드·최대중첩과OS실제동시실행·GPU커널스레드를구분하고,trace오버헤드가있는결과를기존성능A/B에합치지않는다. DLL내부가UE trace를발행하지않거나contextswitch권한이없으면그범위는미확인으로남긴다.


### Unreal Insights 수집 결과 [측정]

N-AR-INSIGHTS-01에서 실제 PIE의 cache OFF/ON을 각각 새 World·10초예열/30초진단으로 수집했다. Game Thread는1개, capture 동시작업은1개였고 메쉬 chunk scope의 중첩 스레드는 최대13/12개였다. 준비·capture·메쉬·선계산에 참여한 누적 합집합은14/13개다. 풀을 공유하므로 역할별 수를 더하지 않는다. ON의 Angular 선계산291회는 모두 발행 scope와 겹쳤다. ContextSwitch는 Windows 권한 부족으로 비활성화되어 실제 OS on-CPU 동시 실행과 native DLL 내부 스레드는 미확인이다. Editor/Game 빌드·회귀26개·원본 ROS·capture당192 chunk 계수 검사는 통과했다. 추적1회 진단을 정식 성능 A/B에 합치지 않고 기본cacheOFF를 유지한다. 결과와 raw ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/RGL_THREAD_INSIGHTS_2026-11-08.md`).

## 2026-12-07 모델별 단독 시각 검증 [검증 범위 한정]

목적은 최종 발표자료에서 빠진 검출점 각도·거리의 단독 효과와 센서 개별화를 보여주는 것이다. `release`의 실제 통합 CPU 경로에서 StreetCanyon·1224광선·FIRST·고정 자세·seed104729를 사용했다. 발사각/검출점각도는 H/V σ0.1/1/3°, 거리는 σ0.02/0.12/0.35m이며 나머지 두 노이즈와 발산을 끈다. 별도 강도 보정은 없고 공통 native 강도100·계수0.1은 유지한다. 각 모델과 zero 대조를4→10센서로 실행했고, 원본 ROS 2 수신·RViz2 직접 캡처와 전체/그룹 PNG·GIF·MP4를 확보했다.

10센서의 단일 seed45개 센서·축 평가에서 표준편차 최대 상대오차는 발사각0.254077%, 검출점각도0.391875%, 거리0.611256%였다. 각 모델의 비활성 센서93360점은 zero와 명중 집합·XYZ·거리가 같았다. 4→10의 공통0/3/6/9 센서는 같은 GUID·capture·ray 키의 결과가 같았다. 기존 Noise 기능 회귀6/6도 통과했다. 4/10 자료는 같은 키의 일부를 공유하므로 독립 반복으로 합산하지 않는다. 검출점·거리 잔차는 같은 함수의 동일 키 참조와 실제 출력1mm 대조이며 독립된 수학 구현 검증은 아니다.

근거는 [상세 조건·결과·시각 자료](../../Reports/NOISE_SINGLE_VISUAL_2026-12-07.md), 중앙 원시 `C:/Users/user/Desktop/GP/Artifacts/Reports/NoiseSingleVisual-20261207-01`이다. 실행 ID는 `n4-zero-a2`, `n4-ray-a1`, `n4-hitpoint-a1`, `n4-distance-a1`, `n10-zero-a1`, `n10-ray-a1`, `n10-hitpoint-a1`, `n10-distance-a1`이며 `four-sensor-gate.json`, `four-ten-parity.json`, `final-audit.json`, `noise-regression-a1`을 연결한다.

남은 한계: release에서 개별 native·공통 native 운영 비교 경로는 제공하지 않는다. 이번 결과는 통합 CPU 시각·기능 범위이며3경로 전체 완료, 3회 독립 통계, 새 성능·실센서 검증으로 승격하지 않는다. 기존 단계/progress 상태와 운영 알고리즘은 변경하지 않았다.
