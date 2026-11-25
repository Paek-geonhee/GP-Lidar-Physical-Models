# CPU Noise와 빔 발산의 통합 LiDAR 단계별 분석 및 검증 계획

## 기준 실행과 우선순위

**가시 후보 준비가 평균 37.20 ms로 가장 길었다.** 첫 요청부터 전체 배치가 준비되기까지 평균 81.36 ms의 약 46%이며, 수확까지 걸린 평균 71.28 ms의 약 52%다. 남은 busy-drop 7건은 모두 수확 전에 발생했다. 가시 후보 탐색은 앞선 탐색·할당·가지치기 실험의 한계를 고려해 현 상태로 고정한다. 후속 실험은 교차 결과 복원·리턴 선택·후처리·발행에 집중한다. 발행 쪽 개선은 발행 완료 지연에서 평가한다. [체크포인트](BEAM_DIVERGENCE_CHECKPOINT_2026-11-22.md) · [발행 인수인계](PUBLICATION_WORKER_HANDOFF_2026-11-22.md)

[측정] 기준은 **pub-worker-20261122-01**의 StreetCanyon 새 World, 실제 PIE NullRHI, 10 Hz, 10센서 × 1,224 원 광선이다. 전체 빔 가시 표면 CPU 경로(4), H/V 전각 0.5°, LAST, 공통 최적화 마스크 238과 채택 빔 프리셋, 버퍼 마스크 17, 전용 발행 워커를 사용했다. A/B/C 센서에는 CPU Angular-ray·Angular-hitpoint·Distance를 각각 다른 설정으로 적용했고, Off 센서도 발산은 유지했다(3/3/3/1). 설정상 보조 한도는 57이며 채택 후보 생성 분기는 원 광선마다 0개 또는 1개를 제안한다. 각도 선계산·GraphRunCtx 상주 워커·비동기 H2D는 OFF다. 현재 작업 트리에서 실행 manifest가 열거한 110개 파일의 SHA-256이 모두 일치했다. [실행 manifest](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-0-a1/manifest.json) · [실제 실행 명령](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-0-a1/editor.cmd) · [센서 설정](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLDivergence/RGLDivergenceRetestPerformance.cpp)

Ryzen 7 8845HS·RTX 4070 Laptop, UE 5.8 Win64·RGL 0.21.0·ROS 2 Jazzy에서 seed 104729·130363·155921마다 10초 예열·30초 계측했다. **893/900 완료**, busy-drop 7, 미발급 0, 원본 10토픽 수신 8,930/8,930이었다. 완료분 평균/p95/p99/최대는 **81.36/87.72/91.88/96.50 ms**, 100 ms 이상은 0건이었다. 예열 포함 완료 1,187배치는 실제 중심·보조·발행을 각각 1회 제출했다. [세 seed 실행 시계와 제출 감사](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/timings.json)

## 여섯 단계의 비용과 계측 경계

다음은 최종 실행의 완료 893배치에서 재집계한 벽시계 평균/p95다. 하위 타이머는 해당 상위 타이머에 포함된다. 배치 p95는 배치별 전체 지연에서 직접 계산한다. 중심·보조의 서비스 구간은 따로 남지만 나머지 Query 타이머는 두 단계의 합계로 저장된다. [104729 원시 CSV](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-0-a1/captures.csv) · [130363 원시 CSV](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-1-a1/captures.csv) · [155921 원시 CSV](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-2-a1/captures.csv)

| 단계 | 현행 경로와 비용 | 평균 / p95 (ms) |
| --- | --- | --- |
| 스냅샷·Angular-ray | Game Thread에서 센서 설정·키·pose·로컬 원점·토픽과 Scene 세대를 확보한다. Angular-ray는 센서 로컬 pose에 결정적 Gaussian 회전을 적용하고 월드 pose로 합성해 RGL 입력으로 변환한다. 마스크 17의 스냅샷 비트는 광선별 진단 문자열 복사와 일반 native 입력의 중복 배열을 생략한다. 센서별 원점 배열, 광선별 숫자 메타데이터 적재, Scene 잠금·transform 동기화·엔티티 스냅샷은 남는다. | 준비 **3.34 / 4.22**, 그 안의 Angular-ray 준비 **1.68 / 2.08**. 난수·회전과 pose 합성·배열 채우기는 한 타이머에 들어간다. |
| 중심 교차 | Noise 적용 pose 12,240개를 하나의 입력으로 모아 공유 Scene에서 RGL FIRST 교차를 1회 제출한다. 입력·노드 구성, 완료 대기, 8개 필드 판독, 실제 제출 pose와 원 광선 키 복원, 중심 결과 인덱싱이 이어진다. RGL ray index로 요청을 찾아 복원하고, dense 결과에서 miss 행도 보존한다. | 중심 서비스 **6.99 / 9.13**. 중심 요청 구성 **0.19 / 0.44**, 중심 결과 인덱싱 **0.09 / 0.15**. 그래프 준비·복원은 아래 두 단계 공통 표에 포함된다. |
| 가시 후보 준비 | 중심 hit/miss와 실제 제출 pose를 받아 World·Scene 세대별 BVH에서 **빔 전체**를 찾는다. 타원과 삼각형 교차, 그림자로 가려진 조각 제거, 가시 극점 조준과 첫 표면 검사 후, 64광선 단위의 192개 병렬 chunk에서 나온 보조 요청을 순서대로 합친다. 인덱스 조회·재구성, 후보 면·다각형·요청의 할당, 스케줄링·join·병합을 포함한다. | **37.20 / 39.62**, 최대 **50.44**. 배치당 평균 BVH 노드 약 **202만**, 삼각형 약 **77.8만** 방문. 탐색 **184.63 ms**는 병렬 작업의 경과 시간 합이다. |
| 보조 교차 | 모든 센서에서 제안된 보조 요청을 하나의 입력으로 합쳐 RGL FIRST를 1회 제출한다. 실측 평균 **11,629개**로 중심의 약 95%다. 같은 필드 판독·복원 경로를 사용하며 실제 교차점이 최종 리턴 XYZ의 출발점이다. | 보조 서비스 **6.96 / 8.97**. 두 서비스 값의 차이에는 스케줄링·동기화·판독도 포함된다. |
| 리턴 선택·CPU 후처리 Noise | 원 광선별로 중심과 보조를 모아 sample index·센서 키·앞면·거리·강도를 확인하고 LAST를 선택한다. 결과를 XYZ·거리·강도·ray index 배열에 적재한 후 native 잠금을 풀고, 실제 중심 pose의 원점을 센서 로컬로 옮겨 Angular-hitpoint → Distance로 보정한다. 선택된 원 광선·sample·return occurrence를 난수 키에 포함한다. XYZ와 signed 거리를 함께 갱신하고, 비활성 센서는 후처리 좌표 왕복을 건너뛴다. | 선택 **5.07 / 7.20**, 결과 적재 **0.12 / 0.34**, CPU 후처리 **2.98 / 4.39**. 후처리에는 두 모델과 공통 좌표 변환·저장이 포함된다. |
| 수확·발행 | 후처리 필드 배열 두 벌을 교환하고 발행을 등록한 시점에 계산 busy를 해제한다. 전용 워커가 원 광선의 센서 귀속으로 점군을 나누고 센서 로컬 XYZ·거리·강도·ray index를 포장한다. 공유 native 잠금 획득 뒤 캡처의 Scene 시각을 복원한다. 각 원본 토픽의 발행 분기를 하나의 그래프로 1회 제출해 완료를 기다린다. 발행 배열과 기존 노드는 재사용한다. | 수확 → 인계 **0.024 / 0.034**, 인계 → 워커 시작 **0.018 / 0.039**, 워커 시작 → 발행 종료 **10.04 / 12.85**. 발행 시간 안에서 제출 → 완료 **7.31 / 9.59**, 나머지 **2.73 / 4.67**. 발행 잠금 대기 평균 **0.0002 ms**. |

[스냅샷·후처리·인계·발행 구현](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp) · [Scene 스냅샷](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLSceneSubsystem.cpp) · [교차·병렬 후보·선택 구현](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp) · [가시 표면 선택](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLBeamVisibilityReference.cpp)

### 중심·보조 Query 공통 비용

| 두 Query 합계 | 평균 / p95 (ms) | 계측 범위 |
| --- | --- | --- |
| 입력 조립 | 0.36 / 0.63 | 호스트에서 pose·range·ring 배열을 채운다. |
| 그래프 준비 | 3.53 / 5.59 | 지역 그래프의 입력 API 호출·노드 구성·연결. RGL 내부 복사·장치 할당의 개별 비용은 미계측이다. |
| 제출 | 0.78 / 1.05 | 제출 멤버십 감사와 graph run 호출의 호스트 경과다. |
| 첫 결과 크기 대기 | 11.28 / 13.75 | 제출 타이머가 끝난 뒤 첫 결과 크기 API가 반환할 때까지다. 호스트 스케줄링, 장치 작업과 동기화가 섞인다. |
| 필드 판독 | 1.89 / 2.35 | 버퍼 크기 설정과 8개 RGL 필드 판독 호출이다. 할당·API·전송의 개별 몫은 미계측이다. |
| 결과 복원 | 2.95 / 4.28 | index 검증, 센서·광선·sample 키와 hit 객체 복원, 실제 pose 보존이다. |
| 그래프 정리 | 0.29 / 0.49 | 두 지역 그래프의 파괴 호출이다. |
| Query 전체(정리 제외) | **20.80 / 23.97** | CSV의 `readback_ms`. 입력 시작부터 결과 복원 종료까지다. |

`query_gpu_span_ms` **13.95 / 16.58 ms**는 제출 직전부터 최종 필드 판독까지의 두 서비스 구간 합이다. `query_cpu_ms` **6.85 / 9.01 ms**는 Query 전체에서 서비스 구간을 뺀 벽시계다. 둘은 이미 `readback_ms`에 포함된다. `publish_gpu_span_ms`도 발행 제출부터 완료 API 반환까지의 서비스 구간이다. CUDA 커널 순수 실행 시간과 외부 ROS 2 수신 지연은 각각 별도 지표다. 평균 23,869광선의 논리적 입력·출력은 ray당 60 B·92 B로 약 **1.37 MiB·2.09 MiB**다. 실제 H2D·D2H 전송량이나 메모리 최고 점유량을 알려면 추가 계측이 필요하다. [Query 타이머·필드](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp) · [버퍼 실험](BUFFER_REUSE_CROSS_2026-11-22.md)

### 직렬 의존성과 실제 중첩

- 한 배치에서는 중심 복원 → 가시 후보 전체 병합 → 보조 교차 → 선택 → 후처리 → 수확 순서가 성립한다. 병렬 탐색의 작업별 경과 합은 후보 준비 벽시계에 더하지 않는다. 선행 빌드에서 탐색·차폐 분할·조준에 배분한 46.94/8.35/6.40 ms는 해당 빌드의 병렬 경과 비중이다. 최종 실행에는 세 항목을 분리하는 `BEAM_COST` 로그가 없어 현재 37.20 ms의 세부 구성은 추가 계측이 필요하다. 가장 느린 최종 배치에서는 후보 준비 43.81 ms, Query 전체 24.05 ms, 선택 7.95 ms가 함께 길었다. [선행 후보 계측](BEAM_BATCH_OPTIMIZATION_2026-11-22.md)
- 계산 워커는 native 잠금을 획득한 뒤 Scene 시각 설정부터 중심·후보·보조·선택·결과 적재까지 잠금을 유지한다. CPU 후처리와 발행 슬롯 대기는 잠금 밖이다. Game Thread의 Scene 동기화와 발행도 같은 잠금을 사용하므로 해당 native 구간은 직렬이다. 계산 워커 시작 → 잠금 획득은 평균 0.032 ms, p95 0.155 ms였다. 잠금 획득 → 수확의 평균 67.84 ms에서 Query·정리·후보·선택·후처리와 별도 기록된 Scene 시각·유효성 검사·중심 요청/인덱싱·결과 적재를 빼면 평균 0.50 ms가 별도 귀속되지 않는다. [스레드 및 잠금 계약](../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)
- 직전 발행 워커 실행 중 다음 요청이 2건 수락됐고, 인계 후 발행 워커 시작 전에도 1건 수락됐다. 세 건 모두 다음 계산 워커는 직전 발행 종료 후에 시작했다. 남은 7건의 드롭은 직전 요청에서 약 **70.91~77.34 ms** 뒤, 그 배치 수확보다 **0.53~1.16 ms** 일찍 들어왔다. 10 Hz의 명목 주기는 100 ms이므로 실제 도착 간격과 완료율을 함께 본다. ready → Game Thread 회수는 평균/p95 약 **0.44/0.44 ms**, 최대 **71.27 ms**였으며 전체 배치 ready 지연 밖에서 보고한다. [요청별 인계·드롭](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/admission-events.csv) · [원시 시각 집계](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/Timeline.py)

## 독립 최적화 후보

후속 작업에서는 후보 순회와 병렬 작업 크기를 보류하고 리턴 선택을 먼저 실측했다. [선택기 교차 검증 결과](RETURN_SELECTION_CROSS_2026-11-22.md)

| 우선순위 | 변경 하나씩 비교 | 판정에 필요한 근거 |
| --- | --- | --- |
| **0. 계측 분해** | 중심·보조 각각의 그래프 준비·제출·첫 대기·필드 판독·복원·정리를 기록한다. Scene 잠금·동기화, 후보 chunk의 대기·실행·merge, 두 후처리 모델과 공통 변환, 발행 분할·입력 준비·제출·완료를 나눈다. | 세부 추적에서는 CPU 실행/스케줄링, 호스트 allocator 호출·바이트, native 워커 기동, CUDA 커널과 전송을 구분한다. 중심과 보조의 시작부터 끝까지 같은 배치 키로 연결하고, 채택 A/B는 양쪽 동일 저비용 계측으로 비교한다. |
| **보류. 병렬 후보 탐색** | 현재 64광선 chunk에서 **chunk 크기만** 32 또는 128로 바꿔 한 조건씩 비교한다. 빔별 경계 검사·가림 제거·첫 표면 검사와 병합 순서는 고정한다. | 느린 chunk의 시작 대기, 실행량, dispatch→join, merge와 수확 p95·p99를 본다. 기하 정답·제안 방향·동률·제출 입력이 같아야 한다. |
| **보류. 후보 순회·할당** | 순회가 지배적이면 같은 BVH와 수치 판정을 유지한 채 순회에 쓰는 노드 경계·child 정보를 연속 배치한다. 할당이 지배적이면 **17→21**로 chunk별 Faces 용량 재사용만 켠다. | 노드·삼각형 방문 수와 표적·차폐면 쌍을 대조한다. Faces는 재할당 수·바이트, chunk 최고 용량 및 종료 후 해제를 확인한다. 이전 Faces 시험은 후보 36.03→35.46 ms, 전체 개선 2/3 seed였다. 빔 전체 검색과 차폐면 목록을 유지한다. |
| **1. 리턴 선택·Query** | **17→25**로 그룹 인덱스 저장만 바꾼다. Query는 **17→19**(호스트 입출력 배열)와 **17→49**(한 캡처 안에서 그래프 토폴로지 재사용)를 각각 비교한다. 결과 복원의 비용이 확인되면 센서별 불변 메타데이터를 참조하는 작은 복원 구조를 별도 후보로 둔다. | 선택 규칙·sample 동률·오류 검사와 bit-exact 출력이 같아야 한다. 이전 그래프 준비+정리와 Query 배열의 해당 단계 이득은 각각 0.16 ms, 0.03 ms였다. 그래프 수명·필드 구성 변경을 별도로 시험한다. 실제 제출 pose·ray index·앞면용 normal을 대체하려면 등가 근거가 필요하다. |
| **3. 스냅샷·CPU Noise** | Scene 동기화와 Angular-ray를 분리한 뒤 센서 pose 역행렬과 센서 공통 메타데이터의 중복 조회·광선별 복사를 하나씩 줄인다. **동일 선택 리턴 배열**에서 Hitpoint만·Distance만·둘 다·둘 다 off로 CPU 후처리 비용을 분해한다. | seed·GUID·sequence·ray·sample·return key, 입력 pose와 출력 필드를 보존한다. Angular-ray 전환은 교차·후보까지 바꾸므로 전체 차이는 혼합 효과다. 레거시 선계산은 로컬 준비 1.417→0.478 ms를 기록했지만 두 seed에서 전체 p95가 증가했다. |
| **4. 수확·발행** | 마스크 17과 전용 워커를 고정한다. 센서 분할·좌표 변환·PointCloud2 입력 적재의 반복 복사를 계측한 뒤, 입력 준비나 completion 경계 중 하나를 개선한다. | 원본 토픽·frame·timestamp·QoS·field 구조와 값을 보존한다. native 완료와 원본 토픽별 수신을 대조하며, 앞선 발행 점유 중 다음 수락·세 번째 drop, 오류 복구와 종료 drain을 확인한다. |

스냅샷 단독(1)에 리턴 선택 버퍼를 추가한 이전 비교(9)에서는 선택 타이머가 개선됐으나 완료율은 하락했다. 격리 RGL 실험에서도 상주 GraphRunCtx 워커의 최대 지연과 비동기 H2D의 역순 재시험 결과가 채택을 뒷받침하지 못했다. 이번에는 여러 변경을 합치기 전에 각각 효과를 확인한다. 평균 60 ms 목표에는 현재 평균에서 21.36 ms를 줄여야 한다. 다른 구간이 그대로라고 가정하면 후보 준비 하나로 달성할 때 허용 평균은 **15.84 ms**다. [버퍼 A/B](BUFFER_REUSE_CROSS_2026-11-22.md) · [마스크 17 선택 근거](SNAPSHOT_REUSE_PAIRS_2026-11-22.md) · [각도 선계산](DivergenceConeAngularPrefetch_2026-11-15/README.md) · [상주 워커](NATIVE_GRAPH_WORKER_2026-11-15.md) · [H2D 재시험](NATIVE_RAYTRACE_REQUEST_H2D_RETEST_2026-11-16.md) · [로드맵](../PROJECT_ROADMAP.md)

## 검증 계획

1. **기준 재현과 시계 대조.** 기준 A는 체크포인트 프리셋, 후보 B는 변경 하나만 켠 동일 빌드로 둔다. 실행마다 모듈·native DLL·맵·소스 해시, 플래그, build 식별자와 새 실행 ID를 보존한다. 세부 추적은 단조 시계와 World·capture 키로 Game Thread, 계산·발행 워커, RGL 제출을 잇는다. 각 대기의 시작/종료, Scene/BVH 최초 구성·세대 변경·안정 구간을 분리한다. [재현 하네스](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/Verify.ps1)
2. **가시 표면 정답과 출력 보존.** `GP.Experiments.BeamVisibilityFourSensor`와 `RGL.Divergence.MeshGuided.BeamOccludedLast`를 포함해 중심 miss, 중심과 다른 엔티티, 부분 가림의 좁은 틈, 완전 차폐, 빈 빔, 앞/뒷면, 비대칭 빔·경사면·이동/세대 변경을 검증한다. Noise OFF에서 기존 고정·변형 FIRST/LAST 정답 각각 48/48을 재현한다. 독립 경계 장면에서 정답 후보 누락, 가시 첫 표면·거리·빔 경계 오류를 따로 세고 제출한 보조 ray·RGL hit·최종 반환을 대조한다. Noise ON에서는 고정 입력과 공통 sequence의 원본 4토픽에서 선택 키·PointCloud2 레이아웃·payload SHA-256을 A/B 비교한다. signed 거리와 XYZ 일관성, Off 센서의 Noise identity, 원점·좌표계와 동률 규칙을 확인한다. [발산 연구 계획](../PhysicalModels/divergence/01_divergence_research-plan.md) · [가시 표면 계약](../PhysicalModels/divergence/02_divergence_core-concepts.md) · [정답 장면](BEAM_BATCH_OPTIMIZATION_2026-11-22.md)
3. **실제 제출·수명·원본 수신.** 정상 비어 있지 않은 배치마다 실제 중심 1회·보조 1회·발행 1회인지 멤버십까지 검사한다. 보조가 필요한 모든 센서의 요청은 한 배열에 모으고 보조 요청이 0개인 정상 장면의 제출 생략은 따로 검증한다. `RGL.Publication.BatchLifecycle`와 `RGL.Sensor.FiveSensorExecutionModes`로 오류 후 같은 World 복구·빈 점군·모드 및 단일/복수 전환·센서 해제·drain·새 World를 확인한다. 센서·Scene 코드 변경 시 Win64 Development Editor와 관련 `RGL.*` 회귀를 실행하고 Game 경로에도 영향이 있으면 Game을 빌드한다. 실제 PIE에서 4센서의 개별 RGL·통합 RGL·통합 전처리를 확인한 뒤 실제 10센서(3/3/3/1)로 늘린다. ROS 2 checker 준비 → 모든 원본 토픽의 frame·시각·점 개수·필드·수신 확인 → RViz2 직접 구독/live 캡처 순서를 적용한다. [발행 수명 및 감사](PUBLICATION_WORKER_HANDOFF_2026-11-22.md) · [시각 검증 규약](../PARALLEL_DEVELOPMENT_CONVENTION.md)
4. **10센서 A/B 판정.** 새 Editor·새 World에서 seed 104729·130363·155921의 A→B / B→A / A→B로 교차한다. 시작 전 1초 간격 10표본에 strict-v1 최대 CPU 15%·GPU 5%를 적용하고, 예열 10초·측정 30초 동안 외부 UE와 CPU/GPU 부하를 기록한다. 단계별 평균·p95·p99·최대, 100 ms 이상 완료 수, 완료/예정, 실제 요청 간격과 발급 지연, busy-drop(수확 전/인계 대기)·미발급·실패를 seed별로 비교한다. 표적 구간이 반복 개선되고 전체 p95·최대·누락 비악화와 100 ms 미만 조건을 충족하면 채택 후보로 올린다. 방향이 엇갈리거나 실행 순서·부하 영향이 크면 인접 역순 A/B로 확인한다. 구현·운영 변경 시 동일 World의 안전한 경로 전환도 따로 재검증한다. 물리 경로 자체를 비교할 때는 나머지 특성을 고정하고 모듈별 zero/공통 native/센서별 CPU를 하나씩 전환한다. [실험·판정 규약](../EXPERIMENT_PROTOCOL.md)

## 집계 재현과 확인 범위

`boundaries.csv`의 `measure_start ≤ min(requested_seconds) < measure_end`로 배치를 선택하고 `(world_id, sequence)`로 묶었다. 센서 10행의 상태와 공통 타이머가 일치하는지 확인하고 배치당 한 번만 집계했다. 전체 지연은 `max(ready_seconds) − min(requested_seconds)`다. 완료 배치의 산술 평균과 nearest-rank 백분위(`ceil(p × n)`번째)를 사용했다. 드롭은 별도로 계산했다. 보조 평균 광선 수는 `submitted_rays − 12,240`의 평균이다. [경계 CSV 예시](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-0-a1/boundaries.csv) · [제출 감사 예시](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-0-a1/graph-submissions.json)

이번 산출물은 원시 재집계, 소스 분석과 후속 검증 계획이다. 새 빌드·실험은 실행하지 않았다. 정확도 근거는 기존 작은 장면의 FIRST/LAST 및 체크포인트의 10센서 LAST 운용 조건에 한정된다. 새 장면의 후보 정확도, 단계별 장치 시간·실제 할당, STRONGEST·다중 리턴 일반화와 실센서 비교는 추가 검증 범위다.
