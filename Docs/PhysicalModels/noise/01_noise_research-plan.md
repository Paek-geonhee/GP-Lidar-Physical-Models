# Noise 물리 모듈 자료조사·초기 계획 [계획]

[검증] CPU 발산과 native 결과 노이즈를 결합하는 경로는 독립 native 프로필을 기준으로 대조한다. 4센서는 결정적 편향과 Off를, 10센서는 비영 분산과 호출 단위 통합을 검사한다. 위치·거리·제출 검증 기록 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_POST_NOISE_BATCH_2026-11-22.md`)

**[공통 시각화 규약 — 2026-10-27, 신규 실행별 적용]** 무렌더링 실제 PIE에서 개별 RGL·통합 RGL·통합 전처리 3케이스×4센서의 유효성을 먼저 확인하고, 같은 profile을 10센서 실제 씬으로 확대해 시각 자료를 확보한다. live ROS 2 수신 확인 후 RViz2를 직접 구독하며 replay하지 않는다. [공통 규약 §10](../../PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [실험 프로토콜 §3.5](../../EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)의 실행/산출물·게이트를 따르며 기존 stage/test 상태는 이 문서 추가로 변경하지 않는다.

> 이 문서는 설계·구현의 입력인 초기 계획이다. 구현 완료, 통계 검증, 실센서 Sim-to-Real 검증 또는 성능 측정을 의미하지 않는다. 세부 개념·계약은 [`02_noise_core-concepts.md`](02_noise_core-concepts.md)를 함께 참조한다.

## 2026-10-31 최종 native 호환성 요구 [계획: 사용자 방향 반영, 미검증]

Noise CPU 전·후처리는 최종적으로 native RGL 발산·raytrace·return 선택 및 intensity/reflectivity 처리와 함께 동작해야 한다. 다른 물리 기능을 0으로 고정한 Noise 단독 시험은 선행 근거이며 최종 호환성 완료를 대신하지 않는다. 기본 경계는 `CPU Angular-ray → native 발산·교차·리턴 선택 → compact/readback → CPU Angular-hitpoint·Distance → 기존 native 출력 보존/발행`이다. 다른 특성의 API 설정은 유지하고, CPU가 담당하는 동일 Noise 효과만 native에서 중립화한다.

여기서 감쇠 호환성은 프로젝트에서 실제 사용하는 native intensity/reflectivity 경로와의 입력·출력 보존을 우선 뜻한다. 고정 헤더의 default intensity·reflectivity alpha를 프로젝트 별도 역제곱 거리 모델과 동일시하지 않는다. native 출력은 측정 오차가 생긴 거리로 다시 보정하거나 Strongest를 재선택하지 않는다. 향후 별도 CPU Intensity 평가에는 Noise 전 물리 거리·입사각을 전달할 계약이 필요하다.

현재 통합 후처리는 FIRST 전용이고 실제 return/sample provenance와 독립 후처리가 미완료다. native 발산이 비영인 조합·복수 return·native intensity 보존을 직접 검증하기 전 최종 호환으로 표시하지 않는다. 세부 불변식은 [02 문서](02_noise_core-concepts.md), 구현 완료 조건은 [04 문서](04_noise_integrated-implementation-plan.md), 비교·판정은 [공통 실험 규약](../../EXPERIMENT_PROTOCOL.md)의 native 호환성 절을 함께 따른다. 이번 요구 추가로 기존 stage/test 상태를 승격하지 않는다.

### FIRST 결합 부분 검증 (2026-10-31)

[검증] `native-compat-functional-20261031-05`: 비영 native 발산0.5°/intensity100/alpha0.1을 유지한 full Noise의 N10/C10/U1 기능·의도성·관련 회귀9개 및 원본ROS60phase를 통과했다. 405개 분포 cell×10000고유 key에서 기존 mean/std gate를 통과했고, U1 독립 참조 최대XYZ0.030711mm/distance0, Native/CPU mean-only 최대XYZ0.794156mm/distance0.799179mm였다. 난수 실현의 동일성을 뜻하지 않는다. native FIRST_LAST는 실행되지만 CPU는 거부한다. 성능·live gate는 별도이며 최종 전정책 호환성은 미완료다. [N-NATIVE-FIRST 기록](stage-records/N-NATIVE-FIRST.md)의 실행·현재 상태·제한을 따른다.

## 2026-10-25 Angular-ray 프로토타입 반영

[검증: 그룹 시각화] 사용자 요청으로 기존 점진 sigma 대신 A(S0–2)=.1°, B(S3–5)=3°, C(S6–8)=10°, Off(S9)=노이즈 비활성의 `grouped331` 시험 profile을 추가했다. 평균0/H·V 동일 sigma이며 최대각 clamp를 도입하지 않는다. 기존 pose 첫 실행을 보존한 뒤 후속 요청의 라인 배치로 별도 실행했다. 실제 native/I-C/U-C 비교와 그룹 camera pass·ROS display topic을 검증했다. 운영 기본값과 다른 두 모듈은 변경하지 않는다. [N-AR-05](stage-records/N-AR-05.md).

[검증: 후속 사용자 지정 배치] 같은 그룹3센서는 같은직선, 그룹 간은 별도 라인으로 실제 배치했다. `separated-lines`의 x=-82.5/-7.5/67.5/127.5m·yaw90°에서 동일 H/V±.1° focused pattern을 사용해 기본360° 분포에 묻힌 noise footprint를 관찰했다. 기존씬·ray수·range·물리모델은 유지하고 새로운pose/FOV/카메라 조건을 별도 manifest와 실행ID로 분리했다. `streetcanyon-grouped-lines-20261025-01`의120cells/2,643,840각·동일CPU660,960hit XYZ/distance0m·외부30stream/12groups와 GIF7/MP4 7을 검증했다. 노이즈 후 clamp·가상 XYZ 이동은 추가하지 않았다.

[구현·부분 검증: 원래 360° 전체 배치] streetcanyon-grouped-grid360-20261025-01에서72×17/1224ray·range0.01–100m를 보존했다. A 노랑 σ=.1°·B 빨강 σ=3°·C 파랑 σ=10°를 각각3센서 열로 배치하고 Off S9는 별도 검정 표식으로 뒀다. 같은 ray zero baseline 대비 통합CPU PCD median 변위=.0557/1.7646/5.2192m, p95=1.0004/19.2387/38.4755m이고 Off=0이다. 실제 PIE 전체 배치 GIF/MP4와 수치/외부 ROS 수신은 통과했다. 재생을 위해 복원한 RViz 실제 창은 회색 빈 viewport라 검증 가능한 RViz 캡처를 확보하지 못했다. 전체 stage는 완료로 표시하지 않는다. focused FOV 결과와 별도 실행이다. [N-AR-06](stage-records/N-AR-06.md).

[구현: 세 케이스 평가 계측] 사용자 정의 ①개별 비동기+센서별 native, ②기존 병합 graph 뒤 공통 native Noise API, ③통합 비동기+센서별 CPU Angular-ray를 주기 전체 완료 latency·실제 offscreen World FPS·profile/원점 정확도로 종합 비교한다. 물리 계산 경로는 바꾸지 않으며 ②의 손실도 결과로 보고한다. FPS를 latency 역수로 대체하지 않는다. [N-AR-04](stage-records/N-AR-04.md)와 실험 프로토콜의 dated 절을 따른다.

[검증: 운영 adapter 후속] 실제 `URGLidarSensorComponent`/`URGLUnifiedLidarSubsystem`에 `bUseAngularRayPreprocessor`(기본false)를 연결했다. World 관리자 FGuid·sequence, GT snapshot, 공유 native 잠금/drain과 같은 canonical world-ray builder를 사용한다. `runtime-accuracy-regression-20261025-07`의 전체9회귀·180cells/1,982,880각·동일키324,523hit XYZ/distance0m·외부10topic 검증을 통과했다. 최대 std 오차1.94864%, 평균.0262289σ다. [N-AR-02](stage-records/N-AR-02.md) 및 [운영 계약](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)의 dated 절을 따른다. 아래의 운영 미구현 표현은 이전 프로토타입 범위 기록이다. Angular-hitpoint·Distance CPU 전체 완료를 뜻하지 않는다.

[보류] CPU Angular-ray와 비영 native Distance 조합은 원점 adapter 부재로 명시적 거부한다. legacy U-native 원점2.6742667m/방향5.6483803° 진단 실패를 보존하며 유효 U-N으로 사용하지 않는다. 성능은 [N-AR-03](stage-records/N-AR-03.md)의 실제 측정 판정을 따른다. Native RNG seed 통제를 가정하지 않는다.

[검증] 후속 비영 pose·실제 StreetCanyon 10센서 시험은 [보충 기록](stage-records/N-AR-01-posed-scenes.md)에 둔다. 서로 다른 위치·pitch/yaw/roll·sigmaH/V0..5°에서 같은 canonical float world snapshot의 I-C/U-C를 검사했다. native/CPU 분포는 개별 기준선과 비교한다. 초기 local/GPU와 world/CPU 변환 경계의1mm 초과 실패를 보존하고 수치 경계를 일치시켰다. 실제 Scene 등록·원점·zero·재매핑·외부ROS·PIE/RViz 근거를 추가하며 운영 adapter/성능 완료로 확대하지 않는다.

[검증] 사용자 요청의 raytrace 이전 Angular-ray 범위만 `N-AR-01`로 분리해 전체 pose CPU 계산, zero/native/CPU 분리, 헤드리스 PIE의 개별/batch 실제 교차, 10센서 축별 분포·외부 ROS 2 수신을 검증했다. 구현 입력·키 직렬화·원시 기록·실행 명령·정량 결과는 [단계 기록](stage-records/N-AR-01.md)에 있다. 아래 조사 시점의 `.cpp`/시험 부재 설명은 당시 사실이며 현재 Angular-ray 계산에는 적용하지 않는다. Angular-hitpoint·Distance·운영 adapter와 전체 N-02~N-06의 미완료 상태는 유지한다.

목적은 sensor-local RGL Y→X 축 회전을 독립 계산으로 재현하는 것이며 새로운 물리 모델·프로덕션 관리자·Content/native binary 변경은 범위 밖이다. [02의 pose·key 계약](02_noise_core-concepts.md#2026-10-25-angular-ray-프로토타입-구체화)을 함께 적용한다. Native 확률 표본과 CPU 표본은 서로 bitwise 동일하다고 주장하지 않는다. latency/drop 성능 A/B는 미측정이다.

[검증] 후속 `unified-extreme-20261025-02`는 동위치4센서의 sigmaH/V=0°/0.01°/1°/5°를 개별 native·통합 공통native(실제 모두0.1°)·통합 CPU로 비교했다. 하나의2,244-ray graph에서 CPU 센서별 분포 보존과 동일 입력 I-C/U-C 대응을 확인하고 실제 PIE/RViz GIF8개를 보존했다. 통합 공통native는 이종 profile 제한 진단이다. 전체 pose에서 양축 적용각을 복원해 compact 전 miss 포함72cells를 평가했다. [설계·조건·정량 결과·재현·한계](stage-records/N-AR-01-unified-visual.md)를 참조하며 운영 adapter/성능 완료로 확대하지 않는다.

## 공통 경로 선택·비교 계약 [계획] — 2026-10-24

Noise 전처리기를 개발·검증할 때 Divergence/return·Intensity는 기존 RGL API로 적용한다. 제안 선택 플래그 `bUseNoisePreprocessor`는 특성 자체가 활성일 때 `false=RGL API`, `true=CPU 전처리기`를 뜻하며, 물리 특성의 활성/비활성과 분리한다. 전처리기는 문서의 전·후처리 전체를 포함하며 적용 stage를 바꾸지 않는다. 현재 설정·실행 구현이 있다는 뜻은 아니다.

API 기준선과 이 플래그만 전환한 조건의 정확도·성능 비교를 필수로 수행하고, 다른 특성의 API 설정은 고정한다. 동일 특성의 native/CPU 효과만 상호 배타적이며 서로 다른 특성의 병용은 허용한다. `FeaturePath`는 특성별로 기록하도록 확장할 계획이다. 복수 전처리기 조합과 동일 CPU 모델의 독립/통합 비교는 별도 조건으로 둔다.

플래그·snapshot·중립화·지원 불가 조합은 [공통 구현 계획 §5.1–5.2](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), 비교 행렬·측정·판정은 [실험 프로토콜 §2.3](../../EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다. 이 계약을 기존 계약/handoff·통합·A/B 단계에 반영하며, 미지원 조합은 사유와 함께 보류하고 다른 특성을 임의로 끄거나 CPU로 대체하지 않는다. 감쇠 확장은 기존 보류 범위를 유지한다.

**[추가·수정 — 공통 B 구조]** 센서별 CaptureSequence·측정 이력은 World 센서 관리자가 보관·발급하고, 개별 센서와 통합 연산 subsystem은 공통 요청 정보를 사용한다. 전체 센서 등록과 통합 참여 목록을 분리하며 busy 판정 전 번호 발급, snapshot/result의 관리 ID·실험 키·sequence 전달, 안전한 담당 전환·공유 Scene 수명 검증을 추가한다. 기존 연산·ray 재분배·publisher는 유지한다. 정확한 변경 표와 순서는 [공통 구현 계획 §1.6](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따르며 main 소유 구현 과제다. 이 설계 확정으로 현재 stage/test 상태를 승격하지 않는다.

**[추가·수정 — 2026-10-25 검증 순서 확정, 미실행]** API 기준선의 센서 원점·축·거리 의미를 먼저 확인·정리하고 기존 U-native 결과는 진단용으로 보존한다. Noise 전처리기는 개별(I-C)과 통합(U-C)에서 각각 검증하며, 같은 입력·ExperimentSeed·논리적 키의 I-C/U-C 대응 검증도 필수다. API/CPU 비교는 I-N/I-C와 검증된 U-N/U-C로 나누고, I-N/U-C는 종합 비교로만 사용한다. 원점 문제가 해결되지 않은 기준선은 blocked로 남기며 pure/가능한 CPU 검증까지 중단하지 않는다. 비교 행렬·게이트·기존 수치 기준은 [실험 프로토콜 §2.5](../../EXPERIMENT_PROTOCOL.md#25-기준선-원점-검증과-개별통합-교차-검증-계획-설계-결정-확정-미실행)를 따른다. 현재 물리 시험·측정 완료를 뜻하지 않는다.

**[추가·수정 — 2026-10-25 구현 단계 결정 원칙]** 남은 native 기준선 연결·난수 생성/키 직렬화·snapshot/재매핑·공유 Scene 수명은 실제 구현에서 필요한 단계에 소스와 테스트 근거로 구체화한다. 지금 사용자 선택을 추가로 요구하는 항목으로 두지 않는다. 이미 확정한 물리 연산·단위·식별자·zero/native/CPU 분리·검증 순서·판정 기준은 유지한다. 연구 범위·물리 동작·비교 조건/판정 기준을 바꿔야 할 때는 변경 근거와 영향을 제시하고 다시 협의한다. 구현 결정을 나중에 한다는 것은 필수 검증이나 완료 게이트를 면제한다는 뜻이 아니다.

구체적인 기술 항목과 기록 원칙은 [구현 계획 §6](04_noise_integrated-implementation-plan.md#main-구현-단계에서-구체화할-기술-항목)을 따른다.

## 1. 목적과 범위

Noise는 다음 세 하위 모델을 하나의 물리 모듈로 관리한다.

1. **angular-ray 전처리**: raytrace 전에 센서-local ray pose에 Gaussian 선택 축 회전을 적용한다(RGL Y→X, A 방식).
2. **angular-hitpoint 후처리**: raytrace와 hit compact 뒤, publish 전 hitpoint를 센서 원점 기준 회전한다.
3. **distance 후처리**: hit의 센서 원점까지 거리에 편향과 거리 의존 표준편차를 적용하고 XYZ와 거리를 함께 갱신한다.

목표는 센서별 파라미터를 API-independent CPU 전·후처리로 보존하면서 공통 RGL raytrace를 사용하는 후보를 정의하고, native RGL 경로와 재현 가능한 A/B 검증을 준비하는 것이다. 범위는 정적/단순 이동 장면, 센서별 ray 및 hit snapshot, 통합·독립 경로 비교다. CUDA kernel, RGL fork, divergence/intensity/return 선택의 새 물리 모델, ROS 2 프로토콜 변경, native DLL 교체, Content 자산 변경은 범위 밖이다.

## 2. 근거 목록과 사실/제안 구분

### 확인된 사실 [검증]

- `Config/DefaultRGLUnified.ini`의 현재 값은 noise 활성화, angular mean 0°, H/V 표준편차 0.10°, 거리 mean 0 m, base 0.03 m, rise 0.002 m/m이다.
- `Plugins/RGLUnreal/.../RGLidarSensorComponent.cpp`의 독립 graph는 `rgl_node_gaussian_noise_angular_ray` 두 개를 raytrace 앞에, `rgl_node_gaussian_noise_distance`를 compact 뒤에 연결한다. 현재 코드에 angular-hitpoint node 연결은 확인되지 않는다.
- `Private/RGLUnifiedLidarSubsystem.cpp`도 공통 angular-ray 두 노드와 distance node를 unified graph에 설정하며, unified 입력에는 센서별 noise를 분리하는 CPU 단계가 확인되지 않는다.
- `Public/RGLPhysicalFeatureTypes.h`에는 CPU snapshot인 `FRGLPhysicalRay`, `FRGLPhysicalHit`, `FRGLNoisePreprocessSettings`가 정의되어 있다. `RGLNoisePreprocessor.h`는 결정론적 CPU reference API를 선언하지만 대응 `.cpp` 구현 파일은 현재 트리에서 확인되지 않았다.
- 좌표 계약은 `FRGLCoordinateConverter` 및 `AGENTS.md`에 따라 UE cm/왼손에서 RGL m/오른손으로 변환하며 Y 부호가 바뀐다. UObject 조회와 pose snapshot은 Game Thread, worker에는 값/배열 복사만 전달한다.
- `RGL_FIELD_RAY_IDX_U32`는 compact 이후 센서·local ray 복원에 사용해야 하며 dual return에서는 같은 ray index가 여러 번 나올 수 있다.
- 현 native API 선언(`Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h`)은 angular-ray를 raytrace 전, angular-hitpoint와 distance를 raytrace 후에 사용하도록 명시한다. hitpoint API는 XYZ와 distance에 영향을 주며 XYZ를 바꾸는 후속 node 뒤에는 잘못된 field가 될 수 있다.
- `Docs/RGL_Multi_Lidar_Initial_Testbed.md` 및 `Docs/PROJECT_ROADMAP.md`는 센서별 특성을 전·후처리로 이동하는 가설과 native/통합 비교를 계획으로 기록한다. 문서의 과거 성능 수치는 이 작업의 새 측정값으로 재사용하지 않는다.

### 계획/제안 [계획]

- API-independent 경로는 CPU에서 ray/hit snapshot을 순수 함수로 처리하고, RGL에는 noise 없는 공통 graph를 제공한다. 이후 통합 실행 연결은 별도 구현 단계다.
- 각 Gaussian sample은 `ExperimentSeed + StableSensorId + CaptureSequence + LocalRayIndex + DivergenceSampleIndex + ModelTag`로 안정된 seed를 만든다. **Distance는 ReturnOccurrence를 추가하여 return별 독립 표본을 생성한다(2026-10-24 설계 결정, 구현 전).** angular-ray는 return 생성 전이므로 ReturnOccurrence를 사용하지 않는다. `StableSensorId`는 최초 구성 때 자동 생성·저장하는 GUID(FGuid, 128비트)로 결정했으며 관리용 `SensorId`와 구분한다. 실행·World 재생성·반복에서 저장된 GUID를 재사용한다. 전체 GUID 전달·seed 직렬화와 남은 복제/동적 생성 정책은 [구현 계획 §3.5](04_noise_integrated-implementation-plan.md#35-stablesensorid의-자동-생성-guid--a-방식-계획-설계-결정-확정-구현-전)를 따른다. 관리자는 등록 시 두 ID를 연결하고 Worker snapshot에 전달한다. Actor 이름/등록 순서나 compact 배열 순번은 seed에 사용하지 않는다.
- `CaptureSequence`는 센서별 유효 capture 요청마다 증가하고 busy-drop도 번호를 소비하도록 결정했다. 요청·수락·완료·drop 사유와 시각을 기록하며 연속 경로 전환으로 번호를 되감지 않는다. 반복 비교는 World 유지 중 API/CPU 전환과 매 조건 World 재생성·예열을 모두 포함한다. [공통 구현 계획 §1.5](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#15-capturesequence와-반복-실행-경계-계획-설계-결정-확정-구현-전), [실험 프로토콜 §2.4](../../EXPERIMENT_PROTOCOL.md#24-world-유지재생성과-예열전환-비교-계획)에 따라 전환 직후·초기화/예열·정상 측정을 분리한다. 번호 보관·발급은 센서 관리자 책임(B 구조)이다. 같은 World의 동일 등록 센서는 반복/예열/경로 전환에도 번호를 유지하고 새 World에서 새 번호 체계를 시작하는 A 방식을 우선 채택했다. 초기 숫자·오버플로·센서 제거/재등록 연결은 후속 결정이며 실행 결과가 아니다.
- [계획: 설계 결정 확정, 구현 전] 센서는 초기화 시 해당 World에 미리 준비된 센서 관리자 `UWorldSubsystem`에 ID를 요청한다. 관리자는 정상 센서에 단조 증가 ID를 발급하고 센서 포인터를 약한 참조로 등록하여 World 안에서 전역 관리하며 World 종료 시 정리한다. 동일 등록 센서의 재요청에는 기존 ID를 반환하며 해제된 ID는 해당 World 수명 동안 재사용하지 않는다. 반복 실험에는 센서 설정의 고정 실험 키를 저장·연결하는 A 방식을 사용한다. GUID 최초 생성·저장은 결정했으며 생성 callback·복제/동적 생성/유효성·개별 해제/종료 정리의 후속 결정은 [공통 구현 계획 §1.4](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#14-센서-관리자와-id-발급-계획-설계-결정-확정-구현-전)를 따르며, ID 정책 결정만으로 N-01 전체를 완료 처리하지 않는다.
- angular-ray와 angular-hitpoint는 서로 대체하지 않고 독립 A/B 조건으로 비교한다. distance는 최종 radial distance와 방향 기반 XYZ를 함께 보정한다.

## 3. 후보 알고리즘과 데이터 계약

**[설계 결정 — A 방식]** CPU Noise 내부의 위치·원점·거리를 모두 m로 계산한다. 아래 수식의 `P,O,d`는 내부 m 값이다. UE/공용 ray·hit snapshot의 위치·원점은 cm를 유지하고 계산 진입에서 `*0.01`, 결과 반환에서 `*100`으로 변환한다. 거리 필드는 m, local 축은 UE basis를 유지한다. native converter의 추가 스케일/Y 부호와 zero identity 왕복은 [공통 구현 계획 §2.1](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#21-cpu-noise-내부-길이-단위--a-방식-계획-설계-결정-확정-구현-전)을 따른다. 이는 구현 전 계약이다.

Gaussian 표준 정규변수 `z ~ N(0,1)`를 Box–Muller 또는 검증된 `FRandomStream` 기반으로 생성한다. **[추가·수정 — 2026-10-25 각도 A 방식, 구현 전]** angular-ray와 angular-hitpoint는 RGL basis에서 `R_X(e_v) R_Y(e_h)`의 선택 축 회전을 재현한다. CPU UE basis에는 `C=diag(1,-1,1)`로 `Q=C^{-1}RC`를 적용한다. azimuth/elevation 직접 가산·elevation clamp는 채택 경로에서 제거한다. angular-ray는 월드 변환 전 ray pose를, angular-hitpoint는 센서 원점 기준 점을 회전한다. H/V draw를 분리하고 hitpoint는 ReturnKey별 표본을 사용한다. 각도 통계는 관측 구면각 차이가 아니라 적용 회전각을 평가한다. 원점·키·근거 한계·회귀는 [통합 구현 계획 §3.6](04_noise_integrated-implementation-plan.md#36-각도-노이즈의-rgl-축-회전-재현--a-방식-계획-설계-결정-확정-구현-전)을 따른다. **Distance는 선택된 유효 return k마다 독립적인 z_k를 사용하며**, 유효한 d_k>0 입력에서 `σ(d_k)=σ_base+σ_rise*d_k`, `d_raw_k=d_k+μ_d+σ(d_k)z_k`, `P'_k=O+d_raw_k*normalize(P_k-O)`로 XYZ와 거리를 함께 갱신한다. `P_k`는 angular-hitpoint 결과이므로 원래 발사 방향으로 되돌리지 않는다. **보정 거리는 음수여도 RGL처럼 그대로 저장한다(2026-10-24 사용자 결정, 구현 전).** clamp/drop/재추출/abs 변환 없이 signed 거리와 XYZ를 보존하며 음수일 때 점이 원점 반대편에 놓이는 결과도 유지한다. `norm(P'-O)=abs(d_raw)`이며 norm으로 거리 필드를 덮어쓰지 않는다. d=0 입력은 native 유효성 판정 우선·잔여 유효 0거리 입력 계산 생략으로 결정했다. invalid 파라미터 처리는 미확정이다. 상세 근거·예제·회귀는 [통합 구현 계획 §3.2](04_noise_integrated-implementation-plan.md#32-음수-보정-거리의-native-방식-보존-계획-설계-결정-확정-구현-전)를 따른다.

**[추가·수정 — 거리 표본 A 방식]** 공식 [develop Gaussian noise 문서](https://github.com/RobotecAI/RobotecGPULidar/blob/develop/docs/GaussianNoise.md)의 거리 의존 sigma 설명과 로컬 native의 point별 난수 생성을 근거로 return별 독립 표본을 채택한다(접근일 2026-10-24). 공식 문서 자체에는 multi-return 상관 규칙이 없다. 같은 ray의 모든 return에 z 하나를 공유하는 B 방식은 기본 경로에서 제외한다. 소스 경로·함수·로컬 commit/DLL 일치 미확인 및 실행 근거 부재는 [통합 구현 계획 §3.1](04_noise_integrated-implementation-plan.md#31-거리-노이즈의-return별-독립-표본--a-방식-계획-설계-결정-확정-구현-전)에 기록했다. ReturnOccurrence는 정책 출력 슬롯(A)으로 결정했다. capture별 정책·역할·슬롯을 보존하며 compact 순번이나 거리순으로 부여하지 않는다. 상세 표·근거·누락 슬롯/동일 후보 회귀는 [구현 계획 §3.4](04_noise_integrated-implementation-plan.md#34-returnoccurrence의-정책-출력-슬롯--a-방식-계획-설계-결정-확정-구현-전)를 따른다. 후보 동률/중복·필드 전달·직렬화는 main handoff의 남은 과제다.

입력은 센서-local, 거리 m, 각도 degree(내부 계산 rad)다. RGL 변환·publish는 noise 처리 후에 한다. hit가 아니면 angular-hitpoint/distance는 identity이며 invalid hit를 새로 만들지 않는다. worker는 UObject를 읽지 않고 immutable snapshot만 사용한다. 설정은 Game Thread에서 복사하며 capture sequence와 ray metadata는 배열 compact 전후 불변으로 보존한다.

**[추가·수정 — 2026-10-24 API 우선·0거리 입력 bypass]** 물리 3모듈의 CPU/native 선택과 별개로 RGL range·raytrace·IS_HIT·compact를 유지한다. non-hit 표시값 0은 API 판정/compact로 제외하고 남은 유효한 0거리 입력은 CPU angular-hitpoint/distance를 생략해 입력을 보존한다. native Noise 재적용·ray 방향 fallback은 하지 않는다. 보정 전 입력의 0과 보정 결과 0/음수, capture hit count 0을 구분한다. 근거·공통 handoff·필수 검증은 [구현 계획 §3.3](04_noise_integrated-implementation-plan.md#33-유효성-판정의-rgl-api-유지와-0거리-입력-계산-생략-계획-설계-결정-확정-구현-전)을 따른다. 현재 구현·시험 결과는 없다.

## 4. 위험과 비범위

- RGL native Gaussian RNG의 seed/분포 구현이 공개 계약과 다를 수 있어 bit-for-bit 일치는 가정하지 않는다.
- angular-hitpoint 후 XYZ만 고치고 distance를 남기면 field 불변식이 깨진다. 반대로 distance 후 방향을 잃으면 오차 위치가 바뀐다.
- compact/dual return에서 배열 위치를 센서로 추정하면 오매핑된다.
- 음수/0 보정 거리의 부호·XYZ·point count 보존을 검사한다. 보정 전 d=0 입력의 exact bypass도 검사한다. 수직 방향의 azimuth 특이점, 큰 각도 wrapping, NaN/inf 입력 처리는 별도 확정해야 한다.
- 후처리로 숨은 표면 또는 추가 return을 만들 수 없다. divergence와 return policy는 별도 모듈/계약이다.

## 5. 단계별 작업 계획

1. **계약 고정 [계획]**: 두 문서의 좌표, 단위, seed, 적용 stage와 zero/native/CPU baseline을 승인한다.
2. **순수 CPU reference [계획]**: 세 하위 모델을 snapshot 단위로 구현하고 hit/거리/XYZ/ray-index 불변식을 단위 테스트한다.
3. **통합 adapter [계획]**: Game Thread snapshot → worker CPU 전처리 → 공통 noise-free RGL raytrace → compact 후 worker 후처리 순서를 연결한다. 기존 native 경로는 비교 baseline으로 남긴다.
4. **A/B 검증 [계획]**: 동일 scene/pose/ray/capture에서 (A) zero, (B) 공통 native RGL noise, (C) 센서별 CPU noise를 비교한다. angular-ray와 angular-hitpoint는 별도 조건이다.
5. **통계·성능 기록 [계획]**: warm-up, 반복 수, 하드웨어/버전, 실행 ID와 원시 결과를 보존하고 평균만으로 결론 내리지 않는다.

## 6. 테스트와 A/B 조건

필수 테스트는 zero identity, 고정 seed 반복 동일성, seed/capture/ray 변경 영향, 평면 표적의 각도·거리 편향/분산, hit=false 보존, finite signed 거리, `P_out=O+distance*u_before_distance` 및 norm과 거리 절댓값의 일치, 음수 결과의 point count/metadata 보존, compact 후 `RGL_FIELD_RAY_IDX_U32` 재매핑, 독립/통합 출력 통계다. 경계 표적은 angular-ray가 표면 교차를 다시 계산하는지 확인하고 angular-hitpoint가 표면 밖으로 나갈 수 있음을 별도로 기록한다.

추가 시험 [계획]: 같은 ReturnKey의 반복 재생, return별 별도 난수 stream, compact 재정렬·독립/통합 CPU 경로의 key별 일치, angular-hitpoint 보정축 보존을 검사한다. sigma>0 유효 입력의 표준화 거리 잔차에 음수 출력도 포함하여 return 간 상관은 protocol §7.6의 abs(Pearson r)<=0.05로 검사하며 표본 수는 §7.4–7.6의 조건을 따른다. native/CPU는 평균·표준편차·분위수·상관을 비교하고 bitwise 일치를 요구하지 않는다. 음수 발생 건수·비율·최솟값도 별도 집계하며 원시 부호·표본을 지우지 않는다.

각 A/B는 같은 RGL/UE/GPU, scene, ray pattern, sensor pose, return mode, range, capture sequence를 사용한다. 결과에는 point count, ray index, XYZ, distance, timestamp/frame, CPU 전·후처리 및 graph 시간을 포함한다. 이 문서 작성 단계에서는 테스트나 측정을 실행하지 않았다.

**[계획: 2026-10-24 성능 기준 확정, 미측정]** 같은 실행 구조에서 다른 특성을 API로 유지한 Noise API/CPU 대응 비교는 capture latency의 median·p95 signed 변화율이 각각 +10% 이하여야 한다. 음수는 개선으로 보존하며 절댓값으로 판정하지 않는다. 정확도·동일 작업 조건·완료/drop 확인과 측정 경계는 [실험 프로토콜 §7.1](../../EXPERIMENT_PROTOCOL.md#71-api-대비-cpu-처리시간-변화율-10-계획-판정-기준-확정-미측정)을 따른다. 이 수치는 성능 목표이며 분포·경로 대응 좌표의 정확도 허용치는 protocol §7.2–7.7의 관련 범위를 따른다. 구현/시험·측정 완료를 뜻하지 않는다.

**[계획: 2026-10-24 Noise 표준편차 5% 확정, 미측정]** 세 하위 모델을 센서·각도 축·거리 조건별로 분리해 설정 sigma 대비 관측 표준편차 상대오차를 5% 이하로 판정한다. Distance의 가변 sigma는 보정 전 거리의 sigma로 잔차를 정규화해 표본 표준편차가 0.95–1.05인지 검사한다. sigma=0에는 비율을 적용하지 않으며 mean도 0이면 identity, mean이 있으면 결정론적 편향 결과를 검사한다. 평균 편향 오차는 설정 sigma의 5% 이하로 확정했다(§7.3). 표본 수는 §7.4의 평가 단위/반복별 최소 10,000개로 확정했다. 경로 대응 좌표는 §7.7의 1 mm, Distance return 간 상관은 §7.6의 abs(r)<=0.05로 확정했다. 나머지 수치/상관과 raw 잔차 수집은 별도 확정/구현한다. [실험 프로토콜 §7.2](../../EXPERIMENT_PROTOCOL.md#72-noise-표준편차-상대오차-5-계획-판정-기준-확정-미측정)를 따르며 현재 시험·측정 결과는 없다.

**[계획: 2026-10-24 평균 편향 허용치 확정, 미측정]** sigma>0인 시험은 abs(mean_observed-mean_configured)<=0.05*sigma_configured로 판정한다. 가변 sigma는 표본별 설정 mean/sigma로 정규화한 잔차 평균의 절댓값이 0.05 이하여야 한다. mean 자체로 나누지 않으며 sigma=0은 결정론적 편향/zero identity를 분리한다. 센서·모델·축·거리별 수집과 나머지 수치 기준은 [실험 프로토콜 §7.3](../../EXPERIMENT_PROTOCOL.md#73-noise-평균-편향-오차는-설정-표준편차의-5-계획-판정-기준-확정-미측정)을 따른다. 전체 정확도·모듈 완료를 뜻하지 않는다.

**[계획: 2026-10-24 유효 표본 수 확정, 미측정]** sigma>0 분포 시험은 각 반복의 센서·하위 모델·평가 축·사전 정의 거리 구간별 최소 10,000개 유효 표본을 수집하고 조건당 최소 3회 반복한다. 동일 키 재생이나 같은 오차를 공유한 sample/return으로 독립 표본 수를 늘리지 않는다. signed 0/음수 출력은 포함하고 non-hit/입력 0거리 bypass는 사유를 기록한다. 부족한 평가 단위는 보류하며 통계 추가 수집과 성능 측정 창을 구분한다. [실험 프로토콜 §7.4](../../EXPERIMENT_PROTOCOL.md#74-noise-분포-시험의-유효-표본-최소-10000개-계획-판정-기준-확정-미측정)의 집계·원시 기록·§7.5의 반복 seed 조건을 따르며 실제 수집/검증 결과는 없다.

**[계획: 2026-10-24 반복 seed 운용 확정, 미실행]** CPU 분포 시험은 반복별 서로 다른 고정 ExperimentSeed를 사용하고 동일 seed·입력·키의 재현성 검사는 별도로 수행한다. ExperimentSeed를 Noise 난수 hash에 포함해 capture snapshot/Worker 값과 raw 기록으로 전달한다. 같은 비교의 대응 CPU 조건은 반복 index별 seed를 맞추되 같은 World의 sequence를 되감거나 GUID를 재생성하지 않는다. 실제 native seed 제어를 가정하지 않고 API/CPU는 분포로 비교한다. seed 목록·키/재생 구분·검증은 [실험 프로토콜 §7.5](../../EXPERIMENT_PROTOCOL.md#75-반복별-고정-cpu-seed와-별도-재현성-검사-계획-설계-결정-확정-미실행)를 따르며 필드/직렬화 연결과 실제 시험은 남아 있다.

**[계획: 2026-10-24 Distance return 간 상관 허용치 확정, 미측정]** 같은 원래 광선의 다른 정책 슬롯에서 생성한 정규화 거리 오차의 Pearson 상관계수는 abs(r)<=0.05로 판정한다. 실행/반복·센서·정책 슬롯 쌍·거리 조건별 고유 유효 짝 최소 10,000개를 사용하고 원래 광선으로 대응시킨다. 선택된 Divergence sample이 다른 return도 짝이 될 수 있으며 배열 이웃/같은 sample 조건으로 추측하지 않는다. sigma=0·관측 분산 0·single-return·짝 부족은 별도 판정하고 signed 0/음수 결과는 보존한다. [실험 프로토콜 §7.6](../../EXPERIMENT_PROTOCOL.md#76-distance-return-간-pearson-상관계수-절댓값-005-이하-계획-판정-기준-확정-미측정)의 짝짓기·제외 기록·구조/통계 검증을 따른다. XYZ/측정축 공분산의 허용치나 모든 형태의 독립성 증명으로 확대하지 않는다. 현재 미실행이다.

**[계획: 2026-10-24 경로 대응 오차 1 mm 확정, 미측정]** zero-noise 또는 완전히 같은 CPU 입력/seed/키를 맞춘 독립/통합 비교에서 각 대응 점의 XYZ 유클리드 차이와 signed distance 차이는 각각 0.001 m 이하여야 한다. 같은 sensor-local frame/단위로 맞추고 StableSensorId·capture·원래 ray/sample·정책 슬롯/ReturnKey와 point count는 정확히 대응시킨다. 배열/최근접 XYZ로 짝을 추측하지 않으며 World 관리 ID·native global ray offset은 원래 귀속으로 복원한다. pure disabled/zero identity는 기존대로 유지하고 다른 native/CPU 난수 실현은 분포로 비교한다. [실험 프로토콜 §7.7](../../EXPERIMENT_PROTOCOL.md#77-독립통합-경로의-xyz거리-차이-1-mm-이하-계획-판정-기준-확정-미측정)의 범위·raw 초과 점 기록·미검증 처리를 따르며 실제 측정은 없다.

**[계획: 2026-10-25 추가 busy-drop 없음 확정, 미측정]** 같은 실행 구조·요청 계획·작업 조건의 Noise API/CPU 비교에서 CPU의 센서별 busy-drop/유효 요청 비율이 API보다 증가하지 않아야 한다. API 0%이면 CPU 0%, API 5%이면 CPU 5% 이하를 목표로 한다. latency median·p95 변화율 각각 +10% 이하와 함께 판정하며 빈 hit 정상 완료·처리 실패·미완료·ROS 2 외부 수신 누락은 구분한다. [실험 프로토콜 §7.8](../../EXPERIMENT_PROTOCOL.md#78-cpu-경로의-센서별-추가-busy-drop-없음-계획-판정-기준-확정-미측정)의 요청 구간·drain 집계·센서/반복/World별 raw count와 측정 조건을 따르며 현재 실제 실행은 없다.

## 7. 완료 기준과 기준 문서

완료는 (1) 세 하위 모델의 입출력·seed·stage가 구현과 일치하고, (2) zero/native/CPU baseline이 중복 적용되지 않으며, (3) 고정 seed와 모든 불변식 테스트가 통과하고, (4) 독립/통합 A/B 원시 데이터와 판정 기준이 보존되고, (5) 센서별 통계·성능 결과가 재현될 때만 `[검증]`으로 승격한다. 실센서 비교 전에는 Sim-to-Real 완료로 표시하지 않는다.

`Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`는 현재 worktree에 동기화되어 있다. 따라서 구현 현황·스레드 세부·실험 측정값은 해당 기준 문서와 실제 소스/설정을 함께 대조하며, 이 계획 문서에서 추정해 추가하지 않는다.

## 8. 출처

- 프로젝트 규칙: `AGENTS.md` (접근일 2026-10-17).
- `Docs/PROJECT_ROADMAP.md`, `Docs/RGL_Multi_Lidar_Initial_Testbed.md`, `Docs/RGL_LIDAR_SENSOR_COMPONENT.md` (접근일 2026-10-17).
- `Config/DefaultRGLUnified.ini`, `Plugins/RGLUnreal/Source/RGLUnreal/Public/{RGLPhysicalFeatureTypes.h,RGLNoisePreprocessor.h}`, 관련 `Private/RGLidarSensorComponent.cpp`, `Private/RGLUnifiedLidarSubsystem.cpp` (접근일 2026-10-17).
- RGL API 선언: `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h`, Gaussian node 선언부 (접근일 2026-10-17).
- 공식 RGL 문서: https://github.com/RobotecAI/RobotecGPULidar/blob/main/docs/GaussianNoise.md (접근일 2026-10-17), “Supported noise types”, “Ray-based angular noise”, “Hitpoint-based angular noise”, “Distance noise” 절.

## 9. [계획] 추가 조사

### 9.1 새로 확인한 권위 자료와 source-to-decision

| 출처(실제 열람) | 출처 사실 | 이 프로젝트의 설계 결정(제안) |
|---|---|---|
| Derek D. Lichti, “Error modelling, calibration and analysis of an AM–CW terrestrial laser scanner system”, *ISPRS Journal of Photogrammetry and Remote Sensing* 61(5), 307–324 (2007), DOI: https://doi.org/10.1016/j.isprsjprs.2006.10.004 (접근일 2026-10-17) | AM–CW TLS의 오차 모델·보정·분석을 다룬 peer-reviewed 논문이다. | 거리·각도 오차를 하나의 무차원 XYZ Gaussian으로 뭉개지 않고, 측정축과 보정 파라미터를 분리한 상태로 기록한다. 실제 센서 파라미터를 이 논문이 우리 구현에 검증했다고 주장하지 않으며, `[보류]` 상관항의 도입 여부는 측정 후 결정한다. |
| C. Mezian, Bruno Vallet, Bahman Soheilian, Nicolas Paparoditis, “UNCERTAINTY PROPAGATION FOR TERRESTRIAL MOBILE LASER SCANNER”, *The International Archives of the Photogrammetry, Remote Sensing and Spatial Information Sciences* XLI-B3, 331–335 (2016), DOI: https://doi.org/10.5194/isprs-archives-xli-b3-331-2016 (접근일 2026-10-17) | 논문 초록은 두 각도와 거리의 Gaussian 분산을 입력으로 하고 calibration 잔차로 6D 변환 covariance를 추정한 뒤 3D point covariance를 전파한다고 명시한다. | angular-ray/hitpoint와 distance의 독립 noise를 기본 계약으로 유지하되, XYZ를 만들 때 Jacobian으로 covariance를 전파하고 축 상관은 명시적 입력이 없으면 0으로 둔다. calibration 반복 측정의 잔차·공분산을 파라미터 추정 근거로 보존한다. |
| RobotecAI, “Gaussian noise”, Robotec GPU Lidar 공식 문서 (문서), 2026 저장소 열람본, https://github.com/RobotecAI/RobotecGPULidar/blob/main/docs/GaussianNoise.md (접근일 2026-10-17) | ray-based angular noise는 raycast 전 적용되어 표면 재교차가 일어나고, hitpoint-based는 raycast 후 원점 주위 회전으로 표면을 벗어날 수 있다. distance noise는 `sigma_base + distance * sigma_slope` 표준편차를 설명한다. | 두 angular stage를 물리적으로 같은 모델로 치환하지 않는다. range-dependent sigma를 distance 계약에 유지하고, XYZ와 distance를 같은 radial update에서 갱신한다. native와 CPU를 동시에 적용하지 않는다. |

### 9.2 설계 정제와 단계별 계획

1. **모델 경계 고정 [계획]**: ray 기반은 재교차 후 표면 제약, hitpoint 기반은 좌표 회전 후 표면 이탈 가능성으로 문서화한다. 둘의 분포를 합산하지 않고 별도 A/B 조건으로 둔다(공식 RGL 문서).
2. **오차 상태와 전파 [계획]**: 관측 상태 `(azimuth, elevation, range)`를 보조 분석에 사용하고, 제안 Gaussian covariance `Σ_meas`를 둔다. 채택한 회전 입력 `(e_h,e_v,d)`와 동일시하거나 회전각 sigma를 관측 각도 sigma로 바로 대입하지 않는다. `p=f(state)`에 대해 `Σ_p ≈ J Σ_meas Jᵀ`를 계산하는 검증용 경로를 추가한다(세 축 상관은 `[보류]`). 이는 문헌의 전파 방법을 반영한 설계 입력이지 구현 검증이 아니다.
3. **범위별 파라미터 추정 [계획]**: 고정 거리·각도 표적 반복 측정에서 평균, 분산, 잔차 covariance를 산출하고, 거리별 분산으로 `base/rise`를 회귀한다. calibration pose/변환 잔차는 별도 표로 보존하며 임의의 문헌 수치를 기본값으로 복사하지 않는다.
4. **수용 기준 [계획]**: zero identity, Distance 전 입력의 `Distance=norm(P-O)`와 보정 후 signed 거리의 `abs(Distance)=norm(P-O)`, 보정축 투영과 signed 거리의 일치, ray index 보존을 먼저 검사한다(내부 m 기준). 그 다음 음수 출력도 포함한 거리 bin별 bias/표준편차, angular residual의 평균·표준편차, XYZ covariance/error-ellipse를 보고한다. 허용 한계와 native-CPU 차이는 실측 전 `[보류]`다.
5. **비교 실행 [계획]**: 같은 snapshot에 zero/native/CPU를 각각 단독 적용하고, angular-ray와 hitpoint를 별도 조건으로 실행한다. 실행 ID, 원시 point/ray 데이터, 파라미터, 엔진·RGL 버전을 함께 보존한다.

새 문헌을 조사했지만 실행 ID와 원시 측정 결과는 없다. 공통 기준 문서는 worktree에 동기화되었으며, 위 단계의 측정·보정 결과는 아직 없으므로 모두 `[계획]` 또는 `[보류]`이다.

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

2026-11-15 후속으로 현재 capture를 비동기 RGL Worker에 넘긴 직후, World당 하나의 전용 스레드에서 다음 sequence의 Angular-ray를 준비하는 모드를 추가한다. 메인 스레드의 누락 없는 현재 pose 결합과 준비 실패 시 fallback을 유지한다. 새 모드의 검증은 준비가 Native 실행 진입보다 먼저 끝날 수 있는지, 같은 입력에서 ray가 bit 단위로 일치하는지, busy-drop과 원본 발행이 기존 계약을 지키는지 확인한다.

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
