# Noise 핵심 개념·설계 입력 [계획]

> 이 문서는 [`01_noise_research-plan.md`](01_noise_research-plan.md)의 계약을 구체화하는 설계 입력이다. 현재 구현이나 측정 결과가 아니며, 이후 설계·구현 agent가 두 문서를 함께 인용해야 한다.

## 1. 모듈 dataflow

```text
Game Thread: 설정/pose/capture snapshot
  → sensor-local ray snapshot
  → [Noise: angular-ray CPU 전처리]
  → UE↔RGL 단위·좌표 변환
  → 공통 RGL raytrace (noise-free baseline)
  → hit compact + RGL_FIELD_RAY_IDX_U32 보존
  → [Noise: angular-hitpoint CPU 후처리]
  → [Noise: distance CPU 후처리]
  → intensity/return 등 다른 모듈
  → sensor-local 변환·publish
```

현재 native 독립/unified graph는 angular-ray와 distance RGL node를 사용한다. RGL API에는 angular-hitpoint도 선언되어 있으나 현재 sensor 구현 연결은 확인하지 못했다. 위 CPU dataflow는 제안이며, native graph와 동일 출력에 중복 적용하지 않는다.

## 2. 좌표·필드·불변식

입력 snapshot은 `FRGLPhysicalRay`/`FRGLPhysicalHit`(`Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h`)의 센서-local UE basis(X forward, Y right, Z up)를 따른다. UE 길이는 cm이지만 이 snapshot의 거리 파라미터는 m이며, RGL 변환은 `FRGLCoordinateConverter`를 통해서만 수행한다. 출력 publish 전 센서 원점과 frame을 다시 적용한다.

유효 hit에 대해 `v=P-O`, `d=|v|`, `u=v/d`(d>0)이고 distance 보정 후 반드시 `P'=O+d' u'` 및 `Distance'=|P'-O|=d'`를 만족한다. angular-hitpoint는 방향 `u`와 position을 함께 갱신한다. angular-ray는 ray direction만 바꾸고 교차 결과는 raytrace가 새로 계산한다. hit=false는 위치·거리·metadata를 생성하거나 유효 hit로 바꾸지 않는다. NaN/inf는 입력 오류로 분리하고 정상 hit 출력에 전파하지 않는다. `SensorId`, `LocalRayIndex`, `CaptureSequence`, `DivergenceSampleIndex`, dual-return occurrence는 compact 전후 보존하며 배열 위치로 센서를 추정하지 않는다.

## 3. 결정론적 난수 계약

난수 key는 다음 튜플의 명시적 정수 직렬화와 `ModelTag`를 hash하여 만든다.

```text
key = Hash(StableSensorId, CaptureSequence, LocalRayIndex,
           DivergenceSampleIndex, ModelTag)
```

`ModelTag`는 `angular-ray`, `angular-hitpoint`, `distance`를 구분한다. Actor runtime name, pointer, 등록 순서, thread schedule은 key에 넣지 않는다. 동일 key·동일 입력·동일 파라미터는 동일 결과여야 하고 capture sequence 또는 model tag가 다르면 stream을 공유하지 않는다. 구현은 `FRandomStream`/검증된 Gaussian 변환을 후보로 하며 RGL native RNG와 bitwise 동일하다고 가정하지 않는다.

## 4. 알고리즘 수식 및 pseudocode

### 4.1 Angular-ray

센서-local 단위방향 `u=(x,y,z)`를 `az=atan2(y,x)`, `el=asin(clamp(z,-1,1))`로 변환한다. 두 독립 표준 정규변수 `z_h,z_v`를 사용해

```text
az' = wrap(az + radians(mean) + radians(std_h) * z_h)
el' = clamp(el + radians(mean) + radians(std_v) * z_v, -π/2, π/2)
u'  = (cos(el')cos(az'), cos(el')sin(az'), sin(el'))
ray.DirectionSensorLocal = normalize(u')
```

`bEnabled=false` 또는 두 표준편차와 평균이 0이면 exact identity를 기대한다. 수직축/azimuth wrapping 정책은 위 식으로 고정하고 큰 각도에 대해서도 finite를 보장한다. 적용 stage는 raytrace 전이며 hitpoint를 직접 이동하지 않는다.

### 4.2 Angular-hitpoint

유효 hit의 `u=normalize(P-O)`에 angular-ray와 같은 각도 noise를 생성하되 `ModelTag`는 다르게 한다. 제안 pseudocode는 다음과 같다.

```text
(az, el) = angles(normalize(P-O))
(az', el') = perturb_with_gaussian(az, el, key(..., "angular-hitpoint"))
u' = direction(az', el')
P' = O + |P-O| * u'
Distance = |P'-O|       // 기존 거리와 수치적으로 일치
```

이는 raytrace 후 좌표만 회전하므로 표면에서 벗어날 수 있다. distance 후처리가 이어지면 angular-hitpoint의 `P'`와 거리값을 입력으로 사용하며 angular-hitpoint 결과를 원래 XYZ로 덮어쓰지 않는다.

### 4.3 Distance

`d=|P-O|`, `σ(d)=max(0, base)+max(0,rise)*d`로 두고

```text
ε = mean + σ(d) * Gaussian(key(..., "distance"))
d' = max(0, d + ε)
u = normalize(P-O) if d>0 else normalize(DirectionSensorLocal)
P' = O + d' * u
Hit.DistanceMeters = d'
Hit.PositionSensorLocal = P'
```

d=0 유효 hit는 정책 결정이 필요하므로 구현 전 reject/방향 fallback 중 하나를 확정한다. 현재 제안은 방향 fallback이며 `[보류]`다. 거리 표준편차의 선형식과 단위는 공식 RGL 문서 및 `rgl_node_gaussian_noise_distance` 선언의 base/rise 의미를 따른다.

## 5. 기준선과 적용 조건

- **zero baseline**: 세 submodel disabled 또는 모든 파라미터 0. ray/hit/metadata identity.
- **native baseline**: 현재 RGL angular-ray/distance node를 독립 graph에 적용. native angular-hitpoint는 별도 실험 조건으로 추가하며 CPU와 중복하지 않는다.
- **CPU baseline**: noise-free 공통 raytrace 전후에 센서별 CPU submodel을 적용. 각 submodel on/off를 독립 조건으로 기록한다.

동일 scene, sensor pose, ray pattern, range, capture sequence, return mode, RGL/UE/GPU 버전에서 A/B를 실행한다. point count, frame/timestamp, ray index, XYZ, distance를 함께 비교하고 실행 ID와 원시 데이터를 보존한다. 이 문서 작성 시점에는 구현·테스트·측정이 없다.

## 6. 테스트 불변식

1. zero 입력은 모든 수치와 metadata를 보존한다.
2. 고정 seed 반복은 bitwise 또는 허용된 부동소수점 오차 내 동일하다.
3. seed tuple의 sensor/capture/ray/model 변경은 다른 stream을 사용한다.
4. 유효 hit의 `distance == norm(position-origin)` 및 finite/비음수 조건을 만족한다.
5. invalid hit는 새 점을 만들지 않고 ray index/센서 metadata를 보존한다.
6. angular-ray 결과는 raytrace 재교차 후 표면 hit를 만들며 angular-hitpoint 결과는 표면 밖일 수 있다.
7. compact 및 dual return 뒤에도 동일 local ray의 중복 hit를 독립적으로 처리한다.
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

- d=0 hit의 방향 fallback/reject, Gaussian stream 구현(Box–Muller와 엔진 stream의 선택), angular mean을 두 축에 동일 적용할지 여부는 구현 전 결정한다.
- RGL native RNG의 seed 계약, native와 CPU의 허용 통계 차이, distance clamp가 물리적으로 허용되는 범위는 측정 전 `[보류]`다.
- `Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`는 존재하지 않아 현황·스레드·측정 프로토콜을 보강할 수 없다.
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
σd(d) = max(0, base) + max(0, rise) * d
```

로 표현할 수 있다. `ρ*`는 현재 프로젝트에서 관측되지 않았으므로 기본값 0을 **제안**하고 `[보류]`로 남긴다. `p(q)=O+d(cos(el)cos(az), cos(el)sin(az), sin(el))`에 대해 검증용 covariance는 `Σp≈JΣqJᵀ`로 계산한다. 이 식은 구현이 covariance를 반드시 생성한다는 뜻이 아니라, 독립 축 가정이 XYZ에서 어떤 상관을 유도하는지 측정·검토하는 기준이다.

수정된 distance pseudocode는 다음과 같다.

```text
d = norm(P-O); u = normalize(P-O)
sigma = max(0, base) + max(0, rise)*d
d2 = max(0, d + mean + sigma*Gaussian(key(...,"distance")))
P2 = O + d2*u
Distance2 = norm(P2-O)       // 같은 계산 결과를 저장
```

`d=0`, 비유한 입력, clamp 편향의 허용 여부는 `[보류]`다. angular-ray는 `q`의 각도만 교란한 뒤 raytrace가 새 교차점을 계산하고, angular-hitpoint는 기존 `d`를 유지한 회전 `u'`로 `P'=O+d u'`를 만든다. 후자는 표면 밖 결과를 허용하며 raytrace를 재실행하지 않는다. 두 단계 모두 native graph와 CPU 경로에 중복 적용하지 않는다.

### 9.3 calibration·측정·수용 기준(계획)

- **Calibration**: 고정 거리/각도와 복수 pose에서 반복 snapshot을 수집하고, 평균·잔차 covariance를 추정한다. calibration 잔차와 random noise를 같은 항으로 합치지 않는다. 실제 파라미터가 없어 현재는 미실행이다.
- **Parameter fit**: 거리 bin별 `d_measured-d_reference`의 평균과 분산을 기록하고 `σd(d)`의 base/rise를 회귀한다. 회귀 적합도와 표본 수를 함께 보존하며 문헌 수치를 기본값으로 사용하지 않는다.
- **Acceptance**: zero identity, finite/nonnegative distance, `Distance=norm(P-O)`, hit=false metadata 보존, compact/dual-return ray-index 보존을 필수 불변식으로 한다. 분포 평가는 bias, 표준편차, 분위수 및 XYZ covariance/error-ellipse를 보고한다. 허용 임계값과 native-CPU 통계 차이는 측정 후 결정(`[보류]`).

### 9.4 refinement → source citation map

| 정제 항목 | 근거 |
|---|---|
| angular-ray와 angular-hitpoint의 stage·표면 차이 | RobotecAI 공식 RGL Gaussian noise 문서 |
| 거리 의존 `base + rise*d` 및 radial XYZ/distance 동기화 | RGL 공식 문서; radial 일관성은 프로젝트 계약 |
| `(az,el,d)`에서 XYZ covariance 전파와 상관 가능성 | Mezian et al. (2016) |
| calibration 파라미터와 측정 오차 분리 | Lichti (2007); Mezian et al. (2016) |
| 거리 bin·bias·분산·error-ellipse 수용 지표 | Mezian et al. (2016)의 covariance/error-ellipse 서술을 참고한 프로젝트 측정 제안 |

위 자료는 설계 방향을 보강할 뿐 현재 구현을 검증하지 않는다. 누락 문서 `Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`는 계속 없으며, 이 문서에는 구현·테스트·측정 완료를 의미하는 `[검증]` 주장을 추가하지 않았다.
