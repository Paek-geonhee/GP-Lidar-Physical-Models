# Intensity 자료 조사 및 초기 계획

**[공통 시각화 규약 — 2026-10-27, 신규 실행별 적용]** 무렌더링 실제 PIE에서 개별 RGL·통합 RGL·통합 전처리 3케이스×4센서의 유효성을 먼저 확인하고, 같은 profile을 10센서 실제 씬으로 확대해 시각 자료를 확보한다. live ROS 2 수신 확인 후 RViz2를 직접 구독하며 replay하지 않는다. [공통 규약 §10](../../PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [실험 프로토콜 §3.5](../../EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)의 실행/산출물·게이트를 따르며 기존 stage/test 상태는 이 문서 추가로 변경하지 않는다.

2026-10-25 사용자 결정 추가: 이번 모델은 **재질/texture 입력을 제외하고 센서 `DefaultIntensity`에서 시작해 거리와 RGL 입사각으로 intensity를 계산**한다(별도 지시 전에는 texture가 설정되어도 사용하지 않음; 각도 radian, 0=수직 입사). native RGL은 비교값이다. 거리 계수는 `f_d(d)=(1m/d)^2`; 1m 미만 증폭을 허용하고 d=0은 센서의 양수 `MinimumRangeMeters`를 분모 하한으로 쓴다. 각도 계수는 공개 RGL GPU source의 `cos(theta)=abs(n·r)` 동작을 따른다. native 비교 fixture는 RGL이 texture 대신 DefaultIntensity를 쓰도록 texture가 없어야 한다. 현재 component 기본 min range는 0.1m지만 UPROPERTY metadata는 0을 허용한다. CPU 모델에 필요한 양수 검증은 미정이다. 2026-10-25 답변으로 감쇠에는 Noise 전 raytrace 물리 이동 거리를 사용하고 Noise는 보고 거리만 변경한다. Intensity가 Noise distance 뒤에서 실행되므로 원래 trace distance sidecar가 필요하다. [S0 기록과 질문 결정표](stage-records/INT-S0.md)를 따른다. 이는 구현·검증 완료를 뜻하지 않는다.

2026-10-25: [S0 정적 조사·질문 결정표](stage-records/INT-S0.md)에 실제 소스 대조와 사용자 결정을 기록했다. 자체 모델의 각도 항은 공개 RGL source에서 확인되는 `cos(theta)=abs(n·r)`를 재현 후보로 삼는다. 정규화 역제곱 거리 항은 RGL intensity 계산에 보이지 않는 별도 프로젝트 확장이다. 기준 거리 입력은 Noise 전 raytrace 물리 이동 거리로 정했으며, Noise 이후까지 원거리를 보존할 sidecar 계약은 main handoff 대상이다. 고정 commit/DLL 동일성과 나머지 경계는 미확정이고 구현·물리 검증 상태는 승격하지 않는다.

상태: **[계획]** (설계·구현·측정 완료 문서가 아님)

## 공통 경로 선택·비교 계약 [계획] — 2026-10-24

Intensity 전처리기를 개발·검증할 때 Noise·Divergence/return는 기존 RGL API로 적용한다. 제안 선택 플래그 `bUseIntensityPreprocessor`는 특성 자체가 활성일 때 `false=RGL API`, `true=CPU 전처리기`를 뜻하며, 물리 특성의 활성/비활성과 분리한다. 전처리기는 문서의 전·후처리 전체를 포함하며 적용 stage를 바꾸지 않는다. 현재 설정·실행 구현이 있다는 뜻은 아니다.

API 기준선과 이 플래그만 전환한 조건의 정확도·성능 비교를 필수로 수행하고, 다른 특성의 API 설정은 고정한다. 동일 특성의 native/CPU 효과만 상호 배타적이며 서로 다른 특성의 병용은 허용한다. `FeaturePath`는 특성별로 기록하도록 확장할 계획이다. 복수 전처리기 조합과 동일 CPU 모델의 독립/통합 비교는 별도 조건으로 둔다.

플래그·snapshot·중립화·지원 불가 조합은 [공통 구현 계획 §5.1–5.2](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), 비교 행렬·측정·판정은 [실험 프로토콜 §2.3](../../EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다. 이 계약을 기존 계약/handoff·통합·A/B 단계에 반영하며, 미지원 조합은 사유와 함께 보류하고 다른 특성을 임의로 끄거나 CPU로 대체하지 않는다. 감쇠 확장은 기존 보류 범위를 유지한다.

**[추가·수정 — 공통 B 구조]** 센서별 CaptureSequence·측정 이력은 World 센서 관리자가 보관·발급하고, 개별 센서와 통합 연산 subsystem은 공통 요청 정보를 사용한다. 전체 센서 등록과 통합 참여 목록을 분리하며 busy 판정 전 번호 발급, snapshot/result의 관리 ID·실험 키·sequence 전달, 안전한 담당 전환·공유 Scene 수명 검증을 추가한다. 기존 연산·ray 재분배·publisher는 유지한다. 정확한 변경 표와 순서는 [공통 구현 계획 §1.6](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따르며 main 소유 구현 과제다. 이 설계 확정으로 현재 stage/test 상태를 승격하지 않는다.

## 1. 목적과 적용 stage

Intensity를 Noise·Divergence와 독립된 물리 모듈로 정의한다. 처리 순서는 프로젝트 규약에 따라 `angular-ray Noise → Divergence/raytrace → compact·return 선택 → angular-hitpoint/distance Noise → Intensity 평가 → sensor-local 변환·ROS 2 publish`를 초기 가설로 둔다. 이 문서는 API-independent CPU 경로를 설계하기 위한 조사 입력이며, 현재 native RGL 동작을 구현 완료로 간주하지 않는다.

## 2. 근거 inventory (사실)

- `Config/DefaultRGLUnified.ini`: `DefaultIntensity=100.0`, `ReflectivityAlpha=0.1`, noise/divergence/return mode의 현재 설정값.
- `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLUnifiedLidarSettings.h`: 위 두 값을 Unified 설정으로 노출한다(ClampMin 0).
- `.../Public/RGLidarSensorComponent.h`: 센서별 `DefaultIntensity`(텍스처 없는 entity fallback 주석)와 `ReflectivityAlpha`(RGL hit-point reflectivity 상수 주석).
- `.../Private/RGLUnifiedLidarSubsystem.cpp`: Raytrace node에 `rgl_node_raytrace_configure_default_intensity`, `..._reflectivity_alpha`를 설정하고 `RGL_FIELD_INTENSITY_F32`를 yield/ROS 출력으로 복사한다. `RGL_FIELD_RAY_IDX_U32`로 sensor 결과를 분배한다.
- `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h`: `RGL_FIELD_INTENSITY_F32`는 intensity texture와 입사각에 의존하는 신호 세기, `RGL_FIELD_REFLECTIVITY_F32`는 hit material의 반사율로 정의된다. `rgl_entity_set_intensity_texture`, `rgl_node_raytrace_configure_default_intensity`, `...reflectivity_alpha` 선언과 fallback/alpha 설명이 있다. (로컬 고정 헤더, RGL 0.21.0 번들)
- `Public/RGLPhysicalFeatureTypes.h`: CPU hit에는 hit 여부, 거리, intensity, sensor/ray/capture 식별자가 있고, `FRGLIntensityInput`에는 native intensity 존재 여부·값과 reflectivity가 있다. `FRGLIntensityPreprocessSettings`에는 enabled/default/alpha 및 opt-in attenuation 값이 선언되어 있다. `RGLIntensityPreprocessor.h`는 `Apply` 선언만 존재하며 이 작업에서는 구현하지 않는다.
- `Docs/RGL_LIDAR_SENSOR_COMPONENT.md`: 현재 PointCloud2 field가 `x,y,z,intensity`이고, 기본값 100·alpha 0.1을 사용하며 재질별 반사도 모델은 아직 적용하지 않았다고 기록한다. native raytrace→compact→format→publish 순서와 ROS 확인 기록도 참고한다.
- `Docs/RGL_Multi_Lidar_Initial_Testbed.md`와 `Docs/PROJECT_ROADMAP.md`: 현재 연구는 센서별 특성을 통합 ray 배열 전·후처리로 보존하는 방향이다.
- 관련 테스트: `Private/Tests/RGLSensorExecutionModeTests.cpp`는 Individual/Unified intensity 설정 일치를 비교하고, `RGLReturnModeTests.cpp` 및 FPS 테스트는 native default intensity를 설정한다. 이는 API 호출/설정 일치의 근거이지 물리 정합성 측정 결과가 아니다.

외부 공식 문서 조회: 2026-10-17에 GitHub `https://github.com/RobotecAI/rgl` 및 raw 경로를 조회했으나 404로 회수하지 못했다. 따라서 외부 URL의 section·동작을 주장하지 않고 로컬 고정 헤더만 인용한다.

필수 문서 상태: `Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`는 이 worktree에 동기화되어 있다. 내용을 추정하지 않으며, 구현·실험 시 해당 문서를 기준으로 확인한다.

## 3. 현재 native 구현과 API-independent 목표

**현재 구현(사실):** RGL Raytrace node가 공통 default intensity와 reflectivity alpha를 적용하고, compact 후 `RGL_FIELD_INTENSITY_F32`를 단일 또는 센서별 PointCloud2로 전달한다. entity intensity texture 연결은 API에 선언되어 있으나 Unreal material 연계가 이 문서의 조사에서 확인되지는 않았다.

**목표(제안):** raytrace 결과의 hit, Noise 전 trace distance, incident angle을 값으로 전달한 뒤 CPU 함수가 sensor `DefaultIntensity`에서 센서별 intensity를 계산하고, 같은 값을 unified 및 per-sensor 출력에 전달한다. texture/material 입력은 별도 지시 전까지 사용하지 않는다. native 공통 경로는 A/B 기준선으로 보존하며 CPU 경로와 중복 적용하지 않는다.

## 4. 범위와 비범위

범위는 sensor `DefaultIntensity`, Noise 전 trace distance, RGL 입사각, 선택된 감쇠식, zero/default identity, 출력 field와 metadata/thread 계약, 독립/통합 A/B 검증이다. `ReflectivityAlpha`는 native RGL 비교 경로 설정일 뿐 CPU 식 입력은 아니다. Texture/material은 별도 지시 전까지 제외한다.

비범위는 대기/투과 모델, 실제 센서 보정, texture 생성/Unreal material 자동 변환, CUDA kernel/RGL fork, multi-return 후보 생성, Noise/Divergence 재설계다. 거리 역제곱과 cosine 입사각 식은 2026-10-25 사용자 선택으로 현재 Intensity 계획 범위에 포함한다.

## 5. 이전 제안 입력 우선순위와 모델 경계 [대체됨]

아래 native/material/default 우선순위는 과거의 조사 후보이며 현재 계약이 아니다. 2026-10-25 결정에 따라 CPU 경로는 entity texture와 reflectivity를 읽지 않고 sensor `DefaultIntensity`를 사용한다. 현재 식과 범위는 문서 머리의 사용자 결정 및 `02_intensity_core-concepts.md` §2를 따른다.

입력 우선순위는 다음 제안으로 고정해 검토한다.

1. 유효한 native/entity intensity(`bHasNativeIntensity=true`)가 있으면 그 값을 사용한다.
2. native 값이 없고 material reflectivity가 있으면 `DefaultIntensity`와 reflectivity/alpha 조합을 사용한다. 정확한 결합식은 미결정이며 측정 전 임의의 물리식으로 확정하지 않는다.
3. 둘 다 없으면 `DefaultIntensity`를 사용한다.
4. 모듈 disabled 또는 hit가 아니면 입력 intensity/zero를 보존하는 identity 규칙을 적용한다.

`ReflectivityAlpha`는 RGL의 hit-point reflectivity 계산 상수로서 material 입력과 구분한다. 거리 attenuation은 이 우선순위에 섞지 않고 opt-in 경계 뒤에 둔다. 음수 설정은 native 호출과 동일하게 0으로 clamp하는 후보이며, 허용 범위는 후속 계약에서 확정한다.

## 6. 좌표·스레드·출력 계약 (제안)

Intensity는 거리 Noise 보정과 XYZ 동기화가 끝난 유효 hit에 평가한다. 입력 거리는 m, reflectivity/intensity는 native field 스케일을 그대로 사용한다. 방향 계산이 필요한 경우 sensor-local UE 기준(X forward, Y right, Z up)에서 수행하고 RGL 변환은 adapter가 담당한다. Game Thread에서 UObject/material을 조회하고 immutable scalar/배열 스냅샷만 worker로 보낸다. `SensorId + capture sequence + local ray index` 및 `RGL_FIELD_RAY_IDX_U32`는 compact·dual return 이후에도 보존한다. 출력은 기존 `x,y,z,intensity`, topic/frame/point count를 바꾸지 않으며 unified/per-sensor가 동일 intensity를 사용한다.

## 7. 위험과 완화

- native와 CPU 중복 적용으로 이중 보정: zero/native/CPU를 별도 A/B 조건으로 둔다.
- material/texture 스케일 불명확: 로컬 API 선언과 실제 field 샘플을 분리 기록하고 식을 보류한다.
- compact 후 sensor/ray 혼동: ray index와 capture metadata를 함께 운반한다.
- non-hit/NaN/음수 값: zero identity, finite 검사, clamp 정책을 테스트 계약으로 둔다.
- 비동기 lifetime/race: Game Thread snapshot, worker immutable data, pending graph 수명 검토를 선행한다.
- ROS field 누락: PointCloud2 schema와 raw field 통계를 별도 검증한다.

## 8. 단계별 작업·실험 계획

1. **계약 확정 [계획]**: 두 문서의 입력·우선순위·단위·stage·thread 경계를 승인하고 공통 기준 문서를 확인한다.
2. **순수 기준 함수 [계획]**: hit/native/material/default만 받는 deterministic 함수와 disabled identity를 구현한다(이 문서 작성에서는 구현하지 않음).
3. **native 기준선 [계획]**: 현재 RGL default/alpha와 CPU zero를 동일 장면에서 기록한다.
4. **재질 입력 [계획]**: 서로 다른 material/entity intensity texture가 가능한 최소 장면에서 실제 field를 확인하고 결합식을 결정한다.
5. **Unified 연결 [계획]**: 독립 센서와 통합 센서에서 동일 ray/capture를 비교한다. warm-up, 반복 수와 하드웨어는 현재 `Docs/EXPERIMENT_PROTOCOL.md`를 따른다. Intensity 자체는 난수를 사용하지 않으며, 실행 ID와 원시 데이터가 아직 없다.
6. **ROS2 검증 [계획]**: `x,y,z,intensity` field, frame, timestamp, topic별 point count 및 sensor 분리를 확인한다.

## 9. 테스트 장면·A/B 조건

제안 장면은 (a) intensity/material 정보가 없는 평면, (b) 서로 다른 reflectivity/texture의 두 평면, (c) 거리만 다른 동일 재질, (d) 경계·비hit 포함 장면이다. A/B는 `A zero(모듈 off)`, `B native RGL`, `C CPU material/default`, 필요 시 `D attenuation opt-in`으로 분리하며 D는 1차 완료 판정에서 제외한다. 독립 그래프와 unified graph에서 같은 pose/ray pattern을 사용한다.

ROS2 판정은 intensity field 존재·타입·유한성, frame/topic, point count, sensor별 분리, RViz Intensity transformer 표시를 기록한다. 실제 센서 비교 없이 Sim-to-Real 완료로 표현하지 않는다.

## 10. 완료 기준과 남은 한계

완료는 (1) 두 문서의 계약 일치, (2) zero/native/CPU 경로의 중복 없음, (3) default/material/native precedence와 범위 불변식 테스트, (4) 독립/통합 출력 정합성 및 ROS2 field 검증, (5) 조건·반복·원시 실행 ID가 기록된 측정으로 판정한다. 현재는 모두 [계획]이며 구현·측정·외부 공식문서 인용은 미완료다.

근거 문서: 이 문서와 `02_intensity_core-concepts.md`는 함께 읽어야 하며, 후속 설계·구현은 두 문서를 모두 인용해야 한다.

## 11. [계획] 추가 조사 — 권위 자료와 설계 추적성

아래 자료는 2026-10-17(Asia/Seoul)에 실제 원문 메타데이터/문서 페이지를 열어 확인했다. 문헌의 연구 결과를 이 프로젝트 구현의 검증 결과로 해석하지 않는다.

| 출처(저자/기관, 정확한 제목, 형식·연도, DOI/안정 URL) | 확인한 출처 사실 | 이 프로젝트의 설계 결정(제안) |
|---|---|---|
| Antero Kukko, Sanna Kaasalainen, Paula Litkey, “Effect of incidence angle on laser scanner intensity and surface data”, *Applied Optics* 47(7), journal article, 2008, DOI [10.1364/ao.47.000986](https://doi.org/10.1364/ao.47.000986) | 제목과 서지정보가 입사각이 laser-scanner intensity와 surface data에 미치는 효과를 다룬다. | 입사각 보정항은 native intensity에 몰래 곱하지 않고 별도 입력/opt-in으로 둔다. 법선·광선이 없으면 material fallback을 만들지 않고 `[보류]`로 기록한다. |
| Franco Coren, Paolo Sterzai, “Radiometric correction in laser scanning”, *International Journal of Remote Sensing*, journal article, 2006, DOI [10.1080/01431160500217277](https://doi.org/10.1080/01431160500217277) | 제목과 서지정보가 laser scanning의 radiometric correction을 다룬다. | calibration/normalization은 raw/native intensity와 별도 stage로 추적하고, 보정되지 않은 native 값을 reflectivity와 동일한 물리량이라고 부르지 않는다. |
| Nathan Sanchiz-Viel, Estelle Bretagne, El Mustapha Mouaddib, Pascal Dassonvalle, “Radiometric correction of laser scanning intensity data applied for terrestrial laser scanning”, *ISPRS Journal of Photogrammetry and Remote Sensing* 172, journal article, 2021, DOI [10.1016/j.isprsjprs.2020.11.015](https://doi.org/10.1016/j.isprsjprs.2020.11.015) | 제목과 서지정보가 terrestrial laser scanning intensity 데이터의 radiometric correction 적용을 명시한다. | calibration coefficient/기준 타깃/정규화 절차는 별도 실험 계약으로 두고, 현재 `DefaultIntensity`를 calibrated reflectance로 표기하지 않는다. |
| Dario Carrea 외 5명, “Correction of terrestrial LiDAR intensity channel using Oren–Nayar reflectance model: An application to lithological differentiation”, *ISPRS Journal of Photogrammetry and Remote Sensing*, journal article, 2016, DOI [10.1016/j.isprsjprs.2015.12.004](https://doi.org/10.1016/j.isprsjprs.2015.12.004) | 제목과 서지정보가 Oren–Nayar reflectance model을 사용한 terrestrial LiDAR intensity channel 보정을 다룬다. | 재질/거칠기 모델은 프로젝트의 API-independent `MaterialModel` 후보일 뿐이다. 식·파라미터를 임의 채택하지 않고 `[보류]`로 두며 native intensity와 material reflectivity 입력을 분리한다. |
| Open Robotics, “msg/PointCloud2 Documentation”, ROS 2 `sensor_msgs` API 문서, 2020 문서 페이지, [stable URL](https://docs.ros2.org/latest/api/sensor_msgs/msg/PointCloud2.html) | 메시지는 `fields`가 binary point layout을 설명하고, header에 sensor acquisition time과 coordinate frame을 둔다. `intensity` 같은 추가 채널을 허용한다. | ROS2 검증은 `fields`의 이름·datatype·offset/point_step, header frame/stamp, width/height·row_step·data 크기와 유한 intensity를 함께 검사한다. 문서가 프로젝트 topic의 실제 준수를 보장한다고 주장하지 않는다. |

### 11.1 정제된 단계와 경계 [과거 제안 — 현재 결정으로 대체]

1. **관측값 분리 [계획]**: `RGL_FIELD_INTENSITY_F32` native 값, material reflectivity, `DefaultIntensity`를 서로 다른 provenance로 저장한다. native가 있으면 우선 사용하되 CPU가 다시 reflectivity/attenuation을 적용하지 않는다( native·CPU 이중 적용 금지).
2. **각도·거리 [계획]**: Kukko 자료가 입사각 효과를 다룬다는 사실만 채택한다. 거리/입사각 항의 수식·단위·계수는 calibration 자료와 실제 장면 측정 전까지 `[보류]`; 1차 target에는 attenuation을 넣지 않는다.
3. **fallback [계획]**: `valid native → material 입력(결합식 미정) → DefaultIntensity` 순서를 유지한다. native가 유한하지 않으면 invalid로 기록하고 다음 fallback으로 간다.
4. **정규화 [계획]**: Coren/Sanchiz-Viel의 radiometric-correction 주제에 따라 보정/정규화는 명시적 별도 stage와 버전 있는 계수로 둔다. 계수가 없으면 native 스케일을 그대로 내보내며 calibrated 단위를 주장하지 않는다.
5. **경계·단위 [계획]**: 거리 입력은 m, intensity는 RGL/native field 스케일, reflectivity는 `[0,1]` 후보로 기록한다. 최종 clamp 상한과 disabled 시 native 보존/zero 의미는 `[보류]`; finite 검사·음수 방지·non-hit zero는 테스트 불변식으로 남긴다.
6. **ROS2 [계획]**: PointCloud2 문서의 layout 계약을 기준으로 field schema와 frame/stamp/count를 raw message에서 확인한다. 이는 ROS transport 검증이지 물리 calibration 검증이 아니다.

반복 수·warm-up·장비·calibration target은 `Docs/EXPERIMENT_PROTOCOL.md`를 기준으로 하되, 실제 실행 ID와 원시 데이터가 없으므로 확정된 측정 결과로 기록하지 않는다. 본 절은 [계획] 설계 입력이며 구현·측정 완료를 뜻하지 않는다.
