# 빔 가시 표면 최적화 실행 원장

각 행은 실행 ID가 다른 Editor·World다. 경과 단위는 ms다. 전체 배치 경과는 가장 이른 센서 요청부터 마지막 센서 결과가 준비될 때까지이며 통합 발행 완료를 포함한다. CPU·GPU 부하는 측정 창의 시스템 평균이다. 대조 모드는 같은 입력을 두 번 계산하므로 그 지연을 속도 순위에 사용하지 않는다. [판정과 결론](BEAM_BATCH_OPTIMIZATION_2026-11-22.md)

## 1차 · CPU와 GPU 분류

| 실행 · seed | 조건 | 후보 평균 | 전체 평균 / p95 / p99 / 최대 | 완료 / busy-drop / 미발급 | 원본 수신 / 기대 | CPU / GPU (%) |
|---|---|---:|---:|---:|---:|---:|
| [104729](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-104729-base-a1) | CPU 참조 | 145.94 | 186.32 / 197.81 / 224.71 / 228.41 | 148 / 148 / 4 | 1480 / 1480 | 63.2 / 4.0 |
| [104729](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-104729-audit-a1) | 정답 대조 | 234.72 | 271.25 / 281.49 / 284.38 / 290.23 | 100 / 99 / 101 | 1000 / 1000 | 42.3 / 27.6 |
| [104729](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-104729-gpu-a1) | GPU 분류 | 237.27 | 274.47 / 296.57 / 315.89 / 315.89 | 98 / 97 / 105 | 980 / 980 | 48.4 / 25.6 |
| [104729](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-104729-cpu-a1) | 기본 CPU 세 옵션 | 126.04 | 171.70 / 179.73 / 184.48 / 189.07 | 150 / 150 / 0 | 1500 / 1500 | 54.7 / 4.4 |
| [104729](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-104729-all-a1) | 기본 CPU와 GPU | 217.63 | 253.98 / 261.41 / 268.67 / 268.81 | 100 / 100 / 100 | 1000 / 1000 | 38.0 / 28.7 |
| [130363](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-130363-cpu-a1) | 기본 CPU 세 옵션 | 125.86 | 171.43 / 179.69 / 183.76 / 187.35 | 150 / 150 / 0 | 1500 / 1500 | 52.9 / 3.9 |
| [130363](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-130363-base-a1) | CPU 참조 | 143.02 | 188.39 / 197.33 / 200.23 / 202.63 | 144 / 144 / 12 | 1440 / 1440 | 58.7 / 5.8 |
| [155921](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-155921-base-a1) | CPU 참조 | 142.78 | 188.17 / 197.31 / 203.16 / 208.67 | 144 / 143 / 13 | 1440 / 1440 | 57.5 / 3.9 |
| [155921](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-155921-cpu-a1) | 기본 CPU 세 옵션 | 125.56 | 171.81 / 178.44 / 180.82 / 181.97 | 150 / 150 / 0 | 1500 / 1500 | 54.5 / 4.7 |

| 4센서 기능·수신 게이트 | 자동화 검사 | 외부 수신 |
|---|---:|---:|
| [기본 CPU와 GPU](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-all-a1) | 성공 2, 실패 0 | 통과 |
| [정답 대조](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-audit-a1) | 성공 2, 실패 0 | 통과 |
| [CPU 참조](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-base-a12) | 성공 2, 실패 0 | 통과 |
| [기본 CPU 세 옵션](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-cpu-a1) | 성공 2, 실패 0 | 통과 |
| [GPU 분류](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-gpu-a1) | 성공 2, 실패 0 | 통과 |

유휴 기준에서 제외하고 새 실행 ID로 재시도한 기록은 [beam-fast-20261122-01-four-base-a1](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-base-a1/idle-result.json), [beam-fast-20261122-01-four-base-a10](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-base-a10/idle-result.json), [beam-fast-20261122-01-four-base-a11](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-base-a11/idle-result.json), [beam-fast-20261122-01-four-base-a2](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-base-a2/idle-result.json), [beam-fast-20261122-01-four-base-a3](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-base-a3/idle-result.json), [beam-fast-20261122-01-four-base-a4](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-base-a4/idle-result.json), [beam-fast-20261122-01-four-base-a5](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-base-a5/idle-result.json), [beam-fast-20261122-01-four-base-a6](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-base-a6/idle-result.json), [beam-fast-20261122-01-four-base-a7](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-base-a7/idle-result.json), [beam-fast-20261122-01-four-base-a8](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-base-a8/idle-result.json), [beam-fast-20261122-01-four-base-a9](../../Artifacts/DivergenceRuntime/beam-fast-20261122-01-four-base-a9/idle-result.json)에 있다.

## 2차 · 삼각형과 그림자 기각

| 실행 · seed | 조건 | 후보 평균 | 전체 평균 / p95 / p99 / 최대 | 완료 / busy-drop / 미발급 | 원본 수신 / 기대 | CPU / GPU (%) |
|---|---|---:|---:|---:|---:|---:|
| [104729](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-104729-base-a1) | CPU 참조 | 145.95 | 196.32 / 203.62 / 209.79 / 212.14 | 126 / 125 / 49 | 1260 / 1260 | 54.8 / 3.7 |
| [104729](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-104729-safeaudit-a1) | 선별 조합 정답 대조 | 210.95 | 261.26 / 274.69 / 287.54 / 292.24 | 100 / 100 / 100 | 1000 / 1000 | 61.0 / 3.2 |
| [104729](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-104729-safe-a1) | 잎·그림자·기본 CPU | 108.84 | 158.95 / 166.59 / 170.14 / 170.72 | 150 / 150 / 0 | 1500 / 1500 | 51.0 / 4.4 |
| [104729](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-104729-leaf-a1) | 잎 각도 검사 | 126.48 | 171.91 / 179.49 / 183.56 / 188.59 | 150 / 150 / 0 | 1500 / 1500 | 54.2 / 3.9 |
| [104729](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-104729-pair-a1) | 그림자 평면 기각 | 131.13 | 176.65 / 185.12 / 194.40 / 195.05 | 150 / 150 / 0 | 1500 / 1500 | 55.2 / 4.3 |
| [130363](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-130363-safe-a1) | 잎·그림자·기본 CPU | 106.35 | 152.82 / 158.81 / 160.48 / 161.20 | 150 / 150 / 0 | 1500 / 1500 | 47.9 / 4.2 |
| [130363](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-130363-base-a1) | CPU 참조 | 143.52 | 189.13 / 196.81 / 202.27 / 206.40 | 146 / 147 / 7 | 1460 / 1460 | 59.6 / 4.0 |
| [155921](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-155921-base-a1) | CPU 참조 | 141.76 | 187.15 / 194.92 / 201.09 / 204.94 | 147 / 147 / 6 | 1470 / 1470 | 57.4 / 4.1 |
| [155921](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-155921-safe-a1) | 잎·그림자·기본 CPU | 106.02 | 151.69 / 158.60 / 162.01 / 162.44 | 150 / 150 / 0 | 1500 / 1500 | 45.6 / 4.5 |

| 4센서 기능·수신 게이트 | 자동화 검사 | 외부 수신 |
|---|---:|---:|
| [정답 대조](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-four-audit-a1) | 성공 1, 실패 1 | 실패 |
| [빔 전체 차폐 깊이 기각 대조](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-four-auditcover-a1) | 성공 1, 실패 1 | 실패 |
| [기본 CPU 세 옵션 대조](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-four-auditcpu-a1) | 성공 2, 실패 0 | 통과 |
| [중심 적중으로 BVH 깊이 제한 대조](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-four-auditcut-a1) | 성공 1, 실패 1 | 실패 |
| [잎 각도 검사 대조](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-four-auditleaf-a1) | 성공 2, 실패 0 | 통과 |
| [그림자 평면 기각 대조](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-four-auditpair-a1) | 성공 2, 실패 0 | 통과 |
| [CPU 참조](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-four-base-a1) | 성공 2, 실패 0 | 통과 |
| [잎 각도 검사](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-four-leaf-a1) | 성공 2, 실패 0 | 통과 |
| [그림자 평면 기각](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-four-pair-a1) | 성공 2, 실패 0 | 통과 |
| [잎·그림자·기본 CPU](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-four-safe-a1) | 성공 2, 실패 0 | 통과 |
| [선별 조합 정답 대조](../../Artifacts/DivergenceRuntime/beam-depth-20261122-01-four-safeaudit-a1) | 성공 2, 실패 0 | 통과 |

## 3차 · 장면 인덱스와 분할 복사

| 실행 · seed | 조건 | 후보 평균 | 전체 평균 / p95 / p99 / 최대 | 완료 / busy-drop / 미발급 | 원본 수신 / 기대 | CPU / GPU (%) |
|---|---|---:|---:|---:|---:|---:|
| [104729](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-104729-audit-a1) | 정답 대조 | 374.59 | 419.85 / 432.20 / 438.86 / 438.86 | 61 / 60 / 179 | 610 / 610 | 62.1 / 2.7 |
| [104729](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-104729-base-a1) | CPU 참조 | 141.20 | 187.44 / 195.79 / 200.66 / 202.86 | 148 / 149 / 3 | 1480 / 1480 | 57.3 / 4.3 |
| [104729](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-104729-safe-a1) | 잎·그림자·기본 CPU | 107.58 | 153.89 / 163.10 / 166.88 / 167.75 | 150 / 150 / 0 | 1500 / 1500 | 49.3 / 4.7 |
| [104729](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-104729-full-a1) | 전체 조합 | 94.09 | 139.77 / 145.68 / 149.36 / 150.40 | 150 / 150 / 0 | 1500 / 1500 | 43.4 / 4.7 |
| [104729](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-104729-fastclip-a1) | CPU 조합과 다각형 복사 지연 | 94.88 | 141.58 / 179.10 / 205.24 / 206.92 | 150 / 149 / 1 | 1500 / 1500 | 45.0 / 4.2 |
| [104729](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-104729-indexed-a1) | CPU 조합과 월드 BVH | 109.67 | 155.13 / 163.74 / 169.16 / 170.46 | 150 / 150 / 0 | 1500 / 1500 | 50.5 / 4.7 |
| [130363](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-130363-full-a1) | 전체 조합 | 94.15 | 139.17 / 146.04 / 151.33 / 152.76 | 150 / 150 / 0 | 1500 / 1500 | 44.0 / 3.9 |
| [130363](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-130363-safe-a1) | 잎·그림자·기본 CPU | 106.92 | 153.05 / 160.83 / 168.85 / 174.97 | 150 / 150 / 0 | 1500 / 1500 | 45.9 / 4.2 |
| [155921](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-155921-safe-a1) | 잎·그림자·기본 CPU | 107.05 | 152.51 / 159.64 / 169.38 / 172.84 | 150 / 150 / 0 | 1500 / 1500 | 48.1 / 4.5 |
| [155921](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-155921-full-a1) | 전체 조합 | 94.23 | 139.68 / 147.06 / 152.80 / 156.68 | 150 / 150 / 0 | 1500 / 1500 | 44.2 / 4.3 |

| 4센서 기능·수신 게이트 | 자동화 검사 | 외부 수신 |
|---|---:|---:|
| [정답 대조](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-four-audit-a1) | 성공 2, 실패 0 | 통과 |
| [CPU 참조](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-four-base-a1) | 성공 2, 실패 0 | 통과 |
| [CPU 조합과 다각형 복사 지연](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-four-fastclip-a1) | 성공 2, 실패 0 | 통과 |
| [전체 조합](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-four-full-a1) | 성공 2, 실패 0 | 통과 |
| [CPU 조합과 월드 BVH](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-four-indexed-a1) | 성공 2, 실패 0 | 통과 |
| [잎·그림자·기본 CPU](../../Artifacts/DivergenceRuntime/beam-index-20261122-02-four-safe-a1) | 성공 2, 실패 0 | 통과 |

## 4차 · 실제 가시선과 거리 정책

| 실행 · seed | 조건 | 후보 평균 | 전체 평균 / p95 / p99 / 최대 | 완료 / busy-drop / 미발급 | 원본 수신 / 기대 | CPU / GPU (%) |
|---|---|---:|---:|---:|---:|---:|
| [104729](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-104729-auditphys-a1) | 가시선 변경·물리 대조 | 462.50 | 508.88 / 538.37 / 571.45 / 571.45 | 52 / 53 / 195 | 520 / 520 | 67.3 / 1.3 |
| [104729](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-104729-legacy-a1) | 이전 조준 정책 | 94.33 | 138.96 / 145.84 / 148.40 / 148.42 | 150 / 150 / 0 | 1500 / 1500 | 42.5 / 4.7 |
| [104729](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-104729-physical-a1) | 가시선 검사 | 96.55 | 141.17 / 148.15 / 151.99 / 158.31 | 150 / 150 / 0 | 1500 / 1500 | 44.0 / 4.1 |
| [104729](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-104729-auditverified-a1) | 차폐 기각·가시선 정답 대조 | 326.00 | 371.00 / 385.53 / 405.83 / 405.83 | 75 / 75 / 150 | 750 / 750 | 67.2 / 1.9 |
| [104729](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-104729-verified-a1) | 가시선 검사와 차폐 표적 기각 | 65.90 | 111.66 / 118.78 / 121.74 / 122.76 | 152 / 148 / 0 | 1520 / 1520 | 32.9 / 4.5 |
| [130363](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-130363-verified-a1) | 가시선 검사와 차폐 표적 기각 | 66.31 | 112.27 / 118.69 / 122.32 / 125.80 | 151 / 149 / 0 | 1510 / 1510 | 34.9 / 4.1 |
| [130363](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-130363-physical-a1) | 가시선 검사 | 96.21 | 141.48 / 148.17 / 153.18 / 157.96 | 150 / 150 / 0 | 1500 / 1500 | 46.7 / 4.9 |
| [130363](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-130363-legacy-a1) | 이전 조준 정책 | 95.96 | 141.44 / 147.07 / 150.82 / 154.94 | 150 / 150 / 0 | 1500 / 1500 | 45.7 / 4.4 |
| [155921](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-155921-legacy-a1) | 이전 조준 정책 | 96.70 | 143.07 / 151.09 / 155.83 / 160.61 | 150 / 150 / 0 | 1500 / 1500 | 46.9 / 4.3 |
| [155921](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-155921-physical-a1) | 가시선 검사 | 95.97 | 142.20 / 149.81 / 153.46 / 155.01 | 150 / 150 / 0 | 1500 / 1500 | 43.2 / 4.5 |
| [155921](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-155921-verified-a1) | 가시선 검사와 차폐 표적 기각 | 65.91 | 111.65 / 119.89 / 122.63 / 122.79 | 154 / 146 / 0 | 1540 / 1540 | 35.7 / 4.2 |
| [104729](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-104729-profile-a1) | 최종 선택 경로의 단계별 비용 계측 | 67.73 | 113.72 / 120.35 / 124.18 / 124.75 | 153 / 147 / 0 | 1530 / 1530 | 34.9 / 4.9 |

| 4센서 기능·수신 게이트 | 자동화 검사 | 외부 수신 |
|---|---:|---:|
| [BVH 제한·가시선 정답 대조](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-four-auditfront-a1) | 성공 1, 실패 1 | 실패 |
| [가시선 변경·물리 대조](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-four-auditphys-a1) | 성공 2, 실패 0 | 통과 |
| [차폐 기각·가시선 정답 대조](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-four-auditverified-a1) | 성공 2, 실패 0 | 통과 |
| [이전 조준 정책](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-four-legacy-a1) | 성공 2, 실패 0 | 통과 |
| [가시선 검사](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-four-physical-a1) | 성공 2, 실패 0 | 통과 |
| [최종 선택 경로의 단계별 비용 계측](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-four-profile-a1) | 성공 2, 실패 0 | 통과 |
| [가시선 검사와 차폐 표적 기각](../../Artifacts/DivergenceRuntime/beam-sight-20261122-01-four-verified-a1) | 성공 2, 실패 0 | 통과 |

## 5차 · 정책 거리 경계와 표적 간 메모리 재사용

| 실행 · seed | 조건 | 후보 평균 | 전체 평균 / p95 / p99 / 최대 | 완료 / busy-drop / 미발급 | 원본 수신 / 기대 | CPU / GPU (%) |
|---|---|---:|---:|---:|---:|---:|
| [104729](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-104729-auditorder-a1) | 거리 순서·배열 조합 정답 대조 | 320.90 | 366.72 / 388.22 / 390.08 / 390.08 | 75 / 75 / 150 | 750 / 750 | 66.0 / 2.0 |
| [104729](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-104729-auditguard-a1) | 차폐면을 보존한 월드 BVH 정답 대조 | 316.60 | 361.16 / 376.22 / 382.19 / 382.19 | 75 / 75 / 150 | 750 / 750 | 62.9 / 2.3 |
| [104729](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-104729-physical-a1) | 가시선 검사 | 65.84 | 112.09 / 119.97 / 123.84 / 128.29 | 151 / 149 / 0 | 1510 / 1510 | 32.6 / 4.4 |
| [104729](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-104729-ordered-a1) | 원뿔 내 거리 경계 순으로 표적 평가 | 66.87 | 113.95 / 138.98 / 148.86 / 154.52 | 153 / 147 / 0 | 1530 / 1530 | 39.1 / 4.7 |
| [104729](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-104729-buffers-a1) | 연속 표적 간 다각형 배열 재사용 | 65.60 | 111.23 / 117.15 / 119.81 / 120.41 | 153 / 147 / 0 | 1530 / 1530 | 31.5 / 4.4 |
| [104729](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-104729-orderedbuffers-a1) | 거리 순서와 표적 간 배열 재사용 | 64.09 | 110.08 / 115.49 / 121.49 / 122.76 | 156 / 144 / 0 | 1560 / 1560 | 33.2 / 4.6 |
| [104729](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-104729-guarded-a1) | 표적 꼭짓점까지 차폐면을 보존한 월드 BVH | 75.97 | 121.27 / 127.99 / 131.74 / 132.42 | 150 / 150 / 0 | 1500 / 1500 | 36.0 / 4.4 |

| 4센서 기능·수신 게이트 | 자동화 검사 | 외부 수신 |
|---|---:|---:|
| [차폐면을 보존한 월드 BVH 정답 대조](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-four-auditguard-a1) | 성공 2, 실패 0 | 통과 |
| [거리 순서·배열 조합 정답 대조](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-four-auditorder-a1) | 성공 2, 실패 0 | 통과 |
| [연속 표적 간 다각형 배열 재사용](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-four-buffers-a1) | 성공 2, 실패 0 | 통과 |
| [표적 꼭짓점까지 차폐면을 보존한 월드 BVH](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-four-guarded-a1) | 성공 2, 실패 0 | 통과 |
| [원뿔 내 거리 경계 순으로 표적 평가](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-four-ordered-a1) | 성공 2, 실패 0 | 통과 |
| [거리 순서와 표적 간 배열 재사용](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-four-orderedbuffers-a1) | 성공 2, 실패 0 | 통과 |
| [가시선 검사](../../Artifacts/DivergenceRuntime/beam-order-20261122-01-four-physical-a1) | 성공 2, 실패 0 | 통과 |

## 6차 · 월드 BVH 노드의 빔 범위 검사

| 실행 · seed | 조건 | 후보 평균 | 전체 평균 / p95 / p99 / 최대 | 완료 / busy-drop / 미발급 | 원본 수신 / 기대 | CPU / GPU (%) |
|---|---|---:|---:|---:|---:|---:|
| [104729](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-104729-auditquad-a1) | 네 측면 정답 대조 | 314.93 | 360.42 / 379.03 / 390.20 / 390.20 | 75 / 75 / 150 | 750 / 750 | 65.2 / 2.5 |
| [104729](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-104729-auditsixteen-a1) | 열여섯 측면 정답 대조 | 317.99 | 363.52 / 382.58 / 397.43 / 397.43 | 75 / 75 / 150 | 750 / 750 | 66.2 / 1.9 |
| [104729](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-104729-physical-a1) | 가시선 검사 | 66.34 | 112.64 / 119.39 / 123.47 / 124.24 | 152 / 148 / 0 | 1520 / 1520 | 32.8 / 4.9 |
| [104729](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-104729-quad-a1) | 네 측면 공간 경계 | 50.18 | 95.46 / 102.21 / 106.68 / 111.94 | 231 / 69 / 0 | 2310 / 2310 | 37.6 / 6.6 |
| [104729](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-104729-sixteen-a1) | 열여섯 측면 공간 경계 | 57.07 | 103.05 / 108.15 / 111.24 / 111.25 | 167 / 133 / 0 | 1670 / 1670 | 32.3 / 5.0 |
| [130363](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-130363-quad-a1) | 네 측면 공간 경계 | 50.09 | 95.33 / 101.02 / 103.51 / 107.53 | 236 / 64 / 0 | 2360 / 2360 | 37.7 / 6.3 |
| [130363](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-130363-physical-a1) | 가시선 검사 | 66.43 | 112.41 / 120.50 / 125.95 / 128.73 | 152 / 148 / 0 | 1520 / 1520 | 32.1 / 3.7 |
| [155921](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-155921-physical-a1) | 가시선 검사 | 66.40 | 111.68 / 118.84 / 120.85 / 120.86 | 152 / 148 / 0 | 1520 / 1520 | 33.4 / 4.7 |
| [155921](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-155921-quad-a1) | 네 측면 공간 경계 | 50.59 | 95.79 / 101.46 / 102.54 / 106.32 | 217 / 83 / 0 | 2170 / 2170 | 36.0 / 6.5 |
| [104729](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-104729-profile-a1) | 최종 선택 경로의 단계별 비용 계측 | 52.89 | 99.12 / 105.90 / 111.08 / 111.54 | 188 / 112 / 0 | 1880 / 1880 | 34.7 / 5.9 |

| 4센서 기능·수신 게이트 | 자동화 검사 | 외부 수신 |
|---|---:|---:|
| [네 측면 정답 대조](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-four-auditquad-a1) | 성공 2, 실패 0 | 통과 |
| [열여섯 측면 정답 대조](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-four-auditsixteen-a1) | 성공 2, 실패 0 | 통과 |
| [가시선 검사](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-four-physical-a1) | 성공 2, 실패 0 | 통과 |
| [최종 선택 경로의 단계별 비용 계측](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-four-profile-a1) | 성공 2, 실패 0 | 통과 |
| [네 측면 공간 경계](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-four-quad-a1) | 성공 2, 실패 0 | 통과 |
| [열여섯 측면 공간 경계](../../Artifacts/DivergenceRuntime/beam-mask-20261122-01-four-sixteen-a1) | 성공 2, 실패 0 | 통과 |

