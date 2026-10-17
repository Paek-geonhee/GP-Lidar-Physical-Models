# Noise 문헌·권위 자료 요약 [계획]

이 문서는 실제로 열람한 자료만 요약한 문헌 조사 입력이다. 논문·공식 문서의 주장은 **출처 사실**로, 프로젝트에 적용하는 내용은 **[계획] 제안**으로 구분한다. 이 문서는 [`01_noise_research-plan.md`](01_noise_research-plan.md)의 source-to-decision 표와 [`02_noise_core-concepts.md`](02_noise_core-concepts.md)의 수식·계약을 보완하며, 구현 완료나 실측 검증을 주장하지 않는다. 접근일은 모두 2026-10-17(Asia/Seoul)이다.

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

## 4. 프로젝트 연결 및 미결정 사항 [계획]

세 자료에서 얻은 공통 설계 입력은 (a) angular와 range 상태를 분리해 모델링할 것, (b) Cartesian covariance는 전파 결과로 검토할 것, (c) 적용 stage와 calibration 근거를 명시할 것이다. 구체적인 seed tuple, 좌표·단위, invalid hit 및 compact/dual-return 계약은 프로젝트 문서의 기존 사실과 제안에 따른다. 세 자료 어느 것도 그 구현을 직접 검증하지 않는다.

`01_noise_research-plan.md`의 단계별 계획과 `02_noise_core-concepts.md`의 covariance 수식은 위 문헌을 반영해 보강되었지만 모두 `[계획]`이다. 상관항, d=0 처리, clamp 편향 허용 범위, native–CPU 통계 허용차, calibration 표본 수와 임계값은 아직 `[보류]`이며 측정 전 확정하지 않는다. 또한 `Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`는 현재 작업 트리에 없어 해당 문서의 현황·실험 결과를 인용하지 않는다.
