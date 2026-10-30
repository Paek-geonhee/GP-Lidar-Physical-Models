# D-P02 — ICESat waveform measurements of within-footprint topographic relief and vegetation vertical structure

- 모듈: Divergence
- 저자: David J. Harding; Claudia C. Carabajal
- 출판 연도: 2005
- 출판처: Geophysical Research Letters 32, L21S10
- DOI: [10.1029/2005GL023471](https://doi.org/10.1029/2005GL023471)
- 원문 안내: [출처 페이지](https://doi.org/10.1029/2005GL023471)
- 최초 조사일: 2026-10-17 (기존 모듈 문서 기록)
- 보관 상태 확인일: 2026-10-18 (Asia/Seoul)
- 관련 범위: footprint 내부 지형·식생 구조와 waveform
- 조사 근거: [기존 문헌 요약 §1.2](../../../PhysicalModels/divergence/03_divergence_literature-summary.md)

## 원문 확보 상태

- 상태: `pdf_saved` — 원문 PDF 확보
- 파일: [원본 PDF](2005_Harding_Carabajal_ICESat_Footprint.pdf)
- 버전: NASA ICESat 공개 저장소의 학술지 출판본
- 다운로드 출처: [PDF](https://icesat.gsfc.nasa.gov/icesat/publications/GRL/harding-1.pdf)
- 저장일: 2026-10-18
- 페이지 수: 4
- 파일 크기: 240874 bytes
- SHA-256: `f06c5d8d53eb1f2b163448326f9b901a815b140e1c0a2fa68dfd579c139da416`
- 식별 확인: PDF 파싱 성공, 첫 3페이지에서 제목과 DOI 확인
- 권리 고지: PDF의 AGU 저작권 고지를 보존한다. 별도 재배포 허용으로 해석하지 않는다.

## 구현 계획에 반영한 근거

- 추적 기록일: 2026-10-18 (Asia/Seoul). 기존 계획의 인용 연결을 정리한 `[계획]` 기록이다.
- 확인 수준: **원문 PDF의 관련 절·식 확인**
- 근거 위치: 저장 PDF 1쪽 §1 [3] 및 §2 [4]–[5]; 2쪽 §3 [9]–[10]. 인쇄 표기 1 of 4, 2 of 4.
- 외부 출처: [DOI 또는 기관·출판사 페이지](https://doi.org/10.1029/2005GL023471)

**출처에서 사용한 내용**

footprint 안의 지형·식생 수직 구조가 waveform에 반영되며, 송신 pulse의 공간·시간 분포와 수신 FOV 감도 및 DEM을 사용하는 instrument model로 비교한다.

**계획으로 옮긴 해석·결정**

한 중심 hit를 footprint 전체의 관측으로 대신하지 않고 공간적으로 다른 표면의 실제 후보를 수집한다. 얇은 전경·후면·경계 장면으로 coverage와 후보 분포를 확인하는 설계 동기로 사용한다.

**기존 계획의 반영 위치**

- [01_divergence_research-plan.md](../../../PhysicalModels/divergence/01_divergence_research-plan.md): 추가 조사 source-to-decision, staged plan 보정 1·3·5
- [02_divergence_core-concepts.md](../../../PhysicalModels/divergence/02_divergence_core-concepts.md): §2 footprint, §5 후보 grouping, 추가 조사 footprint·후보 계약
- [04 통합 구현 계획](../../../PhysicalModels/divergence/04_divergence_integrated-implementation-plan.md): DVG-S1, DVG-S3, DVG-S6
- [progress.json](../../../PhysicalModels/divergence/progress.json)의 기존 시험 ID: DVG.Scene.RealCandidates, DVG.AB.I-C-U-C

**구현·시험 단계에 연결하는 방식**

S1 footprint domain 검토, S3 실제 entity·거리 후보 fixture, S6 coverage·hit/miss 비교에 연결한다. 한 hit에서 hidden return을 만들지 않는 규칙 자체는 프로젝트 제약이다.

**이 논문에서 가져오지 않은 내용**

ICESat waveform/DEM 모델은 RGL의 discrete return, 보조 ray 수, tan 기반 H/V 식, footprint 에너지 가중치 또는 실시간 성능을 제공하지 않는다.

**남은 근거·계획의 공백 [보류]**

광학 profile과 FOV 감도는 현재 구현 범위 밖이다. 프로젝트의 각도 convention·sampling 분포·geometry tolerance는 별도 합의가 필요하다.

시험 ID는 관련 검토 위치를 가리키며 논문에 실린 시험명이거나 현재 Unreal에 등록·통과한 시험이라는 뜻이 아니다. 이번 문서 갱신은 `progress.json`의 상태를 바꾸지 않는다.

[전체 논문→구현 계획 추적표](../implementation-citation-map.md)

## 활용과 한계

기존 문헌 요약의 관련 범위는 footprint 내부 지형·식생 구조와 waveform이다. 설계 근거와 적용 한계는 기존 `01/02/03` 문서를 따른다. 이번 보관 작업은 논문 전체를 새로 검토했거나 프로젝트 센서 모델·통계·성능을 검증했다는 뜻이 아니다.

PDF는 원본 바이트를 보존한다. 다른 판본을 확보하면 기존 파일을 덮어쓰지 않고 파일명·버전·출처·해시를 별도로 기록한다.

[모듈 논문 목록](README.md) · [전체 보관함](../README.md)
