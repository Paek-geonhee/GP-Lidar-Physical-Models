# VisibleSurface 후보 탐색 재사용 검증 결과

실행 ID는 `search-reuse-20261121-01`이다. 빔 후보 공유와 메시 세대별 표면 경계 재사용 모두 4센서 기능 검증을 통과했다. 10센서 독립 선별에서 전체 평균 감소는 각각 **4.28%**, **3.32%**였다. 두 안 모두 5% 진입 조건에 미달해 기본 OFF를 유지하고 3쌍 교차는 시작하지 않았다. [사전 계획](VISIBLE_SURFACE_SEARCH_REUSE_PLAN_2026-11-21.md) · [선별 집계](../../Artifacts/DivergenceRuntime/search-reuse-20261121-01/screen-summary.json)

## 4센서 기능

Editor/Game Win64 Development 빌드와 공통 RGL 회귀 28개를 통과했다. 기준과 두 후보의 실제 RGL 32조건 CSV가 동일했다. FIRST/LAST와 수평·수직 빔의 4센서 중심 miss·부분 가림 8조건에서 실제 리턴과 원래 센서·캡처·샘플 식별자를 확인했다. 중심 그래프는 1회, 보조가 필요한 경우 보조 그래프는 1회였다. 빔별 far 제한, 메시 세대 불일치 fallback, 발행 오류와 복구, 빈 배치, 센서 재등록, pending PIE 종료도 통과했다.

고정 4센서 NullRHI PIE에서는 두 후보 각각 **152개**의 대응 PointCloud2 layout·payload가 기준과 일치했다. 측정 구간에는 세 조건 각각 **120/120개**의 원본 메시지를 수신했다. 세 조건의 완료 배치는 중심·보조 공유 Raytrace 2회와 센서별 분할 후 통합 발행 1회였다. [기능 집계](../../Artifacts/DivergenceRuntime/search-reuse-20261121-01/functional-summary.json)

## 10센서 새 World 선별

UE 5.8.4, Ryzen 7 8845HS, RTX 4070 Laptop GPU·드라이버 596.36에서 같은 Editor/native DLL·StreetCanyon 맵을 사용했다. seed 104729로 기준→빔 공유→표면 경계를 각 1회 비교했다. 매 회차 새 World에서 10초 예열, 30초 계측, 10센서×1,224 rays, 10 Hz, H/V 0.5°, LAST, 보조 한도 1, 마스크 238, CPU Noise 3종과 통합 발행을 고정했다. 상주 워커, 비동기 H2D, Angular-ray 선계산과 기존 실험 옵션 및 추가 세부 타이머는 OFF였다.

| 조건 | 후보 준비 평균 (ms) | 전체 평균 (ms) | p95 / p99 / 최대 (ms) | 완료 / busy-drop / 미발급 | 원본 수신 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 기준 | 145.27 | 180.87 | 186.30 / 188.89 / 190.32 | 150 / 150 / 0 | 1,500 / 1,500 |
| 빔 후보 공유 | 139.16 | 173.14 | 178.29 / 183.31 / 183.91 | 150 / 150 / 0 | 1,500 / 1,500 |
| 표면 경계 재사용 | 140.06 | 174.87 | 179.63 / 183.33 / 190.75 | 150 / 150 / 0 | 1,500 / 1,500 |

- **빔 후보 공유**는 초기 경계 방문을 배치당 3,713,245→1,694,512개로 **54.4%** 줄였다. 빔별 프러스텀 판정 약 371만 회와 삼각형 방문 약 151만 회는 비슷했다. 배치당 빔 12,240개 모두 묶음 경로를 사용했고 fallback은 0이었다. 후보 준비는 6.10 ms, 전체 평균은 7.73 ms, p95는 8.01 ms, 관측 최대는 6.42 ms 줄었다. [빔 공유 원시 CSV](../../Artifacts/DivergenceRuntime/search-reuse-20261121-01-screen-beam-packet-a1/captures.csv)
- **표면 경계 재사용**은 재조준 노드 방문을 배치당 534,651→314,210개로 **41.2%** 줄였다. 인덱스가 배치당 평균 34,001회 사용됐다. 후보 준비는 5.21 ms, 전체 평균은 6.00 ms, p95는 6.67 ms 줄었고 관측 최대는 0.43 ms 늘었다. [표면 경계 원시 CSV](../../Artifacts/DivergenceRuntime/search-reuse-20261121-01-screen-surface-bounds-a1/captures.csv)
- **공통 회계**는 450개 완료 배치, 원본 10토픽 메시지 4,500/4,500개 수신, 처리 실패 0건이다. 모든 완료 배치에서 중심 공유 제출 1회, 보조 공유 제출 1회, 통합 발행 1회였다. [기준 원시 CSV](../../Artifacts/DivergenceRuntime/search-reuse-20261121-01-screen-baseline-a10/captures.csv)

| 조건 | 시작 유휴 CPU/GPU 최대 (%) | 측정 CPU 평균/최대 (%) | 측정 GPU 평균/최대 (%) |
| --- | ---: | ---: | ---: |
| 기준 | 13.9 / 0.0 | 64.68 / 74.8 | 4.00 / 8 |
| 빔 후보 공유 | 11.1 / 0.0 | 56.84 / 68.6 | 2.96 / 7 |
| 표면 경계 재사용 | 9.8 / 0.0 | 58.04 / 64.7 | 3.55 / 4 |

strict-v1의 CPU 최대 15%, GPU 최대 5% 기준은 유지했다. 유휴 초과 4센서 7회와 10센서 8회는 계측에 포함하지 않았다. 10센서에서는 재시작 사이의 CPU 피크가 반복되어 감시 프로세스를 유지하며 1초 간격 연속 10개 통과 구간을 기다렸다. 비교에 쓴 10센서 회차의 프로세스 표본에서 다른 UE는 관측되지 않았다. 측정 중 CPU/GPU 부하는 조건 간 차이가 있었으며, 지연 개선율은 이 단일 seed 선별의 관측값이다. [4센서 시도 기록](../../Artifacts/DivergenceRuntime/search-reuse-20261121-01/four-attempts.jsonl) · [10센서 시도 기록](../../Artifacts/DivergenceRuntime/search-reuse-20261121-01/screen-attempts.jsonl)
