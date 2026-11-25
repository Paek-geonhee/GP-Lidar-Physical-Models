# Raytrace 요청 컨텍스트 H2D 유휴 조건 재시험

같은 추적용 RGL·Editor DLL과 StreetCanyon 10센서 조건에서 `copyFrom`과 같은 스트림의 비동기 H2D를 다시 비교했다. 상주 워커 OFF, EllipticalCone `all`, 마스크 238, LAST 단일 순회, CPU 노이즈 3종 ON·선계산 OFF, XYZ Yield를 유지했다. 매회 새 프로세스와 새 World에서 10초 예열·30초 측정을 실행하며 OFF→ON, ON→OFF, OFF→ON 순서로 세 seed를 맞췄다. [직전 측정과 공통 조건](NATIVE_RAYTRACE_REQUEST_H2D_2026-11-15.md)

성능 실행마다 `strict-v1`을 적용했다. 약 1초 간격 10개 표본에서 최대 시스템 CPU 15% 이하·GPU 5% 이하여야 시작한다. 유휴 기준을 넘은 시도는 원시 파일로 보존한다. 이전 `relaxed-v2` 실행군과 통계를 합치지 않는다. 측정 중 부하는 30초 정상 구간에 해당하는 시스템 CPU, NVIDIA GPU, VRAM 표본을 집계한다. 이 사용률에는 시험 자체가 포함되며 개별 CPU 코어와 CUDA 스트림의 병목은 별도로 판정해야 한다. [실험 프로토콜](../EXPERIMENT_PROTOCOL.md)

Unreal Scene·센서·발산 회귀 27개가 통과했다. 고정 4센서에서 공통 캡처의 원본 PointCloud2 144개와 선택 리턴 4,636개가 일치했다. 유휴 기준을 넘은 후보의 4센서 실행은 기능 확인에 사용했다. [Unreal 회귀](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/regression-retest-20261116-01/automation/index.json) · [4센서 출력 비교](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/strict-retest-20261116-01/gate-trace.json)

실행 명령은 `Scripts/NativeGraphWorker/run.ps1 -RequestUpload -Trace -Measure -RegressionRun regression-retest-20261116-01 -Cohort strict-retest-20261116-01 -IdlePolicy strict-v1 -IdleAttempts 12`이다. [실행별 원시 자료](../../tmp/dvg-native-request-h2d-261115/Artifacts/DivergenceRuntime)

## 재시험 결과 [측정]

유효 회차 6개는 시작 전 CPU 최대 5.1–13.7%, GPU 최대 0%였다. 11개 시도는 CPU 유휴 기준 초과, 1개는 ROS 2 구독 준비 시간 초과로 측정에 들어가지 못했다. 유효 회차 전부 원본 토픽 10개를 수신했고 처리 실패·미발급은 0건이었다. 기존 DLL과 실험 DLL, 맵, 격리 실행 소스의 해시는 직전 측정과 같았다. [실행 ID와 통계](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/strict-retest-20261116-01/summary.json)

| 지표 | 기존 `copyFrom` | 비동기 H2D |
| --- | ---: | ---: |
| 호스트 업로드 호출 평균 (ms) | 8.230 | 0.032 |
| Yield 노드 CPU 대기 평균 (ms) | 11.552 | 3.428 |
| Yield CUDA 이벤트 대기 평균 (ms) | 5.393 | 13.681 |
| 업로드 진입→실제 440 B H2D 시작 평균 (ms) | 8.215 | 8.226 |
| 보조 제출 반환→첫 CUDA 커널 평균 / p95 (ms) | 15.361 / 17.866 | 15.526 / 18.095 |
| 전체 배치 평균 / p95 / 최대 (ms) | 88.81 / 99.30 / 121.45 | 92.18 / 115.82 / 163.12 |
| busy-drop / 발급 | 40/900 | 100/900 |

| seed | 측정 중 CPU 평균 / 최대, OFF→ON (%) | 측정 중 GPU 평균, OFF→ON (%) | 첫 CUDA 커널 평균, OFF→ON (ms) | 전체 평균, OFF→ON (ms) |
| --- | ---: | ---: | ---: | ---: |
| 104729 | 25.3 / 41.3 → 35.6 / 95.2 | 21.9 → 19.2 | 15.387 → 15.964 | 91.75 → 106.10 |
| 130363 | 19.4 / 24.0 → 21.3 / 29.2 | 25.6 → 24.8 | 15.407 → 15.279 | 87.91 → 87.22 |
| 155921 | 20.3 / 26.5 → 21.2 / 34.5 | 24.6 → 25.6 | 15.293 → 15.457 | 86.97 → 87.10 |

배치 지연의 최대 악화와 후보 busy-drop 88건이 첫 쌍의 후보 회차에 집중됐다. 이 회차는 측정 중 CPU 부하도 가장 높으므로 전체 지연 악화를 전송 방식에만 돌릴 수 없다. 부하가 비슷한 나머지 두 쌍에서도 실제 첫 커널과 전체 평균의 변화 방향이 엇갈렸다. 호스트 업로드 시간이 크게 줄고 대기가 CUDA 이벤트 쪽으로 이동하는 현상은 재현됐다.

GPU 1초 표본 최대는 앞선 실험 35%, 이번 재시험 30%였으며, 재시험 VRAM 사용 최대는 1,205/8,188 MiB였다. 이 표본에서 시스템 GPU나 VRAM 포화를 관측하지 않았다. [이전·현재 회차별 자원 집계](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/strict-retest-20261116-01/resources-comparison.json)

## 첫 쌍 seed 104729 재실행 [측정]

상주 워커 OFF에서 첫 쌍만 새 World로 다시 실행했다. 순서는 기존 복사→비동기 H2D였다. 직전 4센서 출력 게이트와 Unreal 회귀 결과를 재사용했고 실험 DLL·Editor·맵·격리 소스의 해시가 같았다. 창은 10초 예열과 30초 측정이었다. 유효 회차의 시작 전 CPU 최대는 15.0%와 13.6%, GPU 최대는 양쪽 0%였다. 유휴 기준을 넘은 이전 시도 10건의 원시 로그를 보존했다. 두 회차 모두 원본 10토픽을 받았고 처리 실패와 미발급은 0건이었다. [실행 ID·CUDA 계측 결과](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/seed104729-20261116-01/summary.json)

| 지표 | 기존 `copyFrom` | 비동기 H2D |
| --- | ---: | ---: |
| 측정 중 CPU 평균 / 최대 (%) | 34.1 / 83.0 | 28.6 / 41.3 |
| 측정 중 GPU 평균 / 최대 (%) | 25.2 / 29 | 22.7 / 28 |
| 호스트 업로드 호출 평균 (ms) | 8.164 | 0.033 |
| 실제 첫 CUDA 커널 평균 / 중앙값 / p95 (ms) | 15.438 / 14.898 / 17.847 | 14.339 / 14.852 / 17.423 |
| 전체 배치 평균 / p95 / 최대 (ms) | 89.20 / 101.18 / 124.96 | 86.64 / 94.33 / 105.35 |
| busy-drop / 발급 | 10/300 | 8/300 |

후보 CPU 최대는 같은 seed의 앞선 실행에서 95.2%, 이번에는 41.3%였고, 해당 배치 평균은 106.10→86.64 ms였다. 이번 한 쌍에서 비동기 H2D의 첫 커널 평균은 1.10 ms, 전체 배치 평균은 2.56 ms 짧았다. 첫 커널 중앙값 차이는 0.046 ms였다. 기준과 후보 사이에 측정 중 CPU 부하 차이가 있어 관측된 지연 차이를 H2D 변경의 독립 효과로 판정하기 어렵다. CPU·GPU 사용률 표본은 정상 구간에서 각각 29개와 28개다. [같은 seed의 이전·현재 자원 집계](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/seed104729-20261116-01/resources-comparison.json)

재현 명령은 `Scripts/NativeGraphWorker/run.ps1 -RequestUpload -Trace -Measure -RegressionRun regression-retest-20261116-01 -Cohort seed104729-20261116-01 -FirstPairFrom strict-retest-20261116-01 -IdlePolicy strict-v1 -IdleAttempts 12`이다. [실행별 원시 로그](../../tmp/dvg-native-request-h2d-261115/Artifacts/DivergenceRuntime)

## seed 104729 역순 재실행 [측정]

같은 seed와 상주 워커 OFF에서 비동기 H2D를 먼저 실행하고 기존 복사를 뒤에 실행했다. 같은 DLL·Editor·맵·격리 소스를 사용했다. 매회 새 World에서 10초 예열 후 30초를 측정했다. 시작 전 최대 CPU는 각각 11.5%와 12.2%, GPU는 양쪽 0%로 `strict-v1`을 통과했다. 두 회차 모두 정상 구간 자원 표본 29개, 원본 10토픽을 확보했고 처리 실패와 미발급은 0건이었다. [역순 실행과 지연 통계](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/seed104729-onfirst-20261116-01/summary.json)

| 지표 | 비동기 H2D · 첫 실행 | 기존 `copyFrom` · 두 번째 실행 |
| --- | ---: | ---: |
| 측정 중 CPU 평균 / 최대 (%) | 27.7 / 40.7 | 26.7 / 47.4 |
| 측정 중 GPU 평균 / 최대 (%) | 23.2 / 27 | 25.3 / 32 |
| 호스트 업로드 호출 평균 (ms) | 0.034 | 8.174 |
| 실제 첫 CUDA 커널 평균 / 중앙값 / p95 (ms) | 15.653 / 14.968 / 17.955 | 15.512 / 14.941 / 18.029 |
| 전체 배치 평균 / p95 / 최대 (ms) | 90.95 / 105.21 / 127.97 | 87.98 / 98.28 / 111.84 |
| busy-drop / 발급 | 19/300 | 9/300 |

측정 중 두 회차의 평균 CPU 차이는 1.0%p, 평균 GPU 차이는 2.2%p였다. CPU 최대값도 직전 순서의 83.0%·41.3%보다 가까웠다. 비동기 H2D의 첫 커널 평균은 이번에 0.14 ms 늦었고 p95는 0.07 ms 빨랐다. 전체 배치 평균과 p95는 각각 2.98 ms와 6.93 ms 늘었다. 앞선 순서에서 관측한 첫 커널 및 전체 평균 단축은 재현되지 않았다. 역순 한 쌍에서 확인한 결과이며 실행 순서 차이의 독립적인 효과는 검증하지 않았다. [정순·역순 자원 기록](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/seed104729-onfirst-20261116-01/resources-comparison.json)

재현 명령은 `Scripts/NativeGraphWorker/run.ps1 -RequestUpload -Trace -Measure -RegressionRun regression-retest-20261116-01 -Cohort seed104729-onfirst-20261116-01 -FirstPairFrom strict-retest-20261116-01 -AsyncFirst -IdlePolicy strict-v1 -IdleAttempts 12`이다.
