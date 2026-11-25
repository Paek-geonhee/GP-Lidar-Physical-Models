# FrustumMask의 100 ms 이상 배치 분석

[측정 재집계] `dvg2-opt-final-l14-frustum-recreate-20261106-10-try1`의 World 재생성 3회가 대상이다. FrustumMask의 최적화 마스크 `14`로 StreetCanyon 실제 PIE NullRHI, 10센서 × 1,224 원 ray, FIRST, Noise OFF, H/V 전각 0.15°, 보조 한도 57, ROS 2 원본 발행을 사용했다. 매 반복의 예열 10초를 제외하고 정상 30초에 발급되어 10센서가 모두 완료한 배치를 집계했다. 지연은 첫 센서 요청부터 Worker의 Native 발행 완료까지다. [실행 조건과 검증 기록](../PhysicalModels/divergence/stage-records/DVG-MESH-OPT-01.md).

| 반복 | 완료 배치 | 100 ms 이상 | p95 / 최대 (ms) | 미발급 슬롯 / busy-drop 배치 |
| --- | ---: | ---: | ---: | ---: |
| 1 | 282 | 65 (23.05%) | 114.29 / 131.63 | 15 / 3 |
| 2 | 300 | 4 (1.33%) | 95.51 / 111.90 | 0 / 0 |
| 3 | 292 | 31 (10.62%) | 105.78 / 116.64 | 6 / 2 |
| 전체 | 874 | 100 (11.44%) | 최대 131.63 | 21 / 5 |

동일 배치에서 센서별로 복제된 시계는 한 번만 사용했다. 구간 합과 전체 지연은 모든 배치에서 0.001 ms 이내로 닫혔고 반복별 원본 완료 배치 수·평균·최댓값과 대조했다. 병렬 메쉬 작업별 시간은 서로 겹치므로 wall time 합계에는 후보 구성 전체만 넣었다. [배치별 계산](../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/frustum-recreate-batches-10.csv), [요약 및 최댓값 배치](../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/frustum-recreate-tail-10.json), [재집계 스크립트](../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/analyze-frustum-tail.py).

## 어느 구간이 길어졌나

100 ms 이상인 각 배치를 같은 반복의 100 ms 미만 배치 평균과 비교했다. 표의 차이는 100개 초과 배치의 평균이며 합계는 **+17.76 ms**다. 가장 큰 증가 구간은 각 초과 배치에서 차이가 가장 큰 구간을 한 번 센 값이다.

| 배치 지연을 구성하는 구간 | 평균 추가 지연 | 가장 큰 증가 구간인 배치 수 |
| --- | ---: | ---: |
| Worker 잔차 | **+4.18 ms** | 34 |
| Native ROS 2 발행 서비스 | **+4.09 ms** | 30 |
| 보조 ray 후보 구성 wall time | +2.92 ms | 16 |
| RGL query 입력·준비·매핑·정리 | +2.45 ms | 11 |
| 리턴 선택·후처리 | +1.93 ms | 7 |
| 요청~Worker 첫 Native 잠금 획득 | +1.16 ms | 1 |
| 중심·보조 raytrace 요청~회수 | +0.87 ms | 1 |
| 발행 CPU 준비 | +0.16 ms | 0 |

RGL query의 호스트 비용 증가 중 **+1.75 ms**는 결과를 원 ray에 다시 연결하는 매핑이었다. 리턴 선택·후처리 증가분은 거의 모두 리턴 선택이었다. 시스템 GPU의 30초 구간 평균은 세 반복에서 약 1.96–2.07%였다. 초과 배치와 미만 배치의 평균 제출 광선은 약 40,784개와 40,776개였고, 평균 검사 진입 삼각형은 약 180,567개와 180,542개였다. 이 집계에서 입력량 증가가 두드러지지 않았다. GPU 자원 표본은 약 1초 단위여서 개별 배치의 원인을 식별할 수 없다.

| 반복별 최댓값 | 같은 반복의 100 ms 미만 평균 대비 주요 증가 |
| --- | --- |
| 1회, sequence 170, **131.63 ms** | 후보 구성 +12.28, 발행 서비스 +9.50, Worker 잔차 +6.28, query 호스트·정리 +5.78 ms |
| 2회, sequence 160, **111.90 ms** | 후보 구성 +6.75, query 호스트·정리 +4.33, 발행 서비스 +3.72, 요청~첫 Native 잠금 +3.61 ms |
| 3회, sequence 261, **116.64 ms** | 발행 서비스 +10.74, Worker 잔차 +8.28, 리턴 선택·후처리 +2.54, 후보 구성 +2.37 ms |

Worker 잔차에는 개별 시계 밖의 원 ray 키 검사, 중심 요청·hit 인덱스 준비, 선택 결과 배열 복사, 발행용 두 번째 Native 잠금 대기 등이 섞여 있다. 기존 CSV에는 두 번째 잠금의 독립 시각이 없다. 또한 Scene의 GT tick이 같은 mutex를 기다리는 시간 중 요청 이전에 발생한 부분은 배치 지연 밖에 있다. 따라서 잔차 4.18 ms를 전부 잠금으로 해석하거나 미발급 21개의 원인을 특정할 수 없다. [Worker 실행과 재잠금](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp#L321), [Scene tick의 잠금](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLSceneSubsystem.cpp#L227).

## 후속 최적화 우선순위 [계획]

| 순서 | 변경 후보와 확인 항목 |
| --- | --- |
| **1. Worker 잔차와 GT 잠금 계측** | 발행 재잠금의 요청·획득·해제, Scene tick의 잠금 대기, 원 ray 키·중심 요청 구성, 선택 결과 변환·복사를 분리한다. 미발급 슬롯을 실제 GT 지연 구간과 시간축에서 대조한다. 배열 또는 키 검사가 크게 나타나면 문자열 키 대신 동일 튜플 키와 정확한 크기의 `Reserve`를 먼저 검증한다. 잠금 경계를 바꾸는 후보는 Scene 세대와 두 raytrace가 같은 장면을 보는 조건을 함께 검증한다. |
| **2. Native 발행의 가장 늦은 그래프 찾기** | 센서별 입력 준비·제출·완료 확인을 나눠 기록하고, 현재 10개 그래프의 전체 완료 시간을 결정하는 구간을 찾는다. Native format·메모리 전송·ROS 발행에서 반복 할당이나 복사가 확인되면 해당 경계부터 줄인다. 기존 topic·frame·stamp·필드와 원본 수신을 유지한다. [배치 발행 루프](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp#L609). |
| **3. 후보 병렬 구성의 느린 묶음 줄이기** | 64 ray 묶음의 시작 지연·실행 최댓값·합치기 시간을 나누고 32/64/128을 동일 입력으로 비교한다. 편차가 큰 묶음과 배열 재할당을 확인한다. 원 ray·sample 순서와 실제 표적·hit가 같아야 한다. [후보 병렬 루프](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp#L239). |
| **4. RGL 결과 매핑과 FIRST 선택 간소화** | `RawSamples`와 입력 배열의 확장을 줄인다. FIRST 전용 분기에서는 현행 sample index 동률 규칙과 모든 오류 검사를 보존하면서 거리·Intensity 이중 정렬과 임시 배열을 줄이는 A/B를 한다. 이후 반복 query 그래프 재사용과 회수 필드 조정을 별도 검증한다. `RGL_FIELD_RAY_IDX_U32`와 capture sidecar에 의한 원 ray 복원을 유지한다. [결과 매핑](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp#L115), [리턴 선택](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp#L353). |

최대 배치에서 100 ms 미만에 들려면 관측값 기준 31.63 ms보다 큰 절감이 필요하다. 당시 발행의 추가 시간 9.50 ms만 줄이는 가정에서는 122.13 ms가 남는다. 출력 보존형 변경부터 각각 비교하고, 동일 조건 3회의 최대·p95·100 ms 이상 배치 수와 완료 Hz·미발급·busy-drop을 함께 판정한다. 보조 ray 예산을 줄이는 후보는 별도의 표적 적중·리턴 품질 시험에서 평가한다.
