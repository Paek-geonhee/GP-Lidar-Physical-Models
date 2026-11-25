# Native RGL GraphRunCtx 상주 워커 실험

2026-11-15에 격리된 RGL 0.21.0 빌드에서 `RGL_GP_PERSISTENT_GRAPH_WORKER=0/1`을 비교했다. ON은 각 그래프에 워커를 처음 한 번 만들고 같은 CUDA 스트림에서 후속 실행에 재사용한다. `RaytraceRequestContext`의 H2D 전송 및 대기는 기존과 같다. 동일 DLL에서 환경변수만 바꾸며 실험에 원래 프로젝트의 배포 DLL은 쓰지 않는다. [설계](NATIVE_GRAPH_START_DESIGN_2026-11-15.md) · [구현과 예외 처리](../PhysicalModels/divergence/stage-records/DVG-NATIVE-WORKER-01.md)

## 검증

- Native 직접 시험은 워커 identity, 반복 node 오류, 복구와 graph detach를 확인했다. 10개 동시 graph의 C API smoke를 ON/OFF 각각 실행했고, Unreal 자동화 회귀 27개에서 Scene 등록, 센서 실행 모드, 발산과 LAST 계약을 확인했다. [실행 기록](../PhysicalModels/divergence/stage-records/DVG-NATIVE-WORKER-01.md)
- 고정 4센서 A/B/C/Off에서 ROS 2 구독기가 받은 PointCloud2의 레이아웃 및 payload 해시를 센서와 capture sequence로 비교했다. Native 추적 ON에서 148개, OFF에서 152개가 워커 ON/OFF 간 일치했다. 선택 리턴 CSV는 두 게이트 각각 4,636개가 바이트 단위로 일치했다. [추적 ON 비교](../../Artifacts/DivergenceRuntime/native-worker-20261115-03/gate-trace.json) · [추적 OFF 비교](../../Artifacts/DivergenceRuntime/native-worker-20261115-03/gate-plain.json)

## Native 추적 ON 교차 결과 [측정]

| 지표 | 워커 OFF | 워커 ON |
| --- | ---: | ---: |
| 발행 제출 반환→첫 노드 평균 / p95 / 최대 (ms) | 10.596 / 18.603 / 32.791 | 0.077 / 0.219 / 0.861 |
| 배치 내 가장 늦은 발행 첫 노드 p95 (ms) | 21.083 | 0.423 |
| 보조 교차 제출 반환→첫 CUDA 커널 평균 / p95 / 최대 (ms) | 15.620 / 18.117 / 30.064 | 15.574 / 18.201 / 31.506 |
| 전체 배치 평균 / p95 / 최대 (ms) | 89.67 / 99.99 / 114.43 | 75.57 / 87.41 / 101.43 |
| 완료 배치 / 발급 | 871 / 900 | 894 / 900 |
| busy-drop / 발급 | 29 / 900 | 6 / 900 |
| 100 ms 초과 / 완료 | 44 / 871 | 1 / 894 |

각 회에서 원본 토픽 10개를 받았고 미발급 슬롯·처리 실패는 0건이었다. 발행 그래프 8,710개와 8,940개를 각각 집계했다. ON 세 회 모두 발행 그래프 10개가 그래프당 스레드 1개를 사용했다. [회차별 지표 및 World ID](../../Artifacts/DivergenceRuntime/native-worker-20261115-03/summary-trace.json) · [발행 그래프와 커널 연결](../../Artifacts/DivergenceRuntime/native-worker-20261115-03/trace-batches.json)

## Native 추적 OFF 교차 결과 [측정]

| 지표 | 워커 OFF | 워커 ON |
| --- | ---: | ---: |
| 전체 배치 평균 / p95 / 최대 (ms) | 87.62 / 98.05 / 106.19 | 75.65 / 88.71 / 106.83 |
| 완료 배치 / 발급 | 894 / 900 | 895 / 900 |
| busy-drop / 발급 | 6 / 900 | 5 / 900 |
| 100 ms 초과 / 완료 | 26 / 894 | 1 / 895 |

추적을 끈 조건에서도 평균은 11.97 ms, p95는 9.34 ms 줄었다. 관측 최대는 0.64 ms 늘었다. ON 평균 75.65 ms와 관측 최대 106.83 ms로 목표 60 ms·약 80 ms에 미달했다. 원본 10토픽을 모든 회차에서 받았고 미발급 슬롯·처리 실패는 0건이었다. [회차별 지표 및 World ID](../../Artifacts/DivergenceRuntime/native-worker-20261115-03/summary-plain.json)

## 조건과 재현

StreetCanyon 이동 10센서(3/3/3/1)·각 1,224 원 ray·10 Hz, 새 Editor와 새 PIE World마다 10초 예열 및 30초 측정. seed 104729·130363·155921마다 OFF→ON, ON→OFF, OFF→ON 순으로 실행한다. EllipticalCone `all`·마스크 238·H/V 전각 0.5°·보조 ray 상한 57·LAST 단일 순회·CPU 노이즈 3종 ON·선계산 OFF·XYZ Yield를 고정한다. CUDA 12.8·OptiX 7.2·RTX 4070 Laptop·드라이버 596.36·UE 5.8 Win64 NullRHI·ROS 2 Jazzy Fast DDS UDPv4(domain 42)를 사용했다.

배치 지연은 최초 요청부터 마지막 센서 결과와 Native 발행 완료까지다. 외부 구독기 수신과 별도 측정이다. 첫 노드는 제출 반환에서 RGL의 첫 `node_enqueue`까지를 사용한다. 반환 전에 실행된 경우는 음수로 보존한다. 첫 CUDA 커널은 같은 보조 교차 제출에 연결된 최초 CUPTI kernel 시작이다. Ready→On-CPU는 관측하지 않았다. 추적 ON/OFF는 별도 교차 실행이며 지연 차이에는 실행 시점의 시스템 부하 차이가 포함될 수 있다.

통합 발행 경로는 센서별 graph를 캐시한다. 반면 발산 `Query`는 호출마다 지역 `FGraph`를 만들고 같은 호출 안에서 해제한다. 워커 옵션은 두 경로 모두에 적용되지만, 보조 교차에서는 이 구조상 다음 배치가 같은 워커를 재사용하지 않는다. [발행 소스](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp) · [보조 교차 소스](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp)

실험은 `Scripts/NativeGraphWorker/build.cmd`, `build_test.cmd`, `setup_gate.py`, `regression.ps1`, `run.ps1 -Trace -Measure`, `run.ps1 -Measure`, `analyze.py`로 실행한다. GP의 기존 native-service와 scheduling 진단 사본 및 산출물을 재사용한다. [빌드 해시와 소스](../../Artifacts/DivergenceRuntime/native-worker-20261115-03/provenance.json) · [최종 DLL 원시 실행 디렉터리](../../tmp/dvg-native-worker-261115-b3/Artifacts/DivergenceRuntime) · [종료 보강 전 추적 교차](../../Artifacts/DivergenceRuntime/native-worker-20261115-02/summary-trace.json)
