# Divergence 문헌 요약

> 원문 보관: [Divergence 논문 목록](../../References/Papers/divergence/README.md). 공개 PDF 확보 여부와 서지 카드는 목록에서 구분한다. 2026-10-18 보관 작업은 아래 최초 조사일·열람 범위 및 `[계획]` 상태를 변경하지 않는다.

- 상태: **[계획]**
- 문서 성격: 실제 확인한 권위 자료를 설계 입력으로 요약한 문서다. 구현·측정 완료나 문헌에 의한 현재 코드 검증을 뜻하지 않는다.
- 상호참조: [`01_divergence_research-plan.md`](01_divergence_research-plan.md), [`02_divergence_core-concepts.md`](02_divergence_core-concepts.md)
- 접근일: 아래 모든 항목은 2026-10-17 (Asia/Seoul)에 서지 정보와 초록 또는 원문 기술서를 확인했다.

## 1. 확인한 자료

### 1.1 Laser beam divergence 계측

- **저자:** Alexander N. Morozov
- **정확한 제목:** “Laser beam divergence meter for lidar systems based on integral optics elements”
- **형식·연도:** SPIE Proceedings 논문, 2006
- **DOI/URL:** https://doi.org/10.1117/12.723042
- **핵심 주장(출처 사실):** Crossref 레코드는 lidar 시스템의 laser beam divergence를 계측하는 장치와 논문 제목·저자·출판연도를 확인한다.
- **Divergence 설계 적용 [계획]:** divergence를 무차원 임의 폭이 아닌 각도 측정량으로 기록한다. CPU reference의 H/V 전각과 `tan(H/2), tan(V/2)` 계약은 2026-10-25 사용자 설계 결정이며, 이 문헌이 convention을 결정한 것은 아니다.
- **직접 일반화할 수 없는 한계:** 레코드가 이 프로젝트의 H/V 설정 의미, RGL beam-width 구현, 타원 footprint 분포를 규정하지 않는다. 따라서 전각 해석이나 API 동등성을 이 논문에서 결론내리지 않는다.

### 1.2 Footprint 안의 실제 구조

- **저자:** David J. Harding, Claudia C. Carabajal
- **정확한 제목:** “ICESat waveform measurements of within-footprint topographic relief and vegetation vertical structure”
- **형식·연도:** *Geophysical Research Letters* 32(21), 학술 논문, 2005
- **DOI/URL:** https://doi.org/10.1029/2005GL023471
- **핵심 주장(출처 사실):** 초록은 laser footprint 내부의 지형·식생 수직 구조가 수신 waveform에 나타나며, 고해상도 DEM에 transmit pulse 공간·시간 분포와 receiver field-of-view 감도를 포함한 instrument model을 적용해 waveform과 비교한다고 설명한다.
- **Divergence 설계 적용 [계획]:** 중심 ray 하나의 hit을 footprint 전체로 복제하지 않는다. range `r`에서 선택된 각도 convention에 따라 `A=r·tan(α_h)`, `B=r·tan(α_v)`인 타원 domain을 만들고, 각 sample을 실제 Scene query에 제출한다. 얇은 표적·가림을 footprint 구조 검증 장면으로 유지한다.
- **직접 일반화할 수 없는 한계:** 이 연구는 ICESat waveform/DEM instrument model이며, RGL의 discrete return API나 이 프로젝트의 UE 좌표·sidecar를 검증하지 않는다. 실제 optical beam profile·수신 감도·에너지 가중치를 현재 설계에 자동으로 부여할 수 없다.

### 1.3 Laser waveform의 다중 성분

- **저자:** M. A. Hofton, J. B. Minster, J. B. Blair
- **정확한 제목:** “Decomposition of laser altimeter waveforms”
- **형식·연도:** *IEEE Transactions on Geoscience and Remote Sensing* 38(4), 학술 논문, 2000
- **DOI/URL:** https://doi.org/10.1109/36.851780
- **핵심 주장(출처 사실):** Crossref 레코드는 laser altimeter waveform decomposition을 다루는 학술 논문의 저자·저널·연도·페이지를 확인한다.
- **Divergence 설계 적용 [계획]:** 하나의 원 ray key 안에서 얻은 실제 후보를 거리·entity·intensity와 함께 분석하고 return 정책을 그 후보 집합에 적용한다. 후보가 하나뿐이면 존재하지 않는 Second/Last를 만들지 않는다.
- **직접 일반화할 수 없는 한계:** waveform decomposition 결과를 기하 ray-trace hit 목록과 동일시할 수 없다. 이 논문은 RGL return enum, UE actor identity, supplemental sample metadata를 정의하지 않는다.

### 1.4 Ray-tracing 기반 LiDAR simulator와 multi-ray 비용

- **저자:** Yaotao Luo, Donghui Xie, Jianbo Qi 외
- **정확한 제목:** “LESS LiDAR: A Full-Waveform and Discrete-Return Multispectral LiDAR Simulator Based on Ray Tracing Algorithm”
- **형식·연도:** *Remote Sensing* 15, 4529, 학술 논문, 2023
- **DOI/URL:** https://doi.org/10.3390/rs15184529
- **핵심 주장(출처 사실):** 초록은 위치·방향·파장별 ray tracing, footprint, multiple scattering, waveform/discrete returns를 포함한 simulator를 설명하고 single-ray와 multi-ray 모드를 비교한다. 보고된 속도·결정계수는 해당 simulator와 장면의 결과다.
- **Divergence 설계 적용 [계획]:** center+supplemental 후보를 API-independent reference 경로로 두고 N별 정확도·coverage·비용을 비교한다. sample index와 seed를 보존해 single/multi-ray 결과를 원 ray에 재연결한다.
- **직접 일반화할 수 없는 한계:** LESS의 radiative-transfer·multispectral·waveform 모델과 수치 결과를 RGL/Unreal의 성능·정확도 목표로 복사할 수 없다. 이 프로젝트는 scattering, wavelength, waveform 수신을 새로 구현하지 않는다.

### 1.5 Monte Carlo/stratified sampling 원리

- **저자:** Matt Pharr, Wenzel Jakob, Greg Humphreys
- **정확한 제목:** *Physically Based Rendering: From Theory to Implementation*, 4th edition, “Improving Efficiency”
- **형식·연도:** 기술서(온라인 공개판), 2023
- **안정 URL:** https://www.pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency
- **핵심 주장(출처 사실):** 해당 장은 stratified sampling이 domain을 겹치지 않는 strata로 나누고 각 영역에서 sample을 뽑아 무작위 clumping을 줄이는 원리를 설명한다.
- **Divergence 설계 적용 [계획]:** 타원 domain에 deterministic stratified 또는 저분산 point를 배치하는 후보를 비교한다. center index 0은 항상 유지하고 supplemental의 coverage·방향 중복·miss율·분산을 측정한다.
- **직접 일반화할 수 없는 한계:** 기술서의 Monte Carlo estimator/렌더링 분산 논의를 LiDAR return 확률, center 고정 샘플의 unbiasedness, 최적 N으로 바로 일반화할 수 없다. domain 규칙·가중치는 [보류]다.

### 1.6 저장소의 공식 RGL API 주석

- **기관/문서:** RGL 저장소, `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h:901-911, 932-942`
- **정확한 제목:** divergence 및 return-mode API 선언·주석(파일 내 문서)
- **형식·연도:** 공식 checkout API 헤더, 연도 미기재
- **안정 URL:** 저장소 상대 경로(외부 공식 웹 문서는 조회 시 404)
- **핵심 주장(출처 사실):** 주석은 divergence가 hit 거리에서 beam width 계산에 사용되고 radians 입력이며, 0이면 multi-return을 끄고 양수일 때 multi-return query에 필요하다고 설명한다.
- **Divergence 설계 적용 [계획]:** native 경로를 기준선으로 보존하고 radians 단위·zero-divergence identity를 확인한다. API-independent 경로의 후보 생성·grouping·provenance는 별도 계약으로 유지한다.
- **직접 일반화할 수 없는 한계:** 주석은 이 프로젝트가 선택할 full/half-angle convention, 타원 sampling, 센서별 unified 정책, sidecar 안정성을 규정하지 않는다. 온라인 URL/접근일을 확인하지 못했으므로 URL 문서의 추가 주장을 만들지 않는다.

## 2. 설계로의 연결 요약 [계획]

- **각도:** CPU reference는 전각으로 결정했으며, native API와의 수치 대응은 별도 확인·검증 대상이다. 어느 문헌도 그 대응을 보장하지 않는다.
- **Footprint:** `A(r), B(r)` 식과 실제 교차 후보 원칙은 Harding–Carabajal의 within-footprint 관측 사실에서 동기를 얻지만 API-independent 제안이다.
- **샘플:** Pharr–Jakob–Humphreys의 stratification 원리를 coverage 실험에만 적용한다. unbiased return을 보장한다고 쓰지 않는다.
- **Multi-return:** waveform/simulator 문헌은 여러 성분과 multi-ray 비용을 조사할 근거다. 한 hit에서 hidden return을 합성하지 않는 계약은 프로젝트 제약이다.
- **Metadata:** 어떤 외부 자료도 `SensorId`, `LocalRayIndex`, `CaptureSequence`, `DivergenceSampleIndex`를 제공하지 않으므로 이는 저장소 사실과 프로젝트 제안으로만 유지한다.
- **수용 지표:** 문헌 수치를 목표값으로 복사하지 않고 hit/miss, entity·거리 일치, return 개수, coverage 및 p50/p95/표준편차를 후속 측정으로 판정한다.

공통 기준 문서는 현재 worktree에 동기화되어 있다. 본 요약과 두 짝 문서는 모두 **[계획]** 상태이며, 코드·테스트·빌드·측정 결과를 대신하지 않는다.

## 구현 계획으로의 인용 추적

[논문→구현 계획 추적표](../../References/Papers/implementation-citation-map.md)와 각 논문 카드에 실제 사용한 출처 범위, 기존 `01/02`의 반영 절, `04` 단계 및 기존 시험 ID를 연결했다. PDF 확보본은 관련 쪽·절·식을 추가 확인하고, 미확보 자료는 서지·초록 범위를 넘어 알고리즘을 인용하지 않는다. 최초 조사일과 이번 추가 확인일, 문헌의 내용과 프로젝트의 설계 해석을 구분한다.
