# DVG-RETEST-12 — 방안 1·2와 Native RGL 발산 비교 재시험 지시

- 상태: [측정·부분 검증]. 사용자 변경 범위인 Noise OFF의1→2 직렬 재시험·원본ROS·최종 회귀는 종료했다. 두 CPU 방안의 성능·coverage 목표는 미달이며 전체 모듈은 완료하지 않았다. Noise 결합은 중단·생략했다.
- 범위: 방안 1(native-reference), 방안 2(mesh-guided). 방안 3은 이번 실행·개선 대상에서 제외한다.
- 공통 계약·통합 하네스 소유자: main. feature 담당은 자신의 소유 모듈/시험/문서만 변경한다.
- 근거: [현황](../../../PROJECT_STATUS.md), [로드맵](../../../PROJECT_ROADMAP.md), [구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md), [실험 프로토콜](../../../EXPERIMENT_PROTOCOL.md), [병렬 규약](../../../PARALLEL_DEVELOPMENT_CONVENTION.md), [연구 계획](../01_divergence_research-plan.md), [핵심 개념](../02_divergence_core-concepts.md), [기존 시험](DVG-MAIN-01.md).

## 핵심 개념과 설계

기존 413.04ms/260.97ms는 후보 생성+query/readback+선택의 기능 시험 관측 합계다. 이전 Noise의 전체 latency와 같은 지표로 취급하지 않는다. 이번에는 두 수치의 원인을 분리하고 Native RGL API와 같은 조건에서 전체 완료 비용을 비교한다. 비교 전 성능 개선을 가정하거나 알고리즘을 임의로 바꾸지 않는다.

### 비교 경로

| 조건 | 발산/리턴 | 목적 |
|---|---|---|
| U-Z | 동일 입력, native divergence=0, FIRST | 원래 ray 수의 교차·발행 비용 |
| U-N | 병합 원 ray에 native API 발산 적용, 원 ray는 CPU 확장하지 않음 | 직접 native 발산 기준선 |
| U-C1 | 센서별 CPU 고정 링, native divergence=0, sample당 FIRST, CPU 선택 | 방안 1 전체 비용 |
| U-C2 | 센서별 메쉬 proposal와 실제 query, native divergence=0, CPU 선택 | 방안 2 전체 비용 |
| I-N | 센서별 native API, 각 센서 H/V·return 보존 | 이종 센서 설정의 유효 native 참조 |
| U-common-diagnostic | 기존 통합 공통 native 설정 | 알려진 센서별 특성 손실을 보존하는 진단 |

- 공통 프로파일 비교: 같은 H/V·ray·pose·range·return으로 U-N과 각 U-C를 비교한다. native zero와 비영 조건을 모두 수집한다. 비영 대표값은 전각 H=V=0.15도이며 0.05/0.5도는 정확도·각도 민감도 조건이다. 지원 범위 밖 H-only/V-only를 native 성공 조건으로 만들지 않는다.
- 이종 프로파일: 기존 A/B/C/Off 0.05/0.15/0.5/0도, 4센서 후10센서3/3/3/1. I-N과 U-C의 설정 보존을 확인한다. U-common-diagnostic을 이종 동등 기준선으로 사용하지 않는다. 추가 group-native를 쓰면 실제 graph 수와 새 경로 이름을 별도로 기록한다.
- 동일 구간에서 목표 발산 이외 특성·publish·진단 활성값을 고정한다. 먼저 Noise=0으로 발산 비용·기하를 분리한다. 이후 기존 검증된 CPU Noise와 native 발산/CPU 발산 결합을 같은 Noise 경로·파라미터로 비교해 과거 50~60ms 경로와 연결한다. 조합이 미지원이면 원인과 필요한 main 경계를 기록하고 다른 경로로 대체하지 않는다.
- 방안 1의 native 비교는 strict reducer/중복 슬롯/중심축 투영을 명시적으로 맞춘다. 방안 2의 실제 교차 XYZ와 native 중심축 투영 XYZ는 raw에서 분리하고, 서로 다른 출력 정책의 차이를 그대로 기하 오차로 세지 않는다.
- Native는 비교 대상이며 물리적 정답이 아니다. 기하 정확도는 알려진 표적/독립 참조와 별도로 확인한다.

### 성능 측정

- 동일 최종 바이너리·고정 scene/profile·하드웨어/드라이버·native DLL hash를 사용한다. 비교할 CPU/native 경로를 모두 포함해 빌드하고 측정 중 교체하지 않는다.
- StreetCanyon, 센서당1,224 ray, range0.01–100m, 동일 실제 owner/센서 배치와 왕복을 유지한다. 성능 시험은 10Hz 실제 요청 시각과 DropNewest depth1로 실행한다. 이전 capture 완료를 기다리는 41step 시험을 처리량 시험으로 재사용하지 않는다.
- 각 조건 예열10초+정상30초, 최소3반복. World 유지/조건별 재생성 모두 수행하고 순서를 교차한다. 조건·seed·tolerance·표적·표시 기준은 실행 전 manifest/conditions로 동결한다. 리소스 유휴 gate와 통계·판정 기준은 실험 프로토콜을 그대로 따른다.
- 필수 지표: 요청→native 발행 완료 전체 latency의 min/max/mean/median/p95/p99/SD, 요청·완료·실패·busy-drop, 완료 scan/s와10센서 batch/s, GT snapshot, worker/lock 대기, 후보 생성, graph 준비/제출, 완료 대기·readback, CPU 선택, Noise, demux·publish.
- cold topology/BVH 구축·Scene 초기화, 센서/모드 전환 및 drain은 정상 구간과 분리한다. 외부 ROS 수신 지연도 native 발행 완료와 구분한다. 완료 지표에 중복 계측 구간을 합산하지 않는다.
- 제출 원 ray/explicit sample/후보 hit/선택 return 수, query batch 수, 실제 수집 가능한 GPU launch 수, CPU/GPU 사용률·peak 메모리를 기록한다. launch/VRAM을 계측할 수 없으면 미계측으로 명시하고 query_count 또는 논리 슬롯 계산으로 대신하지 않는다.
- RViz·화면 캡처·computer-use는 실행하지 않는다. ROS 검사기는 원본 구독만 하며 relay/replay/XYZ·field 수정은 금지한다. accuracy raw의 대량 저장은 timed run과 분리하고 성능 진단 overhead를 기록한다. 기존 live 결과를 새 시각 검증 통과로 승격하지 않는다.

### 추가 기능·정확도 비교

1. zero/off, 위치·회전된 센서, range/단위/원점, 오류 sidecar·miss·빈 완료, 센서별 설정 보존과 중복 발산 0건을 확인한다.
2. 큰 평면, 가는 표적, 모서리/가림·두 깊이, 중심 miss이면서 footprint 안 표적, 서로 다른 entity가 걸친 beam, grazing 표면을 준비한다. Content asset을 저장하지 않는 transient fixture를 사용한다.
3. 같은 표면을 서로 다르게 triangulate한 경우와 mesh transform/scale/세대 변경, topology 미지원/실패를 확인한다. 2번의 center-hit entity 탐색 제한을 숨기거나 없는 후보를 합성하지 않는다.
4. hit/miss·entity·거리 오차, 원 ray별 후보 수/coverage·선택 return/중복 역할, sample cap/truncation, 센서/ray별 실패·누락률과 비용을 Native와 나란히 보고한다. native와 해석적으로 달라야 하는 항목은 사전에 차이를 명시한다.
5. FIRST와 Last/Second/Strongest 및 dual을 실제 native 경로와 비교한다. Strongest 점수는 현재 native query intensity라는 범위에서 검증하고 S4/Intensity 최종 물리 규칙 확정으로 표현하지 않는다. 일반 distinct 선택과 native duplicate-slot 의미 차이를 사전 기록한다. 미지원은 실패 원인·대체 경로·필요 main 변경과 함께 보고한다.
6. 1번 FIRST/Noise=0의 기존 허용치(거리1mm, XYZ성분2mm, intensity0.01)와 key exact를 유지한다. 새 기하·정책 조건의 oracle/수치 tolerance는 해당 실행 전에 동결하고 결과를 본 뒤 완화하지 않는다.

## 트러블슈팅과 역할 경계

- main의 최신 adapter는 미커밋 working tree다. feature checkout HEAD만으로 최신 통합 시험이 가능하다고 가정하지 않는다. source manifest/hash와 필요한 API를 먼저 대조한다.
- 각 feature는 자신의 모듈 내부에서 재현 가능한 순수 계산·direct-native 비교·profiling 시험을 준비할 수 있다. main 통합/공통 하네스 변경은 자기 문서 아래 `MAIN_RETEST_HANDOFF_1.md` 또는 `MAIN_RETEST_HANDOFF_2.md`로 정확한 필드·함수·patch 제안을 전달한다. main이나 다른 worktree를 직접 수정하지 않는다.
- 서로의 빌드/GPU 작업도 경쟁하므로 측정뿐 아니라 UE build/Automation/PIE/native query도 직렬화한다. 1번은 readiness를 보고하고 main의 명시적 실행 허가를 받은 뒤 실행한다. 2번은 준비·코드 작성만 진행하고 1번의 모든 관련 실행 및 프로세스/lock 종료 확인과 main 허가 전에는 실행하지 않는다. 3번은 대기한다.
- feature의 공통 base 부재 등으로 실제 테스트가 불가능하면 어디서 막혔는지, 즉시 우회 가능성, native 직접 검증 대안, main에 필요한 변경을 조사해 전달한다. 기존 부분 결과를 새 재시험 통과로 표시하지 않는다.
- serial 실행 허가와 소스 동기화는 담당 채팅이 아니라 main이 관리한다. 기존 완료 세션의 sequence/raw를 덮어쓰지 않고 새 retest run ID와 별도 gate를 사용한다.

## 자동화 테스트 결과

main에서 canonical 소스를 통합했다. `FRGLCaptureTiming`에 snapshot/worker/lock 경계와 query 단계·선택·메쉬 세부 지표를 추가했고, `GP.Experiments.DivergenceRetest`는 실제 시각의 10Hz 요청과 전체 ready-request latency를 기록한다. 늦어진 Game Thread 요청을 소급해 몰아 보내지 않고 발급하지 못한 nominal slot을 busy-drop과 분리한다. `queue_ms`는 lock 대기와 겹치므로 합산하지 않는다.

실행 순서는 공통 빌드 → 1번 전체 세션 종료/해제 확인 → 2번 전체 세션이다. `Artifacts/DivergenceRuntime/retest-12-20261101-01/preregistered-conditions.json`과 `preregistered-geometry-v2.json`에 실행 전 조건을 동결했다. 정상 측정은 coarse 계측, 세부 query/mesh 계측은 별도 `-ProfileRun` 진단 실행으로 분리한다. Noise=0의 공통 전각은0.15도, full CPU Noise 결합은 기존 Noise 기준선의0.5도로 맞추며 서로 다른 두 leg의 차이를 Noise 단독 비용으로 해석하지 않는다.

`dvg1-retest-contract-20261101-01`은 Native fixture EntityId가2^28 범위를 넘어 초기화 실패했다. 범위 안 ID로 수정한 `-02`는9/9 통과했다. 추가 7장면×9정책 fixture의 `-03`은 Native default intensity 미설정(0) 대 CPU100의 조건 차이로 실패했다. Native100/alpha0.1을 명시한 `dvg1-retest-contract-20261101-04`는10/10 통과했다. 원본 실패 raw와 허용치(거리1mm/XYZ성분2mm/intensity0.01)는 보존했다. 알고리즘을 바꾸거나 허용치를 완화하지 않았다.

최신 Editor 빌드는 `editor-build-05.log`, Game runtime 빌드는 `game-build-02.log`에 근거가 있다. Game의 마지막 geometry fixture 설정 동기화는 최종 검증에서 다시 확인한다. `frozen-source-v3.json`은 공통 실행 소스와 Editor module SHA256을 기록한다. feature는 자기 모듈과 readonly 참조 snapshot을 동기화하고 실제 실행은 main 단일 바이너리에서만 한다.

1번 FIRST/Noise=0의 새4센서 이종 profile `dvg1-retest-hetero4-20261101-01`은190,709쌍 exact hit/key 대응과 원래 허용치, 실제 PIE/원본12topic/왕복 pose 검사를 통과했다. 후속4→10 및 성능·2번 결과는 실행별 기록이 생긴 뒤 추가한다. 이번에는 새 live 시각 검증을 수행하지 않는다.

## 커밋 확정 근거

현재는 재시험 지시/계획이며 구현 완료·성능 개선 판정 근거가 아니다. 기존 미검증 stage 및 no-commit 게이트를 유지한다. 요청한 비교가 끝나기 전 full validation을 선언하지 않는다.

## 사용자 요청에 따른 유휴 기준 변경 — 2026-11-01

성능 시작 조건은 [실험 프로토콜의 새 규약](../../../EXPERIMENT_PROTOCOL.md)에 따라 `relaxed-v2`(10초 표본 평균CPU≤30%/GPU≤10%)로 완화했다. 최대값은 기록만 하며 판정은 평균값을 사용한다. `Run-RGLDivergenceRetest.ps1 -IdlePolicy relaxed-v2`가 새 기본값이고 `-IdlePolicy strict-v1`으로 이전 조건을 명시할 수 있다. 기존 idle 실패와 신규 기준은 별도 실행 ID·manifest로 구분한다. Native/CPU 비교도 같은 정책에서 수집한다. sampler 자체의 기본값은 strict-v1으로 유지해 다른 호출자의 조건을 암묵적으로 바꾸지 않는다.

재부팅 대기 요청은 계속 유효하다. 기준 변경과 판정 함수 검사만 수행하며 새 UE/GPU 시험은 재개하지 않는다.

## 재부팅 후 재개와 ACK 충돌 수정 (2026-11-01)

사용자 재개 지시에 따라 relaxed-v2로 시험을 재개했다. frozen-source-v3의 73개 파일과 Editor DLL hash가 일치하고 game-build-03.log도 성공했다. CPU Noise 4센서 gate `dvg1-retest-gate4-cpu-20261101-05`는 기능·원본 ROS·회계 검사를 통과했다. 짧은 gate의 성능 목표 통과를 의미하지 않는다.

정식 `dvg1-retest-perf-zero-keep-20261101-01`은 6개 측정 phase 후 ROS 검사기가 Windows의 UE 읽기 handle과 `phase-ready.txt` 쓰기 충돌(PermissionError)로 종료해 3회차 준비 timeout으로 실패했다. 원시 기록을 보존하고 정식 3반복 비교에서는 제외한다. 검사기에 최대5초/10ms 간격의 해당 쓰기 재시도를 추가했고, runner는 receipt 부재를 명시적 실패로 기록한다. transient/영구 접근 거부 도구 검사4/4를 통과했다. 알고리즘·C++·Editor DLL·수치 허용치는 바꾸지 않았다. 새 정식 실행 ID 끝자리 `-02`로 전체 반복을 다시 수행한다. 상세 원인은 `Artifacts/DivergenceRuntime/retest-12-20261101-01/phase-ack-collision-diagnosis.json`에 남긴다.

## 사용자 범위 변경 — Noise 결합 생략 (2026-11-01)

사용자가 진행 중인 Noise 결합 시험을 생략하고 방안2를 우선 시험하도록 지시했다. `dvg1-retest-perf-cpu-keep-20261101-02`의 이 작업 소유 UE를 종료하고 runner/구독기/monitor 및 execution.lock 해제를 확인했다. 이 실행은 사용자 중단이며 정식 결과에서 제외한다. 1번의 Noise OFF keep/recreate 각3반복은 보존한다. 나머지 Noise 결합 실행은 두 방안 모두 생략하며 1번 상세 profiling도 뒤로 미룬다. `variant-1-complete.json`은 변경된 범위의 실행 종료를 의미하며 최초 전체 계획의 완료나 성능 통과를 의미하지 않는다. 2번은 Noise OFF 계약·기하/리턴·4→10센서·Native 대비 성능과 별도 상세 profiling을 직렬 실행한다. 조건 변경은 `Artifacts/DivergenceRuntime/retest-12-20261101-01/user-scope-amendment-no-noise.json`에 기록한다.

## 최종 자동화 테스트 결과와 측정 (2026-11-01)

전체 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_RETEST_12_2026-11-01.md`)와 `Artifacts/DivergenceRuntime/dvg-retest12-zero-results-20261101-01/`의 통계·원시 hash·mesh 진단을 따른다. 1번 Native 계약10/10,2번 계약6/6(7fixture×9정책과 generation/empty 경계),2번 이종/공통 각4→10센서의3경로 기능·원본ROS, 최종 공통회귀6/6을 통과했다. 정식4run×9phase의capture 실패0,회계/원본수신 통과이며 raw는 새`-02`로 보존했다. Noise OFF/H=V전각0.15°의World 유지/재생성 각각 CPU1 평균520.38/517.29ms, CPU2 320.30/340.20ms로 Native 기준보다 크게 느렸고, 요청 미발급·추가busy-drop도 관측되어 성능 목표는 미달이다. 2번 상세run은별도380.43ms이고 후보 생성285.16ms 중clipping238.42ms였다. NativeOnly450key/공통hit거리median2.08cm·p9527.47cm(10센서공통profile), center-miss검출손실,다른entity LAST12m대10m,동일평면triangle2→128시proposal2→6을 진단했다. 이 차이는 Native를 물리 정답으로 둔 오차가 아니며, 물리 정확도 향상을 확인한 결과도 아니다.

## 커밋 확정 근거 — 최종 판정

구현 커밋을 수행하지 않는다. 측정은 완료했으나 성능·coverage 목표 미달과 사용자 생략 Noise/새live/독립CPU 등 미실행 범위가 남아 있어 all-tests-passed 게이트를 만족하지 않는다. 기존 staged Noise 작업과 native DLL/Content는 보존했다. C++73개·Editor module은 frozen-source-v3와 같고 native/map hash도 유지했다. 모든 테스트 프로세스 종료·execution.lock 해제 후 분석·문서만 갱신했다. 개선 제안은 계획으로 유지하고 이번 측정 중 알고리즘을 최적화한 것으로 표현하지 않는다.
