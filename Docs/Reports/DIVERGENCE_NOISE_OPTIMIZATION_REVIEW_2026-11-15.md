# GP 발산·CPU 노이즈 최적화 결과와 남은 과제

2026-11-15 · 기존 실험 기록 종합

**CPU 노이즈 3종을 켠 직접 비교에서 EllipticalCone all이 FIRST와 LAST 모두 평균과 p95에서 앞섰다.** FIRST는 평균 72.71 ms·busy-drop 0/900건, LAST는 평균 72.97 ms·최대 101.86 ms였다. 현재까지의 직접 비교에서 네 경로 모두 **평균 60 ms·관측 최대 약 80 ms** 목표를 충족하지 못했다. LAST 기준으로 평균 약 13 ms와 최대 약 22 ms의 추가 절감이 필요하다. [프로젝트 목표](../PROJECT_ROADMAP.md) · [CPU Noise 결합 시험](DivergenceRuntime_2026-11-15/README.md)

## 1. 운영 목표에 해당하는 직접 비교

StreetCanyon 이동 10센서×1,224 원 광선, 목표 10 Hz, World 재생성, 10초 예열·30초 측정, 조건별 교차 3회. A/B/C 각 3대에 CPU Angular-ray·Angular-hitpoint·Distance를 적용했고 1대는 Off 대조군이다. 공통 마스크 238, H/V 전각 0.5°, 보조 광선 상한 57, Angular-ray 선계산 OFF다. 지연은 배치 요청부터 결과 회수와 Native 발행 완료까지이며, 평균·p95·최대는 완료 배치 기준이다. busy-drop은 실제 발급 요청 기준이다. [실험 조건과 원시 요약](DivergenceRuntime_2026-11-15/cpu-noise.json)

| 경로 | 리턴 | 평균 (ms) | p95 (ms) | 최대 (ms) | 100 ms 이상 | busy-drop | 원본 ROS 2 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| FrustumMask 238 | FIRST | 77.58 | 87.06 | **101.67** | 2 | 3/900 | 10/10 토픽 |
| EllipticalCone all | FIRST | **72.71** | **81.50** | 105.37 | 1 | **0/900** | 10/10 토픽 |
| FrustumMask 238 | LAST | 79.23 | 90.42 | 115.46 | 4 | 4/900 | 10/10 토픽 |
| EllipticalCone all | LAST | **72.97** | **85.78** | **101.86** | 1 | **2/900** | 10/10 토픽 |

EllipticalCone은 FrustumMask 대비 FIRST의 평균을 4.87 ms, LAST의 평균을 6.26 ms 줄였다. FIRST의 관측 최대는 3.70 ms 늘었고 LAST의 관측 최대는 13.60 ms 줄었다. 4센서 선행 시험에서 각 경로의 지정 리턴, CPU 효과 적용 및 Off 센서 동작을 확인했다. 10토픽 원본 수신은 구독자 검사 결과이며, 기하 알고리즘 간 리턴 바이트 동등성을 뜻하지 않는다. [반복별 지연과 기능 검증](DivergenceRuntime_2026-11-15/README.md)

### Native 기준선과 리턴 품질

아래 기준선은 커밋 `4cea7f2`, Noise OFF, H/V 전각 0.15°, World 재생성, 조건별 교차 3회다. 세 조건 모두 busy-drop 0/900건과 원본 10토픽 수신을 확인했다. CPU Noise ON 표와는 빔 폭과 바이너리가 달라 표 간 차이로 노이즈 비용을 계산할 수 없다. [Noise OFF 실험](DivergenceRuntime_2026-11-15/README.md)

| 경로 | 평균 (ms) | p95 (ms) | 최대 (ms) | 100 ms 이상 |
| --- | ---: | ---: | ---: | ---: |
| Native RGL | 49.01 | 54.72 | 143.80 | 2 |
| FrustumMask 238 | 64.48 | 75.67 | 151.83 | 2 |
| EllipticalCone all | 59.18 | 68.32 | 77.22 | 0 |

기하 품질은 비대칭 빔·경사면·부분 가림을 따로 비교했다. 같은 실제 보조 광선 예산과 상한 57에서 두 방식 모두 FIRST가 고밀도 실제 RGL 참조와 **6/6** 표면 일치했다. LAST는 EllipticalCone **4/6**, FrustumMask **3/6**이었다. 세로로 넓은 빔의 부분 가림 두 조건에서는 양쪽 모두 약 2 m 가까운 앞면을 반환했다. 별도 중심 miss 시험에서는 보조 영역에 있는 표적 2개를 Native가 검출했고 세 CPU 메쉬 경로는 놓쳤다. [비대칭 빔 품질 비교](DIVERGENCE_MESH_PATH_EVALUATION_2026-11-14.md) · [중심 miss 검증](DivergenceConePrerequisite_2026-11-14/UNIFIED_AB.md)

## 2. 구현 변경별 A/B 검증

### 메쉬 후보·자료구조 최적화

아래의 지연 수치는 각 행의 기준군→변경군 비교다. 10센서 Noise OFF 측정이며 반복 수와 설정은 행별 근거에 있다. 앞선 단계의 절감 시간을 후속 단계에 합산하면 실행 조건과 공통 비용이 중복된다.

| 변경 | 주요 구간 또는 전체 평균 (ms) | 전체 p95 / 최대 (ms) | 검증과 판정 |
| --- | --- | --- | --- |
| Legacy → FrustumMask BVH 평면 마스크 | World 재생성 후보 구성 295.95→90.37, 전체 393.01→173.36 | — | clipping·교차 진입 삼각형 503,077→180,572. 같은 마스크의 고정 RGL 표적에서 sample CSV 일치. [3경로 반복 검증](DivergenceConePrerequisite_2026-11-14/UNIFIED_AB.md) |
| FrustumMask 0→14, clipping 조기 판정·64 ray 묶음 병렬 처리·발행 일괄 제출 | World 재생성 전체 166.90→91.42, World 유지 전체 229.17→127.13 | — | 조합 각 3회. 병렬화 단일 진단에서 후보 구성 118.56→15.39, 발행 일괄 제출 단일 진단에서 Native 발행 44.00→24.32. World 유지 측정은 GPU 부하 편차가 있었다. [초기 조합 검증](DIVERGENCE_OPTIMIZATION_SUMMARY_2026-11-08.md) |
| FrustumMask 14→46, 문자열 키를 구조체 키로 변경 | 전체 74.60→64.06 | 80.82→68.73 / 103.85→82.36 | 중복·잘못된 키 검사를 보존했다. 변경군에 미발급 슬롯 1개가 있었다. [교차 3회](DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md) |
| FrustumMask 46→110, FIRST 단일 순회 | 전체 65.27→63.57 | 70.60→68.25 / 86.70→86.48 | 기존 sample 동률·유효성 규칙 보존. [교차 3회](DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md) |
| EllipticalCone baseline→all, 외접 평면 기각·축 깊이 분류·내부 모서리 풀이 생략 | 후보 구성 11.18→8.80, 전체 70.62→68.24 | 77.69→75.62 / 93.40→84.30 | 비슷한 부하의 재측정 기준군과 비교. 약 57%의 `FindTarget` 호출을 생략했다. 순차 시험으로 전체 지연의 작은 차이에는 실행 순서 영향이 남는다. [모드별 출력과 측정](../PhysicalModels/divergence/stage-records/DVG-MESH-CONE-MODES-01.md) |
| FrustumMask 110→238, query 배열 예약·중간 결과 이동 | 결과 매핑 9.11→3.73, 전체 70.81→62.88 | 84.37→70.29 / 129.15→89.48 | 100 ms 이상 8→0, busy-drop 1→0. 고정 4센서 선택 리턴·원본 payload 일치. [재검증 포함 교차 3회](../PhysicalModels/divergence/stage-records/DVG-MESH-STORAGE-01.md) |
| EllipticalCone all 110→238, 같은 query 저장 공간 개선 | 결과 매핑 8.75→3.71, 전체 62.65→57.79 | 69.47→65.86 / 88.89→79.02 | 양쪽 busy-drop 0. 고정 4센서 선택 리턴·원본 payload 일치. [재검증 포함 교차 3회](../PhysicalModels/divergence/stage-records/DVG-MESH-STORAGE-01.md) |

방안 1 고정 링 CPU 모방은 SampleLookup 생략과 공통 각도 배치 재사용으로 World 재생성 1회 진단의 후보 구성 CPU 시간이 141.12→129.57 ms로 줄었다. 같은 진단의 전체 평균은 471.80→517.61 ms였다. 현재는 비교 기준선으로 보존하고 메쉬 기반 방안을 개선 대상으로 둔다. [고정 링 1회 재시험](DIVERGENCE_NATIVE_OPT_2026-11-01.md) · [개발 방향](../PROJECT_ROADMAP.md)

### CPU Noise ON 후속 최적화

EllipticalCone all·공통 마스크 238·LAST·CPU 노이즈 3종 ON, 10센서 World 재생성, 항목별 교차 3회다. LAST 선택 비교와 Angular-ray 비교는 XYZ Yield를 사용했다. 발행 비교에는 LAST 단일 순회를 사용했고, Angular-ray 비교에는 기존 LAST 정렬을 사용했다. 각 행의 수치는 해당 시험 안의 A/B이며, 세 변경을 함께 적용한 반복 성능은 확보하지 않았다.

| 변경 | 담당 구간 평균 (ms) | 전체 평균 / p95 / 최대 (ms) | 100 ms 초과 / 완료 | busy-drop / 900 | 출력 및 판정 |
| --- | --- | --- | --- | --- | --- |
| LAST 거리·강도 정렬 → 단일 순회 | 리턴 선택 **9.29→6.58** | 95.47→89.08 / 107.14→102.17 / 132.14→135.56 | 150/763→65/844 | 137→56 | 세 쌍 모두 선택 시간 감소. 고정 4센서 원본 152개·리턴 4,636점 일치. 전체 최대는 증가했다. [LAST A/B](DivergenceConeLast_2026-11-15/README.md) |
| XYZ Yield 완료 확인 → ROS 2 publisher 직접 완료 확인 | 발행 완료 대기 **20.30→20.77** | 89.20→90.31 / 103.74→100.03 / 182.15→156.21 | 60/856→42/831 | 44→69 | 원본 152개·리턴 4,636점 일치. 뒤따르는 XYZ 호스트 복사를 제거했으나 대기 평균과 drop이 증가했다. p95 하락은 주로 첫 쌍에서 발생했다. [발행 A/B](DivergenceConePublish_2026-11-15/README.md) |
| Angular-ray 선계산 OFF(0) → 전용 스레드(2) | Game Thread 준비 **1.417→0.478** | 90.20→88.94 / 96.88→96.53 / 114.53→115.11 | 20/861→15/865 | 39→35 | 세 쌍 모두 준비 시간 감소. 캐시 적중 95.95%(7,470/7,785), 원본 148개·리턴 4,636점 일치. 전체 p95는 세 쌍 중 두 쌍에서 증가했다. [전용 스레드 A/B](DivergenceConeAngularPrefetch_2026-11-15/README.md) |

기존 FrustumMask 발행 시작 시점 선계산은 p95 **95.21→97.70 ms**, busy-drop **25→40/899건**이었다. 발행 완료 확인용 XYZ를 Intensity로 바꾼 별도 Noise OFF 시험도 원본 출력은 유지했지만 p95 **101.48→104.48 ms**, 최대 **112.34→129.67 ms**였다. 구현된 선택지는 출력 보존과 전체 성능 개선을 각각 판정해야 한다. [FrustumMask 캐시 A/B](ANGULAR_NOISE_PREFETCH_CROSS_2026-11-08.md) · [Intensity Yield A/B](DIVERGENCE_OPTIMIZATION_SUMMARY_2026-11-08.md)

Noise 전용 최적화에서는 난수 키와 기하 계산을 재사용해 순수 계산 배치 **4.9366→3.1795 ms**, World 재생성의 후처리 평균 **3.9810→2.6428 ms**를 기록했다. 발산까지 켠 별도 4조건 분리 계측에서 Hitpoint만 1.72–2.00 ms, Distance만 1.07–1.22 ms, 둘 다 2.60–2.66 ms였다. 반복 간 부하 변동이 컸으므로 전체 지연의 차이로 각 후처리의 인과 효과를 판정하기는 어렵다. [Noise 전용 최적화](NoiseOptimization_2026-10-30/README.md) · [후처리 분리 계측](DivergencePostNoise_2026-11-15/README.md)

## 3. 남은 문제와 우선순위

| 우선순위 | 남은 문제와 관측 근거 | 다음 검증 |
| ---: | --- | --- |
| 1 | **보조 교차와 발행 완료 대기.** CPU Noise ON의 LAST 서비스 계측에서 보조 광선의 요청·대기·회수 평균은 각각 0.18·17.42·2.49 ms, 발행 완료 대기는 평균 22.73 ms였다. 36.04 ms까지 늘어난 발행 배치에서는 두 센서가 26.04 ms를 차지했다. 직접 완료 확인의 최장 배치에서는 보조 교차 대기 41.18 ms와 메쉬 후보 구성 23.03 ms가 함께 관측됐다. | 같은 배치 ID에 CUDA 이벤트, 결과 전송, Native 노드 포맷·복사·동기화, ROS 2 발행 호출을 연결한다. 원본 10개 토픽 수신을 확인하며 보조 query와 센서별 발행 완료의 p95·최대가 낮아지는지 본다. [서비스 분리 계측](DivergenceConeService_2026-11-15/README.md) · [36.04 ms 분석](DivergenceConePublish_2026-11-15/README.md) |
| 2 | **요청 간격 변동과 busy-drop.** 분리 계측에서 드롭 334건 중 159건은 직전 수락 배치가 100 ms 이내에 완료됐다. 전용 스레드의 선계산 미스 315건도 모두 drop 이후 capture sequence가 건너뛴 경우였다. 완료 시간과 다음 요청 도착 시점을 함께 봐야 한다. | Unreal Insights에서 Game Thread tick·Scene 잠금·Worker 실행 구간에 capture ID와 실제 요청 간격을 맞춘다. `DropNewest`와 식별자 계약을 유지한 채 요청 간격 편차 및 cache miss 복구 비용을 별도로 검증한다. [드롭 시점 분석](DivergenceConeService_2026-11-15/README.md) · [선계산 미스 분석](DivergenceConeAngularPrefetch_2026-11-15/README.md) |
| 3 | **최종 조합과 반복성.** LAST 단일 순회와 전용 스레드의 담당 구간 이득은 재현됐지만 각 A/B의 최대는 늘었다. 직접 발행 완료 확인은 drop이 늘었다. 시작 유휴를 통과한 후처리 실험에서도 재개 구간에 전체 drop 432건 중 423건이 몰렸다. | 먼저 EllipticalCone all에 LAST 단일 순회와 전용 스레드를 함께 적용해 기존 경로와 같은 빌드에서 교차 비교한다. 발행 직접 대기는 별도 변수로 둔다. 실행 중 CPU/GPU 지표와 요청 간격을 남기고, 원본 출력 일치·평균 60 ms·최대 약 80 ms·busy-drop을 함께 판정한다. [세션 부하 근거](DivergencePostNoise_2026-11-15/README.md) |
| 4 | **LAST와 중심 miss의 표면 커버리지.** 전체 보조 광선 한도를 8에서 57로 높여도 가림 시험에서 실제 제출 방향이 늘지 않았다. 중심 광선이 놓친 표적과 세로로 넓은 빔 뒤쪽 표면이 남아 있다. | 같은 예산에서 중심 miss·다른 entity·가림 뒤의 유효 조준점을 확보하는 방법을 검증한다. 고밀도 ray 참조에서 표면 일치율과 실제 광선 수를 비교하고, 성능 이득을 유지하는지 확인한다. 실센서 데이터 비교도 후속 검증 범위다. [고정 표적 품질](DIVERGENCE_MESH_PATH_EVALUATION_2026-11-14.md) · [중심 miss 근거](DivergenceConePrerequisite_2026-11-14/UNIFIED_AB.md) |

운영 발산 런타임 커밋은 `4cea7f2`다. 이후 CPU Noise 결합과 LAST·발행·선계산 비교는 각 보고서가 지정한 실험 빌드의 결과를 인용했다. 본 문서는 기존 결과를 집계한 것이며 새 벤치마크 실행은 포함하지 않는다. [운영 런타임 검증](DivergenceRuntime_2026-11-14/README.md) · [비교·판정 규약](../EXPERIMENT_PROTOCOL.md)
