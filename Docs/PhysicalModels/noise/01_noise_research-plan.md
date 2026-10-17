# Noise 물리 모듈 자료조사·초기 계획 [계획]

> 이 문서는 설계·구현의 입력인 초기 계획이다. 구현 완료, 통계 검증, 실센서 Sim-to-Real 검증 또는 성능 측정을 의미하지 않는다. 세부 개념·계약은 [`02_noise_core-concepts.md`](02_noise_core-concepts.md)를 함께 참조한다.

## 1. 목적과 범위

Noise는 다음 세 하위 모델을 하나의 물리 모듈로 관리한다.

1. **angular-ray 전처리**: raytrace 전에 센서-local ray 방향의 azimuth/elevation을 Gaussian 교란한다.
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
- 각 Gaussian sample은 `SensorId + CaptureSequence + LocalRayIndex + DivergenceSampleIndex + ModelTag`로 안정된 seed를 만든다. Actor 이름/등록 순서는 seed에 사용하지 않는다.
- angular-ray와 angular-hitpoint는 서로 대체하지 않고 독립 A/B 조건으로 비교한다. distance는 최종 radial distance와 방향 기반 XYZ를 함께 보정한다.

## 3. 후보 알고리즘과 데이터 계약

Gaussian 표준 정규변수 `z ~ N(0,1)`를 Box–Muller 또는 검증된 `FRandomStream` 기반으로 생성한다. angular-ray는 local 방향을 azimuth/elevation으로 변환해 `azimuth += μ + σ_h z_h`, `elevation += μ + σ_v z_v` 후 단위벡터로 재구성한다. angular-hitpoint는 hit position을 센서 원점 기준으로 동일한 축 회전해 XYZ와 distance를 동기화한다. distance는 `σ(d)=σ_base+σ_rise*d`, `d' = max(0,d+μ_d+σ(d)z_d)`와 `P'=O+d' * normalize(P-O)`를 후보로 한다. 정확한 축 순서와 경계 처리는 개념 문서의 계약을 따른다.

입력은 센서-local, 거리 m, 각도 degree(내부 계산 rad)다. RGL 변환·publish는 noise 처리 후에 한다. hit가 아니면 angular-hitpoint/distance는 identity이며 invalid hit를 새로 만들지 않는다. worker는 UObject를 읽지 않고 immutable snapshot만 사용한다. 설정은 Game Thread에서 복사하며 capture sequence와 ray metadata는 배열 compact 전후 불변으로 보존한다.

## 4. 위험과 비범위

- RGL native Gaussian RNG의 seed/분포 구현이 공개 계약과 다를 수 있어 bit-for-bit 일치는 가정하지 않는다.
- angular-hitpoint 후 XYZ만 고치고 distance를 남기면 field 불변식이 깨진다. 반대로 distance 후 방향을 잃으면 오차 위치가 바뀐다.
- compact/dual return에서 배열 위치를 센서로 추정하면 오매핑된다.
- 거리 보정으로 0 이하가 되는 hit, 수직 방향의 azimuth 특이점, 큰 각도 wrapping, NaN/inf 입력을 명시적으로 처리해야 한다.
- 후처리로 숨은 표면 또는 추가 return을 만들 수 없다. divergence와 return policy는 별도 모듈/계약이다.

## 5. 단계별 작업 계획

1. **계약 고정 [계획]**: 두 문서의 좌표, 단위, seed, 적용 stage와 zero/native/CPU baseline을 승인한다.
2. **순수 CPU reference [계획]**: 세 하위 모델을 snapshot 단위로 구현하고 hit/거리/XYZ/ray-index 불변식을 단위 테스트한다.
3. **통합 adapter [계획]**: Game Thread snapshot → worker CPU 전처리 → 공통 noise-free RGL raytrace → compact 후 worker 후처리 순서를 연결한다. 기존 native 경로는 비교 baseline으로 남긴다.
4. **A/B 검증 [계획]**: 동일 scene/pose/ray/capture에서 (A) zero, (B) 공통 native RGL noise, (C) 센서별 CPU noise를 비교한다. angular-ray와 angular-hitpoint는 별도 조건이다.
5. **통계·성능 기록 [계획]**: warm-up, 반복 수, 하드웨어/버전, 실행 ID와 원시 결과를 보존하고 평균만으로 결론 내리지 않는다.

## 6. 테스트와 A/B 조건

필수 테스트는 zero identity, 고정 seed 반복 동일성, seed/capture/ray 변경 영향, 평면 표적의 각도·거리 편향/분산, hit=false 보존, finite/거리 비음수, XYZ norm과 distance 일치, compact 후 `RGL_FIELD_RAY_IDX_U32` 재매핑, 독립/통합 출력 통계다. 경계 표적은 angular-ray가 표면 교차를 다시 계산하는지 확인하고 angular-hitpoint가 표면 밖으로 나갈 수 있음을 별도로 기록한다.

각 A/B는 같은 RGL/UE/GPU, scene, ray pattern, sensor pose, return mode, range, capture sequence를 사용한다. 결과에는 point count, ray index, XYZ, distance, timestamp/frame, CPU 전·후처리 및 graph 시간을 포함한다. 이 문서 작성 단계에서는 테스트나 측정을 실행하지 않았다.

## 7. 완료 기준과 누락 문서

완료는 (1) 세 하위 모델의 입출력·seed·stage가 구현과 일치하고, (2) zero/native/CPU baseline이 중복 적용되지 않으며, (3) 고정 seed와 모든 불변식 테스트가 통과하고, (4) 독립/통합 A/B 원시 데이터와 판정 기준이 보존되고, (5) 센서별 통계·성능 결과가 재현될 때만 `[검증]`으로 승격한다. 실센서 비교 전에는 Sim-to-Real 완료로 표시하지 않는다.

`Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`는 현재 작업 트리에서 찾지 못했다. 따라서 구현 현황·스레드 세부·실험 측정값을 해당 문서에서 인용하거나 추정하지 않고, 위 사실은 실제 소스/설정과 존재하는 문서에 한정한다.

## 8. 출처

- 프로젝트 규칙: `AGENTS.md` (접근일 2026-10-17).
- `Docs/PROJECT_ROADMAP.md`, `Docs/RGL_Multi_Lidar_Initial_Testbed.md`, `Docs/RGL_LIDAR_SENSOR_COMPONENT.md` (접근일 2026-10-17).
- `Config/DefaultRGLUnified.ini`, `Plugins/RGLUnreal/Source/RGLUnreal/Public/{RGLPhysicalFeatureTypes.h,RGLNoisePreprocessor.h}`, 관련 `Private/RGLidarSensorComponent.cpp`, `Private/RGLUnifiedLidarSubsystem.cpp` (접근일 2026-10-17).
- RGL API 선언: `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h`, Gaussian node 선언부 (접근일 2026-10-17).
- 공식 RGL 문서: https://github.com/RobotecAI/RobotecGPULidar/blob/main/docs/GaussianNoise.md (접근일 2026-10-17), “Supported noise types”, “Ray-based angular noise”, “Hitpoint-based angular noise”, “Distance noise” 절.
