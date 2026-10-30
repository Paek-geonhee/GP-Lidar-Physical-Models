# Intensity 문헌 요약

> 원문 보관: [Intensity 논문 목록](../../References/Papers/intensity/README.md). 공개 PDF 확보 여부와 서지 카드는 목록에서 구분한다. 2026-10-18 보관 작업은 아래 최초 조사일·열람 범위 및 `[계획]` 상태를 변경하지 않는다.

상태: **[계획]** (문헌 검토 및 설계 입력이며 구현·측정 보고서가 아님)

이 문서는 2026-10-17(Asia/Seoul)에 실제로 확인한 DOI landing page와 ROS 2 문서의 서지정보·제목을 요약한다. 문헌의 존재나 연구 범위를 이 프로젝트 구현의 검증 결과로 해석하지 않는다. 설계 계약과 단계별 적용은 [`01_intensity_research-plan.md`](01_intensity_research-plan.md), 결정적 모델·불변식은 [`02_intensity_core-concepts.md`](02_intensity_core-concepts.md)에 있다.

## 1. 입사각과 laser-scanner intensity

- **저자:** Antero Kukko, Sanna Kaasalainen, Paula Litkey
- **정확한 제목:** “Effect of incidence angle on laser scanner intensity and surface data”
- **학술지·유형·연도:** *Applied Optics* 47(7), 학술 논문, 2008
- **DOI:** [10.1364/ao.47.000986](https://doi.org/10.1364/ao.47.000986)
- **접근일:** 2026-10-17 (Asia/Seoul)
- **핵심 주장(출처 범위):** 제목과 서지정보상 입사각이 laser scanner intensity 및 surface data에 미치는 효과를 연구한다.
- **Intensity 설계 적용 [계획]:** 입사각을 잠재적 보정 입력으로 분리하고, 법선·광선이 검증된 경우에만 별도 opt-in 모델로 평가한다. native/entity intensity에 자동으로 각도항을 다시 곱하지 않는다.
- **직접 일반화할 수 없는 한계:** DOI 페이지에서 확인한 것은 서지정보와 제목이며, 프로젝트 센서의 파장·수광기·출력 스케일·재질·법선 계산을 제공하지 않는다. 따라서 특정 `cos(theta)` 식, 계수, 상한을 구현값으로 일반화할 수 없다.

## 2. Laser scanning radiometric correction

- **저자:** Franco Coren, Paolo Sterzai
- **정확한 제목:** “Radiometric correction in laser scanning”
- **학술지·유형·연도:** *International Journal of Remote Sensing*, 학술 논문, 2006
- **DOI:** [10.1080/01431160500217277](https://doi.org/10.1080/01431160500217277)
- **접근일:** 2026-10-17 (Asia/Seoul)
- **핵심 주장(출처 범위):** 제목과 서지정보상 laser scanning의 radiometric correction을 다룬다.
- **Intensity 설계 적용 [계획]:** raw/native intensity와 calibration·normalization 결과를 별도 provenance와 stage로 보관한다. 보정 계수가 없으면 native RGL field 스케일을 calibrated reflectance라고 부르지 않는다.
- **직접 일반화할 수 없는 한계:** DOI 페이지에는 이 프로젝트의 sensor response, target, 거리 범위, 계수 또는 ROS encoding이 없다. 프로젝트 기본값 100.0이나 alpha 0.1의 물리적 보정값을 이 논문에서 도출할 수 없다.

## 3. Terrestrial laser scanning intensity 보정

- **저자:** Nathan Sanchiz-Viel, Estelle Bretagne, El Mustapha Mouaddib, Pascal Dassonvalle
- **정확한 제목:** “Radiometric correction of laser scanning intensity data applied for terrestrial laser scanning”
- **학술지·유형·연도:** *ISPRS Journal of Photogrammetry and Remote Sensing* 172, 학술 논문, 2021
- **DOI:** [10.1016/j.isprsjprs.2020.11.015](https://doi.org/10.1016/j.isprsjprs.2020.11.015)
- **접근일:** 2026-10-17 (Asia/Seoul)
- **핵심 주장(출처 범위):** 제목과 서지정보상 terrestrial laser scanning에 적용한 laser scanning intensity data의 radiometric correction을 연구한다.
- **Intensity 설계 적용 [계획]:** calibration target, 계수, normalization 버전을 명시하는 별도 실험 계약을 만든다. 1차 target에서는 거리 attenuation을 기본 경로에 넣지 않고, 보정 전·후 값을 혼동하지 않는다.
- **직접 일반화할 수 없는 한계:** 프로젝트 RGL/Unreal raytrace가 논문의 장비·관측 기하·재질과 동일하다는 근거가 없다. 논문 제목만으로 역제곱식, 대기항, 단위 또는 실시간 CPU API를 정당화할 수 없다.

## 4. Reflectance/material response 모델

- **저자:** Dario Carrea, Antonio Abellan, Florian Humair, Battista Matasci, Marc-Henri Derron, Michel Jaboyedoff
- **정확한 제목:** “Correction of terrestrial LiDAR intensity channel using Oren–Nayar reflectance model: An application to lithological differentiation”
- **학술지·유형·연도:** *ISPRS Journal of Photogrammetry and Remote Sensing*, 학술 논문, 2016
- **DOI:** [10.1016/j.isprsjprs.2015.12.004](https://doi.org/10.1016/j.isprsjprs.2015.12.004)
- **접근일:** 2026-10-17 (Asia/Seoul)
- **핵심 주장(출처 범위):** 제목과 서지정보상 Oren–Nayar reflectance model을 사용해 terrestrial LiDAR intensity channel을 보정하고 암석학적 구분에 적용한다.
- **Intensity 설계 적용 [계획]:** `Reflectivity`/material 입력은 native intensity와 다른 provenance로 유지한다. Oren–Nayar는 `MaterialModel` 후보일 뿐이며, `DefaultIntensity × reflectivity × alpha` 같은 식을 승인 없이 채택하지 않는다.
- **직접 일반화할 수 없는 한계:** 프로젝트 material scalar, 거칠기 파라미터, 파장, 입사·관측 기하가 논문 조건과 일치한다는 증거가 없다. 따라서 해당 모델의 파라미터나 lithology 결과를 Unreal material 전체에 직접 적용할 수 없다.

## 5. ROS 2 PointCloud2 권위 문서

- **기관:** Open Robotics
- **정확한 제목:** “msg/PointCloud2 Documentation”
- **문서 유형·연도:** ROS 2 `sensor_msgs` API 문서 페이지, 2020 문서 페이지
- **안정 URL:** [https://docs.ros2.org/latest/api/sensor_msgs/msg/PointCloud2.html](https://docs.ros2.org/latest/api/sensor_msgs/msg/PointCloud2.html)
- **접근일:** 2026-10-17 (Asia/Seoul)
- **핵심 주장(출처 범위):** `fields`가 binary point-data layout을 설명하고, header가 acquisition time과 coordinate frame을 제공하며, intensity 같은 추가 채널을 담을 수 있다고 raw message 정의에 명시한다.
- **Intensity 설계 적용 [계획]:** ROS2 검증에서 `x,y,z,intensity`의 field name·datatype·offset·point_step, header frame/stamp, height/width·row_step·data 크기, finite 값과 sensor topic 분리를 확인한다. 이는 transport/schema 검사이지 물리 calibration의 증명이 아니다.
- **직접 일반화할 수 없는 한계:** 문서는 프로젝트 topic 이름, RGL field의 실제 encoding, per-sensor 분배 또는 intensity 값의 물리적 정확도를 보장하지 않는다. 실제 publish message를 별도 측정하지 않고 준수 완료로 표현할 수 없다.

## 6. 설계에 반영되는 공통 결론 [계획]

1. native intensity와 material reflectivity는 서로 다른 관측/입력 의미로 보존한다.
2. 거리·입사각·radiometric calibration은 문헌상 중요한 보정 맥락이지만, 프로젝트 계수·단위·센서 응답을 측정하기 전에는 1차 기본 경로에 넣지 않는다. attenuation은 opt-in 확장으로 `[보류]`한다.
3. `유효 native → material 모델(식 보류) → DefaultIntensity` fallback을 유지하고, native와 CPU 보정을 이중 적용하지 않는다.
4. finite/non-negative 및 단위(m 거리, native field 스케일) 불변식과 ROS2 PointCloud2 schema 검증은 후속 테스트 계약으로 기록한다.

문헌은 구현 완료나 Sim-to-Real 검증을 주장하지 않는다. 공통 기준 문서는 현재 worktree에 동기화되어 있지만 calibration 조건·반복·하드웨어·실험 ID에 대한 실제 실행 기록은 없으므로 해당 결과는 `[보류]`로 남긴다.

## 구현 계획으로의 인용 추적

[논문→구현 계획 추적표](../../References/Papers/implementation-citation-map.md)와 각 논문 카드에 실제 사용한 출처 범위, 기존 `01/02`의 반영 절, `04` 단계 및 기존 시험 ID를 연결했다. PDF 확보본은 관련 쪽·절·식을 추가 확인하고, 미확보 자료는 서지·초록 범위를 넘어 알고리즘을 인용하지 않는다. 최초 조사일과 이번 추가 확인일, 문헌의 내용과 프로젝트의 설계 해석을 구분한다.
