# 통합 파이프라인 후속 최적화와 검증 준비

사용자의 작업 시작 지시 후 계측 연결·회귀와 새 환경의 운영 경로 3쌍을 완료했다. 아래 본문은 실행 전 계획이며 후속 실제 결과는 [실행 보고서](VISIBLE_SURFACE_OPTIMIZATION_2026-11-20.md)에 기록한다.

- 기준일은 2026-11-20이며 상태는 `[계획]`이다. 이번 작업은 기존 원시 기록의 오프라인 재집계, 소스·바이너리 식별 확인과 문헌 확인을 수행했다.
- 신규 PIE·GPU 기능 시험과 성능 실험의 실행 시점은 사용자의 후속 지시를 따른다. 2026-11-17 중단한 교차 측정은 완료 0/6회 상태로 유지한다.
- [현황](../PROJECT_STATUS.md), [우선순위](../PROJECT_ROADMAP.md), [구현 계약](../SENSOR_MODEL_IMPLEMENTATION_PLAN.md), [실험 기준](../EXPERIMENT_PROTOCOL.md), [Divergence 연구 계획](../PhysicalModels/divergence/01_divergence_research-plan.md), [Divergence 핵심 개념](../PhysicalModels/divergence/02_divergence_core-concepts.md)을 따른다.

## 1. 다음 작업의 출발점

센서별 결과를 한 번 분할해 발행 그래프를 함께 제출하는 변경은 출력·오류·종료 회귀와 10센서 교차 비교를 통과했다. 3쌍 합산에서 발행 제출은 10→1회, 발행 제출부터 네이티브 완료까지 평균은 22.08→7.03 ms, 전체 평균은 94.95→82.92 ms였다. 마지막 신규 회차에 CPU 최대 78.2%와 미발급 11건이 있었다.

같은 seed 155921의 추가 신규→기존 1쌍에서 발행 완료 평균은 19.04→5.99 ms, 전체 평균/p95/최대는 85.85/94.97/108.40→71.08/77.37/88.63 ms였다. 양쪽 모두 300배치 완료, busy-drop·미발급 0건, 원본 10토픽 3,000개 수신이었다. CPU 평균 차이는 2.8%p, GPU 평균 차이는 3.3%p였다. 평균 60 ms와 관측 최대 약 80 ms라는 최종 목표에는 추가 개선이 필요하다. 초기 3쌍과 추가 1쌍은 각각 보존한다. [측정 보고서](PUBLISHER_BATCH_CROSS_2026-11-17.md)

VisibleSurface는 중심 miss와 다른 엔티티의 가시 표면을 검색하는 구현이다. 기존 FrustumMask/EllipticalCone은 중심 hit 엔티티의 메쉬를 검색한다. VisibleSurface는 실제 RGL 기하 32조건과 LAST·CPU Noise 3종·통합 발행의 고정 4센서 원본 수신, 발행 오류 후 같은 World 복구·빈 배치·센서 재등록·pending PIE 종료·새 World 복구를 통과했다. 정식 10센서 성능 비교는 미완료다. [4센서 기록](../../Artifacts/DivergenceRuntime/visible-surface-cross-20261117-01/gates-summary.json), [오류·종료](../../Artifacts/DivergenceRuntime/visible-surface-cross-20261117-01/lifecycle-a1/result.json), [중단 기록](../../Artifacts/DivergenceRuntime/visible-surface-cross-20261117-01/attempts.jsonl)

## 2. 저장된 기록에서 확인한 비용

다음은 seed 155921의 신규 배치 발행 완료 300건을 요청 시각 기준 정상 측정 구간으로 걸러 다시 집계한 값이다. 원시 CSV의 센서 10행을 sequence별 한 배치로 묶었다. 단위는 ms다.

| 구간 | 평균 | p95 | 관측 최대 |
| --- | ---: | ---: | ---: |
| 전체 요청 준비 | 4.88 | 6.00 | 7.49 |
| Angular-ray 준비 | 1.44 | 1.66 | 2.44 |
| 발산 후보 준비 | 10.21 | 11.62 | 14.19 |
| 중심 교차 서비스 | 6.02 | 7.83 | 10.36 |
| 보조 교차 서비스 | 19.61 | 22.46 | 34.53 |
| 리턴 선택 | 6.10 | 9.94 | 12.47 |
| Noise 후처리 | 2.25 | 2.73 | 4.46 |
| 발행 준비 | 4.57 | 6.29 | 8.12 |
| 발행 제출부터 네이티브 완료 | 5.99 | 7.90 | 9.60 |

교차 서비스 구간은 그래프 제출 직전부터 결과 field 회수 완료까지의 경과로 호스트 처리·동기화·복사를 포함한다. Angular-ray는 요청 준비에 포함된다. graph prepare·결과 매핑처럼 겹치는 세부 구간과 각 구간의 p95·최댓값을 합해 전체 지연을 만들지 않는다. 이 실행의 평균 제출 광선은 중심 12,240개를 포함해 51,745.85개였으며, 보조 광선은 평균 39,505.85개였다. [재집계 JSON](../../Artifacts/DivergenceRuntime/optimization-preparation-20261120-01/readiness-checked.json)

고정 4센서 정상 측정 구간의 기존 기록에서는 EllipticalCone 30배치가 후보 준비 평균 4.99 ms, VisibleSurface 25배치가 60.26 ms였다. 기대 원본 메시지는 각각 120/120, 100/100개 수신했다. VisibleSurface에는 busy-drop 5건이 있었다. 시작 유휴 검사는 EllipticalCone CPU 최대 16.4%, VisibleSurface 74.1%로 둘 다 strict-v1을 통과하지 못했고 기능 진단 옵션으로 실행됐다. 이 수치는 후보 준비를 세분화할 근거이며, 두 알고리즘의 정식 성능 판정은 `[보류]`다.

## 3. 다음 최적화의 순서

| 순서 | 작업과 가설 | 확인 후 선택할 변경 |
| --- | --- | --- |
| 0 | 기존 배치 발행을 기준선으로 고정하고, 중단된 EllipticalCone 57 대 VisibleSurface 1의 10센서 3쌍을 확보한다. | VisibleSurface의 광선 감소와 CPU 후보 비용을 함께 판단한다. 기준 경로 채택은 측정 후 결정한다. |
| 1 | VisibleSurface의 entity BVH 구축, 빔 후보 순회, 정확한 조준점 계산, 가림 검사·재조준, 병렬 묶음 대기를 분리한다. | 느린 구간 하나씩 개선한다. 후보 보존·동률·가림 검사 한도·실제 교차 규약을 유지한다. |
| 2 | 후보 재조준에서 같은 표면을 다시 순회하거나 같은 삼각형을 좌표 변환하는 비용을 확인한다. | 같은 capture·같은 광선의 중간 데이터와 작업 버퍼 재사용, 보수적인 노드 기각과 방문 순서를 비교한다. |
| 3 | capture마다 생성하는 entity BVH와 64광선 병렬 묶음이 꼬리 지연을 만드는지 확인한다. | BVH 구축이 유의하면 불변 topology 재사용·transform 갱신을 설계한다. 묶음 편차가 유의하면 작업 분할만 비교한다. |
| 4 | 선택한 기하 경로의 후보 비용이 줄어든 뒤 graph 준비·결과 매핑·리턴 선택의 잔여 비용을 확인한다. | 버퍼 수명과 provenance 검사를 보존하는 단일 변경을 A/B로 검증한다. |

VisibleSurface는 이미 64광선 묶음 병렬 경로를 공유한다. entity BVH는 capture당 한 번 생성해 작업 간 읽기 공유하며, 재조준은 같은 표면의 삼각형을 추가 탐색할 수 있다. 따라서 병렬 실행의 존재, BVH 구축 비용과 가림 검사의 비중을 각각 확인한다. 작업 묶음의 시간을 더한 값과 배치 벽시계 시간을 구분한다. [공통 런타임](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp), [VisibleSurface 구현](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLVisibleSurface.cpp)

상주 워커와 비동기 H2D, Angular-ray 선계산은 이번 기준 비교에서 OFF로 고정한다. 앞선 시험에서 호스트 업로드 감소와 실제 첫 CUDA 커널·전체 지연의 개선이 일치하지 않았으므로, 이를 기하 최적화와 동시에 변경하는 안은 후순위로 둔다. Intensity는 현재 RGL이 반환한 값을 보존한다. [이전 H2D 재측정](NATIVE_RAYTRACE_REQUEST_H2D_RETEST_2026-11-16.md)

## 4. 실행 전에 보강할 계측과 분석

런타임 계측 추가는 `[계획]`이다. 원본 수신 누락과 p99 분석은 신규 오프라인 분석 도구에 반영했다.

| 수집 항목 | 현재 근거와 빈 부분 | 구현·검증 경계 |
| --- | --- | --- |
| entity BVH 구축 시간 | `FRGLVisibleSurface` 생성이 후보 준비 전체에 포함됨 | 별도 경과와 entity·node 수를 capture에 한 번 기록 |
| 빔 검색·조준 | `TraverseMs`에 순회·좌표 변환·정밀 교차가 함께 포함됨 | 개별 광선 고빈도 타이머의 비용을 제한하고 후보·정밀 검사 수를 함께 기록 |
| 가림·재조준 | 내부 `VisibilityMs`, `VisibilityChecks`, `BlockedDirections`, `UncertainDirections`가 누적되지만 captures.csv로 전달되지 않음 | 내부 profile → capture timing → CSV → 분석 JSON 연결. 실제 CSV 헤더와 값을 확인 |
| 병렬 묶음 편차 | 고정 64광선 `ParallelFor`, 묶음별 경과·대기 없음 | capture/묶음 ID, queue wait, wall time과 후보 수를 진단 실행에서 수집 |
| 조준·실제 hit 품질 | 고정 fixture에는 center hit·target entity·실제 hit가 있음 | 이동 장면에서 중심 miss→보조 hit, 조준 불일치·정상 miss·예산 소진·불확실을 구분 |
| 외부 수신 완료 | 기존 교차 분석기는 누락 메시지를 집계하지만 최종 실패 조건에 빠져 있음 | 신규 `Analyze-RGLVisibleSurfaceCross.py`에서 토픽별 기대 stamp 누락 0과 전체 완료 배치 공통 stamp 수 일치를 판정 |
| 꼬리 지연 | 기존 교차 분석기는 평균·중앙값·p95·최대를 제공 | 신규 분석기에서 p99를 추가하고 완료 배치 수·100 ms 초과·예정/발급 분모를 함께 출력 |

실제 CUDA 제출·첫 커널의 지연을 다시 확인할 때는 별도 짧은 진단 trace를 사용한다. 소스와 query 수 확인, `optixLaunch` 확인, 장치 커널 실행 시작 확인은 각각 근거 수준을 표시한다. RGL 그래프와 CUDA Graph의 이름을 혼용하지 않는다. Windows에서 설치된 Nsight Systems의 지원 옵션을 확인한 뒤 실행 명령을 확정한다. 상세 trace의 오버헤드는 성능 본측정과 분리한다.

## 5. 실험 행렬과 판정

| 단계 | 비교 조건 | 반복과 목적 |
| --- | --- | --- |
| 선행 기능 | 중심 miss·별도 entity·부분/완전 가림·비대칭 빔·동률·empty·오류·pending 종료 | 같은 바이너리로 기존 고정 4센서 게이트를 확인. 소스·바이너리가 달라졌으면 해당 게이트를 다시 실행 |
| 운영 경로 비교 | EllipticalCone all/57/LAST 단일 순회 대 VisibleSurface/1/LAST 공통 선택 | 새 Editor·새 World에서 각 3회, 총 6회. 알고리즘과 운영 광선 예산의 결합 효과 |
| 동일 예산 비교 | EllipticalCone/1 대 VisibleSurface/1, LAST | 후속 각 3회. 표면 선택 효과를 동일한 상한에서 확인하며 실제 광선 수도 보고 |
| 정책 확대 | FIRST에서 같은 대응 비교 | LAST 비교 이후 별도 실행 ID로 실시 |
| 출력 보존 최적화 | 선정한 같은 기하 경로의 기존/변경 구현 | 출력·오류·종료 게이트 후 단일 변경별 각 3회. 해당 최적화 효과를 분리 |

운영 경로 비교는 StreetCanyon 이동 10센서×1,224 원 광선, 목표 10 Hz, CPU Noise 3종과 A/B/C/Off 3/3/3/1, H/V 전각 0.5°, 공통 마스크 238, 기존 10토픽·로컬 frame·UDPv4를 고정한다. seed 104729는 Cone→Visible, 130363은 Visible→Cone, 155921은 Cone→Visible 순서다. 각 회 10초 예열 후 30초를 측정하며 strict-v1의 CPU 최대 15%·GPU 최대 5%, 1초 간격 10표본을 시작 기준으로 사용한다. 같은 GPU에서 직렬 실행하고 시작 유휴 실패·실행 중 부하·실패한 시도도 보존한다.

고정 기하 fixture는 기존 10/12 m 기대 표면과 1 mm 허용차, 강도 회수와 실제 제출 수로 판정한다. 경로 간 조준 규칙이 다르면 원본 payload 차이를 실제 선택 표면·거리·강도로 설명한다. 동일 경로의 출력 보존 최적화는 고정 seed·입력·sequence에 대한 선택 리턴과 토픽별 payload 일치를 요구한다.

완료 배치에서 중심 query 1회와 보조 배열이 있을 때 query 1회, 점이 있는 센서의 통합 발행 1회를 확인한다. 후보 준비·교차 서비스·리턴 선택·후처리·발행 준비·완료 대기·전체 지연과 CPU/GPU 부하를 각 회별로 보고한다. native 발행 완료와 원본 subscriber 수신을 각각 확인한다. 실패 0, 원본 기대 메시지 누락 0을 요구하고 busy-drop·미발급을 합산한 예정 슬롯 회계를 함께 제시한다.

최적화 채택 근거는 반복별 지연 변화의 일관성, p95·p99·관측 최대와 누락의 비악화, 기능·수명 회귀 통과다. 부하 차이가 크거나 방향이 엇갈리면 최초 기록을 보존하고 해당 대응 쌍의 재실행 필요성을 판단한다. 최종 평균 60 ms·관측 최대 약 80 ms 목표와 +10% native 비교 등 기존 프로젝트 판정 기준을 유지한다. 관측 최대는 측정 길이·완료 수에 한정해 해석한다.

## 6. 이번에 마련한 오프라인 준비 도구

실행 명령은 `python -B Scripts/Prepare-RGLVisibleSurfaceExperiment.py --output <새 JSON 경로>`다. 도구는 저장된 원시 CSV·manifest·수신 기록과 현재 파일을 읽고 출력 JSON을 새 경로에 작성한다. 보존된 원시 데이터를 변경하지 않으며 신규 실험 실행 상태는 `experimentExecuted=false`로 기록한다.

후속 집계는 `python -B Scripts/Analyze-RGLVisibleSurfaceCross.py --cohort <실행 cohort 경로> --output <새 summary 경로>`를 사용한다. 보존된 교차 분석기의 raw 검증 함수를 재사용하고 수신 완전성 판정과 p99를 추가했다. `--partial`은 완료 슬롯만 읽으며 완료 0건이면 `complete=false`로 기록한다. 실험을 실행하는 기능은 없다. 오프라인 회귀는 기존 10센서 완료 300배치와 메시지 누락 주입으로 검사한다.

오프라인 검사 4/4를 통과했다. 기존 완료 300배치·원본 3,000개 수신을 수락하고, 수신 수 1개 감소와 토픽별 누락 stamp 주입을 각각 거부했으며, 중단 cohort를 완료 0/6회로 판정했다. 보존된 PowerShell 실행기 4개의 구문 해석도 통과했다. 새 10센서 VisibleSurface 결과를 처리한 검증은 후속 실험 이후에 수행한다. [분석 도구](../../Scripts/Analyze-RGLVisibleSurfaceCross.py), [준비 도구](../../Scripts/Prepare-RGLVisibleSurfaceExperiment.py), [오프라인 회귀 결과](../../Artifacts/DivergenceRuntime/optimization-preparation-20261120-01/offline-validation.json)

이번 정적 확인에서 검증용 fixture의 Editor DLL·RGL DLL·맵 해시가 기존 게이트와 일치했고, module source 88파일도 모두 일치했다. main과는 `RGLUnifiedLidarSubsystem.cpp`, `RGLDivergenceRetestPerformance.cpp`, `RGLCaptureRuntime.h`, `RGLUnifiedLidarSubsystem.h` 네 파일이 달랐다. 이는 검증용 발행 비교·오류 주입·회계 훅을 포함한 차이다. main에서 실행할 때 같은 검증 근거를 사용하려면 실제 소스·하네스 차이를 반영하고 새 바이너리를 고정해 관련 게이트를 확인한다. 세 바이너리·맵과 모듈 소스 외의 환경 동일성은 실행 시 다시 기록한다.

기존 보존 경로의 `Run-VisibleSurfaceCross.ps1`는 완료 0/6회에서 재개할 수 있도록 설계되어 있으며, 중단된 run ID 대신 새로운 시도 ID를 사용한다. 실행 전 위 분석 판정·계측 보강 중 해당 실행에 필요한 변경을 main 소유로 준비하고 새 실행 ID와 소스 snapshot을 연결한다. 런타임 계측 변경과 신규 게이트·성능 실행은 사용자 후속 지시 시점의 작업이다.

## 7. 추가 확인한 1차 자료

열람일은 2026-11-20이다. 문헌의 성능 결과와 GP의 실측 결과는 각각 기록한다.

| 자료와 확인 범위 | 계획에 반영한 내용과 한계 |
| --- | --- |
| Pharr·Jakob·Humphreys, PBRT 4판 §7.3, BVH 구축·배치·순회. [저자 공개본](https://www.pbr-book.org/4ed/Primitives_and_Intersection_Acceleration/Bounding_Volume_Hierarchies) | 하위 트리 기각과 데이터 배치·방문 비용을 확인했다. GP의 entity BVH 구축·순회 계측과 버퍼 재사용을 검토하는 설계 입력이다. |
| Emre·Kanak·Steinberg, 2025, DOI `10.1111/cgf.70230`, 초록·§1·§4, 빔 폭과 순회/기하 검사 비용. [저자 원문](https://ssteinberg.xyz/2025elliptical_cones/2025_elliptical_cone_tracing.pdf) | 빔 폭에 따라 순회와 primitive 검사 비중이 달라지는 점을 확인했다. 현재 0.5° 조건에서 기각·정밀 검사 비용을 각각 측정한다. GP의 유클리드 거리·가림·리턴 품질은 고정 fixture로 별도 확인한다. |
| NVIDIA Nsight Systems User Guide, Focused Profiling·Marking and Labeling Regions·overhead 권고. [공식 문서](https://docs.nvidia.com/nsight-systems/UserGuide/index.html) | 진단 구간을 제한하고 CPU와 CUDA timeline을 연결한다. 상세 수집은 오버헤드를 수반하므로 본측정과 별도 실행한다. 온라인 문서의 옵션은 설치 버전·Windows 지원과 대조해 사용한다. |
