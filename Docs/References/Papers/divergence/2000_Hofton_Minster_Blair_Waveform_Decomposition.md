# D-P03 — Decomposition of laser altimeter waveforms

- 모듈: Divergence
- 저자: M. A. Hofton; J. B. Minster; J. B. Blair
- 출판 연도: 2000
- 출판처: IEEE Transactions on Geoscience and Remote Sensing 38(4), 1989–1996
- DOI: [10.1109/36.851780](https://doi.org/10.1109/36.851780)
- 원문 안내: [출처 페이지](https://doi.org/10.1109/36.851780)
- 최초 조사일: 2026-10-17 (기존 모듈 문서 기록)
- 보관 상태 확인일: 2026-10-18 (Asia/Seoul)
- 관련 범위: waveform의 다중 성분과 return 후보 해석
- 조사 근거: [기존 문헌 요약 §1.3](../../../PhysicalModels/divergence/03_divergence_literature-summary.md)

## 원문 확보 상태

- 상태: `reference_only` — 원문 PDF 미확보, 서지정보·출처 보관
- 사유: 해당 IEEE 논문과 일치하는 공개 PDF를 확보하지 못했다. NASA의 1999년 Gaussian Decomposition 보고서는 별도 자료이므로 이 논문으로 대체 저장하지 않는다.
- 후속 확보: 출판사·기관 저장소의 공개본 또는 사용자가 제공한 이용 가능한 원문을 확인한 뒤 추가한다.

## 구현 계획에 반영한 근거

- 추적 기록일: 2026-10-18 (Asia/Seoul). 기존 계획의 인용 연결을 정리한 `[계획]` 기록이다.
- 확인 수준: **기존 제목·서지 범위; 본문 미확인**
- 근거 위치: 기존 03 §1.3의 제목·저자·저널 서지 확인. 해당 IEEE 논문 PDF와 본문 절·식·페이지 미확인.
- 외부 출처: [DOI 또는 기관·출판사 페이지](https://doi.org/10.1109/36.851780)

**출처에서 사용한 내용**

laser altimeter waveform decomposition을 다루는 연구라는 서지 주제를 사용했다.

**계획으로 옮긴 해석·결정**

여러 return을 하나의 원 ray에 대응하는 관측 성분·후보 집합의 문제로 보고 후보 수집과 return 선택을 분리한다. 실제 후보가 없는 Second/Last를 생성하지 않는다.

**기존 계획의 반영 위치**

- [01_divergence_research-plan.md](../../../PhysicalModels/divergence/01_divergence_research-plan.md): 추가 조사 source-to-decision, staged plan 보정 3
- [02_divergence_core-concepts.md](../../../PhysicalModels/divergence/02_divergence_core-concepts.md): §5 후보 grouping, 추가 조사 실제 다중 후보·시뮬레이션 및 후보 계약
- [04 통합 구현 계획](../../../PhysicalModels/divergence/04_divergence_integrated-implementation-plan.md): DVG-S3, DVG-S4
- [progress.json](../../../PhysicalModels/divergence/progress.json)의 기존 시험 ID: DVG.Scene.RealCandidates, DVG.Return.Grouping

**구현·시험 단계에 연결하는 방식**

S3 실제 후보 수집과 S4 grouping/return 정책을 구분한 설계의 주제 동기다. 후보 수 이내로 출력한다는 검사는 프로젝트 요구에서 나온다.

**이 논문에서 가져오지 않은 내용**

waveform 성분과 기하 ray hit는 동등하지 않다. 논문의 decomposition 알고리즘·Gaussian fitting을 구현한 것으로 쓰거나 First/Last/Strongest enum·tie-break의 근거로 삼지 않는다.

**남은 근거·계획의 공백 [보류]**

본문 알고리즘의 직접 활용은 원문 확보 전 [보류]. NASA의 제목이 다른 1999년 보고서를 해당 2000년 IEEE 논문으로 대체하지 않는다.

시험 ID는 관련 검토 위치를 가리키며 논문에 실린 시험명이거나 현재 Unreal에 등록·통과한 시험이라는 뜻이 아니다. 이번 문서 갱신은 `progress.json`의 상태를 바꾸지 않는다.

[전체 논문→구현 계획 추적표](../implementation-citation-map.md)

## 활용과 한계

기존 문헌 요약의 관련 범위는 waveform의 다중 성분과 return 후보 해석이다. 설계 근거와 적용 한계는 기존 `01/02/03` 문서를 따른다. 이번 보관 작업은 논문 전체를 새로 검토했거나 프로젝트 센서 모델·통계·성능을 검증했다는 뜻이 아니다.

PDF는 원본 바이트를 보존한다. 다른 판본을 확보하면 기존 파일을 덮어쓰지 않고 파일명·버전·출처·해시를 별도로 기록한다.

[모듈 논문 목록](README.md) · [전체 보관함](../README.md)
