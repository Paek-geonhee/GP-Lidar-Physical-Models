# D-P01 — Laser beam divergence meter for lidar systems based on integral optics elements

- 모듈: Divergence
- 저자: Alexander N. Morozov
- 출판 연도: 2006
- 출판처: SPIE Proceedings
- DOI: [10.1117/12.723042](https://doi.org/10.1117/12.723042)
- 원문 안내: [출처 페이지](https://doi.org/10.1117/12.723042)
- 최초 조사일: 2026-10-17 (기존 모듈 문서 기록)
- 보관 상태 확인일: 2026-10-18 (Asia/Seoul)
- 관련 범위: LiDAR beam divergence 계측과 각도 convention
- 조사 근거: [기존 문헌 요약 §1.1](../../../PhysicalModels/divergence/03_divergence_literature-summary.md)

## 원문 확보 상태

- 상태: `reference_only` — 원문 PDF 미확보, 서지정보·출처 보관
- 사유: 공개 PDF 위치를 확인하지 못했다. 기존 문서의 2006년은 인용 표기를 보존한 값이며 행사·출판 날짜의 구분은 원문 확보 시 재확인한다.
- 후속 확보: 출판사·기관 저장소의 공개본 또는 사용자가 제공한 이용 가능한 원문을 확인한 뒤 추가한다.

## 구현 계획에 반영한 근거

- 추적 기록일: 2026-10-18 (Asia/Seoul). 기존 계획의 인용 연결을 정리한 `[계획]` 기록이다.
- 확인 수준: **기존 제목·서지 범위; 본문 미확인**
- 근거 위치: 기존 03 §1.1의 Crossref 서지·제목 확인. 원문 절·식·페이지 미확인.
- 외부 출처: [DOI 또는 기관·출판사 페이지](https://doi.org/10.1117/12.723042)

**출처에서 사용한 내용**

LiDAR용 laser beam divergence 계측을 다루는 논문이라는 주제만 확인했다.

**계획으로 옮긴 해석·결정**

divergence를 단위 있는 각도 측정량으로 취급하고 full-angle/half-angle convention을 설정에 명시한다. 어느 convention을 선택할지는 미결정으로 유지한다.

**기존 계획의 반영 위치**

- [01_divergence_research-plan.md](../../../PhysicalModels/divergence/01_divergence_research-plan.md): 추가 조사: source-to-decision 표, staged plan 보정 1
- [02_divergence_core-concepts.md](../../../PhysicalModels/divergence/02_divergence_core-concepts.md): 추가 조사: citation map, footprint 식과 샘플 의사코드 보정
- [04 통합 구현 계획](../../../PhysicalModels/divergence/04_divergence_integrated-implementation-plan.md): DVG-S0, DVG-S1
- [progress.json](../../../PhysicalModels/divergence/progress.json)의 기존 시험 ID: DVG.Contract.Handoff, DVG.Ref.ZeroIdentity

**구현·시험 단계에 연결하는 방식**

S0의 각도·단위 계약과 S1 샘플 생성에 앞서 H/V convention을 결정해야 한다는 검토 항목의 배경으로만 사용한다.

**이 논문에서 가져오지 않은 내용**

r*tan(H/2) 식, radians API, 타원 분포, zero identity 또는 전각 선택을 이 논문이 규정한다고 인용할 수 없다. radians는 RGL 고정 헤더, identity는 프로젝트 계약의 근거다.

**남은 근거·계획의 공백 [보류]**

원문 확인 전 정량적인 divergence 식의 근거로는 [보류]. 현재 연결은 주제 동기 수준이다.

시험 ID는 관련 검토 위치를 가리키며 논문에 실린 시험명이거나 현재 Unreal에 등록·통과한 시험이라는 뜻이 아니다. 이번 문서 갱신은 `progress.json`의 상태를 바꾸지 않는다.

[전체 논문→구현 계획 추적표](../implementation-citation-map.md)

## 활용과 한계

기존 문헌 요약의 관련 범위는 LiDAR beam divergence 계측과 각도 convention이다. 설계 근거와 적용 한계는 기존 `01/02/03` 문서를 따른다. 이번 보관 작업은 논문 전체를 새로 검토했거나 프로젝트 센서 모델·통계·성능을 검증했다는 뜻이 아니다.

PDF는 원본 바이트를 보존한다. 다른 판본을 확보하면 기존 파일을 덮어쓰지 않고 파일명·버전·출처·해시를 별도로 기록한다.

[모듈 논문 목록](README.md) · [전체 보관함](../README.md)
