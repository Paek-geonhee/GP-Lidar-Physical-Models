# I-P02 — Radiometric correction in laser scanning

- 모듈: Intensity
- 저자: Franco Coren; Paolo Sterzai
- 출판 연도: 2006
- 출판처: International Journal of Remote Sensing 27(15), 3097–3104
- DOI: [10.1080/01431160500217277](https://doi.org/10.1080/01431160500217277)
- 원문 안내: [출처 페이지](https://www.tandfonline.com/doi/full/10.1080/01431160500217277)
- 최초 조사일: 2026-10-17 (기존 모듈 문서 기록)
- 보관 상태 확인일: 2026-10-18 (Asia/Seoul)
- 관련 범위: radiometric calibration과 pseudo-reflectance
- 조사 근거: [기존 문헌 요약 §2](../../../PhysicalModels/intensity/03_intensity_literature-summary.md)

## 원문 확보 상태

- 상태: `reference_only` — 원문 PDF 미확보, 서지정보·출처 보관
- 사유: 출판사에 원문 접근이 필요한 것으로 표시되며 공개 PDF를 확보하지 못했다. 권호 연도 2006과 온라인 게시일 2007-02-22를 구분한다.
- 후속 확보: 출판사·기관 저장소의 공개본 또는 사용자가 제공한 이용 가능한 원문을 확인한 뒤 추가한다.

## 구현 계획에 반영한 근거

- 추적 기록일: 2026-10-18 (Asia/Seoul). 기존 계획의 인용 연결을 정리한 `[계획]` 기록이다.
- 확인 수준: **기존 제목·서지 범위; 본문 미확인**
- 근거 위치: 기존 03 §2의 DOI 제목·서지 확인 범위를 사용. 원문 PDF의 절·식·쪽수 미확인.
- 외부 출처: [DOI 또는 기관·출판사 페이지](https://doi.org/10.1080/01431160500217277)

**출처에서 사용한 내용**

laser scanning의 radiometric correction을 다루는 연구라는 제목·서지 범위를 사용했다.

**계획으로 옮긴 해석·결정**

raw/native intensity와 calibration·normalization 결과를 별도 provenance로 취급하고 보정 계수·기준 표적 없이 native 값을 calibrated reflectance라고 부르지 않는다.

**기존 계획의 반영 위치**

- [01_intensity_research-plan.md](../../../PhysicalModels/intensity/01_intensity_research-plan.md): §11 source-to-decision, §11.1.4 정규화
- [02_intensity_core-concepts.md](../../../PhysicalModels/intensity/02_intensity_core-concepts.md): §10.1 Radiometric correction, §10.3 입사각·거리 경계
- [04 통합 구현 계획](../../../PhysicalModels/intensity/04_intensity_integrated-implementation-plan.md): INT-S1, INT-S2, INT-S6
- [progress.json](../../../PhysicalModels/intensity/progress.json)의 기존 시험 ID: RGL.Intensity.ContractReview, RGL.Intensity.SourcePrecedence, INT.AB.I-Z-I-N-U-Z-I-C-U-C

**구현·시험 단계에 연결하는 방식**

S1의 source·단위·보정 범위 결정과 S2 source precedence에 연결한다. S6 비교에서는 raw/native/CPU 조건과 보정 여부를 명시하는 배경이다.

**이 논문에서 가져오지 않은 내용**

이 논문의 보정식·계수·정량 성능을 인용하거나 native 우선 fallback·ROS encoding·reflectivity alpha의 직접 근거로 사용할 수 없다.

**남은 근거·계획의 공백 [보류]**

원문 확보 전 보정 모델의 직접 채택은 [보류]. calibration 구현을 1차 target에 추가하지 않으며, 동일 입력을 고정한 CPU identity와 실제 센서의 거리 의존성을 구분한다.

시험 ID는 관련 검토 위치를 가리키며 논문에 실린 시험명이거나 현재 Unreal에 등록·통과한 시험이라는 뜻이 아니다. 이번 문서 갱신은 `progress.json`의 상태를 바꾸지 않는다.

[전체 논문→구현 계획 추적표](../implementation-citation-map.md)

## 활용과 한계

기존 문헌 요약의 관련 범위는 radiometric calibration과 pseudo-reflectance이다. 설계 근거와 적용 한계는 기존 `01/02/03` 문서를 따른다. 이번 보관 작업은 논문 전체를 새로 검토했거나 프로젝트 센서 모델·통계·성능을 검증했다는 뜻이 아니다.

PDF는 원본 바이트를 보존한다. 다른 판본을 확보하면 기존 파일을 덮어쓰지 않고 파일명·버전·출처·해시를 별도로 기록한다.

[모듈 논문 목록](README.md) · [전체 보관함](../README.md)
