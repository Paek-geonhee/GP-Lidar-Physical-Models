# EllipticalCone LAST 단일 순회 선택

## 구현

EllipticalCone `all`에서 `-RGLDvgLastSelection`을 주면 단일 LAST가 유효 hit를 한 번 훑으면서 최대 교차 거리를 선택한다. 기존 경로의 sample index 오름차순과 중복·중심 sample 검사를 사용한다. 같은 최대 거리가 나오면 선택을 뒤의 sample로 갱신하므로 가장 큰 sample index가 선택된다. 이전의 거리 안정 정렬에서 마지막 항목을 선택할 때와 같다. 모든 hit의 거리와 강도 유효성을 계속 검사하고 실제 교차의 좌표·신호와 LAST 슬롯 0을 그대로 전달한다.

## [검증] 성능 시험 전 출력 동등성

같은 Editor 바이너리에서 기존 정렬과 단일 순회 각각을 실행해 동률, 강도·거리 오류, 중복 sample, 중심 sample 누락, miss를 검사했다. 고정 자세의 CPU Noise ON 4센서 시험에서 양쪽이 공통으로 수신한 capture sequence 38개를 맞춰 4개 토픽의 원본 PointCloud2 152개를 비교했다. frame, layout, field와 payload 바이트의 해시가 모두 같았다. 매회 stamp는 해당 실행의 통합 Scene 시각과 맞춰 sequence 확인에 사용했다. 최종 capture의 선택 리턴 4,636점도 sample, 슬롯, entity, 거리, 강도와 XYZ가 일치했다. [동등성 결과](../../../Artifacts/DivergenceRuntime/cone-last-20261115-01/gate-result.json)

## 이동 10센서 비교 조건

직전 [서비스 구간 계측](../DivergenceConeService_2026-11-15/README.md)의 StreetCanyon 10센서 조건을 사용했다. 통합 비동기, 각 1,224개 원 광선, 10 Hz, 10 m 왕복, EllipticalCone `all`(7), 공통 마스크 238, H/V 전각 0.5°, 원 광선당 보조 한도 57이다. CPU Angular-ray, Angular-hitpoint, Distance는 A/B/C 센서 9개에서 활성화했고 Off 센서 1개는 대조군이다. Angular-ray 선계산은 OFF다. 매회 새 World에서 10초 예열 후 30초를 측정했다. 각 seed 104729, 130363, 155921에 대해 정렬→순회, 순회→정렬, 정렬→순회 순서로 실행했다.

Windows UE 5.8 NullRHI, Ryzen 7 8845HS, RTX 4070 Laptop GPU와 드라이버 596.36, 동일 RGL 0.21.0 및 ROS 2 Jazzy Fast DDS UDPv4(domain 42)를 사용했다. 시작 유휴 기준은 10초 평균 CPU ≤30%, GPU ≤10%다. 배치 지연은 첫 센서의 요청부터 Worker가 발행을 완료한 시간까지다. p95·최대는 완료 배치에서 구했다. 100 ms 경계는 엄격한 초과로 집계했다.

## [측정] 교차 3회 결과

| 순서 | 경로 | 평균 (ms) | p95 (ms) | 최대 (ms) | 100 ms 초과 / 완료 | busy-drop / 요청 | 리턴 선택 평균 (ms) | 시스템 GPU 평균 |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 기존 정렬 | 93.32 | 102.05 | 116.38 | 24 / 268 | 32 / 300 | 8.77 | 24.59% |
| 2 | 단일 순회 | 87.62 | 96.17 | 103.74 | 2 / 296 | 4 / 300 | 6.17 | 24.90% |
| 3 | 단일 순회 | 84.26 | 89.69 | 96.24 | 0 / 300 | 0 / 300 | 6.40 | 25.03% |
| 4 | 기존 정렬 | 96.97 | 106.37 | 116.79 | 62 / 245 | 55 / 300 | 9.65 | 20.00% |
| 5 | 기존 정렬 | 96.30 | 110.53 | 132.14 | 64 / 250 | 50 / 300 | 9.49 | 21.25% |
| 6 | 단일 순회 | 96.65 | 111.18 | 135.56 | 63 / 248 | 52 / 300 | 7.30 | 20.38% |
| 합산 | **기존 정렬** | **95.47** | **107.14** | **132.14** | **150 / 763** | **137 / 900** | **9.29** | |
| 합산 | **단일 순회** | **89.08** | **102.17** | **135.56** | **65 / 844** | **56 / 900** | **6.58** | |

시작 유휴 GPU 평균은 여섯 실행 모두 0.00%였다. 측정 중 시스템 GPU 사용률에는 RGL 작업 자체가 포함된다. 여섯 World의 ID가 서로 다르고 원시 요청·완료 회계, 원본 ROS 2 토픽 10개 검사, 공통 stamp 확인을 통과했다. 성능 측정에서 미발급 슬롯과 실패 capture는 모두 0건이었다.

| 반복 | 선택 평균 변화 (ms) | 전체 p95 변화 (ms) | 최대 변화 (ms) | 100 ms 초과 변화 | busy-drop 변화 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | −2.60 | −5.87 | −12.64 | −22 | −28 |
| 2 | −3.26 | −16.67 | −20.55 | −62 | −55 |
| 3 | −2.19 | +0.65 | +3.42 | −1 | +2 |

리턴 선택 평균은 합산 기준 약 29% 줄었고 세 반복 모두 개선됐다. 전체 p95는 합산 기준 4.97 ms 줄었다. 최장 단일 순회 배치(6번 실행 seq 157, 135.56 ms)에서 발행 완료 대기는 36.04 ms, 메쉬 후보 구성은 15.32 ms, 리턴 선택은 12.96 ms였다. 최장 기존 배치의 발행 완료 대기는 28.41 ms였다. 선택 구간에서 줄인 시간이 전체 최대 지연의 감소로 이어진 정도는 반복별로 달랐다.

CPU 노이즈 3종과 CPU 발산을 함께 적용한 요청→발행 경로의 [최종 목표](../../PROJECT_ROADMAP.md)는 평균 60 ms, 최대 약 80 ms다. 단일 순회 측정값은 평균이 목표보다 29.08 ms, 관측 최대가 80 ms 기준보다 55.56 ms 길었다.

## 근거

- [Editor 빌드](../../../Artifacts/DivergenceRuntime/cone-last-20261115-01/editor-build.log), [Game 빌드 및 기능 회귀 27개](../../../Artifacts/DivergenceRuntime/cone-last-20261115-01/regression/verification.json)
- [반복별 통계, paired 차이, 원본 수신 대조, 바이너리 해시](summary.json)
- [실행 기록과 센서별 raw](../../../tmp/dvg-cone-last-261115/Artifacts/DivergenceRuntime/)
- [실행 스크립트](../../../Artifacts/DivergenceRuntime/cone-last-20261115-01/run.ps1), [출력 비교 코드](../../../Artifacts/DivergenceRuntime/cone-last-20261115-01/gate.py), [집계 코드](../../../Artifacts/DivergenceRuntime/cone-last-20261115-01/analyze.py), [소스 해시](../../../Artifacts/DivergenceRuntime/cone-last-20261115-01/snapshot.json)
