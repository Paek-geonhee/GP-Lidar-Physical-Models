# Intensity 핵심 개념 및 설계 입력

**[공통 시각화 규약 — 2026-10-27, 신규 실행별 적용]** 무렌더링 실제 PIE에서 개별 RGL·통합 RGL·통합 전처리 3케이스×4센서의 유효성을 먼저 확인하고, 같은 profile을 10센서 실제 씬으로 확대해 시각 자료를 확보한다. live ROS 2 수신 확인 후 RViz2를 직접 구독하며 replay하지 않는다. [공통 규약 §10](../../PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [실험 프로토콜 §3.5](../../EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)의 실행/산출물·게이트를 따르며 기존 stage/test 상태는 이 문서 추가로 변경하지 않는다.

2026-10-25 사용자 결정 추가: 이번 모델은 재질/texture 입력을 제외하고 센서 `DefaultIntensity`에서 시작한다. 별도 지시 전에는 entity texture가 있어도 무시한다. native RGL은 비교용이며, 경로 비교 fixture도 texture 없는 조건을 사용해야 한다. angle은 RGL 입사각(rad, 0=수직)이고 공개 RGL GPU source의 각도 항 `cos(theta)=abs(n·r)`를 따른다. 거리 항은 `f_d(d)=(1m/d)^2`이며 1m 미만 증폭을 허용하고 `MinimumRangeMeters`를 양수 분모 하한으로 쓴다. 직접 거리 감쇠는 RGL intensity 계산에 없어 이 항은 별도 프로젝트 확장이다. Noise 전 raytrace 물리 이동 거리를 쓰고 Noise는 보고 거리를 바꾼다. Intensity 평가가 Noise 후이므로 원거리 필드 보존 계약이 필요하다. component 기본 min range는 0.1m이나 metadata는 0도 허용해 positive validation과 snapshot 연결이 미정이다. [S0 기록과 질문 결정표](stage-records/INT-S0.md)를 따른다.

2026-10-25: [S0 정적 조사·질문 결정표](stage-records/INT-S0.md)에 실제 소스와 사용자 결정을 기록했다. 자체 물리 모델의 현재 수식 초안은 §2를 따른다. Noise·Divergence 완료 후 결합 검증하며, off/invalid 계약, Strongest score와 최종값의 시점, fixed RGL/DLL과의 실제 호환성은 아직 미완료다.

상태: **[계획]**. 이 문서는 완료된 구현이나 측정 보고서가 아니라, `01_intensity_research-plan.md`와 함께 후속 설계·구현에 필요한 계약을 고정하는 요약이다.

## 공통 경로 선택·비교 계약 [계획] — 2026-10-24

Intensity 전처리기를 개발·검증할 때 Noise·Divergence/return는 기존 RGL API로 적용한다. 제안 선택 플래그 `bUseIntensityPreprocessor`는 특성 자체가 활성일 때 `false=RGL API`, `true=CPU 전처리기`를 뜻하며, 물리 특성의 활성/비활성과 분리한다. 전처리기는 문서의 전·후처리 전체를 포함하며 적용 stage를 바꾸지 않는다. 현재 설정·실행 구현이 있다는 뜻은 아니다.

API 기준선과 이 플래그만 전환한 조건의 정확도·성능 비교를 필수로 수행하고, 다른 특성의 API 설정은 고정한다. 동일 특성의 native/CPU 효과만 상호 배타적이며 서로 다른 특성의 병용은 허용한다. `FeaturePath`는 특성별로 기록하도록 확장할 계획이다. 복수 전처리기 조합과 동일 CPU 모델의 독립/통합 비교는 별도 조건으로 둔다.

플래그·snapshot·중립화·지원 불가 조합은 [공통 구현 계획 §5.1–5.2](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), 비교 행렬·측정·판정은 [실험 프로토콜 §2.3](../../EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다. 이 계약을 기존 계약/handoff·통합·A/B 단계에 반영하며, 미지원 조합은 사유와 함께 보류하고 다른 특성을 임의로 끄거나 CPU로 대체하지 않는다. 감쇠 확장은 기존 보류 범위를 유지한다.

**[추가·수정 — 공통 B 구조]** 센서별 CaptureSequence·측정 이력은 World 센서 관리자가 보관·발급하고, 개별 센서와 통합 연산 subsystem은 공통 요청 정보를 사용한다. 전체 센서 등록과 통합 참여 목록을 분리하며 busy 판정 전 번호 발급, snapshot/result의 관리 ID·실험 키·sequence 전달, 안전한 담당 전환·공유 Scene 수명 검증을 추가한다. 기존 연산·ray 재분배·publisher는 유지한다. 정확한 변경 표와 순서는 [공통 구현 계획 §1.6](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따르며 main 소유 구현 과제다. 이 설계 확정으로 현재 stage/test 상태를 승격하지 않는다.

## 1. 계약과 적용 위치

Intensity는 Noise·Divergence와 독립된 모듈이다. 초기 pipeline은 `raytrace/return 후보 확정 → compact → Noise 후처리 → Intensity → sensor-local 변환·publish`이다. 현재 native 경로는 비교 기준선이며 CPU 경로와 동시에 적용하지 않는다.

입력 스냅샷(제안):

- `bIsHit`, `DistanceMeters`(m), `SensorId`, `LocalRayIndex`, `CaptureSequence`, `RGL_FIELD_RAY_IDX_U32`.
- `FRGLIntensityInput`: `bHasNativeIntensity`, `NativeIntensity`, `Reflectivity`.
- 센서별 immutable 설정: `bEnabled`, `DefaultIntensity`, `ReflectivityAlpha`; attenuation은 기본 0이며 별도 opt-in.

출력: 유효 hit마다 유한한 scalar intensity를 `FRGLPhysicalHit::Intensity`와 기존 `RGL_FIELD_INTENSITY_F32`에 기록한다. PointCloud2의 기존 `x,y,z,intensity`, topic/frame, point count, sensor 분리 계약은 유지한다. non-hit는 compact 전에는 zero/identity로 다루되 publish 대상이 아니다.

Game Thread는 UObject/entity 조회와 설정 snapshot을 담당하고 worker는 복사된 값만 읽는다. 단, 현재 Intensity 계약은 material/texture를 조회·전달하지 않는다. compact 이후 배열 위치로 센서를 추정하지 않고 ray index와 capture metadata를 사용한다. 좌표 단위는 거리 m, sensor-local 기준은 UE X-forward/Y-right/Z-up이며 RGL 변환은 adapter 경계다.

## 2. 결정적 모델 의사코드 (제안)

```text
Apply(hit, settings, traceDistanceMeters, incidentAngleRadians):
  if not hit.bIsHit:
      hit.Intensity = 0
      return
  if not settings.bEnabled:
      preserveInputOrNativeIntensity(hit)
      return

  # Entity intensity texture / Reflectivity는 별도 지시 전까지 읽지 않는다.
  d = max(traceDistanceMeters, settings.MinimumRangeMeters)
  value = settings.DefaultIntensity
       * cos(incidentAngleRadians)
       * (1m / d)^2
  hit.Intensity = value
```

위 식은 사용자 선택을 반영한 계획 단계 계약이다. 입사각 항 `cos(theta)`는 RGL 공개 GPU 로직과 같게 두고, 거리 역제곱 항은 RGL native intensity에 없는 자체 확장이다. 거리는 Noise 전 raytrace 거리이며 Noise 후처리까지 별도 metadata로 보존해야 한다. texture가 없는 fixture에서 native RGL의 `DefaultIntensity × cos(theta)`와 CPU 결과를 비교하면 거리 1m에서 각도 동작 비교가 가능하다. minimum range의 positive validation, non-finite input 처리, 출력 상한/clamp 및 native disabled 시 preservation 세부는 S1에서 확정한다.

## 3. 기본값과 native 비교 경계

CPU 경로는 sensor snapshot의 `DefaultIntensity`만 사용한다. Entity texture와 `Reflectivity`는 별도 지시 전까지 무시하며, 기존 native intensity를 CPU 계산의 입력으로 사용하지 않는다. native 경로는 비교 기준이다. RGL은 entity texture가 설정된 경우 texture 값을 쓸 수 있으므로, native와 CPU를 수치 비교할 fixture에서는 intensity texture를 지정하지 않아야 한다.

RGL 근거: 고정 번들 `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h`는 `RGL_FIELD_INTENSITY_F32`의 texture·입사각 의존성을 설명하고, texture가 없으면 `rgl_node_raytrace_configure_default_intensity` 값이 사용된다고 명시한다. `ReflectivityAlpha`는 `REFLECTIVITY_F32` 계산용이며 이번 CPU Intensity 식에는 포함하지 않는다. 공개 RGL GPU source에서 확인한 입사각 cosine은 pinned GPU implementation과 DLL에서 별도 검증 전까지 호환 후보로 취급한다.

## 4. 불변식과 identity

- `DefaultIntensity`, `ReflectivityAlpha`, attenuation coefficient는 음수 입력을 허용하지 않는 후보 계약(현재 native 호출은 `Max(0)` 사용)이다.
- intensity는 NaN/Inf가 아니며 기본 모델에서는 음수가 아니다.
- zero/default identity: 모듈 off 및 attenuation 0은 입력 좌표·거리·ray index·point count를 변경하지 않는다. native 기준선과 CPU 경로는 같은 field를 중복 보정하지 않는다.
- 동일 snapshot, 동일 입력, 동일 capture metadata는 실행 순서와 worker 분할에 관계없이 같은 결과를 낸다. Intensity 자체에는 난수를 사용하지 않는다.
- range attenuation은 거리 Noise나 Divergence를 대신하지 않고 별도 opt-in일 때만 실행한다. 실제 감쇠식·단위는 이 문서에서 미결정이다.
- dual return에서는 같은 ray index가 여러 번 나올 수 있으므로 hit/return 레코드별 intensity를 유지한다.

## 5. 메타데이터·thread 경계

센서/광선 식별은 `SensorId + CaptureSequence + LocalRayIndex`와 native `RGL_FIELD_RAY_IDX_U32`를 함께 보존한다. Game Thread가 만든 settings와 Noise 전 trace distance snapshot을 worker로 값 복사만 전달한다. UObject를 worker에서 조회하지 않으며, graph 실행·scene 수명·pending capture 정리는 Unified subsystem의 기존 비동기 계약을 따른다. Intensity 계산 후 sensor-local 좌표 변환과 ROS publish에 같은 scalar를 전달한다.

## 6. 테스트 matrix (계획)

| 조건 | 입력 | 기대 판정 |
|---|---|---|
| zero/off | hit + 입력/native/default | geometry·보고 거리 불변, off는 입력/native intensity 보존 |
| texture 제외 | texture 유무가 다른 entity, 동일 sensor DefaultIntensity | CPU 경로 출력은 texture 유무에 영향받지 않음 |
| native 비교 | texture 없는 fixture, 1m, 여러 입사각 | RGL native와 CPU `DefaultIntensity × cos(theta)`의 angle behavior 비교 |
| range | 동일 각도·DefaultIntensity, pre-Noise trace 거리 0.5/1/2m | 거리 항만 적용할 때 정규화 역제곱 비율 확인; 1m 미만 증폭 허용 |
| Noise timing | 같은 pre-Noise trace distance, 다른 post-Noise reported distance | Intensity는 같고 보고 distance만 Noise 결과 유지 |
| invalid | NaN/Inf/음수/비hit | finite·clamp·zero 규칙은 S1에서 정한 뒤 검증 |
| mapping | 2+ 센서, compact/dual return | ray index로 sensor 복원, intensity 누수 없음 |
| A/B | independent vs unified 동일 rays | field 값·point count·metadata 정합 |
| ROS2 | single/per-sensor topic | x/y/z/intensity schema, frame/topic/count 확인 |

테스트는 (a) texture가 설정돼도 무시되는 CPU fixture, (b) native 비교용 texture-free fixture, (c) 입사각 및 Noise 전 거리 조합, (d) 경계·비hit 장면을 사용한다. 반복·warm-up·하드웨어는 현재 `Docs/EXPERIMENT_PROTOCOL.md`를 따른다. 실행 ID와 원시 데이터는 아직 없다.

## 7. 미결정 사항

- (별도 사용자 지시가 있기 전까지) Unreal material/texture 입력은 비범위다.
- fixed RGL commit/GPU implementation/DLL의 입사각 계산 수치 일치 여부와 output clamp 정책.
- disabled 시 native 보존과 완전 zero 중 최종 의미.
- attenuation을 언제 별도 모듈/실험으로 승인할지.
- native field와 CPU field의 정확한 byte/ROS encoding 및 material별 측정 기준.
- 현재 공통 기준 문서와 실제 CPU adapter 간 field·unit handshake 및 publisher 경계.

## 8. 후속 구현에서 허용되는 표면

설계 승인 후 최소 변경 표면은 다음으로 제한한다.

- `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLIntensityPreprocessor.h` 및 대응 `Private/RGLIntensityPreprocessor.cpp`의 순수 계산 함수.
- `Public/RGLPhysicalFeatureTypes.h`의 입력/설정/출력 계약(필요할 때만).
- `Public/RGLUnifiedLidarSettings.h`, `RGLUnifiedLidarSubsystem.h/.cpp`, `RGLidarSensorComponent.h/.cpp`의 설정 snapshot 및 pipeline adapter.
- intensity 관련 기존 Unreal Automation 테스트와 ROS2 field 검증 테스트.
- `Config/DefaultRGLUnified.ini`는 승인된 기본값 변경이 있을 때만 동기화한다.

이 작업에서는 위 표면을 수정하지 않았다. native DLL, ThirdParty 고정 헤더, Content/assets, AGENTS.md, 공통 설정과 생성물을 변경 대상에 포함하지 않는다.

## 9. 근거 및 추적성

따라서 본 문서의 모든 알고리즘·결합식·측정값은 [계획] 또는 [보류]이며 구현/검증 완료를 주장하지 않는다.

## 10. [계획] 추가 조사 — 근거 기반 정제와 인용 map

다음 자료는 2026-10-17(Asia/Seoul)에 실제 DOI landing page 또는 ROS 문서 페이지를 열어 서지정보와 제목을 확인했다. 아래는 source fact와 프로젝트 제안을 분리한 설계 입력이며, 구현·측정 결과가 아니다. 상세 요약은 `03_intensity_literature-summary.md`를 참조한다.

### 10.1 source fact → 제안 contract

- **입사각:** Kukko, Kaasalainen, Litkey, “Effect of incidence angle on laser scanner intensity and surface data”, *Applied Optics* 47(7), 2008, DOI `10.1364/ao.47.000986`는 제목 그대로 입사각과 laser-scanner intensity의 관계를 연구한다. **제안:** `cos(theta)` 등 특정 식을 채택하지 않고, 법선·광선이 함께 검증된 경우에만 별도 opt-in 항으로 확장한다. native intensity에 자동 재적용하지 않는다.
- **Radiometric correction:** Coren & Sterzai, “Radiometric correction in laser scanning”, *International Journal of Remote Sensing*, 2006, DOI `10.1080/01431160500217277`, 및 Sanchiz-Viel 외, “Radiometric correction of laser scanning intensity data applied for terrestrial laser scanning”, *ISPRS Journal of Photogrammetry and Remote Sensing* 172, 2021, DOI `10.1016/j.isprsjprs.2020.11.015`는 각각 laser-scanning intensity radiometric correction을 제목과 연구 범위로 명시한다. **제안:** calibration/normalization은 raw/native field와 provenance가 다른 별도 stage로 두며 계수·target·단위를 측정 전에는 확정하지 않는다.
- **재질 반응:** Carrea 외, “Correction of terrestrial LiDAR intensity channel using Oren–Nayar reflectance model: An application to lithological differentiation”, *ISPRS Journal of Photogrammetry and Remote Sensing*, 2016, DOI `10.1016/j.isprsjprs.2015.12.004`는 Oren–Nayar reflectance model 기반 보정을 다룬다. **제안:** 프로젝트 `MaterialModel`은 후보로만 남기고 reflectivity/alpha 결합식을 보류한다. `RGL_FIELD_REFLECTIVITY_F32`(material scalar)와 native intensity(texture·angle 의존 가능)를 같은 입력으로 취급하지 않는다.
- **ROS2 layout:** Open Robotics, “msg/PointCloud2 Documentation”, `sensor_msgs` API 문서, 2020 문서 페이지, `https://docs.ros2.org/latest/api/sensor_msgs/msg/PointCloud2.html`는 `fields`가 binary layout을 기술하고 header가 timestamp/frame을 제공하며 intensity 같은 채널을 허용한다고 설명한다. **제안:** ROS 검증은 field name/datatype/offset/point_step, frame·stamp, count/row_step/data 크기 및 finite 값을 raw message에서 확인한다.

### 10.2 이전 provisional model [대체됨]

```text
if !hit: 0
else if !enabled: identity(native 값 보존 또는 zero는 [보류])
else if hasNative && finite(native): native                 # source provenance 유지
else if finite(reflectivity): MaterialModel(default, alpha, reflectivity)  # 식 [보류]
else: max(default, 0)
```

이 식은 사용자 결정 전의 초안으로 현재 계약이 아니다. 현재 선택한 식과 texture 제외 정책은 §2와 §3을 따른다. 문헌의 한계와 calibration 근거는 여전히 별도로 검토한다.

### 10.3 citation map 및 테스트 불변식 [계획]

| 정제 항목 | 인용 | 검증할 불변식 |
|---|---|---|
| native vs material 분리 | RGL 로컬 `core.h`; Carrea 2016 | native 유효 시 default/material 변화가 값에 영향 없음; native/CPU 이중 적용 없음 |
| 입사각·거리 경계 | Kukko 2008; Coren 2006 | attenuation/angle off에서 거리·각도 변화가 intensity를 바꾸지 않음; opt-in은 별도 provenance |
| calibration/normalization | Sanchiz-Viel 2021 | 계수 없는 실행은 calibrated 단위를 주장하지 않음; calibration version 누락 시 `[보류]` |
| finite/clamp/단위 | 위 문헌은 물리 맥락만 제공 | m 입력, finite 출력, non-hit zero, 음수 clamp; 상한은 측정 전 `[보류]` |
| ROS2 field | Open Robotics PointCloud2 문서 | `x,y,z,intensity` schema·datatype·offset·frame/stamp·count가 실제 메시지와 일치 |

공통 기준 문서 `Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`는 현재 worktree에 동기화되어 있다. 위 불변식은 여전히 실행 결과가 아닌 후속 테스트 계약이며, 이 문서와 `01_intensity_research-plan.md`의 `[계획]` 상태를 유지한다.
