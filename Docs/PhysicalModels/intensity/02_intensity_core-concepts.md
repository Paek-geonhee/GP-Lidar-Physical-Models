# Intensity 핵심 개념 및 설계 입력

상태: **[계획]**. 이 문서는 완료된 구현이나 측정 보고서가 아니라, `01_intensity_research-plan.md`와 함께 후속 설계·구현에 필요한 계약을 고정하는 요약이다.

## 1. 계약과 적용 위치

Intensity는 Noise·Divergence와 독립된 모듈이다. 초기 pipeline은 `raytrace/return 후보 확정 → compact → Noise 후처리 → Intensity → sensor-local 변환·publish`이다. 현재 native 경로는 비교 기준선이며 CPU 경로와 동시에 적용하지 않는다.

입력 스냅샷(제안):

- `bIsHit`, `DistanceMeters`(m), `SensorId`, `LocalRayIndex`, `CaptureSequence`, `RGL_FIELD_RAY_IDX_U32`.
- `FRGLIntensityInput`: `bHasNativeIntensity`, `NativeIntensity`, `Reflectivity`.
- 센서별 immutable 설정: `bEnabled`, `DefaultIntensity`, `ReflectivityAlpha`; attenuation은 기본 0이며 별도 opt-in.

출력: 유효 hit마다 유한한 scalar intensity를 `FRGLPhysicalHit::Intensity`와 기존 `RGL_FIELD_INTENSITY_F32`에 기록한다. PointCloud2의 기존 `x,y,z,intensity`, topic/frame, point count, sensor 분리 계약은 유지한다. non-hit는 compact 전에는 zero/identity로 다루되 publish 대상이 아니다.

Game Thread는 UObject/material/entity 조회와 설정 snapshot을 담당하고 worker는 복사된 값만 읽는다. compact 이후 배열 위치로 센서를 추정하지 않고 ray index와 capture metadata를 사용한다. 좌표 단위는 거리 m, sensor-local 기준은 UE X-forward/Y-right/Z-up이며 RGL 변환은 adapter 경계다.

## 2. 결정적 모델 의사코드 (제안)

```text
Apply(hit, input, settings):
  if not hit.bIsHit:
      hit.Intensity = 0
      return
  if not settings.bEnabled:
      hit.Intensity = input.bHasNativeIntensity ? input.NativeIntensity : hit.Intensity
      return

  if input.bHasNativeIntensity and finite(input.NativeIntensity):
      value = input.NativeIntensity                 # native/entity 우선
  else if finite(input.Reflectivity):
      value = MaterialModel(settings.DefaultIntensity,
                            settings.ReflectivityAlpha,
                            clamp(input.Reflectivity, 0, 1))
  else:
      value = settings.DefaultIntensity              # fallback

  value = finite(value) ? max(value, 0) : max(settings.DefaultIntensity, 0)
  if settings.RangeAttenuationPerMeter != 0:         # 별도 opt-in, 1차 제외
      value = ApplyDocumentedAttenuation(value, hit.DistanceMeters)
  hit.Intensity = value
```

`MaterialModel`의 정확한 결합식은 아직 결정하지 않는다. 로컬 API는 reflectivity를 material scalar, alpha를 RGL hit-point 계산 상수로 설명하지만 프로젝트의 material 입력 스케일과 결합식 측정은 없다. 따라서 위 의사코드는 우선순위와 경계만 고정한 설계 골격이며, 임의의 곱셈식을 구현 완료로 간주하지 않는다. disabled 상태의 native 보존은 native 기준선과 CPU off를 비교하기 위한 선택안이며 최종 semantics는 계약 승인 시 확정한다.

## 3. 기본값·native·material 우선순위

1. 유효 native/entity intensity.
2. native가 없을 때 유효 material reflectivity 기반 값.
3. 둘 다 없을 때 `DefaultIntensity`.

RGL 근거: `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h`의 `RGL_FIELD_INTENSITY_F32` 설명은 intensity texture와 입사각을, `RGL_FIELD_REFLECTIVITY_F32` 설명은 hit material scalar를 명시한다. 같은 파일의 `rgl_entity_set_intensity_texture`, `rgl_node_raytrace_configure_default_intensity`, `..._reflectivity_alpha` 선언은 texture fallback·default·alpha API 경계를 보여준다. Unreal 현재 경로는 `Private/RGLUnifiedLidarSubsystem.cpp`에서 두 configure API를 호출하고 intensity field를 yield한다. `Config/DefaultRGLUnified.ini`의 현재 값은 100.0/0.1이다.

## 4. 불변식과 identity

- `DefaultIntensity`, `ReflectivityAlpha`, attenuation coefficient는 음수 입력을 허용하지 않는 후보 계약(현재 native 호출은 `Max(0)` 사용)이다.
- intensity는 NaN/Inf가 아니며 기본 모델에서는 음수가 아니다.
- zero/default identity: 모듈 off 및 attenuation 0은 입력 좌표·거리·ray index·point count를 변경하지 않는다. native 기준선과 CPU 경로는 같은 field를 중복 보정하지 않는다.
- 동일 snapshot, 동일 입력, 동일 capture metadata는 실행 순서와 worker 분할에 관계없이 같은 결과를 낸다. Intensity 자체에는 난수를 사용하지 않는다.
- range attenuation은 거리 Noise나 Divergence를 대신하지 않고 별도 opt-in일 때만 실행한다. 실제 감쇠식·단위는 이 문서에서 미결정이다.
- dual return에서는 같은 ray index가 여러 번 나올 수 있으므로 hit/return 레코드별 intensity를 유지한다.

## 5. 메타데이터·thread 경계

센서/광선 식별은 `SensorId + CaptureSequence + LocalRayIndex`와 native `RGL_FIELD_RAY_IDX_U32`를 함께 보존한다. Game Thread가 만든 material/entity scalar snapshot은 worker로 값 복사만 전달한다. UObject를 worker에서 조회하지 않으며, graph 실행·scene 수명·pending capture 정리는 Unified subsystem의 기존 비동기 계약을 따른다. Intensity 계산 후 sensor-local 좌표 변환과 ROS publish에 같은 scalar를 전달한다.

## 6. 테스트 matrix (계획)

| 조건 | 입력 | 기대 판정 |
|---|---|---|
| zero/off | hit + native/material/default | 좌표·거리·metadata 불변, 정의된 identity |
| native | valid native + 다른 default | native 우선, default 무영향 |
| material | native 없음 + reflectivity 0/1/중간 | 선택한 MaterialModel의 단조성·범위 기록 |
| fallback | native/material 없음 | DefaultIntensity와 일치 |
| invalid | NaN/Inf/음수/비hit | finite·clamp·zero 규칙 준수 |
| range | 거리 다른 동일 재질 | attenuation off에서는 동일, opt-in은 별도 식 검증 |
| mapping | 2+ 센서, compact/dual return | ray index로 sensor 복원, intensity 누수 없음 |
| A/B | independent vs unified 동일 rays | field 값·point count·metadata 정합 |
| ROS2 | single/per-sensor topic | x/y/z/intensity schema, frame/topic/count 확인 |

테스트는 (a) 평면 fallback, (b) 다른 material/texture, (c) 거리 차이, (d) 경계·비hit 장면을 사용한다. 실제 실행 ID, 반복·warm-up·하드웨어는 누락된 `Docs/EXPERIMENT_PROTOCOL.md` 복구 후 정한다.

## 7. 미결정 사항

- Unreal material/texture를 RGL intensity texture 또는 reflectivity로 변환하는 입력 경로.
- `MaterialModel`의 수식과 reflectivity/alpha 스케일, intensity 상한.
- disabled 시 native 보존과 완전 zero 중 최종 의미.
- attenuation을 언제 별도 모듈/실험으로 승인할지.
- native field와 CPU field의 정확한 byte/ROS encoding 및 material별 측정 기준.
- 누락된 `PROJECT_STATUS`, `SENSOR_MODEL_IMPLEMENTATION_PLAN`, `EXPERIMENT_PROTOCOL`의 권위 내용.

## 8. 후속 구현에서 허용되는 표면

설계 승인 후 최소 변경 표면은 다음으로 제한한다.

- `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLIntensityPreprocessor.h` 및 대응 `Private/RGLIntensityPreprocessor.cpp`의 순수 계산 함수.
- `Public/RGLPhysicalFeatureTypes.h`의 입력/설정/출력 계약(필요할 때만).
- `Public/RGLUnifiedLidarSettings.h`, `RGLUnifiedLidarSubsystem.h/.cpp`, `RGLidarSensorComponent.h/.cpp`의 설정 snapshot 및 pipeline adapter.
- intensity 관련 기존 Unreal Automation 테스트와 ROS2 field 검증 테스트.
- `Config/DefaultRGLUnified.ini`는 승인된 기본값 변경이 있을 때만 동기화한다.

이 작업에서는 위 표면을 수정하지 않았다. native DLL, ThirdParty 고정 헤더, Content/assets, AGENTS.md, 공통 설정과 생성물을 변경 대상에 포함하지 않는다.

## 9. 근거 및 추적성

주요 근거는 `01_intensity_research-plan.md`, `AGENTS.md`의 물리 모듈 규약, `Docs/RGL_LIDAR_SENSOR_COMPONENT.md`, `Docs/RGL_Multi_Lidar_Initial_Testbed.md`, `Docs/PROJECT_ROADMAP.md`, `Config/DefaultRGLUnified.ini`, 로컬 `rgl/api/core.h`, `RGLPhysicalFeatureTypes.h`, Unified subsystem 코드와 관련 테스트다. 공식 외부 URL은 2026-10-17 조회가 404여서 인용하지 않았다. 따라서 본 문서의 모든 알고리즘·결합식·측정값은 [계획] 또는 [보류]이며 구현/검증 완료를 주장하지 않는다.
