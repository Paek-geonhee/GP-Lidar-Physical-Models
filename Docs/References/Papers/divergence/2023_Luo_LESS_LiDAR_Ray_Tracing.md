# D-P04 — LESS LiDAR: A Full-Waveform and Discrete-Return Multispectral LiDAR Simulator Based on Ray Tracing Algorithm

- 모듈: Divergence
- 저자: Yaotao Luo; Donghui Xie; Jianbo Qi; Kun Zhou; Guangjian Yan; Xihan Mu
- 출판 연도: 2023
- 출판처: Remote Sensing 15(18), 4529
- DOI: [10.3390/rs15184529](https://doi.org/10.3390/rs15184529)
- 원문 안내: [출처 페이지](https://www.mdpi.com/2072-4292/15/18/4529)
- 최초 조사일: 2026-10-17 (기존 모듈 문서 기록)
- 보관 상태 확인일: 2026-10-18 (Asia/Seoul)
- 관련 범위: multi-ray footprint·waveform·discrete return과 계산 비용
- 조사 근거: [기존 문헌 요약 §1.4](../../../PhysicalModels/divergence/03_divergence_literature-summary.md)

## 원문 확보 상태

- 상태: `pdf_saved` — 원문 PDF 확보
- 파일: [원본 PDF](2023_Luo_LESS_LiDAR_Ray_Tracing.pdf)
- 버전: 출판사 공개 출판본; 실제 저장본 DOI·제목 확인 후 확정
- 다운로드 출처: [PDF](https://mdpi-res.com/d_attachment/remotesensing/remotesensing-15-04529/article_deploy/remotesensing-15-04529.pdf)
- 저장일: 2026-10-18
- 페이지 수: 25
- 파일 크기: 1930383 bytes
- SHA-256: `1bdaca66af8774a229e4eb62ec3eeca7e4193e0d9ad20ac0292ba88b6a285642`
- 식별 확인: PDF 파싱 성공, 첫 3페이지에서 제목과 DOI 확인
- 권리 고지: PDF 첫 페이지: Creative Commons Attribution 4.0 (CC BY 4.0).

## 구현 계획에 반영한 근거

- 추적 기록일: 2026-10-18 (Asia/Seoul). 기존 계획의 인용 연결을 정리한 `[계획]` 기록이다.
- 확인 수준: **원문 PDF의 관련 절·식 확인**
- 근거 위치: 저장 PDF 6–7쪽 §3.2–3.2.1, Figures 4–5; 20–21쪽 §5.2; 22쪽 §5.3 및 Table 9. PDF와 논문 쪽수 동일.
- 외부 출처: [DOI 또는 기관·출판사 페이지](https://doi.org/10.3390/rs15184529)

**출처에서 사용한 내용**

여러 실제 ray query로 beam cone을 근사하고 footprint 단면을 샘플링한다. sample 증가에 따른 비용을 설명하며 single-ray와 multi-ray 결과·계산시간을 비교한다.

**계획으로 옮긴 해석·결정**

center+supplemental reference에서 실제 Scene 교차 후보를 수집하고 sample 수별 coverage·return 개수·추가 ray 배수·처리시간을 비교한다. native/CPU와 독립/통합 비교는 별도 조건으로 둔다.

**기존 계획의 반영 위치**

- [01_divergence_research-plan.md](../../../PhysicalModels/divergence/01_divergence_research-plan.md): 추가 조사 source-to-decision, staged plan 보정 2·3·5
- [02_divergence_core-concepts.md](../../../PhysicalModels/divergence/02_divergence_core-concepts.md): §3 sample 의사코드, 추가 조사 후보·grouping·한계 및 측정 수용 기준
- [04 통합 구현 계획](../../../PhysicalModels/divergence/04_divergence_integrated-implementation-plan.md): DVG-S1, DVG-S3, DVG-S6
- [progress.json](../../../PhysicalModels/divergence/progress.json)의 기존 시험 ID: DVG.Ref.Determinism, DVG.Scene.RealCandidates, DVG.AB.I-C-U-C, DVG.AB.SequentialGPU

**구현·시험 단계에 연결하는 방식**

S1 보조 ray 생성, S3 실제 교차 query, S6 sample 배수·정확도·시간 분석의 방법상 근거다. deterministic seed와 동일 GPU 순차 실행은 프로젝트 재현성·비교 계약이다.

**이 논문에서 가져오지 않은 내용**

LESS의 원형 grid·Gaussian 에너지 가중치·scattering·waveform 후처리를 채택하지 않았다. 논문의 시간·속도비·점 수를 RGL 성능 목표로 복사하거나 center index 0·sidecar 규칙의 출처로 삼지 않는다.

**남은 근거·계획의 공백 [보류]**

프로젝트의 sample 분포·N·가중치·정확도 tolerance는 미확정이다. multi-ray가 모든 조건에서 더 정확하다는 보편 판정도 하지 않는다.

시험 ID는 관련 검토 위치를 가리키며 논문에 실린 시험명이거나 현재 Unreal에 등록·통과한 시험이라는 뜻이 아니다. 이번 문서 갱신은 `progress.json`의 상태를 바꾸지 않는다.

[전체 논문→구현 계획 추적표](../implementation-citation-map.md)

## 활용과 한계

기존 문헌 요약의 관련 범위는 multi-ray footprint·waveform·discrete return과 계산 비용이다. 설계 근거와 적용 한계는 기존 `01/02/03` 문서를 따른다. 이번 보관 작업은 논문 전체를 새로 검토했거나 프로젝트 센서 모델·통계·성능을 검증했다는 뜻이 아니다.

PDF는 원본 바이트를 보존한다. 다른 판본을 확보하면 기존 파일을 덮어쓰지 않고 파일명·버전·출처·해시를 별도로 기록한다.

[모듈 논문 목록](README.md) · [전체 보관함](../README.md)
