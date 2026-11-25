# Native RaytraceNode 요청 컨텍스트 H2D 비교

`RaytraceNode`의 pinned 요청 컨텍스트를 그래프 CUDA 스트림에서 H2D로 전송한다. 후보는 복사 완료를 호스트에서 기다리는 호출을 생략하고 같은 스트림에 OptiX와 reduction을 순서대로 제출한다. 기준은 공용 `copyFrom`의 기존 동작을 사용한다. 같은 격리 DLL에서 `RGL_GP_ASYNC_RAYTRACE_REQUEST`만 바꿨고, 상주 워커는 두 조건에서 OFF로 고정했다. [설계](NATIVE_GRAPH_START_DESIGN_2026-11-15.md) · [구현·검증 기록](../PhysicalModels/divergence/stage-records/DVG-NATIVE-REQUEST-H2D-01.md)

고정 4센서 출력 비교에 앞서 네이티브 재제출·파괴·토폴로지 변경, H2D 직후 오류와 종료를 검증했다. 오류 전용 빌드가 OptiX 제출 전에 실패한 경우에도 `destroy`와 `cleanup`이 이미 제출된 스트림 콜백을 기다렸다. UE NullRHI Scene·센서·발산 회귀 27개를 통과했다. [네이티브 정상·실패 로그 및 빌드 식별자](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01) · [UE 회귀](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/regression/automation/index.json)

고정 4센서의 공통 capture sequence 37개에서 원본 PointCloud2 148개의 레이아웃·payload 해시가 일치했다. 같은 마지막 capture의 선택 리턴 4,636개를 담은 CSV 바이트도 일치했다. [4센서 비교](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/gate-trace.json)

이동 10센서의 고정 조건은 StreetCanyon, 매회 새 Editor 및 PIE World, 10 Hz, 예열 10초·측정 30초, 각 센서 1,224 원 ray, profile 3/3/3/1, EllipticalCone `all`, 마스크 238, H/V 전각 0.5°, 보조 상한 57, LAST 단일 순회, CPU 노이즈 3종 ON·선계산 OFF, XYZ Yield다. seed 104729·130363·155921 순으로 기준→후보, 후보→기준, 기준→후보를 사용한다. 계측은 양쪽에 동일하게 적용했다. [실험 프로토콜](../EXPERIMENT_PROTOCOL.md) · [원시 실행 디렉터리](../../tmp/dvg-native-request-h2d-261115/Artifacts/DivergenceRuntime)

UE 5.8 Win64 NullRHI, RGL 0.21.0, RTX 4070 Laptop·드라이버 596.36, CUDA 12.8, OptiX 7.2, ROS 2 Jazzy Fast DDS UDPv4(domain 42)를 사용했다. `Scripts/NativeRaytraceUpload/build.cmd`, `build.cmd --fault-test`, `test_native.py`, `setup_gate.py`, `Scripts/NativeGraphWorker/regression.ps1 -RequestUpload`, `run.ps1 -RequestUpload -Trace -Measure`로 재현한다. [격리 빌드와 해시](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/provenance.json)

호스트 업로드 호출은 기준의 `copyFrom` 또는 후보의 `cudaMemcpyAsync`를 포함하는 scope의 경과다. 보조 Yield의 노드 CPU 대기와 CUDA event 대기도 호스트 타임라인에서 구한다. 첫 CUDA 커널은 그래프 제출 반환부터 실제 CUPTI kernel 시작까지이며, 별도로 raytrace 노드에 연결된 첫 커널도 확인한다. CUPTI로 전송 440 B의 큐 대기와 장치 실행 시간을 추적하고 첫 raytrace 커널과 같은 스트림인지 검사한다. 각 구간은 겹칠 수 있다. 전체 배치 지연은 최초 요청에서 마지막 센서의 Native 발행 완료까지이며 외부 ROS 2 수신은 별도로 검사한다.

## 10센서 새 World 교차 결과 [측정]

| 지표 | 기존 `copyFrom` | 같은 스트림 비동기 H2D |
| --- | ---: | ---: |
| 호스트 업로드 호출 평균 / p95 (ms) | 8.203 / 8.530 | 0.032 / 0.048 |
| Raytrace 노드 진입→호스트 OptiX 제출 평균 (ms) | 8.642 | 0.492 |
| Yield 노드 CPU 완료 대기 평균 (ms) | 11.659 | 3.500 |
| Yield CUDA 이벤트 대기 평균 (ms) | 5.356 | 13.660 |
| 보조 그래프 제출 반환→Yield 결과 크기 반환 평균 (ms) | 17.022 | 17.168 |
| 호스트 업로드 진입→실제 H2D 시작 평균 (ms) | 8.188 | 8.224 |
| 440 B 장치 H2D 실행 평균 (ms) | 0.005685 | 0.005690 |
| 보조 그래프 제출 반환→첫 CUDA 커널 평균 / p95 / 최대 (ms) | 15.429 / 17.856 / 26.506 | 15.572 / 18.103 / 35.204 |
| 전체 배치 평균 / p95 / 최대 (ms) | 88.98 / 98.21 / 122.07 | 89.20 / 100.44 / 114.89 |
| 완료 / 발급 | 880 / 900 | 883 / 900 |
| busy-drop / 발급 | 20 / 900 | 17 / 900 |

비동기 경로는 호스트 업로드 호출을 평균 8.17 ms 단축했다. Yield의 CPU 대기는 8.16 ms 줄고 CUDA 이벤트 대기는 8.30 ms 늘었다. 실제 H2D의 시작·실행 시간은 거의 같았고, 제출 반환→첫 커널 평균 및 p95가 각각 0.14 ms와 0.25 ms 늘었다. 후보의 883개 완료 배치 모두에서 호스트 업로드가 H2D 완료 전에 반환했다. 양쪽 1,763개가 모두 440 B H2D와 첫 raytrace 커널을 동일 스트림에서 올바른 순서로 실행했다.

전체 평균과 p95의 개선을 관측하지 못했다. 후보의 최대는 낮아졌지만 프로젝트 목표인 평균 60 ms·관측 최대 약 80 ms에는 미달했다. 모든 회차에 원본 10토픽을 수신했고 실패·미발급은 0건이었다. 이 판정은 동일하게 Native 추적을 켠 두 조건에 적용된다. [실행 ID 및 개별 회차 통계](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/summary.json) · [배치별 CUDA 연결](../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/batches.json)
