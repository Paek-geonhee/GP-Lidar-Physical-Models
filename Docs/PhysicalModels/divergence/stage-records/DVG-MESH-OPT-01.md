# DVG-MESH-OPT-01 메쉬 발산 순차 최적화

- 작업공간 `main`, 2026-11-06 (Asia/Seoul). UE 5.8 Win64, Ryzen 7 8845HS, RTX 4070 Laptop GPU(596.36), 프로젝트 고정 RGL 0.21.0, ROS 2 Jazzy.
- 실험은 같은 바이너리에서 변경 하나만 켜고 끈다. 채택 근거는 출력 보존과 측정 결과를 구분한다. 설계 및 검증 순서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_MESH_OPTIMIZATION_RESEARCH_2026-11-06.md`).

## 핵심 개념과 설계

1단계는 순수 MeshGuided capture의 spacing 상태 배열과 추가 탐색용 sample lookup을 생략한다. 활성 `SpacingOnePass`의 cap·unresolved 상태와, 활성 `SpacingResultGuided`의 후속 query·키 복원은 기존대로 유지한다. 대상 표면·광선·리턴·출력 계약은 동일하다. `-RGLDvgOptimization=<mask>`로 진단 경로를 선택한다. `1`은 spacing 자료구조 생략이다. `Run-RGLDivergenceRetest.ps1 -MeshOptimization`은 선택값과 4센서 게이트의 일치를 검증한다.

## 트러블슈팅

UE 빌드의 UBA 기본 경로에 쓰기 권한이 없어 `UBA_ROOT`를 해당 실행의 프로젝트 내 artifact 경로로 지정했다. Sandbox 내부 UE 실행은 자동화 결과를 생성하지 못했다. 실제 NullRHI·ROS 2 runner는 호스트에서 권한 승인 후 실행했다. 첫 기준 4센서의 CPU 유휴 평균은 37.73%였다. 해당 실행은 기능 판정에만 사용했으며 10센서 A/B는 둘 다 CPU/GPU 유휴 기준을 통과했다.

최종 Editor와 Game의 Development Win64 빌드가 통과했다. 첫 Game 빌드는 PCH와 동시 컴파일로 OS 커밋 메모리 한도를 넘었다. `-MaxParallelActions=2` 재시도가 통과했다. [Editor 빌드](../../../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/build-editor-l4.log), [Game 빌드](../../../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/build-game-l4-retry.log).

## 자동화 테스트 결과

### 1단계 — 불필요한 spacing 자료구조 제거 [진단 측정]

Editor 빌드 통과 후 기준과 변경 조건에서 기능 회귀가 각각 **14/14**였다. FrustumMask의 query/sample 64/451행, EllipticalCone의 15/88행이 조건 간 각각 바이트 단위로 일치했다. 4센서·10센서 실동작에서 원본 ROS 수신과 capture·계측 회계를 통과했다. 실행 ID는 `dvg2-opt-l{0|1}-contract-20261106-02`, `dvg2-opt-l{0|1}-frustum-{gate|keep}-20261106-02`다. [A/B 계측과 동일성 검사](../../../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/l0-l1-frustum-02.json).

| 10센서 World 유지 1회 | 기준 | spacing 자료구조 생략 |
| --- | ---: | ---: |
| 배치 평균 / p95 | 223.76 / 233.44 ms | 242.19 / 259.21 ms |
| 전체 후보 구성 평균 | 122.40 ms | 129.42 ms |
| 메쉬 계측 밖 후보 구성 평균 | 17.35 ms | 17.32 ms |
| 요청 / 완료 Hz | 4.43 / 4.30 | 4.10 / 3.97 |
| busy-drop / 미발급 슬롯 | 3.01% / 167 | 3.25% / 177 |

메쉬 계측 밖 비용은 lookup의 단독 시간이 아니다. 이 단일 반복에서 해당 구간은 유사했고 변경군의 clipping과 발행 비용도 함께 증가했다. 관측된 전체 차이를 lookup 생략에 귀속하지 않는다. 1단계는 실험 플래그에 두고 다음 단계의 기준에는 적용하지 않는다.

### 2단계 — 기하 조기 판정 첫 비교 [진단 측정]

마스크 `2`는 FrustumMask의 평면 분류와 EllipticalCone의 모서리 거리 구간 검사를 켠다. FrustumMask의 첫 버전은 현재 다각형의 부호 거리를 별도 배열에 저장하고 혼합 부호일 때만 다각형을 다시 생성했다. Cone은 유효 거리 구면이 모서리의 거리 범위에 들어올 때만 구면 교차 방정식을 푼다. 시작 유휴 기준, 기능 회귀 14/14씩, 실제 RGL CSV 바이트 일치와 4→10센서 원본 수신·회계를 확인했다. 10센서에는 통합 CPU 경로만 예열 10초와 측정 30초를 실행했다. [FrustumMask A/B](../../../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/l0-l2-frustum-03.json), [EllipticalCone A/B](../../../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/l0-l2-cone-03.json).

| 경로 | 삼각형 처리 평균 | 후보 구성 평균 | 배치 평균 | 배치 p95 |
| --- | ---: | ---: | ---: | ---: |
| FrustumMask 기준 → 변경 | 79.60 → 93.91 ms | 131.78 → 144.29 ms | 242.21 → 252.59 ms | 258.29 → 262.67 ms |
| EllipticalCone 기준 → 변경 | 70.80 → 62.66 ms | 116.28 → 107.82 ms | 226.85 → 218.42 ms | 241.51 → 226.95 ms |

Cone은 교차 구간 11.50%, 전체 평균 3.71% 단축을 한 번 관찰했다. FrustumMask 첫 버전은 clipping 비용이 증가했다. 후속 구현은 거리 배열을 없애고 원래 wrap edge부터 첫 경계 교차까지 부호를 확인한다. 전부 같은 부호면 기존 다각형을 유지하거나 비운다. 교차가 있으면 앞의 안쪽 정점들을 원래 순서로 붙이고 기존 교차 수식을 이어서 적용한다.

FrustumMask 수정안을 새 기준 실행과 다시 비교했다. 전체 평균 **223.62 → 221.27 ms**, p95 **235.81 → 230.59 ms**, 삼각형 처리 평균 **75.14 → 69.94 ms**, 후보 구성 **123.38 → 118.15 ms**였다. 요청 4.60 → 4.50 Hz, 완료 4.33 → 4.37 Hz, busy-drop 5.80% → 2.96%, 미발급 162 → 165다. 두 조건 모두 시작 유휴, 기능 14/14, 실제 교차 fixture CSV 일치, 4/10센서 ROS 수신과 계측 회계를 확인했다. 두 경로에서 국소 비용이 낮았던 마스크 `2`를 병렬화의 비교 기준으로 사용한다. [FrustumMask 수정안 A/B](../../../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/l0-l2-frustum-04.json).

### 3단계 — 후보 구성 CPU 병렬화 [구현]

마스크 `4`는 순수 MeshGuided이며 원 광선 128개 이상인 capture에서 조준 요청 구성을 64광선 단위로 나눈다. Worker가 중심 RGL 결과를 회수한 후 UE task들이 Scene snapshot과 중심 hit를 읽고 묶음별 후보와 계측에만 쓴다. 묶음 순서로 합친 후 같은 Worker가 기존 잠금 아래 보조 RGL query 한 번을 제출한다. 혼합 경로와 작은 capture는 직렬 경로를 사용한다. 병렬의 메쉬 내부 subphase는 작업별 경과 시간의 합이다. 배치 wall time인 후보 구성 전체에서 이 값을 빼지 않는다.

마스크 `2 → 6` 비교에서 기능 회귀 **15/15**와 기존 평면·타원 CSV 동일성, 두 센서·256광선의 표적/실제 hit/리턴 순서 CSV **1,255행**의 바이트 일치를 확인했다. 4/10센서 ROS 수신과 capture·계측 회계도 통과했다. 10센서 기준과 변경의 시작 GPU 사용률은 0%였다. [병렬화 A/B](../../../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/l2-l6-frustum-05.json).

| 10센서 FrustumMask World 유지 1회 | 직렬 | 병렬 |
| --- | ---: | ---: |
| 후보 구성 경과 시간 | 118.56 ms | 15.39 ms |
| 전체 배치 평균 / p95 | 221.88 / 231.13 ms | 120.23 / 126.78 ms |
| 요청 / 완료 Hz | 4.43 / 4.33 | 7.93 / 7.73 |
| busy-drop / 미발급 슬롯 | 2.26% / 167 | 2.52% / 62 |
| Native 발행 서비스 | 43.02 ms | 43.37 ms |

후보 구성은 87.02%, 전체 배치 평균은 45.81% 줄었다. 병렬 작업별 clipping 구간 합은 94.69 ms였다. 이 값에는 겹쳐 실행된 시간이 포함된다. 다음 발행 A/B의 기준은 `6`이다.

### 4단계 — 발행 그래프 제출 후 일괄 완료 확인 [구현]

마스크 `8`은 MeshGuided 통합 CPU의 센서별 ROS 2 발행에서 사용한다. 센서별 포인트와 기존 발행 그래프를 모두 준비하고 나서 비동기로 제출한 뒤, 성공적으로 제출한 그래프 각각의 완료를 확인한다. 캡처 clock과 포인트 메모리를 유지하며 기존 Native 잠금에서 일한다. `rgl_graph_get_result_size`의 완료 확인은 고정 소스의 `waitForResults()`와 `Node::synchronize()`를 따른다. 겹치는 서비스 구간은 첫 제출부터 마지막 완료까지 한 번만 잰다. [고정 RGL API 구현](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/api/apiCore.cpp), [RGL 그래프 실행](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/graph/GraphRunCtx.cpp), [ROS publisher의 scene clock](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/extensions/ros2/src/graph/Ros2PublishPointsNode.cpp).

마스크 `6 → 14` 비교에서 기능 회귀 15/15와 평면·타원·256광선의 실제 교차 CSV 바이트 일치, 4/10센서 원본 수신 및 계측 회계를 확인했다. 변경 조건에서 예열을 포함해 4센서 모두가 공유한 capture stamp 38개, 10센서 모두가 공유한 stamp 336개를 확인했다. [발행 대기 A/B](../../../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/l6-l14-frustum-06.json), [10센서 ROS 원본 수신](../../../../Artifacts/DivergenceRuntime/dvg2-opt-l14-frustum-keep-20261106-06/receipt.json).

| 10센서 FrustumMask World 유지 1회 | 센서마다 즉시 대기 | 제출 후 완료 확인 |
| --- | ---: | ---: |
| Native 발행 서비스 | 44.00 ms | 24.32 ms |
| 전체 배치 평균 / p95 | 120.30 / 127.14 ms | 109.14 / 115.03 ms |
| 후보 구성 경과 시간 | 15.32 ms | 15.46 ms |
| 요청 / 완료 Hz | 7.80 / 7.80 | 8.57 / 8.40 |
| busy-drop / 미발급 슬롯 | 0.43% / 66 | 1.56% / 43 |

발행 서비스는 44.73%, 전체 배치 평균은 9.28% 줄었다. 초당 완료 배치 수는 증가했고 busy-drop도 증가했다. 기하 판정·CPU 병렬화·발행을 합한 `14`를 동일 바이너리의 원래 FrustumMask `0`과 비교한다.

### 조합 A/B — FrustumMask `0 → 14`

World 유지에서 조건별 10초 예열·30초 측정 3회를 완료했다. 각 조건 안에서 동일한 World를 확인했다. 동일 C++·Editor DLL·Native DLL·map 및 원본 ROS 수신·계측 회계를 검증했다. A와 B의 시작 GPU 평균은 모두 0%였고 시작 CPU 평균은 27.87%, 25.46%였다. 아래 범위는 3회 각각의 지표 범위다. [World 유지 반복 원시 요약](../../../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/final-l0-l14-keep-08.json).

| 지표 | 원래 FrustumMask | 최적화 조합 |
| --- | ---: | ---: |
| 전체 배치 평균 | 218.71–240.13 ms | 120.36–131.29 ms |
| 배치 p95 | 238.80–268.97 ms | 128.89–154.80 ms |
| 배치 최댓값 | 242.33–299.80 ms | 137.58–204.37 ms |
| 후보 구성 평균 | 118.05–126.65 ms | 17.65–20.53 ms |
| Native 발행 서비스 평균 | 44.65–49.01 ms | 27.82–30.47 ms |
| 초당 완료 배치 | 4.00–4.40 | 6.97–7.73 |
| busy-drop | 1.55–4.00% | 2.92–8.73% |
| 미발급 슬롯 / 반복 | 163–175 | 60–72 |

반복별 평균 지연의 평균은 229.17 → 127.13 ms로 44.53% 줄었다. 100 ms와 10 Hz 목표에는 미달했다. A/B 런타임 시스템 전체 GPU 평균은 0.91% / 26.99%였다. 이 계측은 외부 작업의 점유와 RGL 점유를 분리하지 않으므로 차이가 큰 두 반복군의 효과 크기는 관측값으로 해석한다. 시작 유휴 기준을 통과한 각 단계 A/B와 이 반복의 방향을 함께 확인한다. 최적화군의 각 반복에서 10센서 공통 capture stamp 272/309/289개를 확인했다. [최적화군 수신 원시값](../../../../Artifacts/DivergenceRuntime/dvg2-opt-final-l14-frustum-keep-20261106-08-try1/receipt.json).

### World 재생성 재개와 유지 조건 대조 [측정]

최초 재생성 시도는 시작 GPU 평균 27.90%에서 보류됐다. 사용자가 GPU 작업을 종료한 뒤에도 첫 세 시도는 CPU 평균 35.89% / 63.40% / 51.61%로 시작 기준을 넘겼다. 이전 작업에서 남아 있던 Unreal 빌드 두 개를 실행 ID로 확인해 종료하고 재시도했다. 두 조건 모두 `relaxed-v2` 기준을 통과했다. 시작 CPU/GPU 평균은 마스크 `14`가 29.53% / 0%, 마스크 `0`이 24.86% / 0%였다. [GPU 유휴 실패](../../../../Artifacts/DivergenceRuntime/dvg2-opt-final-l14-frustum-recreate-20261106-08-try3/idle-result.json), [CPU 유휴 실패](../../../../Artifacts/DivergenceRuntime/dvg2-opt-final-l14-frustum-recreate-20261106-09-try3/idle-result.json).

기존 유지 조건의 소스·설정·맵·DLL 해시 89개와 GPU 드라이버를 대조했다. 동일 StreetCanyon·10센서·센서당 원 ray 1,224개·FIRST·Noise OFF·H/V 전각 0.15°·보조 한도 57·10 Hz 요청으로 `14` 3회 완료 후 `0` 3회를 실행했다. 매 반복은 서로 다른 PIE World에서 10초 예열 후 30초 계측했다. 양 조건 모두 Automation, ROS 2 원본 수신 및 capture 회계를 통과했다. 최적화군의 10센서 공통 stamp는 예열을 포함해 374 / 393 / 390개였다. [재생성 반복 원시 요약](../../../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/final-l0-l14-recreate-10.json).

| 재생성 | 반복 | 배치 평균 / p95 / 최대 (ms) | 요청 / 완료 (Hz) | busy-drop | 미발급 슬롯 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 기존 `0` | 1 | 167.40 / 175.96 / 194.50 | 5.73 / 5.70 | 0.58% | 128 |
| 기존 `0` | 2 | 166.27 / 173.09 / 178.75 | 5.77 / 5.73 | 0.58% | 127 |
| 기존 `0` | 3 | 167.03 / 175.42 / 185.20 | 5.77 / 5.73 | 0.58% | 127 |
| 최적화 `14` | 1 | 95.23 / 114.29 / 131.63 | 9.50 / 9.40 | 1.05% | 15 |
| 최적화 `14` | 2 | 88.73 / 95.51 / 111.90 | 10.00 / 10.00 | 0.00% | 0 |
| 최적화 `14` | 3 | 90.28 / 105.78 / 116.64 | 9.80 / 9.73 | 0.68% | 6 |

완료 Hz는 정상 30초 동안 발급된 요청 중 10센서가 전부 완료한 배치를 30초로 나눈 값이다. 예열 때 발급되어 정상 구간에 완료된 배치는 이 수치에서 제외한다. 재생성 최적화군의 2회차는 완료 시각 기준으로 집계하면 예열 경계 때문에 10.03 Hz다. 두 정의는 원시 요약에 각각 보존했다.

| 반복별 평균의 평균 | World 유지 기존 → 최적화 | World 재생성 기존 → 최적화 |
| --- | ---: | ---: |
| 전체 배치 지연 | 229.17 → 127.13 ms (−44.53%) | 166.90 → 91.42 ms (−45.23%) |
| 후보 구성 | 122.97 → 19.55 ms | 88.32 → 13.66 ms |
| Native 발행 서비스 | 46.43 → 29.37 ms | 34.97 → 21.95 ms |
| RGL query 요청~회수 | 10.31 → 11.83 ms | 9.09 → 9.44 ms |

두 World에서 최적화의 지연 절감 폭은 약 45%로 관측됐다. 재생성 최적화군은 세 반복 평균이 모두 100 ms 미만이었고, p95가 100 ms 미만이면서 10 Hz를 완료한 반복은 1회였다. 최대 지연 100 ms 미만을 만족한 반복은 없었다. 계측 구간의 시스템 전체 GPU 평균은 재생성 기존/최적화에서 각각 1.29–1.50% / 1.96–2.07%, 이전 유지 최적화군에서 30.11–37.45%였다. 절대 지연의 World 간 차이에는 계측 부하 차이도 포함된다. 재생성에서 Scene 재등록 7.69–9.70 ms와 메쉬 topology 스냅샷 8.17–10.93 ms는 예열 전 비용으로 따로 기록했다. [World 간 비교와 반복별 시스템 부하](../../../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/keep-vs-recreate-10.json).

### 타원 원뿔 World 재생성 [부분 측정]

FrustumMask 재생성 실행과 소스·설정·맵·DLL 해시 89개와 GPU 드라이버가 일치했다. 타원 원뿔 마스크 `0`·`14`는 모두 4센서 기능·원본 수신 게이트를 통과했다. 10센서 최적화군 `dvg2-opt-final-l14-cone-recreate-20261106-11-try1`은 시작 CPU 평균 24.44%, GPU 0%에서 진입했다. 서로 다른 세 PIE World에서 각 10초 예열·30초 측정했고 Automation·원본 ROS 2 수신·capture 회계를 통과했다. 10센서 공통 타임스탬프는 예열 포함 352 / 337 / 269개였다. [부분 측정과 기존 FrustumMask 대조](../../../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/cone-recreate-11-partial.json).

| 타원 원뿔 `14` | 배치 평균 / p95 / 최대 (ms) | 완료 (Hz) | busy-drop | 미발급 슬롯 | 시스템 GPU 평균 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1회 | 99.39 / 114.92 / 140.92 | 9.03 | 1.09% | 26 | 1.90% |
| 2회 | 102.56 / 136.62 / 301.54 | 8.60 | 5.84% | 26 | 3.14% |
| 3회 | 150.91 / 225.17 / 255.04 | 6.10 | 2.14% | 113 | 69.00% |

FrustumMask 최적화군의 재생성 3회 범위는 배치 평균 88.73–95.23 ms, p95 95.51–114.29 ms, 완료 9.40–10.00 Hz였다. 타원 원뿔의 첫 두 반복에서 관측한 지연과 완료율은 이 범위보다 불리했다. 3회차는 계측 중 시스템 GPU 평균이 69.00%로 높아 별도로 해석한다. 타원 원뿔의 원 ray·보조 ray 합계는 배치당 약 40,514–40,525개였고 FrustumMask 최적화군은 약 40,776–40,778개였다.

기존 타원 원뿔 `0`은 10센서 시작 유휴 검사에서 GPU 평균 99.00%, 55.90%로 두 차례 기준을 넘겨 측정을 시작하지 못했다. 사용자가 현재 확보한 결과만 정리하기로 해 추가 실행을 종료했다. 타원 원뿔 내부의 최적화 전후 차이와 두 경로의 성능 우열 판정은 보류한다.

### FrustumMask 최대 지연 후속 재집계

World 재생성 최적화군의 완료 배치 874개 중 100개가 100 ms 이상이었다. 같은 반복의 100 ms 미만 배치와 비교했을 때 Worker 잔차와 Native 발행 서비스가 평균 +4.18 / +4.09 ms 늘었다. 최대 배치 131.63 ms에서는 후보 구성 증가 +12.28 ms가 가장 컸다. 배치별 근거와 추가 최적화 우선순위 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_TAIL_LATENCY_2026-11-06.md`).

### 2026-11-14 타원 원뿔 0↔14 교차 재검증 [측정]

기존 부분 측정은 보존했다. 확정 비교는 원뿔 전용 마스크 0을 고정하고 공통 마스크 0↔14를 0→14 / 14→0 / 0→14 순으로 실행했다. 두 마스크의 26개 회귀, 실제 RGL CSV 4개, 고정 4센서 선택 리턴 4,637행과 ROS 2 네 토픽 layout·payload 일치를 확인했다. 첫 기능 시도는 원뿔 전용 all=7을 요구하는 별도 품질 시험을 포함해 그 시험만 실패했다. 해당 시험을 분리하고 같은 원뿔 기준 모드에서 전용 회귀 범위를 새 실행 ID로 재실행했다. 4센서의 기능 결과를 성능 표에 합치지 않았다.

새 Editor·World 6회 모두 시작 유휴·원본 구독·요청 및 capture 회계를 통과했다. 전체 평균/p95/최대는 184.85/208.00/226.52 → 81.93/91.99/105.58 ms였다. 100 ms 이상 완료 배치는 460→10, busy-drop은 20→1, 미발급 슬롯은 420→2였다. 세 쌍에서 개선이 재현됐고 14의 최대 100 ms 기준은 세 번째 반복에서 미달했다. 실행과 숫자 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/README.md`)

## 커밋 확정 근거

기본 마스크는 `0`이다. `-RGLDvgOptimization=14`로 조합을 선택할 수 있고, runner는 `-MeshOptimization 14`를 사용한다. World 유지·재생성의 FrustumMask 내부 최적화 A/B를 측정했다. 타원 원뿔의 재생성 교차 A/B는 2026-11-14에 완료했다. 전체 물리·시각 검증과 Native 대비 합격 판정은 별도로 유지한다.

메쉬 기하 분류와 공통 최적화 비트는 메쉬 계산 소스에 포함한다. 원 광선 묶음 병렬 처리와 발행 완료 회수는 공통 운영 런타임에 연결된다. 공통 소스 빌드·회귀 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/geometry-verification.json`)

2026-11-14 [검증] 공통 capture·Scene·통합 운영 소스에 연결했다. 분리한 소스에서 Editor·Game 빌드, RGL 기능 회귀 및 ROS 2 원본 수신을 검증했다. 운영 단계와 재검증 근거 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceRuntime_2026-11-14/README.md`)
