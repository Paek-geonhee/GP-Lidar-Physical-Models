# I-P03 — Radiometric correction of laser scanning intensity data applied for terrestrial laser scanning

- 모듈: Intensity
- 저자: Nathan Sanchiz-Viel; Estelle Bretagne; El Mustapha Mouaddib; Pascal Dassonvalle
- 출판 연도: 2021
- 출판처: ISPRS Journal of Photogrammetry and Remote Sensing 172, 1–16
- DOI: [10.1016/j.isprsjprs.2020.11.015](https://doi.org/10.1016/j.isprsjprs.2020.11.015)
- 원문 안내: [출처 페이지](https://doi.org/10.1016/j.isprsjprs.2020.11.015)
- 최초 조사일: 2026-10-17 (기존 모듈 문서 기록)
- 보관 상태 확인일: 2026-10-18 (Asia/Seoul)
- 관련 범위: TLS intensity의 거리·입사각·장비 영향 보정
- 조사 근거: [기존 문헌 요약 §3](../../../PhysicalModels/intensity/03_intensity_literature-summary.md)

## 원문 확보 상태

- 상태: `pdf_saved` — 원문 PDF 확보
- 파일: [원본 PDF](2021_Sanchiz-Viel_TLS_Radiometric_Correction.pdf)
- 버전: HAL hal-03042545v1 저자 기탁본; 출판본과 구분하며 PDF 표제·DOI로 식별
- 다운로드 출처: [PDF](https://hal.science/hal-03042545/document)
- 저장일: 2026-10-18
- 페이지 수: 32
- 파일 크기: 8640501 bytes
- SHA-256: `95828bb51d43179bb0720c50fcfb147a4cd980bd55be7960f322888b4b31452c`
- 식별 확인: PDF 파싱 성공, 첫 3페이지에서 제목과 DOI 확인
- 권리 고지: HAL PDF 표지: Creative Commons Attribution-NonCommercial 4.0 (CC BY-NC 4.0).
- 기관 저장소 식별자: [기탁본](https://hal.science/hal-03042545v1)

## 구현 계획에 반영한 근거

- 추적 기록일: 2026-10-18 (Asia/Seoul). 기존 계획의 인용 연결을 정리한 `[계획]` 기록이다.
- 확인 수준: **원문 PDF의 관련 절·식 확인**
- 근거 위치: HAL PDF 9쪽 §2.4, 10쪽 Figure 2·§3, 15쪽 §3.2.3, 17쪽 §4.1. HAL 표지 1쪽을 포함한 번호이며 본문 인쇄 쪽수는 각각 8·9·14·16.
- 외부 출처: [DOI 또는 기관·출판사 페이지](https://hal.science/hal-03042545v1)

**출처에서 사용한 내용**

intensity는 광학·전자·소프트웨어 처리를 거친 DN이며, raw intensity를 표면 반사율 관련 값으로 보정하려면 거리·입사각별 calibration target 관측과 조건·모델이 필요함을 설명한다.

**계획으로 옮긴 해석·결정**

native intensity를 reflectivity와 동일시하지 않고 보정 여부·계수 버전·표적·단위를 구분한다. 입력·측정 근거가 없을 때 감쇠·정규화 모델을 1차 기본 경로에 추가하지 않는다.

**기존 계획의 반영 위치**

- [01_intensity_research-plan.md](../../../PhysicalModels/intensity/01_intensity_research-plan.md): §11 source-to-decision, §11.1.4 정규화
- [02_intensity_core-concepts.md](../../../PhysicalModels/intensity/02_intensity_core-concepts.md): §10.1 Radiometric correction, §10.2·10.3 calibration/normalization
- [04 통합 구현 계획](../../../PhysicalModels/intensity/04_intensity_integrated-implementation-plan.md): INT-S1, INT-S3, INT-S6
- [progress.json](../../../PhysicalModels/intensity/progress.json)의 기존 시험 ID: RGL.Intensity.ContractReview, RGL.Intensity.ReturnMapping, INT.AB.I-Z-I-N-U-Z-I-C-U-C

**구현·시험 단계에 연결하는 방식**

S1의 source/단위 및 보정 범위, S3의 입력 field/provenance handoff, S6의 비교 조건 기록에 연결한다. per-return mapping 자체는 공통 계약에서 온다.

**이 논문에서 가져오지 않은 내용**

HAL 기탁본의 장비·표적·스케일·보정식·계수를 프로젝트 기본값으로 채택하지 않는다. DefaultIntensity·ReflectivityAlpha·fallback 순서나 실제 ROS field 준수를 이 논문이 증명하지 않는다.

**남은 근거·계획의 공백 [보류]**

04에는 calibration 실행을 별도 필수 stage로 정하지 않았다. 실제 calibration의 계수 버전·target manifest schema·시험 ID는 미정이며 후속 범위 승인 전 [보류]다.

시험 ID는 관련 검토 위치를 가리키며 논문에 실린 시험명이거나 현재 Unreal에 등록·통과한 시험이라는 뜻이 아니다. 이번 문서 갱신은 `progress.json`의 상태를 바꾸지 않는다.

[전체 논문→구현 계획 추적표](../implementation-citation-map.md)

## 활용과 한계

기존 문헌 요약의 관련 범위는 TLS intensity의 거리·입사각·장비 영향 보정이다. 설계 근거와 적용 한계는 기존 `01/02/03` 문서를 따른다. 이번 보관 작업은 논문 전체를 새로 검토했거나 프로젝트 센서 모델·통계·성능을 검증했다는 뜻이 아니다.

PDF는 원본 바이트를 보존한다. 다른 판본을 확보하면 기존 파일을 덮어쓰지 않고 파일명·버전·출처·해시를 별도로 기록한다.

[모듈 논문 목록](README.md) · [전체 보관함](../README.md)
