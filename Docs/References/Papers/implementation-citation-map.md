# 논문에서 구현 계획까지의 인용 추적

- 기록일: 2026-10-18 (Asia/Seoul)
- 상태: [계획] — 문헌·설계 근거를 정리한 기록이며 구현·기능·통계·성능 완료를 의미하지 않는다.
- 대상: 기존 조사 논문 10편. PDF 발췌 확인 4편, 출판사 초록 확인 1편, 기존 제목·서지 범위를 유지한 5편. 전체 논문 완독 목록이 아니다.

## 기록 방법과 읽는 순서

각 논문 카드의 `구현 계획에 반영한 근거` 절을 상세 기록으로 사용한다. `출처의 확인 내용 → 기존 01/02의 설계 해석 → 04의 구현 단계 → progress.json의 기존 시험 ID → 가져오지 않은 내용·남은 한계` 순서로 추적한다. [JSON 목록](implementation-citation-map.json)은 같은 연결을 기계 판독 형식으로 보관한다.

최초 `01/02/03`의 조사일은 2026-10-17이다. 원문 4편의 관련 절·식과 Kukko 초록은 이번 2026-10-18 추적 작업에서 추가 확인했다. 현재 PDF가 있다는 사실을 최초 계획 작성 당시 본문을 읽었다는 증거로 사용하지 않는다. 04 단계와의 연결은 기존 문서에 기록된 내용을 이번에 대조한 결과이며 작성자의 과거 의사결정을 새로 추정한 기록이 아니다.

PDF 쪽수는 저장된 파일의 첫 페이지를 1로 센다. HAL 기탁본은 표지가 있어 논문 인쇄 쪽수와 1쪽 차이가 난다. 미확보 논문에는 가상의 페이지·식 번호나 직접 인용문을 만들지 않았다. 문헌 요지는 한국어로 재서술하고 프로젝트에서 변형한 부분을 별도 표시했다.

## 논문별 연결

| ID·논문 카드 | 이번 추적의 확인 범위 | 계획의 채택·해석 | 관련 단계 |
|---|---|---|---|
| [N-P01 · Derek D. Lichti (2007)](noise/2007_Lichti_AM-CW_Error_Modelling.md) | 기존 제목·서지 범위; 본문 미확인 | 각도·거리 측정 상태를 분리하고 calibration에 의한 계통 성분과 무작위 Noise를 구분한다. 논문의 장비 계수·정확도 수치를 프로젝트 기본값으로 복사하지 않는다. | N-01, N-02, N-06 |
| [N-P02 · Miloud Mezian (2016)](noise/2016_Mezian_Uncertainty_Propagation.md) | 원문 PDF의 관련 절·식 확인 | 프로젝트 측정 상태 q=(az,el,d)에서 Σp≈JΣqJᵀ를 검토 기준으로 두고, 입력축 독립이 XYZ 독립을 뜻하지 않음을 기록한다. calibration 잔차와 Noise 표본 통계를 구분한다. | N-01, N-05, N-06 |
| [D-P01 · Alexander N. Morozov (2006)](divergence/2006_Morozov_Beam_Divergence_Meter.md) | 기존 제목·서지 범위; 본문 미확인 | divergence를 단위 있는 각도 측정량으로 취급하고 full-angle/half-angle convention을 설정에 명시한다. 어느 convention을 선택할지는 미결정으로 유지한다. | DVG-S0, DVG-S1 |
| [D-P02 · David J. Harding (2005)](divergence/2005_Harding_Carabajal_ICESat_Footprint.md) | 원문 PDF의 관련 절·식 확인 | 한 중심 hit를 footprint 전체의 관측으로 대신하지 않고 공간적으로 다른 표면의 실제 후보를 수집한다. 얇은 전경·후면·경계 장면으로 coverage와 후보 분포를 확인하는 설계 동기로 사용한다. | DVG-S1, DVG-S3, DVG-S6 |
| [D-P03 · M. A. Hofton (2000)](divergence/2000_Hofton_Minster_Blair_Waveform_Decomposition.md) | 기존 제목·서지 범위; 본문 미확인 | 여러 return을 하나의 원 ray에 대응하는 관측 성분·후보 집합의 문제로 보고 후보 수집과 return 선택을 분리한다. 실제 후보가 없는 Second/Last를 생성하지 않는다. | DVG-S3, DVG-S4 |
| [D-P04 · Yaotao Luo (2023)](divergence/2023_Luo_LESS_LiDAR_Ray_Tracing.md) | 원문 PDF의 관련 절·식 확인 | center+supplemental reference에서 실제 Scene 교차 후보를 수집하고 sample 수별 coverage·return 개수·추가 ray 배수·처리시간을 비교한다. native/CPU와 독립/통합 비교는 별도 조건으로 둔다. | DVG-S1, DVG-S3, DVG-S6 |
| [I-P01 · Antero Kukko (2008)](intensity/2008_Kukko_Incidence_Angle_Intensity.md) | 출판사 초록 확인; 본문 미확보 | 입사각 효과를 native/material 입력과 구분되는 잠재 보정 요인으로 남기고, 법선·광선·센서 응답이 확인되기 전에는 별도 각도항을 기본 경로에 곱하지 않는다. | INT-S1, INT-S2, INT-S6 |
| [I-P02 · Franco Coren (2006)](intensity/2006_Coren_Sterzai_Radiometric_Correction.md) | 기존 제목·서지 범위; 본문 미확인 | raw/native intensity와 calibration·normalization 결과를 별도 provenance로 취급하고 보정 계수·기준 표적 없이 native 값을 calibrated reflectance라고 부르지 않는다. | INT-S1, INT-S2, INT-S6 |
| [I-P03 · Nathan Sanchiz-Viel (2021)](intensity/2021_Sanchiz-Viel_TLS_Radiometric_Correction.md) | 원문 PDF의 관련 절·식 확인 | native intensity를 reflectivity와 동일시하지 않고 보정 여부·계수 버전·표적·단위를 구분한다. 입력·측정 근거가 없을 때 감쇠·정규화 모델을 1차 기본 경로에 추가하지 않는다. | INT-S1, INT-S3, INT-S6 |
| [I-P04 · Dario Carrea (2016)](intensity/2016_Carrea_Oren-Nayar_Intensity_Correction.md) | 기존 제목·서지 범위; 본문 미확인 | material 반응은 native field와 별도 입력으로 취급하고 Oren–Nayar는 MaterialModel의 조사 후보로만 남긴다. ReflectivityAlpha와 reflectivity를 곱하는 임의 결합식은 채택하지 않는다. | INT-S1, INT-S2, INT-S6 |

## 논문과 별도로 정한 계약

| 계획 항목 | 실제 근거와 구분 |
|---|---|
| Noise angular-ray/hitpoint의 적용 위치, 거리 sigma의 base+rise*d | RGL 공식 Gaussian noise 문서와 고정 API. Lichti·Mezian의 식으로 인용하지 않는다. |
| UE/RGL 좌표·cm/m·센서 원점, Game Thread/Worker, Scene 수명 | 프로젝트 구현 계약·기존 코드의 경계다. 학술 논문이 구현을 검증한 것으로 쓰지 않는다. |
| seed tuple, CaptureKey/RayKey/ReturnKey, compact sidecar | 프로젝트 재현성·식별 계약이다. 논문이 이 ID 체계를 제공하지 않는다. |
| H/V 전각·반각, tan footprint, center sample 0, grouping/tie-break | 프로젝트가 결정할 설계다. Morozov·Harding에서 완성된 알고리즘을 가져온 것으로 쓰지 않는다. |
| stratified/저분산 sampling의 일반 원리 | PBRT 기술서의 근거다. 논문 10편의 직접 근거와 구분한다. |
| DefaultIntensity, ReflectivityAlpha, native 우선 fallback | RGL API·현 설정 및 프로젝트의 미결정 제안이다. Intensity 논문에서 계수·우선순위를 얻은 것이 아니다. |
| ROS PointCloud2 field·frame·count | ROS 메시지 문서와 실제 subscriber 확인 대상이다. intensity calibration 논문의 판정 기준과 구분한다. |

## 연결하면서 확인한 공백 [보류]

- N-P02: 02에는 covariance/error-ellipse 분석이 있지만 04에는 별도 필수 산출물·시험 ID가 확정되지 않았다. N-01/N-05/N-06은 검토 위치로만 연결했다.
- D-P01·D-P03: 서지 주제만으로 beam 각도식이나 waveform decomposition 알고리즘을 채택했다고 말할 수 없다. 원문 확인 전 정량적 근거는 보류한다.
- I-P01·I-P02: CPU의 추가 거리/각도 보정이 없다는 계약과 native 관측값의 물리적 불변성을 구분해야 한다. 입력을 고정한 identity/source precedence 검사로 해석한다.
- I-P03: calibration의 계수 버전·target 기록 필요성은 설계 입력이다. 구체 manifest schema나 별도 calibration 구현 stage가 확정된 것은 아니다.
- I-P04: Oren–Nayar는 조사 후보다. MaterialModel 식·거칠기·alpha 결합 및 계수는 미결정이다.

문헌과의 연결만으로 stage·시험 상태를 올리지 않는다. `progress.json`, 구현 소스, 실제 시험 결과 및 원시 실험 기록은 이번 변경에서 갱신하지 않았다.

## 관련 목록

- [논문 보관함](README.md)
- [논문 외 기술서·API 출처](supporting-sources.md)
- [Noise 04 구현 계획](../../PhysicalModels/noise/04_noise_integrated-implementation-plan.md)
- [Divergence 04 구현 계획](../../PhysicalModels/divergence/04_divergence_integrated-implementation-plan.md)
- [Intensity 04 구현 계획](../../PhysicalModels/intensity/04_intensity_integrated-implementation-plan.md)
