# EllipticalCone LAST 발행 완료 대기

## 36.04 ms 배치 분석

직전 [LAST 단일 순회 교차 측정](../DivergenceConeLast_2026-11-15/README.md)의 6번 실행 `dvg-cone-last-261115-s6-r3-linear-a1`, sequence 157이다. 완료 배치 전체 지연은 135.56 ms였다. 10개 발행 그래프에 실행을 요청한 뒤 결과 크기 호출에서 기다린 호스트 시간의 합이 36.04 ms였다. 같은 실행의 완료 배치 248개에서 발행 완료 대기 중앙값은 22.03 ms, p95는 29.98 ms였다. [원시 센서별 계측](../../../tmp/dvg-cone-last-261115/Artifacts/DivergenceRuntime/dvg-cone-last-261115-s6-r3-linear-a1/captures.csv)

| 완료를 확인한 센서 | 해당 배치 대기 (ms) | 같은 실행의 센서별 p95 (ms) | 포인트 |
| --- | ---: | ---: | ---: |
| 06 | 16.40 | 4.87 | 1,171 |
| 02 | 9.64 | 6.66 | 1,154 |
| 00 | 4.32 | 16.84 | 1,154 |
| 01 | 3.33 | 10.07 | 1,172 |
| 05 | 2.30 | 5.41 | 1,151 |
| 나머지 5개 센서 합 | 0.05 | | 5,801 |

센서 06·02의 호출에서 26.04 ms(72.3%)가 관측됐다. 전체 포인트는 11,603개로 같은 실행의 중앙값 11,590개보다 13개 많았다. 그래프는 센서별로 모두 제출된 뒤 차례로 완료를 확인한다. 특정 센서의 호출을 기다리는 동안 다른 센서 그래프도 실행된다.

로컬 RGL 소스의 develop ref가 플러그인에 기록된 `d615cd52fcf34bbe14a300375296d55fc9455c1e`와 일치했다. 해당 구현에서 ROS 2 노드는 포맷된 포인트를 메시지로 복사하고 CUDA 스트림을 동기화한 뒤 발행한다. 뒤에 붙은 Yield는 XYZ를 호스트 캐시에 다시 복사한다. 결과 크기 조회는 지정한 노드의 CPU 실행과 CUDA 완료 이벤트를 기다린다. 기존 계측은 이 전체 경로에 진입한 뒤의 대기만 포함하므로 36.04 ms를 수신 지연이나 XYZ 복사 단독 비용으로 환산할 수 없다. [ROS 2 발행 노드](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/extensions/ros2/src/graph/Ros2PublishPointsNode.cpp), [Yield 노드](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/graph/YieldPointsNode.cpp), [결과 조회 API](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/api/apiCore.cpp), [노드 완료 경계](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/graph/Node.cpp)

## 변경

`-RGLDvgLastPublisherDirectWait`는 EllipticalCone `all`의 LAST 단일 순회와 센서별 배치 발행에서 활성화한다. 포맷 노드 뒤의 ROS 2 publisher를 그래프 끝으로 삼고, 같은 결과 크기 API를 publisher에 호출해 Native 발행 실행과 CUDA 이벤트를 기다린다. XYZ를 복사하는 완료 전용 Yield는 생략된다. 센서별 발행 순서, 포맷·토픽·QoS·Scene stamp와 완료 뒤 버퍼 해제 계약을 공유한다. 수락한 모든 그래프를 기다린 뒤 공통 Scene 잠금을 놓는다. 같은 World에서 센서의 리턴 정책이 바뀌면 직전 capture가 완료된 뒤 해당 publisher 그래프를 재구성한다.

## 비교 조건

같은 바이너리에서 고정 4센서의 원본 PointCloud2를 공통 capture sequence별로 먼저 비교한다. 이어 StreetCanyon 이동 10센서 조건으로 각 1,224개 원 광선, 10 Hz, EllipticalCone `all`(7), 공통 마스크 238, LAST 단일 순회, 전각 H/V 0.5°, 보조 한도 57을 적용했다. A/B/C/Off 센서의 기존 3/3/3/1 구성을 사용했고 A/B/C의 CPU Angular-ray·Angular-hitpoint·Distance를 활성화했으며 선계산은 OFF다. 각 World를 재생성해 10초 예열·30초 측정, seed 104729, 130363, 155921에서 Yield→직접 대기, 직접 대기→Yield, Yield→직접 대기 순으로 비교한다.

환경은 UE 5.8 NullRHI, RGL 0.21.0, Ryzen 7 8845HS, RTX 4070 Laptop GPU(596.36), ROS 2 Jazzy Fast DDS UDPv4(domain 42)다. 전체 배치 지연은 첫 센서 요청부터 Worker의 발행 완료 표시까지이며 원본 ROS 2 수신 검사도 별도로 수행한다.

## [검증] 원본 ROS 2 출력

4센서, 고정 자세, CPU 노이즈 ON에서 양쪽이 공통 수신한 capture sequence 38개에 대해 4개 토픽의 원본 PointCloud2 152개를 센서·sequence별로 대조했다. frame, field layout, payload 바이트가 일치했다. 마지막 동일 capture의 선택 리턴 4,636점도 sample·entity·거리에 더해 XYZ와 intensity까지 일치했다. 각 경로의 Native stamp는 같은 실행의 Scene stamp를 이용해 실제 sequence에 연결했다. [게이트 비교 결과](../../../Artifacts/DivergenceRuntime/cone-publish-20261115-01/gate-result.json)

## [측정] 교차 3회 비교

| 순서 | 완료 대상 | 전체 평균 (ms) | 전체 p95 (ms) | 전체 최대 (ms) | 100 ms 초과 / 완료 | busy-drop / 요청 | 발행 완료 대기 평균 / p95 (ms) | 시스템 CPU 평균 | 시스템 GPU 평균 |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | XYZ Yield | 92.09 | 119.81 | 182.15 | 39 / 275 | 25 / 300 | 21.28 / 30.64 | 34.67% | 23.32% |
| 2 | ROS 2 publisher | 90.49 | 100.51 | 156.21 | 15 / 279 | 21 / 300 | 20.73 / 24.47 | 24.59% | 24.04% |
| 3 | ROS 2 publisher | 86.28 | 93.57 | 105.47 | 4 / 299 | 1 / 300 | 19.29 / 22.34 | 23.28% | 24.55% |
| 4 | XYZ Yield | 85.98 | 91.18 | 96.01 | 0 / 300 | 0 / 300 | 19.22 / 21.92 | 22.18% | 25.71% |
| 5 | XYZ Yield | 89.82 | 102.18 | 128.94 | 21 / 281 | 19 / 300 | 20.49 / 24.66 | 23.72% | 24.07% |
| 6 | ROS 2 publisher | 94.89 | 102.35 | 116.61 | 23 / 253 | 47 / 300 | 22.55 / 26.18 | 26.10% | 21.07% |
| 합산 | **XYZ Yield** | **89.20** | **103.74** | **182.15** | **60 / 856** | **44 / 900** | **20.30 / 25.94** | | |
| 합산 | **ROS 2 publisher** | **90.31** | **100.03** | **156.21** | **42 / 831** | **69 / 900** | **20.77 / 24.96** | | |

6회 모두 서로 다른 World를 사용했고 시작 유휴 검사를 통과했다. 계측 소스로 실제 완료 대상 노드를 확인했고, 원본 ROS 2 토픽 10개와 수신 stamp·배치 회계가 통과했다. 미발급 슬롯과 실패 capture는 모두 0건이다. p95와 최대는 완료 배치에서 산출하고, busy-drop 비율의 분모는 발급된 900개 배치다.

| 반복 | 전체 평균 변화 (ms) | 전체 p95 변화 (ms) | 전체 최대 변화 (ms) | 발행 대기 평균 변화 (ms) | busy-drop 변화 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | −1.60 | −19.30 | −25.95 | −0.55 | −4 |
| 2 | +0.30 | +2.39 | +9.46 | +0.08 | +1 |
| 3 | +5.07 | +0.16 | −12.33 | +2.06 | +28 |

직접 대기는 후속 XYZ 복사를 제거했다. 전체 p95는 합산에서 감소했지만 2·3회차에서 각각 2.39 ms, 0.16 ms 늘었다. 첫 비교에서 기존군의 측정 중 시스템 CPU가 평균 34.67%, 최고 85.5%였고, 직접 대기군은 평균 24.59%, 최고 35.0%였다. 새 시험의 기존군 최장 182.15 ms에서 중심 교차 대기 30.06 ms와 발행 대기 40.78 ms가 함께 길었다. 직접 대기의 최장 156.21 ms에서는 보조 교차 대기 41.18 ms와 메쉬 후보 구성 23.03 ms가 함께 길었다.

세 번째 비교의 busy-drop은 19→47건이었다. 직전 수락 배치가 100 ms 이내에 완료된 경우가 각각 12건과 40건이었다. 드롭 시 직전 요청과의 간격 중앙값은 68.58→66.46 ms였으므로 완료 지연과 요청 간격의 영향을 함께 봐야 한다.

발행 완료 대기 p95는 0.98 ms 줄고 평균은 0.47 ms 늘었다. 전체 busy-drop은 44→69건이었다. 출력 동등성을 검증한 직접 대기를 실행 옵션으로 제공한다. 최종 통합 성능 목표인 평균 60 ms와 관측 최대 약 80 ms는 두 경로 모두 미달했다. [로드맵](../../PROJECT_ROADMAP.md)

## 근거

- [Editor 빌드](../../../Artifacts/DivergenceRuntime/cone-publish-20261115-01/editor-build.log), [Game 빌드 및 회귀 27개](../../../Artifacts/DivergenceRuntime/cone-publish-20261115-01/regression/verification.json)
- [반복별 통계와 센서별 분석](summary.json)
- [계측 원시 데이터와 매니페스트](../../../tmp/dvg-cone-publish-261115/Artifacts/DivergenceRuntime/)
- [실행 스크립트](../../../Artifacts/DivergenceRuntime/cone-publish-20261115-01/run.ps1), [집계 스크립트](../../../Artifacts/DivergenceRuntime/cone-publish-20261115-01/analyze.py), [검증 소스 해시](../../../Artifacts/DivergenceRuntime/cone-publish-20261115-01/snapshot.json)
