# 스냅샷 기준 리턴 선택·발행 버퍼 채택 비교

## 채택 결정

StreetCanyon 10센서 전체 빔 CPU 참조·CPU Noise 3종·통합 발행 경로의 기준 조합으로 **스냅샷＋발행 버퍼(`-RGLBufferReuse=17`)**를 채택한다. 예정 900배치 중 864건을 완료해 세 조합 중 완료율이 가장 높았고, 완료된 세 실행의 최대 지연이 모두 100ms 미만이었다. 스냅샷 단독 대비 busy-drop은 42→36건, 최대는 120.12→98.35ms, 전체 평균은 83.79→83.94ms였다. 이 판정은 측정한 경로의 프리셋 선택에 적용하며 실행 시 마스크를 명시한다. C++과 하네스의 공통 기본값은 0이다.

발행 버퍼 추가 시 세 seed의 완료 건수 차이는 각각 +12, −9, +3이었다. p95가 낮아진 것은 마지막 seed 한 번이며, 기준에서 100ms 이상이었던 네 배치도 이 seed에 집중됐다. 당시 평균 CPU 부하는 기준 43.7%, 발행 버퍼 38.5%였다. 따라서 실행 전 유휴 기준을 통과해도 최대 지연 차이 21.77ms를 전부 버퍼 재사용의 효과로 돌릴 수 없다. 발행 CPU 구간 자체의 평균 차이도 seed별 +0.03, −0.08, −0.01ms였다.

리턴 선택 그룹 추가는 선택 구간을 세 번 모두 0.10~0.26ms 단축했지만 완료 건수가 기준보다 23건 감소하고 busy-drop이 65건으로 늘어 제외한다. 직전 독립 시험에서 스냅샷 단독은 900/900건, 이번에는 858/900건을 완료했다. 채택에는 이번 인접 기준을 사용했고, 100ms 미만은 이번 완료 배치에서 관측한 범위다.

## 비교 조건

측정 머신은 Ryzen 7 8845HS와 GeForce RTX 4070 Laptop GPU(드라이버 596.36)를 사용했다. UE 5.8 Win64 헤드리스 PIE, CUDA·ROS 2 원본 발행 환경에서 실행했다.

기준 A는 스냅샷 중복 입력·문자열 제거만 켠 `-RGLBufferReuse=1`이다. B는 A에 리턴 선택 그룹의 첫 두 인덱스 내부 저장만 추가한 9, C는 A에 World 소유 센서별 발행 점군 버퍼 재사용만 추가한 17이다. 이번 결정 범위는 이 세 조건의 선택이다. [이전 6단계 독립 시험](BUFFER_REUSE_CROSS_2026-11-22.md) · [발산 연구 계획](../PhysicalModels/divergence/01_divergence_research-plan.md) · [발산 설계](../PhysicalModels/divergence/02_divergence_core-concepts.md)

1. 고정 4센서에서 같은 시퀀스·원본 토픽의 PointCloud2 해시를 A와 대조하고, 실제 중심 교차·보조 교차·통합 발행이 완료 배치당 각각 1회인지 확인한다. 세 조건이 모두 통과한 뒤 10센서를 시작한다.
2. StreetCanyon 10센서, 센서당 1,224광선, CPU Noise 3종, 빔 전체 CPU 참조 경로, LAST, 통합 발행을 유지한다. 상주 워커·비동기 H2D·angular-ray 선계산은 OFF다. 같은 빌드로 실행마다 새 World를 만들고, 직전 실험과 같은 유휴 기준(CPU 최대 15%, GPU 최대 5%), 예열 10초, 10Hz 측정 30초를 적용한다.
3. seed 104729는 B→A→C, 130363은 C→A→B, 155921은 B→A→C 순서다. 두 조합 모두 각 seed에서 인접한 동일 기준과 대조한다. 측정은 조건별 3회, 총 9회다. 전체 평균·p95·최대는 완료 배치를 합산하고 p95는 최근접 순위법을 사용한다. 별도로 seed별 지연, 300개 예정 슬롯 대비 완료·busy-drop·미발급, 원본 10토픽 수신, CPU/GPU 부하와 실제 제출 횟수를 확인한다.
4. 채택은 원본 출력·통합 제출 보존을 전제로 한다. 완료율과 busy-drop을 먼저 확인하고, 완료분 평균·p95·최대와 100ms 이상 건수가 여러 seed에서 함께 개선되는지 판단한다. 개선 방향이 섞이면 단일 최솟값만으로 추가 변경을 채택하지 않는다. [실험 프로토콜](../EXPERIMENT_PROTOCOL.md) · [실행 명령과 순서](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01/Campaign.ps1)

채택 조합의 busy-drop 36건은 다음 요청이 직전 배치의 발행 시작 전 28건, 발행 중 8건 들어오면서 발생했다. 실제 요청 간격은 69.67~86.45ms였다. [요청·발행·busy 해제 시점 대조](SNAPSHOT_MASK17_BUSY_DROP_2026-11-22.md)

## 실측 결과

### 고정 4센서 원본 출력·실제 제출

| 조건(mask) | 완료 | 중심·보조·발행 (각각) | 기준과 일치한 원본 메시지 |
|---|---:|---:|---:|
| [스냅샷 (1)](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-four-1-a1/graph-submissions.json) | 39 | 39 | 기준 4토픽 |
| [스냅샷＋리턴 선택 (9)](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-four-9-a1/graph-submissions.json) | 39 | 39 | [148개](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-four-9-a1/payload-parity.json) |
| [스냅샷＋발행 버퍼 (17)](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-four-17-a1/graph-submissions.json) | 39 | 39 | [148개](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-four-17-a1/payload-parity.json) |

### 10센서 완료 배치 합산

| 조건 | 평균 / p95 / 최대(ms) | ≥100ms | 완료 / 예정 | 완료율 | busy-drop / 미발급 | 원본 수신 / 기대 |
|---|---:|---:|---:|---:|---:|---:|
| 스냅샷 | 83.79 / 90.45 / 120.12 | 4 | 858 / 900 | 95.33% | 42 / 0 | 8,580 / 8,580 |
| 스냅샷＋리턴 선택 | 83.80 / 90.02 / 96.32 | 0 | 835 / 900 | 92.78% | 65 / 0 | 8,350 / 8,350 |
| 스냅샷＋발행 버퍼 | 83.94 / 90.36 / 98.35 | 0 | 864 / 900 | 96.00% | 36 / 0 | 8,640 / 8,640 |

### seed별 실행 순서와 부하

| seed | 조건 | 평균 / p95 / 최대(ms) | ≥100ms | 완료 / busy-drop / 미발급 | CPU / GPU 평균 | 예열 포함 단계당 제출 |
|---|---|---:|---:|---:|---:|---:|
| 104729 | [스냅샷＋리턴 선택](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r0-i0-m9-a1/manifest.json) | 83.89 / 90.47 / 93.95 | 0 | 280 / 20 / 0 | 37.6% / 8.3% | [376](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r0-i0-m9-a1/graph-submissions.json) |
| 104729 | [스냅샷](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r0-i1-m1-a1/manifest.json) | 84.08 / 90.45 / 96.86 | 0 | 278 / 22 / 0 | 37.0% / 8.4% | [376](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r0-i1-m1-a1/graph-submissions.json) |
| 104729 | [스냅샷＋발행 버퍼](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r0-i2-m17-a1/manifest.json) | 84.68 / 91.22 / 94.84 | 0 | 290 / 10 / 0 | 38.4% / 8.6% | [386](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r0-i2-m17-a1/graph-submissions.json) |
| 130363 | [스냅샷＋발행 버퍼](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r1-i0-m17-a1/manifest.json) | 83.96 / 90.47 / 98.35 | 0 | 282 / 18 / 0 | 37.3% / 8.4% | [375](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r1-i0-m17-a1/graph-submissions.json) |
| 130363 | [스냅샷](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r1-i1-m1-a1/manifest.json) | 83.73 / 89.55 / 94.69 | 0 | 291 / 9 / 0 | 38.5% / 8.3% | [389](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r1-i1-m1-a1/graph-submissions.json) |
| 130363 | [스냅샷＋리턴 선택](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r1-i2-m9-a1/manifest.json) | 83.29 / 88.28 / 96.32 | 0 | 276 / 24 / 0 | 36.6% / 7.9% | [371](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r1-i2-m9-a1/graph-submissions.json) |
| 155921 | [스냅샷＋리턴 선택](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r2-i0-m9-a1/manifest.json) | 84.23 / 90.21 / 92.90 | 0 | 279 / 21 / 0 | 36.6% / 7.8% | [376](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r2-i0-m9-a1/graph-submissions.json) |
| 155921 | [스냅샷](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r2-i1-m1-a1/manifest.json) | 83.57 / 91.93 / 120.12 | 4 | 289 / 11 / 0 | 43.7% / 8.3% | [384](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r2-i1-m1-a1/graph-submissions.json) |
| 155921 | [스냅샷＋발행 버퍼](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r2-i2-m17-a1/manifest.json) | 83.17 / 88.10 / 95.19 | 0 | 292 / 8 / 0 | 38.5% / 8.4% | [389](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r2-i2-m17-a1/graph-submissions.json) |

### 같은 seed의 인접 기준 대비 차이

| seed | 추가 변경 | 해당 단계 평균(ms) | 전체 평균 / p95 / 최대 차이(ms) | 완료 차이 | busy-drop 차이 |
|---|---|---:|---:|---:|---:|
| 104729 | 스냅샷＋리턴 선택 | -0.19 | -0.19 / +0.02 / -2.91 | +2 | -2 |
| 130363 | 스냅샷＋리턴 선택 | -0.10 | -0.44 / -1.26 / +1.63 | -15 | +15 |
| 155921 | 스냅샷＋리턴 선택 | -0.26 | +0.66 / -1.72 / -27.22 | -10 | +10 |
| 104729 | 스냅샷＋발행 버퍼 | +0.03 | +0.59 / +0.78 / -2.01 | +12 | -12 |
| 130363 | 스냅샷＋발행 버퍼 | -0.08 | +0.23 / +0.92 / +3.65 | -9 | +9 |
| 155921 | 스냅샷＋발행 버퍼 | -0.01 | -0.40 / -3.83 / -24.93 | +3 | -3 |

9회에서 완료 배치의 원본 메시지 25,570건을 확인했다. 예열 포함 3,422배치에서 중심 교차·보조 교차·통합 발행이 각각 배치당 한 번이었다. 모든 실행의 소스·모듈·native DLL·맵 해시가 일치했다. [원시 집계](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01/summary.json) · [재집계 코드](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01/Results.py)
