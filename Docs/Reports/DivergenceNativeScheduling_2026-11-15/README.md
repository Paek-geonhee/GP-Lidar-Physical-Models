# Unreal Insights로 본 RGL 그래프 시작 지연

발행 그래프의 `std::thread` 생성 호출은 평균 **0.043 ms**, 제출 반환 뒤 자식 함수 진입까지는 평균 **10.930 ms**였다. 보조 교차에서는 제출 반환부터 첫 CUDA 커널까지 평균 **15.437 ms**였고, 이 중 `RaytraceRequestContext`의 복사·동기화 호출이 평균 **8.209 ms**를 차지했다. 실제 440바이트 H2D 활동은 평균 **0.0056 ms**였다. [수치 및 배치별 요약](summary.json)

## 조건과 추적 범위

직전 CUDA·ROS 2 분리 계측과 같은 StreetCanyon 이동 10센서(각 1,224 원 광선), 10 Hz, 회차별 새 Editor·새 World, 10초 예열·30초 측정, seed 104729·130363·155921. EllipticalCone all(7), 공통 마스크 238, LAST 단일 순회, H/V 전각 0.5°, 보조 상한 57, CPU 노이즈 3종 ON·Angular-ray 선계산 OFF, XYZ Yield 발행 완료 확인을 유지했다. [직전 시험 조건](../DivergenceNativeService_2026-11-15/README.md)

Native RGL의 그래프 제출·스레드 진입·raytrace 호스트 범위를 Unreal Insights CPU scope로 기록했다. Windows QPC 앵커 두 개로 Insights·Native 호스트·CUPTI 디바이스 시간을 맞췄다. 그래프 포인터를 동일 캡처의 제출·완료 범위 안에서 연결했다. CPU scope는 경과 시간이며 해당 스레드가 실제 CPU를 점유한 시간과는 구분된다.

| 범위 | 시작·종료 기준 |
| --- | --- |
| 제출 호출자의 선행 작업 | 이전 그래프 동기화, 실행 순서 구성·노드 검증·실행 상태 초기화를 별도 기록 |
| 스레드 생성 | 호출자에서 `std::thread` 생성 표현식 직전부터 반환까지 |
| 제출 반환 이후 진입 전 간격 | 그래프 제출 반환부터 자식 함수의 첫 Native 마커까지. 여기에는 레디 큐 대기 외에도 런타임 시작과 추적 마커 진입 비용이 포함될 수 있음 |
| 진입 이후 첫 노드까지 | 원본의 시작 플래그 확인과 첫 노드 실행 진입. 제출 반환 기준으로 자른 값과 자식 함수 진입 시점 기준 값을 각각 보존 |
| 보조 교차 첫 CUDA 커널 이전 | 첫 Native 노드→`RaytraceNode`→OptiX 제출→첫 관측 CUPTI CUDA 커널. 버퍼, Scene AS/SBT, 요청 컨텍스트 복사, OptiX 제출의 호스트 구간을 별도 기록 |

Windows에서 커널 ReadyThread·ContextSwitch 시작이 거부됐고 사용자 지시에 따라 해당 채널을 빼고 실행했다. **OS Ready→On-CPU 대기는 미계측**이다. 제출 반환 뒤 진입 전 간격은 직접 관측된 경과 시간으로만 보고한다. [권한 확인 기록](../../../Artifacts/DivergenceRuntime/cone-insights-scheduling-20261115-01/wpr-unprivileged.log)

계측은 별도 Editor·Native DLL을 사용했다. 정식 운영 바이너리에서 계측 ON/OFF의 오버헤드는 측정하지 않았다. 원본 4센서 PointCloud2 148개의 payload·레이아웃과 선택 리턴 4,636점 및 LAST 계약 검사를 통과했다. [고정 조건 출력 비교](../../../Artifacts/DivergenceRuntime/cone-insights-scheduling-20261115-01/gate-result.json) · [계측 DLL 출처](../../../Artifacts/DivergenceRuntime/cone-insights-scheduling-20261115-01/native/provenance.json)

## 반복 결과

| 회차 | 완료 | 평균 (ms) | p95 (ms) | 최대 (ms) | 100 ms 초과 / 완료 | busy-drop / 발급 | 원본 ROS 2 |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 283 | 90.73 | 106.61 | 139.48 | 25/283 | 17/300 | 10/10 |
| 2 | 289 | 89.95 | 97.05 | 115.93 | 8/289 | 11/300 | 10/10 |
| 3 | 294 | 89.04 | 95.89 | 109.79 | 2/294 | 6/300 | 10/10 |
| 합산 | 866 | **89.90** | **98.37** | **139.48** | **35/866** | **34/900** | 10/10 |

지연은 발급된 배치의 최초 요청부터 결과 회수 및 Native 발행 완료까지다. 처리 실패·미발급은 0건이었다. 34건 중 19건은 직전 배치의 전체 지연이 100 ms 이내인 경우에도 발생했다. 드롭 당시의 실제 요청 간격 중앙값은 회차별 74.44·66.66·68.67 ms였다. 시작 GPU 평균은 모두 0%, 실행 중 시스템 GPU 평균은 24.00–25.32%였다. CPU scope·디바이스 추적을 켠 이번 시험은 병목 위치를 판별하는 진단이며, 과거 시험과의 차이를 성능 개선율로 산정하지 않는다. [반복별 원시 수치](summary.json)

## 발행 그래프 제출에서 첫 Native 노드까지

완료 배치 866개에서 발행 그래프 8,660개를 분석했다. 표의 앞 세 행은 제출 호출 안에서 실행되고, 뒤 세 행 중 마지막 두 구간은 제출 반환부터 첫 노드까지를 구성한다.

| 구간, 그래프당 | 평균 (ms) | p95 (ms) | 최대 (ms) |
| --- | ---: | ---: | ---: |
| 이전 실행 동기화 | <0.001 | 0.001 | 0.012 |
| 제출 호출자 선행 작업 | 0.004 | 0.007 | 0.101 |
| `std::thread` 생성 호출 | **0.043** | **0.119** | **0.293** |
| 제출 반환 → 첫 Native 노드 | **10.950** | **19.314** | **31.517** |
| └ 제출 반환 → 자식 함수 첫 마커 | 10.930 | 19.292 | 31.500 |
| └ 자식 함수 진입 뒤 → 첫 노드 | 0.021 | 0.033 | 0.497 |

배치마다 가장 늦은 센서만 집계하면 제출 반환→첫 노드의 중앙값은 **18.52 ms**, p95는 **23.47 ms**였다. 전체 최대 지연 139.48 ms였던 1회차 캡처 201에서는 가장 늦은 센서의 첫 노드까지 **27.63 ms**가 걸렸다. 발행 그래프 시작 지연 자체의 최댓값은 1회차 캡처 170, 센서 ID 16의 **31.52 ms**였다. RGL이 요청마다 새 스레드를 띄우는 구조에서 지연이 자식 함수 진입 전에 집중됐다. Windows 스케줄링과 C++ 스레드 시작 비용의 비중은 이 기록에서 분해할 수 없다. [그래프별 범위와 극단 배치](summary.json)

## 보조 교차 제출에서 첫 CUDA 커널까지

| 구간, 배치당 | 평균 (ms) | p95 (ms) | 최대 (ms) |
| --- | ---: | ---: | ---: |
| 제출 호출자 선행 작업 | 0.020 | 0.029 | 0.056 |
| `std::thread` 생성 호출 | 0.131 | 0.196 | 0.368 |
| 제출 반환 → 자식 함수 첫 마커 | 2.713 | 3.674 | 4.589 |
| 제출 반환 → 첫 Native 노드 | 2.736 | 3.711 | 4.617 |
| 첫 Native 노드 → `RaytraceNode` | 0.022 | 0.033 | 0.079 |
| `RaytraceNode` 진입 → OptiX 제출 진입 | 8.626 | 9.061 | 18.709 |
| └ 출력·multi-return 버퍼 준비 | 0.373 | 0.430 | 10.789 |
| └ Scene AS/SBT 접근 | 0.001 | 0.002 | 0.008 |
| └ 요청 컨텍스트 `copyFrom` 호출 | **8.209** | **8.546** | **9.085** |
| 　 └ `copyFrom` 진입 → 실제 H2D 시작 | 8.192 | 8.534 | 9.072 |
| 　 └ 실제 440바이트 H2D | 0.0056 | 0.0059 | 0.0217 |
| 　 └ H2D 종료 → `copyFrom` 반환 | 0.011 | 0.019 | 0.133 |
| OptiX 제출 호출 | 0.146 | 0.210 | 0.779 |
| OptiX 반환 → 첫 관측 CUDA 커널 | 3.908 | 5.971 | 7.033 |
| **제출 반환 → 첫 관측 CUDA 커널** | **15.437** | **17.930** | **24.982** |

`RaytraceNode`의 요청 컨텍스트는 pinned host에서 해당 그래프의 `DeviceAsyncArray`로 복사된다. 현재 `IAnyArray::copyFrom` 내부는 목적지 스트림에 `cudaMemcpyAsync`를 제출한 뒤 `cudaStreamSynchronize`한다. 기록상 대부분의 경과가 실제 H2D 이전에 발생했다. 그 경과를 선행 스트림 작업, 드라이버 큐, OS 스케줄링의 몫으로 세분하지는 못했다. 같은 스트림에서 실행 순서를 보존하는 한, 호스트 동기화를 줄인 값이 첫 커널 시작 개선으로 그대로 이어지는지도 별도 A/B가 필요하다. [Native RaytraceNode](</C:/Users/user/Dev/RobotecGPULidar/src/graph/RaytraceNode.cpp>) · [공용 배열 복사](</C:/Users/user/Dev/RobotecGPULidar/src/memory/IAnyArray.hpp>)

최장 보조 교차는 3회차 캡처 212였다. 첫 커널까지 24.98 ms가 걸렸고, 버퍼 준비 **10.79 ms**, 요청 컨텍스트 복사 호출 **7.86 ms**, 자식 함수 진입 전 간격 **2.44 ms**를 각각 관측했다. 버퍼 준비는 평소 평균 0.37 ms였으므로 이 배치의 추가 지연에 기여했다. [최장 보조 교차 배치](summary.json)

## 코드 개선 인계

1. **발행 그래프 스레드 재사용을 먼저 설계한다.** `GraphRunCtx::executeAsync`가 요청마다 시작하는 스레드를 상주 워커 또는 제한된 실행기로 바꾸는 진단 옵션을 검토한다. 직접 관측된 목표 지표는 제출 반환→첫 노드 p95·최대이며, 스레드 생성 호출 절감량만으로 결과를 판단하지 않는다. 기존 CUDA 스트림·완료 이벤트, 예외 전파, graph detach와 World/Scene 종료 동기화를 설계에서 명시한다. [Native GraphRunCtx](</C:/Users/user/Dev/RobotecGPULidar/src/graph/GraphRunCtx.cpp>)
2. **보조 교차의 요청 컨텍스트 전송은 독립 A/B로 설계한다.** `RaytraceNode` 안에서만 pinned host→같은 그래프 스트림의 H2D와 OptiX 실행을 순서대로 넣고, 호스트 펜스 생략을 검토한다. 다음 run이 pinned 데이터를 다시 쓰는 시점과 그래프 해제·오류 경로를 먼저 확인한다. 드물게 느린 버퍼 준비는 별도 계측 후 저장 공간 재사용을 검토한다. [보조 교차 세부 수치](summary.json)
3. **고정 4센서 출력 일치 후 10센서 교차 비교**를 적용한다. 동일 조건에서 각각 세 회 수행해 첫 노드·첫 CUDA 커널, 요청→발행 평균·p95·최대, busy-drop과 원본 ROS 2 10개 토픽을 확인한다. 기존 DropNewest, 캡처 ID, LAST 동률, CPU 노이즈, Scene 수명 및 센서별 토픽을 검증한다. 프로젝트가 배포하는 Native DLL은 검증된 채택 전까지 유지한다.

## 원본

- [1회 Unreal Insights trace](../../../tmp/dvg-cone-insights-scheduling-261115/Artifacts/DivergenceRuntime/dvg-cone-insights-scheduling-261115-r1/capture.utrace) · [2회 trace](../../../tmp/dvg-cone-insights-scheduling-261115/Artifacts/DivergenceRuntime/dvg-cone-insights-scheduling-261115-r2/capture.utrace) · [3회 trace](../../../tmp/dvg-cone-insights-scheduling-261115/Artifacts/DivergenceRuntime/dvg-cone-insights-scheduling-261115-r3/capture.utrace)
- [세 회 Native·CUPTI와 Insights CSV](../../../tmp/dvg-cone-insights-scheduling-261115/Artifacts/DivergenceRuntime/) · [집계 코드](../../../Artifacts/DivergenceRuntime/cone-insights-scheduling-20261115-01/analyze.py) · [Editor 빌드](../../../Artifacts/DivergenceRuntime/cone-insights-scheduling-20261115-01/editor-build-b2.log)
- Insights의 그래프 스레드 진입 이벤트와 Native QPC 진입 마커 수는 세 회 모두 일치했다. 두 앵커에서 추정한 시계 오프셋의 차이는 **0.15–0.55 µs**였다. [추적 무결성 검사](summary.json)
