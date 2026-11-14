# 메쉬 발산 통합 A/B 판정

StreetCanyon 이동 10센서×1,224 원 광선, FIRST, Noise OFF, H/V 전각 0.15°, 보조 한도 57, 공통 최적화 0과 타원 전용 최적화 0. UE 5.8 Development Win64, NullRHI, RTX 4070 Laptop GPU 596.36, RGL 0.21.0, ROS 2 Jazzy. 정상 구간마다 예열 10초와 측정 30초, 10 Hz 목표, 경로별 동일 seed 104729/130363/155921. World 유지의 완료된 Legacy·FrustumMask를 재사용했고 타원 원뿔은 새 실행 ID로 재개했다. 재생성은 EllipticalCone → FrustumMask → Legacy 순서로 실행했다. [조건](unified-ab-conditions.json), [중단 기록](PAUSE.md)

## 유효성 및 결과

10센서의 54개 측정 구간이 Automation, 원본 ROS 2의 구간당 10개 topic 수신·frame·필드, capture 및 배치 회계를 통과했다. 조건별 World 유지 1개, 재생성 9개를 확인했다. 모든 정식 실행은 시작 유휴를 통과했으며, Editor DLL·RGL DLL·맵·소스 해시가 일치했다. 반복별 원시 지연, 측정 중 CPU/GPU 부하, seed, World ID 및 실행 당시 HEAD를 보존했다. [실행별 원시 위치 및 판정](unified-ab-results.json)

| World | 메쉬 경로 | CPU 평균 / p95 평균 / 최대 (ms) | Native / zero 평균 (ms) | CPU 완료 Hz | CPU busy-drop / 미발급 배치 | clipping·교차 진입 삼각형 | 후보 구성 (ms) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 유지 | Legacy | 352.57 / 385.54 / 415.22 | 46.45 / 45.82 | 2.79 | 9 / 641 | 503,339 | 266.03 |
| 유지 | FrustumMask | 200.32 / 213.11 / 224.99 | 48.86 / 48.16 | 4.80 | 18 / 450 | 180,565 | 100.14 |
| 유지 | EllipticalCone | 171.68 / 190.71 / 207.31 | 46.70 / 46.22 | 5.58 | 8 / 389 | 180,668 | 87.28 |
| 재생성 | EllipticalCone | 170.89 / 187.34 / 210.05 | 46.34 / 45.22 | 5.56 | 14 / 386 | 180,682 | 86.20 |
| 재생성 | FrustumMask | 173.36 / 190.28 / 207.16 | 45.95 / 45.96 | 5.48 | 13 / 394 | 180,572 | 90.37 |
| 재생성 | Legacy | 393.01 / 428.50 / 460.67 | 51.18 / 51.48 | 2.49 | 6 / 670 | 503,077 | 295.95 |

평균·p95·완료율·삼각형 수·후보 구성은 반복별 숫자의 평균이며 최대와 누락은 3회 전체를 사용한다. busy-drop은 10센서 보고를 배치 단위로 환산했다. 미발급은 예정 슬롯에 capture 요청이 발급되지 않은 수다. FrustumMask와 EllipticalCone은 두 World에서 Legacy보다 clipping·교차에 진입하는 삼각형과 전체 평균을 줄였다. 재생성의 전체 평균은 각각 173.36, 170.89 ms로 Legacy 393.01 ms보다 낮았다. Native 대비 공통 성능 목표와 최대 100 ms 미만 목표는 마스크 0에서 충족하지 못했다. Native 비교의 median·p95 변화와 추가 busy-drop은 반복별 집계에 있다.

## 리턴과 소스 검증

같은 마스크 0의 고정 RGL 표적에서 Legacy와 FrustumMask의 sample CSV가 바이트 단위로 일치했다. 세 CPU 경로는 각각 Native와 FIRST/LAST의 hit 유무가 14개 중 12개 일치했다. 두 불일치는 중심 광선이 놓친 표적이며 Native는 검출했다. 두 쪽 모두 hit인 10개 중 entity 일치는 경로별 9개였다. 다른 entity 가림의 LAST 한 조건에서 서로 다른 표면을 선택했다. 이전 마스크 110 및 원뿔 all 시험의 가림 결과는 그 설정으로 한정한다. [같은 마스크의 표적·리턴 근거](baseline-quality.json), [비대칭 빔·부분 가림 결과](../DivergenceComparison_2026-11-14/quality-summary.json)

독립 스냅샷의 Editor·Game Win64 Development 빌드와 기준·최적화 모드별 순수 기하 및 관련 회귀를 통과했다. [빌드·회귀 근거](geometry-verification.json) 운영 런타임은 미커밋 공통 capture·Scene·통합 경로와 연결되어 별도 소스 반영 범위로 남긴다. 이번 A/B의 통과 범위는 원본 수신과 데이터 계약, 실제 표적 검증 및 Legacy 대비 개선이다. 전체 물리 검증의 Native 성능·coverage 목표는 미달로 기록했다. [단계 기록](../../PhysicalModels/divergence/stage-records/DVG-MESH-CONE-01.md)
