# N-P02 — UNCERTAINTY PROPAGATION FOR TERRESTRIAL MOBILE LASER SCANNER

- 모듈: Noise
- 저자: Miloud Mezian; Bruno Vallet; Bahman Soheilian; Nicolas Paparoditis
- 출판 연도: 2016
- 출판처: ISPRS Archives XLI-B3, 331–335
- DOI: [10.5194/isprs-archives-XLI-B3-331-2016](https://doi.org/10.5194/isprs-archives-XLI-B3-331-2016)
- 원문 안내: [출처 페이지](https://isprs-archives.copernicus.org/articles/XLI-B3/331/2016/)
- 최초 조사일: 2026-10-17 (기존 모듈 문서 기록)
- 보관 상태 확인일: 2026-10-18 (Asia/Seoul)
- 관련 범위: 각도·거리 측정 불확실성의 점 공분산 전파
- 조사 근거: [기존 문헌 요약 §2](../../../PhysicalModels/noise/03_noise_literature-summary.md)

## 원문 확보 상태

- 상태: `pdf_saved` — 원문 PDF 확보
- 파일: [원본 PDF](2016_Mezian_Uncertainty_Propagation.pdf)
- 버전: 출판사 공개 출판본
- 다운로드 출처: [PDF](https://isprs-archives.copernicus.org/articles/XLI-B3/331/2016/isprs-archives-XLI-B3-331-2016.pdf)
- 저장일: 2026-10-18
- 페이지 수: 5
- 파일 크기: 2769445 bytes
- SHA-256: `baf08214e55f4ddacf05eab4d3a7a4e754c074cfc50cef204c9e2735dfb7194c`
- 식별 확인: PDF 파싱 성공, 첫 3페이지에서 제목과 DOI 확인
- 권리 고지: 출판사 페이지: CC BY 3.0

## 서지 표기 차이

출판사 웹 서지에는 C. Mezian으로 표시되지만 확보한 PDF 첫 페이지는 Miloud Mezian으로 표기한다. 보관함은 PDF 표기를 사용하고 이 차이를 남긴다.

## 구현 계획에 반영한 근거

- 추적 기록일: 2026-10-18 (Asia/Seoul). 기존 계획의 인용 연결을 정리한 `[계획]` 기록이다.
- 확인 수준: **원문 PDF의 관련 절·식 확인**
- 근거 위치: 저장 PDF 2쪽 §1.1 식 (9); 3–4쪽 §2.1–2.2 식 (14)–(16), Table 1; 4쪽 §2.3. 인쇄 쪽수 332–334.
- 외부 출처: [DOI 또는 기관·출판사 페이지](https://doi.org/10.5194/isprs-archives-XLI-B3-331-2016)

**출처에서 사용한 내용**

각도·거리와 보정·항법 오차를 관측량으로 구분하고 Jacobian을 통해 점 공분산으로 전파한다. 식 (15)는 관측 독립을 가정하고 식 (16)은 출력 XYZ 공분산을 계산하며 §2.3은 오차 타원체를 설명한다.

**계획으로 옮긴 해석·결정**

프로젝트 측정 상태 q=(az,el,d)에서 Σp≈JΣqJᵀ를 검토 기준으로 두고, 입력축 독립이 XYZ 독립을 뜻하지 않음을 기록한다. calibration 잔차와 Noise 표본 통계를 구분한다.

**기존 계획의 반영 위치**

- [01_noise_research-plan.md](../../../PhysicalModels/noise/01_noise_research-plan.md): §9.1, §9.2.2·4 오차 전파·수용 기준
- [02_noise_core-concepts.md](../../../PhysicalModels/noise/02_noise_core-concepts.md): §9.2 covariance 제안식, §9.3–9.4 측정·인용 map
- [04 통합 구현 계획](../../../PhysicalModels/noise/04_noise_integrated-implementation-plan.md): N-01, N-05, N-06
- [progress.json](../../../PhysicalModels/noise/progress.json)의 기존 시험 ID: N-CON-01, N-FN-01, N-FN-03, N-AB-01

**구현·시험 단계에 연결하는 방식**

N-01의 상관 가정·통계 tolerance 검토와 N-05/N-06의 분포·정확도 분석에 연결한다. covariance는 02의 분석 제안이며 현재 04의 별도 필수 산출물로 확정되어 있지 않다.

**이 논문에서 가져오지 않은 내용**

논문은 18개 관측량의 mobile mapping 모델이다. 프로젝트의 3변수 sensor-local 모델, elevation 정의·UE 좌표식, seed·multi-return 상관을 그대로 제공하지 않는다. Table 1 수치를 기본값으로 이식하지 않는다.

**남은 근거·계획의 공백 [보류]**

covariance/error-ellipse의 구체적인 시험 ID·허용치·산출물은 04에 명시되지 않았다. 이번 연결은 검토 위치만 식별하며 새 필수 시험이나 완료 판정을 만들지 않는다.

시험 ID는 관련 검토 위치를 가리키며 논문에 실린 시험명이거나 현재 Unreal에 등록·통과한 시험이라는 뜻이 아니다. 이번 문서 갱신은 `progress.json`의 상태를 바꾸지 않는다.

[전체 논문→구현 계획 추적표](../implementation-citation-map.md)

## 활용과 한계

기존 문헌 요약의 관련 범위는 각도·거리 측정 불확실성의 점 공분산 전파이다. 설계 근거와 적용 한계는 기존 `01/02/03` 문서를 따른다. 이번 보관 작업은 논문 전체를 새로 검토했거나 프로젝트 센서 모델·통계·성능을 검증했다는 뜻이 아니다.

PDF는 원본 바이트를 보존한다. 다른 판본을 확보하면 기존 파일을 덮어쓰지 않고 파일명·버전·출처·해시를 별도로 기록한다.

[모듈 논문 목록](README.md) · [전체 보관함](../README.md)
