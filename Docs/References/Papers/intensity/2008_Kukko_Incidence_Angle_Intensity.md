# I-P01 — Effect of incidence angle on laser scanner intensity and surface data

- 모듈: Intensity
- 저자: Antero Kukko; Sanna Kaasalainen; Paula Litkey
- 출판 연도: 2008
- 출판처: Applied Optics 47(7), 986–992
- DOI: [10.1364/AO.47.000986](https://doi.org/10.1364/AO.47.000986)
- 원문 안내: [출처 페이지](https://opg.optica.org/ao/abstract.cfm?uri=ao-47-7-986)
- 최초 조사일: 2026-10-17 (기존 모듈 문서 기록)
- 보관 상태 확인일: 2026-10-18 (Asia/Seoul)
- 관련 범위: 입사각·표면 특성과 intensity
- 조사 근거: [기존 문헌 요약 §1](../../../PhysicalModels/intensity/03_intensity_literature-summary.md)

## 원문 확보 상태

- 상태: `reference_only` — 원문 PDF 미확보, 서지정보·출처 보관
- 사유: 출판사 페이지가 Not Accessible로 표시된다. Aalto 학위논문 수록 목록은 별도 자료이며, 해당 논문 단독 PDF를 확보하지 못했다.
- 후속 확보: 출판사·기관 저장소의 공개본 또는 사용자가 제공한 이용 가능한 원문을 확인한 뒤 추가한다.

## 구현 계획에 반영한 근거

- 추적 기록일: 2026-10-18 (Asia/Seoul). 기존 계획의 인용 연결을 정리한 `[계획]` 기록이다.
- 확인 수준: **출판사 초록 확인; 본문 미확보**
- 근거 위치: 최초 03 §1은 제목·서지 확인. 이번에는 Optica 출판사 페이지의 Abstract만 추가 확인; 본문 PDF의 절·식·쪽수 미확인.
- 외부 출처: [DOI 또는 기관·출판사 페이지](https://opg.optica.org/ao/abstract.cfm?uri=ao-47-7-986)

**출처에서 사용한 내용**

초록은 입사각에 따른 laser intensity를 실험하고 표적의 밝기·표면 특성에 따라 영향이 달라짐을 설명한다.

**계획으로 옮긴 해석·결정**

입사각 효과를 native/material 입력과 구분되는 잠재 보정 요인으로 남기고, 법선·광선·센서 응답이 확인되기 전에는 별도 각도항을 기본 경로에 곱하지 않는다.

**기존 계획의 반영 위치**

- [01_intensity_research-plan.md](../../../PhysicalModels/intensity/01_intensity_research-plan.md): §11 source-to-decision, §11.1.2 각도·거리
- [02_intensity_core-concepts.md](../../../PhysicalModels/intensity/02_intensity_core-concepts.md): §10.1 입사각, §10.2 provisional model, §10.3 입사각·거리 경계
- [04 통합 구현 계획](../../../PhysicalModels/intensity/04_intensity_integrated-implementation-plan.md): INT-S1, INT-S2, INT-S6
- [progress.json](../../../PhysicalModels/intensity/progress.json)의 기존 시험 ID: RGL.Intensity.ContractReview, RGL.Intensity.SourcePrecedence, INT.AB.FeatureCombinations

**구현·시험 단계에 연결하는 방식**

S1에서 각도항의 범위와 native provenance를 정하고 S2에서 선택한 source만 적용한다. 향후 각도 확장을 승인하면 S6 조합 비교 대상으로 검토한다. 현재 각도 보정 모델을 구현하는 계획으로 확장하지 않는다.

**이 논문에서 가져오지 않은 내용**

특정 cos(theta) 식·계수·보편 각도 임계값 또는 프로젝트 default=100/alpha=0.1을 이 논문에서 얻지 않았다. attenuation off만으로 native 입력값 자체가 각도에 불변이라고 주장할 수 없다.

**남은 근거·계획의 공백 [보류]**

원문과 calibration 자료가 없어 정량 모델은 [보류]. off/identity 검사는 native/material 입력을 고정한 CPU의 추가 보정 여부를 검사하며 실제 센서 입력의 각도 불변성을 뜻하지 않는다.

시험 ID는 관련 검토 위치를 가리키며 논문에 실린 시험명이거나 현재 Unreal에 등록·통과한 시험이라는 뜻이 아니다. 이번 문서 갱신은 `progress.json`의 상태를 바꾸지 않는다.

[전체 논문→구현 계획 추적표](../implementation-citation-map.md)

## 활용과 한계

기존 문헌 요약의 관련 범위는 입사각·표면 특성과 intensity이다. 설계 근거와 적용 한계는 기존 `01/02/03` 문서를 따른다. 이번 보관 작업은 논문 전체를 새로 검토했거나 프로젝트 센서 모델·통계·성능을 검증했다는 뜻이 아니다.

PDF는 원본 바이트를 보존한다. 다른 판본을 확보하면 기존 파일을 덮어쓰지 않고 파일명·버전·출처·해시를 별도로 기록한다.

[모듈 논문 목록](README.md) · [전체 보관함](../README.md)
