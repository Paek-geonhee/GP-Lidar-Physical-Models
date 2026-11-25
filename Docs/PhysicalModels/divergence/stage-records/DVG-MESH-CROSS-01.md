# DVG-MESH-CROSS-01 EllipticalCone와 FrustumMask 교차 비교

2026-11-14, main. 비교 대상은 공통 마스크 110의 FrustumMask와 공통 마스크 110에 원뿔 전용 비트 7을 적용한 EllipticalCone이다.

## 핵심 개념과 설계

성능 측정은 StreetCanyon의 이동 10센서×1,224 ray에서 수행한다. FIRST, Noise OFF, H/V 전각 0.15°, 보조 광선 한도 57, 목표 10 Hz, PIE NullRHI를 고정한다. 새 Editor와 새 World를 매회 열고 10초 예열 후 30초를 측정한다. 순서는 EllipticalCone→FrustumMask / FrustumMask→EllipticalCone / EllipticalCone→FrustumMask이며 각 비교 쌍의 설정 seed는 104729/130363/155921이다. [실험 프로토콜](../../../EXPERIMENT_PROTOCOL.md), [연구 계획](../01_divergence_research-plan.md), [핵심 개념](../02_divergence_core-concepts.md)

품질 검증은 실제 RGL에서 경사면과 부분 가림 두 종류(동일 entity와 별도 entity)를 측정한다. H/V 전각 0.60°/0.20° 및 0.20°/0.60°, FIRST와 LAST, 보조 한도 1·8·57을 동일하게 사용한다. 각 방향의 실제 첫 교차를 수집한 31,417개 고밀도 RGL 광선에서 유클리드 거리의 최소·최대와 표면을 기준으로 잡는다. Native 발산 API 결과도 별도 참조로 수집한다. 부분 가림의 앞·뒤 깊이는 10 m와 12 m이고 동일 entity라도 표면 깊이로 구분한다. 품질 fixture는 캡처와 난수에 의존하지 않는 고정 pure-geometry 장면이다.

## 트러블슈팅

최초 성능 시도 세 건은 시작 GPU 평균 29.3%, 55.2%, 37.5%로 relaxed-v2의 10% 이하 기준을 넘었다. 당시 사용자가 대기를 요청해 중단했고, GPU 작업 종료 후 다시 시작했다. 첫 유효 시도는 시작 CPU 평균 14.15%, GPU 0%였다. 기능 게이트는 원본 수신과 모드 확인에 사용했다.

## 자동화 테스트 결과

업데이트된 Editor Development 빌드와 Unreal 자동화 10/10을 통과했다. 양 경로의 고정 4센서 게이트에서 ROS 2 원본 수신과 계측 회계를 확인했다. 품질 검증은 각 경로에서 36조건을 실행했다. 표면 일치는 12조건씩 집계했으며 거리 오차는 표면까지 일치한 조건에 대해서만 집계했다.

| 보조 광선 한도 | EllipticalCone 표면 일치 / 거리 MAE | FrustumMask 표면 일치 / 거리 MAE |
| ---: | ---: | ---: |
| 1 | 9/12 / 0.00 mm | 8/12 / 23.07 mm |
| 8 | 10/12 / 0.01 mm | 9/12 / 9.41 mm |
| 57 | 10/12 / 0.01 mm | 9/12 / 9.41 mm |

한도 57에서 FIRST 표면은 양쪽 모두 6/6, LAST 표면은 EllipticalCone 4/6, FrustumMask 3/6이다. 경사면의 FIRST/LAST 네 조건에서 EllipticalCone은 기준 거리와 기록 정밀도 내에서 일치했고, FrustumMask의 절대 오차는 7.35–35.34 mm였다. 가로가 넓을 때 EllipticalCone은 두 부분 가림 모두에서 12 m 후면을 선택했고, FrustumMask는 동일 entity의 후면만 선택했다. 세로가 넓을 때는 두 경로 모두 12 m 후면을 놓쳤다. 부분 가림의 잘못된 리턴은 약 2 m 가까운 앞면이었다. 한도 8과 57에서 실제 제출 수가 동일해 광선 한도 증가만으로 결과가 개선되지 않았다. Native API는 이 고정 fixture의 12/12 표면에서 일치했다. [품질 원시 CSV](../../../../Artifacts/DivergenceRuntime/dvg-cone-cross-20261114-01-quality/quality.csv), [집계](../../../../Artifacts/DivergenceRuntime/cone-cross-20261114-01/quality-summary.json)

### 10센서 World 재생성 [측정]

GPU 작업 종료 후 여섯 실행이 시작 유휴 기준을 통과했다. 시작 GPU 평균은 모두 0%, 계측 중 시스템 GPU 평균은 2.00–2.41%였다. 동일 Editor 바이너리, 원본 ROS 2 수신, 배치 회계, World ID 여섯 개와 쌍별 동일 seed를 확인했다. 전체 지연은 원 요청에서 Native 발행 완료까지이며 평균·p95·최대는 모두 완료 배치 기준이다. [반복별 수치와 실행 ID](../../../../Artifacts/DivergenceRuntime/cone-cross-20261114-01/performance-summary.json)

| 순서 | 경로 | 평균 / p95 / 최대 (ms) | 완료 배치 | 미발급 |
| ---: | --- | ---: | ---: | ---: |
| 1 | EllipticalCone all | 72.35 / 82.39 / 95.36 | 300 | 0 |
| 2 | FrustumMask 110 | 73.86 / 86.20 / 99.14 | 300 | 0 |
| 3 | FrustumMask 110 | 72.80 / 79.74 / 87.64 | 300 | 0 |
| 4 | EllipticalCone all | 72.04 / 80.08 / 90.71 | 300 | 0 |
| 5 | EllipticalCone all | 72.23 / 79.22 / 84.51 | 296 | 4 |
| 6 | FrustumMask 110 | 74.55 / 81.87 / 90.72 | 297 | 3 |

완료 배치를 합치면 EllipticalCone은 평균 72.21 ms, p95 80.30 ms, 최대 95.36 ms였고 FrustumMask는 73.73 / 82.25 / 99.14 ms였다. 두 경로 모두 100 ms 이상 배치와 busy-drop은 0건이었다. EllipticalCone은 세 쌍에서 전체 평균을 각각 1.50 / 0.75 / 2.33 ms 줄였다. CPU 후보 구성 평균은 9.07 대 12.46 ms였고 RGL 요청~결과 회수는 10.02 대 10.01 ms였다. 발행 서비스는 21.95 대 21.70 ms, 배치당 제출 광선은 40,515 대 40,770개였다. 동일한 보조 한도에서 실제 제출 수 차이도 함께 기록했다.

## 커밋 확정 근거

Editor 빌드, 기능 검증 및 교차 3쌍을 완료해 `progress.json`에 [측정]으로 기록했다. 성능 이점은 주로 후보 구성에 있고 전체 평균 차이는 약 2.1%였다. 기하 정확도는 고정 시험 장면으로 한정하며, 다른 장면의 일반화, 중심 miss·후면 후보 확보 및 실센서 비교가 남아 있다.

2026-11-14 [검증] 공통 capture·Scene·통합 운영 소스에 연결했다. 분리한 소스에서 Editor·Game 빌드, RGL 기능 회귀 및 ROS 2 원본 수신을 검증했다. 운영 단계와 재검증 근거 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceRuntime_2026-11-14/README.md`)
