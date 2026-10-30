# Noise 문헌·권위 자료 요약 [계획]

> 원문 보관: [Noise 논문 목록](../../References/Papers/noise/README.md). 공개 PDF 확보 여부와 서지 카드는 목록에서 구분한다. 2026-10-18 보관 작업은 아래 최초 조사일·열람 범위 및 `[계획]` 상태를 변경하지 않는다.

이 문서는 실제로 열람한 자료만 요약한 문헌 조사 입력이다. 논문·공식 문서의 주장은 **출처 사실**로, 프로젝트에 적용하는 내용은 **[계획] 제안**으로 구분한다. 이 문서는 [`01_noise_research-plan.md`](01_noise_research-plan.md)의 source-to-decision 표와 [`02_noise_core-concepts.md`](02_noise_core-concepts.md)의 수식·계약을 보완하며, 구현 완료나 실측 검증을 주장하지 않는다. 최초 접근일은 2026-10-17(Asia/Seoul)이며 2026-10-24 추가 확인은 §3.1에 별도로 기록한다.

## 1. Derek D. Lichti (논문)

- **정확한 제목**: “Error modelling, calibration and analysis of an AM–CW terrestrial laser scanner system”
- **저자/기관**: Derek D. Lichti
- **학술지·문서 유형**: *ISPRS Journal of Photogrammetry and Remote Sensing*, 61(5), 307–324, peer-reviewed journal article
- **연도**: 2007
- **DOI/안정 URL**: https://doi.org/10.1016/j.isprsjprs.2006.10.004
- **접근일**: 2026-10-17

### 핵심 요약(출처 사실)
제목과 Crossref 서지 레코드로 확인되는 바와 같이 AM–CW terrestrial laser scanner의 오차 모델링, calibration, 분석을 다루는 연구다. TLS 측정 오차를 보정·분석하는 계측 관점의 문헌이며, 단순한 XYZ 무작위 잡음만으로 센서 오차를 표현하지 않는 접근을 취한다는 점이 핵심 관련성이다.

### Noise 설계에 적용하는 점 [계획]
- 입력 상태를 azimuth/elevation/range로 분리하고, calibration 성분과 무작위 Gaussian 성분을 별도 기록한다.
- angular-ray와 angular-hitpoint를 같은 후처리로 합치지 않고 적용 stage를 명시한다.
- 반복 calibration 결과가 없을 때 문헌의 장비 수치나 계수를 기본값으로 복사하지 않는다.

### 직접 일반화할 수 없는 한계
이 문헌은 특정 AM–CW TLS 시스템의 모델·분석이며, RGL의 raytrace/hitpoint node 의미나 이 프로젝트의 UE↔RGL 좌표 변환을 검증하지 않는다. 논문에 있는 장비 파라미터를 현재 LiDAR 설정에 직접 적용할 근거도 없다. 따라서 위 적용은 설계 방향에 대한 [계획]이며 구현·통계 검증 결과가 아니다.

## 2. C. Mezian, Bruno Vallet, Bahman Soheilian, Nicolas Paparoditis (논문)

> 서지 표기 차이(2026-10-18): 출판사 웹 서지는 `C. Mezian`으로 표시하지만 확보한 PDF 첫 페이지는 `Miloud Mezian`이다. 아래는 최초 조사 표기를 보존하고 [보관함 서지 카드](../../References/Papers/noise/2016_Mezian_Uncertainty_Propagation.md)에 원문 표기와 차이를 기록한다.

- **정확한 제목**: “UNCERTAINTY PROPAGATION FOR TERRESTRIAL MOBILE LASER SCANNER”
- **저자/기관**: C. Mezian, Bruno Vallet, Bahman Soheilian, Nicolas Paparoditis
- **학술지·문서 유형**: *The International Archives of the Photogrammetry, Remote Sensing and Spatial Information Sciences*, XLI-B3, 331–335, conference proceedings article
- **연도**: 2016
- **DOI/안정 URL**: https://doi.org/10.5194/isprs-archives-xli-b3-331-2016
- **접근일**: 2026-10-17

### 핵심 요약(출처 사실)
열람한 초록은 3D 점의 불확실성을 계산하는 pipeline을 제시하며, laser scanner의 두 각도와 거리 측정 분산을 Gaussian으로 가정하고, scanner calibration 잔차 및 직접 지오리퍼런싱 장치의 불확실성을 포함해 point별 variance–covariance matrix를 전파한다고 설명한다. 결과는 error ellipse로 시각화할 수 있다고 서술한다.

### Noise 설계에 적용하는 점 [계획]
- 측정 상태 `q=(az,el,d)`와 Cartesian point `p(q)`를 분리하고 `Σp ≈ JΣqJᵀ`를 검토용 기준식으로 둔다.
- XYZ 축이 자동으로 독립이라고 가정하지 않는다. 상관계수 입력이 없을 때 0을 쓰는 것은 현재 프로젝트의 명시적 가정이며 `[보류]`로 남긴다.
- 거리 bin별 bias·분산과 covariance/error-ellipse를 수용 지표 후보로 기록하고, calibration 잔차를 random noise와 별도 보존한다.

### 직접 일반화할 수 없는 한계
대상은 mobile laser scanner와 지오리퍼런싱 pipeline이며, RGL의 native RNG, ray 기반 angular noise, hitpoint 회전, dual-return compact semantics를 다루지 않는다. 초록에 제시된 Gaussian·분산·전파 서술은 원시 센서와 보정 장치의 불확실성 분석 맥락이므로, 현재 프로젝트의 `base + rise*d` 구현이나 허용 임계값을 직접 증명하지 않는다.

## 3. RobotecAI 공식 RGL 문서

- **저자/기관**: RobotecAI
- **정확한 제목**: “Gaussian noise”
- **학술지·문서 유형**: Robotec GPU Lidar 공식 API/개념 문서
- **연도**: 저장소 문서(열람본의 별도 발행 연도 표기 없음; 2026-10-17 접근)
- **안정 URL**: https://github.com/RobotecAI/RobotecGPULidar/blob/main/docs/GaussianNoise.md
- **접근일**: 2026-10-17

### 핵심 요약(출처 사실)
문서는 Gaussian noise를 평균 `μ`와 표준편차 `σ`로 설명한다. ray-based angular noise는 raycast 전에 ray를 회전시키며 이후 raytrace 결과가 표면에 남는다. hitpoint-based angular noise는 raycast 후 LiDAR 원점 주위로 hitpoint를 회전시키므로 표면에서 벗어날 수 있다. distance noise는 hitpoint와 원점 사이 거리를 바꾸고, 거리 표준편차를 base 값과 거리 1 m당 rise의 선형식으로 설명한다. 각 node의 API 호출과 적용 위치도 문서화한다.

### Noise 설계에 적용하는 점 [계획]
- angular-ray와 angular-hitpoint를 독립 A/B 조건으로 유지하고, 전자는 재교차, 후자는 후처리 회전으로 계약한다.
- `σd(d)=σbase+σrise·d` 형태를 후보 계약으로 유지하되, 실제 파라미터는 calibration 측정으로 추정한다.
- distance 처리에서 `d'`와 `P'=O+d'u`를 같은 단계에서 갱신해 XYZ와 distance의 일관성을 보장한다.
- native graph와 CPU reference가 동시에 noise를 적용하지 않도록 실행 조건을 상호 배타적으로 기록한다.

### 직접 일반화할 수 없는 한계
공식 문서는 RGL node의 의미와 사용법을 설명하지만 특정 실제 센서의 calibration 정확도, covariance 추정, 허용 오차를 제공하지 않는다. 문서의 Gaussian semantics가 현재 CPU reference 구현의 bitwise RNG 결과나 Sim-to-Real 타당성을 보장하지도 않는다. 따라서 위 항목은 API-independent 프로젝트 설계 [계획]이며, native와 CPU의 통계 일치를 주장하지 않는다.

### 3.1 develop 문서와 로컬 소스 추가 확인 — 2026-10-24

- 추가 열람 URL: https://github.com/RobotecAI/RobotecGPULidar/blob/develop/docs/GaussianNoise.md (접근일 2026-10-24). 위 2026-10-17 main 문서의 최초 조사 기록과 구분한다. 문서의 multi-return 난수 공유·상관 규칙은 명시되지 않는다.
- 로컬 소스 정적 확인: `C:/Users/user/Dev/RobotecGPULidar/src/graph/GaussianNoiseDistanceNode.cpp`의 `enqueueExecImpl`, `src/gpu/gaussianNoiseKernels.cu`의 `kAddGaussianNoiseDistance`, `src/gpu/helpersKernels.cu`의 `kSetupRandomNumberGenerator`. point 수별 난수 상태, point별 `curand_normal(&randomStates[tid])`, `curand_init(seed, tid, 0, ...)`를 확인했다. ray index로 묶어 표본을 공유하는 처리는 확인되지 않는다.
- 적용 [계획]: Distance의 return별 독립 표본(A), `base+rise*d`, angular-hitpoint 이후 방향을 유지하는 XYZ/distance 동시 갱신, ReturnOccurrence를 포함한 안정된 distance seed를 채택한다. 같은 광선에 하나의 z를 공유하는 B 방식은 기본 경로에서 제외한다.
- 추가 확인·적용 [계획]: [공식 develop 거리 커널](https://github.com/RobotecAI/RobotecGPULidar/blob/develop/src/gpu/gaussianNoiseKernels.cu#L49-L66)은 보정 거리를 음수여도 그대로 저장한다. 로컬 API의 `src/api/apiCore.cpp`, `rgl_node_gaussian_noise_distance`는 base/rise>=0 설정을 검사하지만 보정 출력의 음수를 제한하지 않는다. point 수와 다른 필드도 노드에서 유지한다. 2026-10-24 사용자 결정에 따라 CPU도 clamp/drop/재추출/abs 없이 signed 거리와 radial XYZ를 보존한다. 이 API 동작은 공식 GaussianNoise 설명 문서에 명시된 별도 보장과 구분한다.
- 유효성 API 추가 확인·적용 [계획]: bundled API 헤더와 로컬 SetRangeRaysNode.cpp·optixPrograms.cu·CompactByFieldPointsNode.cpp에서 range/hit 판정·compact를 확인했다. 세 모듈의 CPU 분리에도 이 native 경계를 유지한다. 로컬 src/math/Vector.hpp의 normalized()는 길이로 나누며 0 길이 분기가 없다. 사용자 지시에 따라 잔여 유효 0거리 입력은 계산을 생략하고 native Gaussian 노드를 예외 대체 수단으로 재적용하지 않는다. 근거 범위·판정·검증은 [구현 계획 §3.3](04_noise_integrated-implementation-plan.md#33-유효성-판정의-rgl-api-유지와-0거리-입력-계산-생략-계획-설계-결정-확정-구현-전)을 따른다(접근일 2026-10-24).
- return 식별 추가 확인·적용 [계획]: bundled API의 RETURN_TYPE_U8·rgl_return_type_t·rgl_return_mode_t와 로컬 src/gpu/nodeKernels.cu의 역할별 후보 선택·saveReturnAsHit를 확인했다(접근일 2026-10-24). 사용자 결정으로 ReturnOccurrence는 capture 정책의 출력 슬롯(A)을 사용하고 native return type/CPU 선택 역할을 같은 슬롯 의미로 연결한다. 정책 표·근거 범위·미실행 회귀는 [구현 계획 §3.4](04_noise_integrated-implementation-plan.md#34-returnoccurrence의-정책-출력-슬롯--a-방식-계획-설계-결정-확정-구현-전)를 따른다. 필드 수집과 실제 독립/통합 복원은 아직 구현·검증하지 않았다.
- 한계: 로컬 checkout commit·현재 DLL과의 일치는 미확인이다. README의 native 출처 commit `d615cd52fcf34bbe14a300375296d55fc9455c1e`를 위 열람본의 검증된 commit으로 간주하지 않는다. 실행 ID·물리 시험·통계 측정은 없다. 정책 슬롯의 필드 연결·후보 동률/중복·직렬화와 invalid 입력 처리는 남은 과제이며 native/CPU bitwise RNG 일치를 보장하지 않는다. signed 거리의 XYZ 관계·회귀는 [구현 계획 §3.2](04_noise_integrated-implementation-plan.md#32-음수-보정-거리의-native-방식-보존-계획-설계-결정-확정-구현-전)를 따른다.
- 수식·단계·시험 연결: [통합 구현 계획 §3.1](04_noise_integrated-implementation-plan.md#31-거리-노이즈의-return별-독립-표본--a-방식-계획-설계-결정-확정-구현-전), [핵심 개념 §4.3](02_noise_core-concepts.md#43-distance). return 간 거리 표본 독립성은 §2의 측정축 covariance와 별개의 결정이다.

### 3.2 선택 축 회전 재현의 추가 근거 — 2026-10-25 [계획]

로컬 `src/gpu/gaussianNoiseKernels.cu`의 두 angular kernel은 Gaussian 각도로 `Mat3x4f::rotationRad(axis, error)`를 적용한다. ray는 원점 frame에서 pose 전체를, hitpoint는 원점 기준 점을 회전한다. `src/graph/GaussianNoiseAngularRayNode.cpp`·`GaussianNoiseAngularHitpointNode.cpp`의 원점 변환과 ray/point별 난수 배열, `src/math/Mat3x4f.hpp`의 회전 정의를 함께 확인했다. 현재 프로젝트의 두 실행 graph는 horizontal Y→vertical X를 사용하며 `FRGLCoordinateConverter`는 Y 부호를 반전한다. 독립은 월드 pose 적용 전, 통합은 `SensorPose*MakeLocalRay`를 만든 뒤 noise를 적용한다. 로컬 `src/graph/Interfaces.hpp`의 source 누적 변환 identity와 결합하면 통합 noise의 회전/거리 원점이 센서-local과 다를 수 있다. 이는 정적 추론이며 현재 DLL 실행으로 확인한 결론이 아니다. 기존 U-native를 동등한 물리 기준선으로 채택하기 전 원점 회귀·기준선 설계 검토가 필요하다. 따라서 사용자 A 결정은 해당 순서·부호를 CPU에 재현하는 계획이다. 관측 azimuth/elevation 직접 가산과 동일하다는 주장은 철회한다. 문헌의 측정축 분산 전파는 보조 분석으로 유지하되 설정 회전각 sigma와 동일시하지 않는다.

근거는 로컬 소스 정적 확인이고 checkout commit·배포 DLL 일치, 실행 ID·통계 결과는 없다. 현재 graph에 없는 Angular-hitpoint native 비교 연결과 단축/복합 회전·원점/좌표·표본 검증이 필요하다. 수식·입출력·키·시험은 [통합 구현 계획 §3.6](04_noise_integrated-implementation-plan.md#36-각도-노이즈의-rgl-축-회전-재현--a-방식-계획-설계-결정-확정-구현-전)을 따른다. Lichti/Mezian 논문이 이 RGL 연산을 직접 제시하거나 프로젝트 구현을 검증한 것으로 인용하지 않는다.

## 4. 프로젝트 연결 및 미결정 사항 [계획]

세 자료에서 얻은 공통 설계 입력은 (a) angular와 range 상태를 분리해 모델링할 것, (b) Cartesian covariance는 전파 결과로 검토할 것, (c) 적용 stage와 calibration 근거를 명시할 것이다. 구체적인 seed tuple, 좌표·단위, invalid hit 및 compact/dual-return 계약은 프로젝트 문서의 기존 사실과 제안에 따른다. 세 자료 어느 것도 그 구현을 직접 검증하지 않는다.

`01_noise_research-plan.md`의 단계별 계획과 `02_noise_core-concepts.md`의 covariance 수식은 위 문헌을 반영해 보강되었지만 모두 `[계획]`이다. Distance의 return별 독립 표본과 음수 보정 결과의 native 방식 보존·API 유효성 우선/잔여 0거리 입력 bypass는 결정했다. 각도 A와 연구용 통계·경로 대응·성능 기준은 [실험 프로토콜 §7](../../EXPERIMENT_PROTOCOL.md#7-판정-기준)의 사전 기준을 따른다. 다른 상관항·invalid 처리·회전/잔차 adapter는 남은 구현 설계이며 실센서 calibration 표본 수·임계값은 현재 연구용 Gaussian 검증과 구분해 `[보류]`로 둔다. 공통 기준 문서는 현재 worktree에 존재하지만, 이 문서는 현황·실험 결과를 대신하지 않는다.

## 구현 계획으로의 인용 추적

[논문→구현 계획 추적표](../../References/Papers/implementation-citation-map.md)와 각 논문 카드에 실제 사용한 출처 범위, 기존 `01/02`의 반영 절, `04` 단계 및 기존 시험 ID를 연결했다. PDF 확보본은 관련 쪽·절·식을 추가 확인하고, 미확보 자료는 서지·초록 범위를 넘어 알고리즘을 인용하지 않는다. 최초 조사일과 이번 추가 확인일, 문헌의 내용과 프로젝트의 설계 해석을 구분한다.
