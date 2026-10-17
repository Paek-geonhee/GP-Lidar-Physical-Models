# 센서 특성 모델 구현 계획

- 상태: [계획]
- 목적: 통합 RGL raytrace에서 센서별 Noise, Divergence, Intensity 특성을 보존하기 위한 데이터·좌표·스레드 계약을 고정한다.
- 범위: Noise의 angular-ray·angular-hitpoint·distance, Divergence sample/candidate, Intensity 평가와 독립·통합 실행 연결
- 비범위: CUDA kernel, RGL fork, 새로운 native DLL, 실제 센서 calibration

현재 구현과 계획을 구분한다. 현재 통합 경로는 센서별 ray pattern·pose·range를 결합하지만 물리 특성 파라미터는 subsystem 전역 설정을 사용한다. 아래 계약을 실제 통합 경로에 연결하기 전에는 센서별 특성 보존을 완료로 판정하지 않는다.

## 1. 공통 데이터 계약

### 1.1 Ray

현재 소스의 `FRGLPhysicalRay`를 CPU 전처리 경계의 기준 타입으로 사용한다.

| 필드 | 단위·좌표 | 소유권 |
|---|---|---|
| `OriginSensorLocal` | 센서 local UE 좌표, cm 규칙은 변환 경계에서 명시 | capture snapshot 값 |
| `DirectionSensorLocal` | 센서 local 단위 방향 | capture snapshot 값 |
| `MinimumRangeMeters`, `MaximumRangeMeters` | m | 센서 설정의 복사본 |
| `SensorId` | 안정된 실험 센서 ID | capture 불변 메타데이터 |
| `LocalRayIndex` | 센서 내부 원래 ray index | capture 불변 메타데이터 |
| `CaptureSequence` | capture 단조 증가 식별자 | capture 불변 메타데이터 |
| `DivergenceSampleIndex` | 원래 ray는 0, 보조 sample은 고유 index | sample 메타데이터 |

### 1.2 Hit

현재 소스의 `FRGLPhysicalHit`를 hitpoint 후처리와 Intensity 입력의 기준 타입으로 사용한다. `PositionSensorLocal`, `DistanceMeters`, `DirectionSensorLocal`, `SensorId`, `LocalRayIndex`, `CaptureSequence`, `DivergenceSampleIndex`는 함께 갱신·보존한다.

거리 보정 후 `DistanceMeters`와 `PositionSensorLocal`은 같은 ray 방향 기준으로 일치해야 한다. hit가 아닌 항목은 물리 후처리 대상에서 제외한다.

### 1.3 UObject와 worker 경계

- [구현] UObject 조회, 설정 읽기, component pose snapshot은 Game Thread에서 수행한다.
- [계획] worker에는 값과 배열의 복사본만 전달한다. worker가 UObject를 직접 조회하지 않는다.
- [구현] 독립 비동기 실행은 pending 작업 하나만 허용하며 새 요청은 DropNewest로 버린다.
- [주의] 기본 Scene은 process-global이므로 센서별 lock만으로 Scene 갱신·실행·해제의 순서가 보장된다고 가정하지 않는다.
- [계획] graph 변경·파괴, 센서 해제, World 종료 전에 pending 작업을 정리하고 Scene 수명을 확인한다.

## 2. 좌표와 단위 계약

- Unreal 입력은 cm·왼손 좌표다.
- RGL raytrace 입력은 m·오른손 좌표다.
- 좌표 변환은 `FRGLCoordinateConverter` 하나를 사용하며 Y 부호 반전을 포함한다.
- 센서 원점을 월드 원점으로 대체하지 않는다.
- angular-ray noise는 센서 local 방향에서 적용한 뒤 World pose를 적용한다.
- angular-hitpoint와 distance 후처리는 hit compact 이후, publish 전 센서 local 좌표 경계에서 적용한다.
- 거리 보정은 ray 방향을 유지하며 XYZ와 거리 필드를 함께 갱신한다.

## 3. 처리 순서

고정 순서:

```text
Noise(angular-ray 전처리)
  → Divergence sample/ray 생성 및 raytrace
  → hit compact 및 candidate 선택
  → Noise(angular-hitpoint, distance 후처리)
  → Intensity 평가
  → sensor-local 변환 및 publish
```

현재 native 독립 graph는 angular noise → raytrace → compact → distance noise → transform → format/publish를 사용한다. 현재 CPU 참조 전처리기는 이 graph에 연결되지 않았으므로, 연결 시 native noise와 CPU noise가 중복되지 않는 조건을 별도로 검증한다.

## 4. 모듈별 계약

### 4.1 Noise

- [구현] `FRGLNoisePreprocessSettings`가 angular mean/stddev와 거리 mean/base/rise를 보유한다.
- [구현] `FRGLNoisePreprocessor`가 angular-ray, angular-hitpoint, distance API를 제공한다.
- [계획] angular-ray 키는 `SensorId + CaptureSequence + LocalRayIndex + angular-ray`를 포함한다.
- [계획] hitpoint와 distance는 동일 hit의 ray index·capture metadata를 유지한다.
- [계획] zero-noise는 입력 identity, native는 공통 RGL 설정, CPU는 센서별 설정으로 분리한다.

### 4.2 Divergence

- [구현] `FRGLDivergencePreprocessSettings`와 `FRGLDivergencePreprocessor`가 footprint와 보조 sample 메타데이터를 표현한다.
- [계획] 보조 ray는 실제 교차 후보를 수집하기 위해 raytrace 입력으로 생성한다. 하나의 hit를 후처리해 숨은 표면을 만들지 않는다.
- [계획] `SensorId`, 원래 `LocalRayIndex`, `DivergenceSampleIndex`를 후보에 보존한다.
- [계획] return mode는 후보 수집 뒤 적용하며, compact 이후에는 `RGL_FIELD_RAY_IDX_U32`와 capture metadata로 원래 센서를 복원한다.
- [보류] 현재 통합 경로의 센서별 divergence 후보 생성·선택·재매핑은 구현되지 않았다.

### 4.3 Intensity

- [구현] `FRGLIntensityInput`과 `FRGLIntensityPreprocessSettings`가 native intensity, reflectivity와 기본값을 표현한다.
- [계획] 후보 선택과 거리·reflectivity 확정 뒤 intensity를 평가한다.
- [계획] PointCloud와 ROS 2 `intensity` field에 동일한 값을 전달한다.
- [보류] 센서별 CPU intensity 경로와 material/entity 입력 우선순위는 실행 경로에 연결되지 않았다.

## 5. 실행 모드와 기준선

| 기준선 | 처리 특성 | 용도 |
|---|---|---|
| zero | Noise/Divergence/CPU 특성 비활성 또는 identity | 입력 보존·좌표 계약 |
| native | 공통 RGL native node 설정 | 기존 독립 graph 기준 |
| CPU | 센서별 CPU 전·후처리 | 통합 경로 특성 보존 후보 |

각 기준선은 독립 실행과 통합 실행에서 같은 Scene, pose, ray pattern, range, capture sequence를 사용한다. 같은 출력에 native와 CPU 특성을 중복 적용하지 않는다.

## 6. 완료 조건

- [계획] zero-noise identity와 좌표 변환 자동 테스트 통과
- [계획] 센서별 고정 seed 반복 결과 일치
- [계획] 평면·경계 표적에서 angular 및 distance 오차 통계 확인
- [계획] divergence sample 배수와 후보 공간 분포 확인
- [계획] intensity 기본값·reflectivity별 field 확인
- [계획] 독립/native와 통합/CPU의 정확도 A/B 및 성능 원시 데이터 보존
- [보류] 실제 센서 calibration 전에는 실세계 정확도 완료 판정 금지

## 7. 근거와 남은 결정

근거 파일:

- `AGENTS.md`
- `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h`
- `RGLNoisePreprocessor.h`, `RGLDivergencePreprocessor.h`, `RGLIntensityPreprocessor.h`
- `RGLidarSensorComponent.cpp`
- `RGLUnifiedLidarSubsystem.cpp`
- `Config/DefaultRGLUnified.ini`

남은 결정:

- [보류] capture sequence 발급 주체와 저장 위치
- [보류] CPU 전처리와 RGL field buffer 사이의 실제 adapter
- [보류] multi-return 후보의 저장·정렬 규칙
- [보류] 센서별 topic과 single-topic 통합 frame의 최종 계약
