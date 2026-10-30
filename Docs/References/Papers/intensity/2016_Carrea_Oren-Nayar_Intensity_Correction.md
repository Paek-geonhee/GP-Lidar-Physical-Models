# I-P04 — Correction of terrestrial LiDAR intensity channel using Oren–Nayar reflectance model: An application to lithological differentiation

- 모듈: Intensity
- 저자: Dario Carrea; Antonio Abellan; Florian Humair; Battista Matasci; Marc-Henri Derron; Michel Jaboyedoff
- 출판 연도: 2016
- 출판처: ISPRS Journal of Photogrammetry and Remote Sensing 113, 17–29
- DOI: [10.1016/j.isprsjprs.2015.12.004](https://doi.org/10.1016/j.isprsjprs.2015.12.004)
- 원문 안내: [출처 페이지](https://www.sciencedirect.com/science/article/pii/S0924271615002658)
- 최초 조사일: 2026-10-17 (기존 모듈 문서 기록)
- 보관 상태 확인일: 2026-10-18 (Asia/Seoul)
- 관련 범위: Oren–Nayar 재질 반사 모델과 intensity 보정
- 조사 근거: [기존 문헌 요약 §4](../../../PhysicalModels/intensity/03_intensity_literature-summary.md)

## 원문 확보 상태

- 상태: `reference_only` — 원문 PDF 미확보, 서지정보·출처 보관
- 사유: 출판사 페이지에 기관 접근·구매가 표시된다. 정확히 대응하는 기관 공개 PDF를 확보하지 못했다.
- 후속 확보: 출판사·기관 저장소의 공개본 또는 사용자가 제공한 이용 가능한 원문을 확인한 뒤 추가한다.

## 구현 계획에 반영한 근거

- 추적 기록일: 2026-10-18 (Asia/Seoul). 기존 계획의 인용 연결을 정리한 `[계획]` 기록이다.
- 확인 수준: **기존 제목·서지 범위; 본문 미확인**
- 근거 위치: 기존 03 §4의 DOI 제목·서지 확인 범위. 원문 PDF의 절·식·쪽수 미확인.
- 외부 출처: [DOI 또는 기관·출판사 페이지](https://doi.org/10.1016/j.isprsjprs.2015.12.004)

**출처에서 사용한 내용**

Oren–Nayar reflectance model을 사용한 terrestrial LiDAR intensity 보정과 lithological differentiation이라는 연구 주제를 사용했다.

**계획으로 옮긴 해석·결정**

material 반응은 native field와 별도 입력으로 취급하고 Oren–Nayar는 MaterialModel의 조사 후보로만 남긴다. ReflectivityAlpha와 reflectivity를 곱하는 임의 결합식은 채택하지 않는다.

**기존 계획의 반영 위치**

- [01_intensity_research-plan.md](../../../PhysicalModels/intensity/01_intensity_research-plan.md): §11 source-to-decision, §11.1.1·3 관측값 분리·fallback
- [02_intensity_core-concepts.md](../../../PhysicalModels/intensity/02_intensity_core-concepts.md): §2 MaterialModel 보류, §10.1 재질 반응, §10.3 native vs material 분리
- [04 통합 구현 계획](../../../PhysicalModels/intensity/04_intensity_integrated-implementation-plan.md): INT-S1, INT-S2, INT-S6
- [progress.json](../../../PhysicalModels/intensity/progress.json)의 기존 시험 ID: RGL.Intensity.ContractReview, RGL.Intensity.SourcePrecedence, INT.AB.FeatureCombinations

**구현·시험 단계에 연결하는 방식**

S1에서 material 입력·존재 flag·식의 승인이 필요함을 식별하고, 승인된 경우에만 S2 순수 계산과 source precedence 시험으로 연결한다. 실제 material 모델 비교는 S6의 후속 검토 위치다.

**이 논문에서 가져오지 않은 내용**

Oren–Nayar 구현·거칠기 파라미터·reflectivity 범위·native 우선순위·alpha 식을 논문 제목에서 도출하지 않는다. 현재 MaterialModel은 미결정이다.

**남은 근거·계획의 공백 [보류]**

원문·센서/material 관측·모델 승인 전 정량 알고리즘 채택은 [보류]. 논문이 후보로 언급됐다는 사실과 프로젝트에 구현됐다는 주장을 분리한다.

시험 ID는 관련 검토 위치를 가리키며 논문에 실린 시험명이거나 현재 Unreal에 등록·통과한 시험이라는 뜻이 아니다. 이번 문서 갱신은 `progress.json`의 상태를 바꾸지 않는다.

[전체 논문→구현 계획 추적표](../implementation-citation-map.md)

## 활용과 한계

기존 문헌 요약의 관련 범위는 Oren–Nayar 재질 반사 모델과 intensity 보정이다. 설계 근거와 적용 한계는 기존 `01/02/03` 문서를 따른다. 이번 보관 작업은 논문 전체를 새로 검토했거나 프로젝트 센서 모델·통계·성능을 검증했다는 뜻이 아니다.

PDF는 원본 바이트를 보존한다. 다른 판본을 확보하면 기존 파일을 덮어쓰지 않고 파일명·버전·출처·해시를 별도로 기록한다.

[모듈 논문 목록](README.md) · [전체 보관함](../README.md)
