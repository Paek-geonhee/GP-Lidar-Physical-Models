# N-P01 — Error modelling, calibration and analysis of an AM–CW terrestrial laser scanner system

- 모듈: Noise
- 저자: Derek D. Lichti
- 출판 연도: 2007
- 출판처: ISPRS Journal of Photogrammetry and Remote Sensing 61(5), 307–324
- DOI: [10.1016/j.isprsjprs.2006.10.004](https://doi.org/10.1016/j.isprsjprs.2006.10.004)
- 원문 안내: [출처 페이지](https://doi.org/10.1016/j.isprsjprs.2006.10.004)
- 최초 조사일: 2026-10-17 (기존 모듈 문서 기록)
- 보관 상태 확인일: 2026-10-18 (Asia/Seoul)
- 관련 범위: 각도·거리 오차 모델링과 calibration
- 조사 근거: [기존 문헌 요약 §1](../../../PhysicalModels/noise/03_noise_literature-summary.md)

## 원문 확보 상태

- 상태: `reference_only` — 원문 PDF 미확보, 서지정보·출처 보관
- 사유: 공개 PDF 위치를 확인하지 못했다. 기존 조사는 서지 레코드 범위이며 원문 확보·완독으로 승격하지 않는다.
- 후속 확보: 출판사·기관 저장소의 공개본 또는 사용자가 제공한 이용 가능한 원문을 확인한 뒤 추가한다.

## 구현 계획에 반영한 근거

- 추적 기록일: 2026-10-18 (Asia/Seoul). 기존 계획의 인용 연결을 정리한 `[계획]` 기록이다.
- 확인 수준: **기존 제목·서지 범위; 본문 미확인**
- 근거 위치: 기존 03 §1의 제목·Crossref 서지 확인 범위. PDF 미확보이므로 원문 절·식·페이지는 미확인.
- 외부 출처: [DOI 또는 기관·출판사 페이지](https://doi.org/10.1016/j.isprsjprs.2006.10.004)

**출처에서 사용한 내용**

AM–CW TLS의 오차 모델링·calibration·분석을 다루는 연구라는 서지 범위를 사용했다.

**계획으로 옮긴 해석·결정**

각도·거리 측정 상태를 분리하고 calibration에 의한 계통 성분과 무작위 Noise를 구분한다. 논문의 장비 계수·정확도 수치를 프로젝트 기본값으로 복사하지 않는다.

**기존 계획의 반영 위치**

- [01_noise_research-plan.md](../../../PhysicalModels/noise/01_noise_research-plan.md): §9.1 source-to-decision, §9.2.3 범위별 파라미터 추정
- [02_noise_core-concepts.md](../../../PhysicalModels/noise/02_noise_core-concepts.md): §9.1, §9.3 calibration, §9.4 calibration 파라미터와 측정 오차 분리
- [04 통합 구현 계획](../../../PhysicalModels/noise/04_noise_integrated-implementation-plan.md): N-01, N-02, N-06
- [progress.json](../../../PhysicalModels/noise/progress.json)의 기존 시험 ID: N-CON-01, N-UT-03, N-UT-05, N-AB-01

**구현·시험 단계에 연결하는 방식**

N-01에서 mean/bias와 stddev의 의미·단위를 동결하고, N-02의 각도·거리 시험에서 편향과 분산을 따로 검사하며, N-06에서 센서별 분포 차이를 보고하는 계획의 배경이다.

**이 논문에서 가져오지 않은 내용**

Gaussian 생성기, base+rise*d, angular-ray/hitpoint의 적용 stage, seed tuple 및 native/CPU adapter는 이 논문에서 도출한 것이 아니다.

**남은 근거·계획의 공백 [보류]**

정량식·계수의 직접 인용은 원문 확보 전 [보류]. 실센서 calibration을 N-02 완료 조건이나 1차 필수 작업으로 추가하지 않는다.

시험 ID는 관련 검토 위치를 가리키며 논문에 실린 시험명이거나 현재 Unreal에 등록·통과한 시험이라는 뜻이 아니다. 이번 문서 갱신은 `progress.json`의 상태를 바꾸지 않는다.

[전체 논문→구현 계획 추적표](../implementation-citation-map.md)

## 활용과 한계

기존 문헌 요약의 관련 범위는 각도·거리 오차 모델링과 calibration이다. 설계 근거와 적용 한계는 기존 `01/02/03` 문서를 따른다. 이번 보관 작업은 논문 전체를 새로 검토했거나 프로젝트 센서 모델·통계·성능을 검증했다는 뜻이 아니다.

PDF는 원본 바이트를 보존한다. 다른 판본을 확보하면 기존 파일을 덮어쓰지 않고 파일명·버전·출처·해시를 별도로 기록한다.

[모듈 논문 목록](README.md) · [전체 보관함](../README.md)
