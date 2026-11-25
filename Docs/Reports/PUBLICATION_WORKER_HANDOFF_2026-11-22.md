# 통합 캡처의 busy 해제와 발행 워커

## 마스크 17 검증 결과

고정 4센서 원본 해시 148개가 기존 경로와 일치했다. 10센서에서는 직전 발행 워커가 실행 중일 때 다음 캡처가 **2건 수락**됐다. 세 seed 합산 busy-drop은 기존 36건에서 7건, 완료율은 96.00%에서 99.22%가 됐다. 인계 후 발행 워커가 시작되기 전에 수락된 1건은 별도로 집계했다. 원본 10토픽 수신과 단계별 통합 제출을 통과했으므로 측정한 StreetCanyon 경로에서 분리된 발행 워커를 유지한다. [동일 seed의 이전 마스크 17 기록](SNAPSHOT_REUSE_PAIRS_2026-11-22.md) · [이전·신규 원시 비교](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/comparison.json)

| seed | 발행 중 수락 기존→신규 | busy-drop 기존→신규 | 완료 기존→신규 | 평균 기존→신규(ms) | p95 기존→신규(ms) | 최대 기존→신규(ms) |
|---|---:|---:|---:|---:|---:|---:|
| 104729 | 0→1 | 10→2 | 290→298 / 300 | 84.68→81.19 | 91.22→86.08 | 94.84→90.35 |
| 130363 | 0→0 | 18→1 | 282→299 / 300 | 83.96→80.64 | 90.47→86.34 | 98.35→93.79 |
| 155921 | 0→1 | 8→4 | 292→296 / 300 | 83.17→82.27 | 88.10→90.45 | 95.19→96.50 |
| 합산 | **0→2** | **36→7** | **864→893 / 900** | **83.94→81.36** | **90.36→87.72** | **98.35→96.50** |

합산 지연은 완료 배치 전체의 분포다. 기존·신규 모두 미발급과 100ms 이상 완료 배치가 0건이었다. 측정 구간의 실행별 CPU/GPU 평균은 기존 37.3~38.5%/8.4~8.6%, 신규 37.7~38.1%/8.0~8.6%였다. 동일 seed의 과거 실행과 비교했으므로 busy-drop 감소 29건 전부를 인계 시점 변경의 효과로 돌릴 수 없다. 마지막 seed에서는 p95와 최대가 증가했다.

직전 발행 종료 8.93ms 전(seed 104729, 시퀀스 293)과 10.59ms 전(seed 155921, 시퀀스 126)에 새 요청을 수락했다. seed 130363의 시퀀스 312는 인계 후 발행 워커 기동 전이었다. 세 요청 모두 새 계산 워커는 직전 발행이 끝난 뒤 1.28~1.55ms 사이에 시작했다. 측정 구간의 실제 수락 중첩과 계산 워커 실행 중첩은 각각 2건과 0건이었다. 남은 7건은 전부 수확이 끝나기 전에 요청이 도착해 발생했다. [요청별 단조 시각](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/admission-events.csv)

계산 워커가 Noise 후처리까지 마친 XYZ·거리·강도·원래 광선 인덱스와 센서 귀속 정보를 인계하면 다음 캡처를 수락한다. 발행 워커는 한 World에서 하나이며, 센서별 분할·포맷 입력 준비·통합 그래프 제출·완료 대기를 담당한다. 비동기 실행에서 계산과 발행의 스레드 ID를 따로 남긴다. 동기 호출과 진단 replay는 호출 중 발행까지 마친 뒤 반환한다. [구현](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp) · [이전 busy-drop 진단](SNAPSHOT_MASK17_BUSY_DROP_2026-11-22.md)

## 계측 시점

`captures.csv`의 단조 시계(초)를 같은 World와 sequence로 묶는다. 요청은 센서별로 기록되며 배치 시작은 가장 이른 요청이다.

| 필드 | 의미 |
|---|---|
| `requested_seconds`, `admission_check_s` | 센서 번호 발급, Game Thread의 busy 판정 직전. 드롭 행에도 판정 시각을 기록한다. |
| `worker_start`, `harvest_end_s` | 계산 워커 시작, 후처리·진단 판독을 마치고 발행에 넘길 값이 준비된 시점 |
| `busy_released_s` | 완성된 버퍼의 소유권 교환과 발행 작업 등록을 마쳐 다음 계산을 받을 수 있게 된 시점. 계산 실패 시에는 인계 없이 해당 작업의 busy 종료를 기록한다. |
| `publish_worker_start_s` | 발행 워커가 패킷을 열고 점군 분할·포장을 시작한 시점 |
| `publish_native_acquired_s` | 발행 워커가 process-global RGL 잠금을 획득한 시점. 이후 캡처의 Scene 시각을 복원하고 해당 배치의 그래프를 갱신·제출한다. |
| `publish_end`, `ready_seconds` | native 완료 대기를 포함한 발행 함수 반환, 최종 Worker 결과 준비. 전체 배치 지연은 마지막 ready에서 첫 요청을 뺀 값이다. |
| `gt_collect_s` | Game Thread에서 최종 결과를 센서 관리자에 반영하는 시각 |
| `capture_thread_id`, `publish_thread_id` | 계산과 발행을 수행한 실제 OS 스레드 ID |

발행이 지연되면 다음 한 배치는 계산할 수 있다. 계산이 먼저 끝나면 native 잠금을 놓고 앞선 발행 자리를 기다린다. 이 대기는 `busy_released_s − harvest_end_s`에 포함된다. 두 벌의 결과 배열은 이 경계에서 교환한다. 발행 워커 기동 대기는 `publish_worker_start_s − busy_released_s`, 발행 전체는 `publish_end − publish_worker_start_s`다. 발행 중 공유 Scene 잠금을 기다린 구간은 `publish_lock_wait_ms`로 따로 기록한다. 외부 ROS 2 수신은 원본 구독 기록으로 대조한다.

## 회귀 조건

발행을 인계 직후에 멈추는 고정 4센서 회귀에서 두 번째 캡처가 수락되고, 두 계산 버퍼가 모두 사용 중일 때 세 번째 요청은 DropNewest로 남아야 한다. 오류 주입 후 같은 World 복구, 빈 점군, 단일·복수 발행 그래프 전환, 종료 drain과 새 World 재시작도 검사한다. 고정 장면은 기존 마스크 17의 원본 4토픽 해시와 대조한다. StreetCanyon 10센서 마스크 17에서는 CPU Noise 3종·빔 전체 CPU 참조·LAST·통합 발행, 상주 GraphRunCtx 워커·비동기 H2D OFF를 유지한다. [하네스](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/Verify.ps1) · [발산 연구 계획](../PhysicalModels/divergence/01_divergence_research-plan.md) · [발산 규약](../PhysicalModels/divergence/02_divergence_core-concepts.md)

## 빌드와 수명 회귀

[검증] 최종 Win64 Development Editor·Game 빌드가 통과했다. 첫 Game 빌드는 빌드 도중 `Drop`의 서명이 변경되어 링크에 실패했다. 최종 소스에서 센서 관리자 번역 단위까지 다시 빌드했다. [Editor 빌드](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/GPEditor-a2.log) · [Game 빌드](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/GP-a2.log)

[검증] 헤드리스 PIE의 `RGL.Publication.BatchLifecycle`과 `RGL.Sensor.FiveSensorExecutionModes`가 모두 통과했다. 발행을 일시 정지한 첫 배치와 그 사이 수락한 둘째 배치가 각각 4센서 완료, 생산자가 점유된 동안의 셋째 배치는 4센서 모두 busy-drop이었다. 발행 오류 후 복구, 0점·단일·복수 발행, 종료와 다음 World 재시작도 통과했다. [4센서 수명 회귀](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/lifecycle/automation/index.json) · [5센서 모드 전환](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/modes/automation/index.json)

최초 시도는 GPU 부하로 유휴 기준을 충족하지 못해 보류했다. 재개 후에는 고정 4센서 직전과 10센서 각 seed 직전 모두 연속 10표본이 strict-v1 기준을 통과했다. 4센서 유휴 최대 CPU/GPU는 10.6%/0%, 10센서 세 실행은 각각 12.1%/0%, 10.3%/0%, 11.6%/0%였다. [최초 유휴 기록](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-four-17-a1/idle-result.json) · [재개한 4센서 유휴 기록](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-four-17-a12/idle-result.json)

## 원본 출력과 10센서 계측

고정 4센서에서 기존 마스크 17과 시퀀스·토픽이 일치하는 PointCloud2 메시지 148건의 레이아웃과 payload 해시가 일치했다. 완료 40배치 모두 중심·보조·발행 각 1회였다. [원본 대조](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-four-17-a12/payload-parity.json)

Ryzen 7 8845HS·GeForce RTX 4070 Laptop GPU에서 StreetCanyon 새 World, 10Hz, 실행별 10초 예열 후 30초 측정했다. CPU/GPU 최대 유휴 기준 15%/5%를 적용했다. 겹침은 앞 배치의 발행 워커 시작 시각 이상, 발행 종료 시각 미만에 다음 요청이 수락된 경우다. 인계 후 발행 워커가 시작되기까지의 대기는 제외했다.

| seed | 완료 / busy-drop / 미발급 | 수확 전 드롭 / 인계 대기 드롭 | 발행 중 다음 수락 | 전체 평균 / p95 / 최대(ms) | 원본 수신 | CPU / GPU 평균 |
|---|---:|---:|---:|---:|---:|---:|
| [104729](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-0-a1/manifest.json) | 298 / 2 / 0 | 2 / 0 | 1 | 81.19 / 86.08 / 90.35 | 2,980 | 38.0% / 8.6% |
| [130363](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-1-a1/manifest.json) | 299 / 1 / 0 | 1 / 0 | 0 | 80.64 / 86.34 / 93.79 | 2,990 | 37.7% / 8.5% |
| [155921](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-2-a1/manifest.json) | 296 / 4 / 0 | 4 / 0 | 1 | 82.27 / 90.45 / 96.50 | 2,960 | 38.1% / 8.0% |

| 완료 배치 구간 | 평균(ms) | p95(ms) | 최대(ms) |
|---|---:|---:|---:|
| 첫 요청 → 수확 완료 | 71.285 | 76.860 | 87.207 |
| 수확 완료 → 인계·busy 해제 | 0.024 | 0.034 | 0.870 |
| 첫 요청 → busy 해제 | 71.308 | 76.919 | 87.230 |
| 인계 → 발행 워커 시작 | 0.018 | 0.039 | 0.151 |
| 발행 워커 시작 → 발행 종료 | 10.037 | 12.852 | 16.410 |
| 발행 중 native 잠금 대기 | 0.000 | 0.000 | 0.001 |
| 최종 ready → GT 회수 | 0.442 | 0.442 | 71.272 |
| 첫 요청 → 최종 ready | 81.363 | 87.723 | 96.499 |

완료분의 원본 메시지 8,930건을 10토픽에서 확인했다. 예열 포함 1,187배치 모두 실제 중심 교차·보조 교차·통합 발행이 각각 1회였다. 실행별 전용 발행 스레드 ID는 한 개였고 모든 완료 배치에서 계산 스레드와 달랐다. [시각과 스레드 감사](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/timings.json) · [수락 중첩 및 드롭별 대조](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/admission-events.csv)
