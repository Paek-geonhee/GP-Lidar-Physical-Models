# Divergence 통합 구현 계획

**DVG-BEAM-SKIP-CENTER**는 CPU 각도 전처리 이후 pose가 확정된 전체 빔 경로에서 공유 확인 교차만 제출하는 단계다. 기존 두 단계와 같은 바이너리에서 고정·변형 4센서의 FIRST/LAST 물리 정답, 원본 4토픽 및 오류·종료를 확인하고, StreetCanyon 10센서의 세 seed 교차에서 채택을 판정한다. Native 각도 노이즈가 필요한 경우 기존 실제 pose 회수를 따른다. [실험 조건](../../EXPERIMENT_PROTOCOL.md#2026-11-24-전체-빔-선행-중심-교차-생략)

**DVG-QUERY-PATH-MOVE**는 빠른 LAST·마스크 17을 양쪽에 두고 중심·보조 결과 복원의 비용을 분해한다. 경로 문자열의 복사와 요청 버퍼 소유권 이전을 같은 바이너리로 비교한다. 세부 계측은 별도 실행에 두며, 실제 선택 키·경로와 원본 토픽, 가시 표면, 제출 횟수, 10센서 지연·완료율로 판정한다. [실행 기록](stage-records/DVG-QUERY-PATH-MOVE.md)

DVG-BUFFER-REUSE는 스냅샷, 두 교차의 배열과 그래프, 빔 후보, 선택 그룹, 발행 포장을 개별 비교하고 전체 조합을 동일 seed의 인접 기준과 비교한다. 측정 조건과 원시 근거 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BUFFER_REUSE_CROSS_2026-11-22.md`)

**DVG-BEAM-STABLE-100**은 전체 빔 CPU 경로의 100 ms 안정화 단계다. 고정 4센서 기하·가시선·공유 제출·원본 토픽과 오류·종료를 확인하고, 10센서에서 독립 선별한 후보를 세 seed로 교차 검증한다. 각 seed의 p95, 100 ms 이상 건수, 최대, 누락된 요청과 원본 수신을 함께 판정한다. 실험 이력 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_100MS_STABILITY_2026-11-22.md`)

**DVG-BEAM-BATCH-CERT-01**은 CPU 참조 경로에서 탐색·그림자 차집합·조준을 독립적으로 줄이고 캡처 전체의 GPU 후보 분류를 비교하는 단계다. 기본 경로 채택은 고정 장면과 동일 캡처 정답 대조를 통과한 뒤 새 World에서 전체 배치 지연·누락·수신으로 판정한다. [단계 기록](stage-records/DVG-BEAM-BATCH-CERT-01.md)

후속 변경은 첫 가시 표면 검사와 4측면 BVH를 통과한 조합을 기준으로 삼는다. 물리적으로 다른 표면 ID, 오류·종료 회귀, 센서별 추가 Raytrace 제출은 기각한다. 전체 운영 지연 달성과 최적화의 상대 개선은 별도로 판정한다. 6차 최종 판정과 재현 명령 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_BATCH_OPTIMIZATION_2026-11-22.md`)

장면 BVH와 삼각형 그림자를 이용한 CPU 참조는 고정 4센서에서 FIRST/LAST 표면과 단계별 공유 제출 검사를 통과했다. 엄격한 원뿔 경계 포함은 후속 판정 대상으로 남는다. [DVG-BEAM-VISIBILITY-CPU-01](stage-records/DVG-BEAM-VISIBILITY-CPU-01.md)

**DVG-MESH-CONE-PHYSICAL-01.** 활성 EC의 앞면·가림·실제 XYZ를 먼저 확인한 뒤 같은 메시의 경계 조준을 개선한다. FIRST/LAST와 Native 비교, 보류 표적, 회귀 및 원본 발행은 각각 기록한다. [단계 기록](stage-records/DVG-MESH-CONE-PHYSICAL-01.md)

**2026-11-21 단계 종결.** DVG-MESH-SURFACE-PROFILE-01부터 DVG-MESH-SEARCH-REUSE-01까지의 후속 최적화·계측을 복원 전 이력으로 보존한다. 이 단계들의 채택 판정은 실패이며 추가 구현·교차 실험은 종료했다. 복원 기준과 근거 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_CLOSEOUT_2026-11-21.md`)

## DVG-MESH-SEARCH-REUSE-01 — 빔 간 후보 공유·표면 경계 재사용 [측정]

초기 검색은 같은 캡처의 최대 4개 빔이 원래 BVH를 함께 방문하고 빔별 프러스텀 마스크·leaf 순서를 유지한다. 가림 뒤 재조준은 불변 메시 세대의 표면별 노드·삼각형을 원래 순서로 재사용한다. 두 안 모두 4센서 기능 게이트를 통과했다. 10센서 전체 평균 5% 개선의 교차 진입 조건에 미달해 두 옵션은 기본 OFF를 유지한다. [단계 기록](stage-records/DVG-MESH-SEARCH-REUSE-01.md) · 실행 결과 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_SEARCH_REUSE_2026-11-21.md`)

## DVG-MESH-BOUNDS-BLOCKER-01 — 거리 경계 기각과 블로커 광선 계수 [측정]

기존 VisibleSurface를 기준으로 실제 중심 리턴보다 개선될 수 없는 초기 후보 BVH 경계를 기각하는 안과 최근접 블로커의 광선별 계수를 재사용하는 안을 독립 비교한다. 심하게 얇은 삼각형·불안정한 변환·중심 miss에는 거리 기각을 적용하지 않는다. 기존 근거리·원거리 리턴 정책, 보조 한도 1, 단계별 공유 그래프와 발행을 유지한다. 기하·4센서·오류·종료·10센서 선별을 순서대로 실행하고 선별 통과 조건만 3쌍 교차한다. 이전 계측과 우선순위 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_CANDIDATE_COST_2026-11-21.md`)

두 안 모두 기능 게이트를 통과했다. 10센서 선별을 통과한 안이 없어 두 플래그의 기본 적용은 보류한다. [단계 기록](stage-records/DVG-MESH-BOUNDS-BLOCKER-01.md) · 실험 결과 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_BOUNDS_BLOCKER_2026-11-21.md`)

## DVG-MESH-CANDIDATE-COST-01 — 후보 준비 분해와 중복 작업 제거 [측정]

같은 캡처에서 탐색, 최근접 블로커 교차, 재조준, 병렬 묶음 경과와 결과 조립을 분리한다. 탐색 누적과 각 묶음의 배치 벽시계를 별도 단위로 해석한다. 독립 비교는 기존 방문 순서 OFF의 VisibleSurface를 기준으로 프러스텀 평면 재사용, 재조준의 표면별 BVH 가지치기를 각각 켠다. 출력 보존 시험 이후 짧은 선별 측정을 하고, 이득이 재현된 안만 3쌍 교차 및 결합 비교로 승격한다. 기존 10센서 원본·오류·종료 게이트를 적용한다. 작업 계획 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_CANDIDATE_PLAN.md`)

새 10센서 상세 진단에서 후보 준비 132.44 ms 중 병렬 구간이 130.07 ms였다. 두 변경은 출력과 수명 게이트를 통과했다. 지연 선별을 통과한 안이 없어 기본 적용은 보류한다. [단계 기록](stage-records/DVG-MESH-CANDIDATE-COST-01.md) · 다음 실험 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_CANDIDATE_COST_2026-11-21.md`)

## DVG-MESH-VISIBILITY-ORDER-01 — 가림 BVH 방문 순서 [측정]

가림 검사에서 같은 보수적 slab 판정의 진입 거리를 얻어 가까운 자식을 먼저 방문한다. 가장 가까운 실제 blocker와 거리 동률의 entity/triangle 순위는 기존 식을 사용한다. 기본 OFF인 `-RGLDvgVisibleNearFirst`로 같은 바이너리에서 비교한다. 탐색 후보·보조 광선·가림 검사 상한과 CPU Noise·발행 경계를 보존한다. 기하·고정 4센서 원본·오류·종료 이후 새 World VisibleSurface OFF/ON 각 3회를 측정한다.

독립 CPU 12그룹, 실제 기하 32조건·원본 152개 동등성, 오류·종료·관련 RGL 28개를 통과했다. 3쌍 평균/p95는 188.46/207.64→174.42/182.76 ms, 관측 최대는 254.15→298.94 ms였다. 추가 역순 1쌍은 분리해 보존했다. 기본 적용은 보류한다. [단계 기록](stage-records/DVG-MESH-VISIBILITY-ORDER-01.md)

## DVG-MESH-SURFACE-PROFILE-01 — 가시 표면 비용 계측과 교차 비교 [측정]

main에 검증용 캡처/발행 회계·오류 주입을 연결하고, entity BVH 구축과 가림 검사·병렬 묶음 wall time·시작 지연을 CSV로 전달한다. 시작 지연에는 앞선 묶음 실행이 포함되며 순수 OS queue wait로 해석하지 않는다. 실제 교차·고정 4센서 출력·오류·종료 및 Editor/Game 빌드 이후 새 World 10센서의 Cone 57 대 VisibleSurface 1을 각 3회 비교한다. 사전 계획 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NEXT_OPTIMIZATION_PLAN_2026-11-20.md`)

교차 3쌍에서 전체 평균은 Cone 74.73 ms, VisibleSurface 179.90 ms였다. 완료는 900/448배치, busy-drop은 0/449건, 미발급은 0/3건이었다. 완료 배치 원본 수신·단계별 공통 query 2회·통합 발행 1회를 확인했다. [단계 기록](stage-records/DVG-MESH-SURFACE-PROFILE-01.md)

## DVG-MESH-SURFACE-01 — 가시 표면 선택과 보조 광선 0~1개 [구현]

외접 FrustumMask로 여러 entity와 삼각형을 좁히고 EllipticalCone으로 조준점을 계산한다. CPU의 가림 확인에서 선택된 한 방향만 기존 RGL 교차 배치에 연결한다. 독립 C++·실제 RGL 교차·4센서 원본 ROS 2 기능 시험을 통과했다. 10센서 교차 성능과 전체 시각 검증이 남아 있다. [단계 기록](stage-records/DVG-MESH-SURFACE-01.md)

## DVG-NATIVE-REQUEST-H2D-01 — Native raytrace 요청 컨텍스트 업로드 [측정]

상주 워커 OFF에서 한 개의 pinned `RaytraceRequestContext`만 기존 복사 또는 같은 graph stream의 비동기 H2D로 보낸다. 오류·종료와 고정 4센서 원본 출력 확인 후 새 World의 이동 10센서 비교를 각 조건 3회 교차한다. 호스트 업로드와 Yield 대기, 실제 첫 CUDA 커널의 시작 시각을 구분한다. [단계 기록](stage-records/DVG-NATIVE-REQUEST-H2D-01.md)

## DVG-NATIVE-WORKER-01 — Native GraphRunCtx 상주 워커 [측정]

격리된 DLL에서 graph 단위 워커 재사용을 비교한다. 오류 재조회·복구·종료와 고정 4센서 원본 출력을 검증한 뒤, 같은 DLL에서 ON/OFF의 이동 10센서 새 World를 조건별 3회 교차한다. 첫 노드, 보조 첫 CUDA 커널, 전체 완료 지연과 원본 ROS 2 수신을 판정한다. 요청 컨텍스트 전송 실험은 별도다. [단계 기록](stage-records/DVG-NATIVE-WORKER-01.md)

## DVG-MESH-PUBLISH-01 — EllipticalCone LAST 발행 직접 대기 [측정]

LAST 단일 순회에서 완료 대기가 36.04 ms였던 배치를 센서별로 분석했다. 완료용 Yield와 publisher 직접 대기에서 고정 4센서의 원본 ROS 2 바이트를 비교한 뒤 CPU 노이즈 3종·선계산 OFF의 이동 10센서 World 재생성을 각 3회 교차했다. [단계 기록](stage-records/DVG-MESH-PUBLISH-01.md)

## DVG-MESH-LAST-01 — EllipticalCone 단일 순회 LAST [측정]

고정 4센서에서 거리 동률과 원본 ROS 2 출력의 일치를 확인한 뒤 CPU 노이즈 3종 ON·선계산 OFF, 10센서 World 재생성에서 기존 정렬과 단일 순회를 각 3회 교차했다. 선택 시간, 전체 p95·최대·100 ms 초과·busy-drop을 기록했다. [단계 기록](stage-records/DVG-MESH-LAST-01.md)

## DVG-RUNTIME-01 — 공통 capture·Scene과 발산 운영 통합 [검증]

메쉬 및 비교 후보는 공통 World 캡처, immutable Scene·mesh와 기존 Native Noise에 연결한다. 이름·스케줄·원 ray sidecar와 원본 ROS 2 필드 계약을 검증한다. [단계 기록](stage-records/DVG-RUNTIME-01.md)

## DVG-MESH-CROSS-01 — 원뿔·평면 마스크 교차 비교 [측정]

공통 마스크 110의 두 경로를 World 재생성 조건에서 세 쌍으로 교차했다. 별도 실제 RGL fixture에서 비대칭 각도와 부분 가림의 FIRST/LAST를 동일 보조 광선 한도에 맞춰 비교했다. [반복 및 품질 기록](stage-records/DVG-MESH-CROSS-01.md)

## DVG-MESH-CONE-MODES-01 — EllipticalCone 최적화 모드 [측정]

동일 바이너리에서 기존 타원 원뿔과 삼각형 외접 평면 기각, 깊이 범위 분류, 내부 모서리 교차 풀이 생략을 각각 선택하거나 조합할 수 있다. 공통 최적화 마스크와 별도로 선택하며 실행 기록과 4센서 게이트에 모드가 연결된다. Editor·Game 빌드와 모드별 회귀·원본 출력·10센서 성능 측정을 완료했다. [모드와 실행 기록](stage-records/DVG-MESH-CONE-MODES-01.md)

## DVG-MESH-YIELD-01 — FrustumMask 발행 완료와 Worker 세부 계측

기존 FrustumMask `14`와 발행 완료용 Intensity Yield를 켠 `30`을 비교한다. 발행 format과 실제 ROS 2 메시지 필드, 샘플·리턴 계약은 두 조건이 공유한다. Worker 잔차에서 Scene 시간 설정, 원 ray 검증, 중심 요청 구성과 결과 인덱스, 선택 결과 복사, 발행 전 잠금 대기를 개별 구간으로 기록한다. 출력 일치의 고정 pose 게이트와 이동 10센서 최대 지연 반복 계측을 분리한다. [실험 프로토콜](../../EXPERIMENT_PROTOCOL.md), 병목 근거 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_TAIL_LATENCY_2026-11-06.md`).

## DVG-MESH-OPT-01 — 메쉬 발산 순차 A/B

순서는 간격 적응형 전용 자료구조 생략, 두 조준 경로의 조기 판정, 원 ray 묶음 CPU 병렬화, 센서별 발행 제출·완료 분리다. 각 단계는 직전 조건과 동일 바이너리에서 비교하고 원 ray·sample 키, 조준점, 실제 RGL 결과와 선택 리턴을 대조한다. 병렬 CPU 작업에는 capture 불변 데이터만 넘기고 결과는 원래 순서로 합친다. 발행 실험은 모든 제출 결과를 회수하고 동일 topic·frame·stamp·payload의 원본 수신을 검증한다. 보조 ray 예산과 공면 패치 변경은 출력 차이가 생길 수 있어 이 순서의 결과 보존형 비교와 분리한다. 최적화 조사 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_MESH_OPTIMIZATION_RESEARCH_2026-11-06.md`).

구현별 활성 비트, 기능 판정, 기준·변경의 실행 ID와 계측은 [DVG-MESH-OPT-01 단계 기록](stage-records/DVG-MESH-OPT-01.md)에서 관리한다.

## DVG-MESH-CONE-01 — 타원 빔 교차와 조준점 선택 [측정]

2026-11-14 [측정] StreetCanyon 10센서의 Legacy·FrustumMask·EllipticalCone을 World 유지·재생성에서 각 3회 비교했다. 원본 ROS 2 수신·capture 회계·World 식별과 기하 fixture를 확인했다. Legacy 대비 검사 삼각형과 전체 평균이 줄었고, Native 대비 성능과 중심 miss의 coverage 목표는 남았다. [단계 기록](stage-records/DVG-MESH-CONE-01.md)

2026-11-06 사용자 결정에 따라 A와 B의 구현·검증을 `main`에서 순서대로 수행한다. 기존 2번 메쉬 기반 조준점 채팅의 소스와 인계 자료는 main 대조 기록으로 연결한다. 메쉬 기반 조준점 main 인계 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/PhysicalModels/divergence/variants/mesh-guided/MAIN_CONTINUATION.md`).

두 논문 로직을 각각 `FRGLMeshFrustumMask`, `FRGLEllipticalConeIntersection`으로 분리했다. `EMeshGuidedPath`의 `Legacy`, `FrustumMask`, `EllipticalCone`으로 capture의 내부 계산을 선택한다. 기본 경로는 Legacy이며 EllipticalCone은 외접 마스크를 공통 검색으로 사용한다. UE Editor/Game 빌드와 기능 회귀 13/13을 확인했다. 정식 성능과 coverage 판정은 아래 검증 범위를 따른다. [구현 및 실행 기록](stage-records/DVG-MESH-CONE-01.md).

목표는 센서별 빔 영역을 삼각형 메쉬와 직접 대조하고, 소수의 조준점으로도 리턴 정책에 필요한 표면을 얼마나 잘 발견하는지 확인하는 것이다. 기존 2번의 캐시된 mesh-local BVH, capture snapshot, RGL 보조 광선 배치, 리턴 선택과 원 ray 추적 경계를 활용한다. [현재 2번 구현과 문헌 비교](03_divergence_literature-summary.md), 기존 병목과 검증 기록 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_RETEST_12_2026-11-01.md`).

| 채택 범위 | 논문에서 가져올 부분 | GP에서 구현할 단위 |
| --- | --- | --- |
| **A. 검색 비용 분리** | Assarsson·Möller (2000) §3.4의 AABB–평면 검사와 부모→자식 평면 마스크. [원문](https://www.cse.chalmers.se/~uffe/vfc_bbox.pdf) | 현재 16각형 빔의 평면을 원 ray마다 한 번 구성한다. 각 노드에서 AABB가 평면의 바깥이면 기각하고, 완전히 안쪽이면 자식 마스크에서 그 평면을 지운다. 잎의 삼각형 인덱스 정렬, 기존 clipping 및 정점 평균을 유지해 조준점과 제출 순서를 비교한다. |
| **B. 교차와 조준점의 핵심 알고리즘** | Emre·Kanak·Steinberg (2025) §3.1.1–3.1.4의 원뿔–평면·모서리·삼각형 교차. [원문](https://onlinelibrary.wiley.com/doi/full/10.1111/cgf.70230) | 삼각형의 정점, 모서리와 빔 경계의 교차, 삼각형 안에 들어오는 원뿔–평면 교차의 축 깊이 극점을 사용해 조준 후보를 만든다. 순수 CPU 계산을 기존 `FRGLMeshGuided::Propose`의 표적 생성 경계에 비교용으로 연결한다. 타원 경계의 점을 보존하도록 B의 조기 기각은 타원을 모두 포함하는 **외접** 평면을 쓴다. |
| **C. 부분 가림 연구** | Heckbert·Hanrahan (1984) §2의 투영 다각형 가시 영역 계산. [원문](https://my.eng.utah.edu/~cs6965/papers/p119-heckbert.pdf) | B의 LAST가 부분 가림 fixture에서 후면을 놓치면 조사한다. 앞·뒷판의 겹치는 방향과 해당 방향의 거리 순서를 계산해, 뒤쪽 표면 중 드러난 부분에서 목표점을 고른다. 먼저 정답이 알려진 두 표면에서 효과와 비용을 분리한다. |

**구현 경계.** A는 기존과 같은 내접 16각형을 쓰는 성능 비교다. 기존 BVH의 mesh-local AABB와 비교할 수 있도록 빔 평면을 entity마다 한 번 mesh-local로 변환한다. 월드 좌표가 `p_world=M·p_local+t`이면 월드 평면 `n·p_world+d≥0`은 local에서 `Mᵀn·p_local+(n·t+d)≥0`이다. 경계에 걸친 상자는 하위 검사로 넘긴다. B는 빔 형상과 조준 규칙을 바꾸는 품질 비교다. A의 순수 효과는 기존 방식과 같은 한도로 재고, B의 조준점 효과는 기존·신규 모두 동일 한도로 비교한 뒤 보조 광선 최대 1개 조건을 별도로 검사한다. 첫 통합 대상은 현재 중심 hit의 entity다. 이후 중심 miss 및 다른 entity가 원인인 누락은 같은 Scene snapshot에서 entity bounds 검색을 확대하는 별도 실험으로 다룬다.

**B의 좌표와 순위.** H/V는 전각이며 `a=tan(H/2)`, `b=tan(V/2)`를 사용한다. 빔 좌표 `(x,y,z)`에서 `z>0`이고 `(x/a)²+(y/b)²≤z²`인 표면점이 조준 후보가 된다. 두 전각이 0이면 기존 중심 경로를 사용한다. 논문의 축 깊이 `z`는 후보 계산에 쓰고, 조준점의 센서 원점 기준 거리 `r=|P−O|`로 범위와 FIRST/LAST 우선순위를 판정한다. 축 깊이로 거리를 예비 제한할 때 타원 전체를 포함하는 `r_min/sqrt(1+max(a²,b²)) ≤ z ≤ r_max`를 사용할 수 있다. 극점 하나가 거리 범위를 벗어나면 같은 삼각형 내 거리 경계 교차나 다른 유효점을 별도로 확인한다. 모드별 조준 순위와 동률 규칙은 시험 전에 고정한다.

선택한 세계 좌표 조준점(cm)과 mesh 세대·원 삼각형 인덱스를 보조 sample sidecar에 기록한다. 기존 RGL 배치에 조준 방향을 제출하고 실제 hit의 entity·거리(m)·좌표를 회수한다. 리턴 선택은 실제 중심/보조 hit를 사용한다. 가려진 표면을 겨냥했다면 실제로 앞에서 맞은 hit가 기록된다. Strongest와 dual은 후보별 신호·출력 계약과 별도 검증을 따른다. [데이터 및 Scene 계약](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md).

| 순서 | 통과 근거 |
| --- | --- |
| 1. A의 출력 보존 | 같은 입력·예산에서 조준한 삼각형, 순서, 방향 및 실제 hit 일치를 확인한다. 얇은 경계와 비균일 scale을 포함해 유효 후보가 기각되지 않는지 검사한다. node/leaf 방문, clipping 진입, 후보 생성 시간은 따로 기록한다. |
| 2. B의 순수 교차 | 빔 안 정점, 모서리 교차, 모든 정점이 빔 밖인 큰 면, 접선, 공유 모서리, `H≠V`, near/far 경계와 zero를 검사한다. 해석 답이 있는 fixture에서 교차 존재·점의 표면 귀속·방향과 거리 조건을 확인한다. |
| 3. RGL 교차와 후보 예산 | 중심 hit, 중심 miss, 다른 entity, 삼각분할 변경 및 완전·부분 가림을 구분한다. 기존 2번과 B의 의도 표면 적중률, FIRST/LAST의 표면·거리 차이, 조준 실패 사유를 기록한다. Native는 호환성 비교로 쓰고, 단순 fixture의 해석 답과 오프라인 고밀도 ray는 별도 품질 참조로 쓴다. |
| 4. 통합 비용 | 관련 Editor/Game 빌드와 기능 회귀를 마치고 4센서 기능·원본 수신을 확인한다. 유효한 후보만 10센서 동일 조건에 확대한다. 후보 수, 실제 보조 ray 수, query 요청~회수, 전체 지연·처리량·drop을 기존 2번·zero·직접 Native와 비교한다. [실험 프로토콜](../../EXPERIMENT_PROTOCOL.md) |

후속 결정은 A에서 보존성과 비용을, B에서 동일 보조 광선 예산의 표면 선택 품질과 전체 비용을 각각 확인한 뒤 내린다. C는 B에서 부분 가림이 주요 실패 원인으로 남는 경우에만 비용을 잰다. 개선 판정·수치 허용오차·실행 예산은 측정 전에 고정한다. [단계 상태](progress.json).

## DVG-NATIVE-OPT-01 — 고정 링 CPU 최적화

[측정·한정 검증] [단계 기록](stage-records/DVG-NATIVE-OPT-01.md)과 progress로 capture-local 각도 pattern 재사용·고정 링의 adaptive 인덱스 생략을 추적한다. Native bit/기하 계약·빌드/회귀 후 동일 조건 단일 반복을 수행하고 원래 성능·coverage gate를 유지한다.


기능14/14·4센서 readiness 후 두 World의 유효1회를 측정했다. 전후 수치·검증·남은 한계 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NATIVE_OPT_2026-11-01.md`).

## DVG-SERVICE-TIMING — 사용자 정의 GPU 서비스 계측

[측정·한정 검증] 기존 알고리즘을 유지하고 main 공통 계측·CSV·분할 회계 검증을 확장한다. [단계 기록](stage-records/DVG-SERVICE-TIMING.md)과 progress의 같은 ID로 Editor/Game, 회귀, 1→2 직렬·두 World 각1회 상세 측정과 원본 ROS를 추적한다. 정식3반복 gate·전체 모듈 완료와 구분한다.

새 단일 반복 결과·계측 경계·원시 자료 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_SERVICE_TIMING_2026-11-01.md`). 이전 성능·coverage 미달 및 전체 모듈 미완료는 유지한다.

## DVG-COLOCATED-04의 한정 범위 — 2026-11-01

[단계 기록](stage-records/DVG-COLOCATED-04.md)과 progress의 같은 ID로 동일 pose·ray·Noise OFF,4센서의0.05/0.15/0.5°/Off 및 FIRST/LAST 기능·원본 ROS·반복 재현성을 추적한다. 기존 모델을 변경하지 않는 제어 fixture이며 사용자 요청에 따라4센서에 한정한다. 다음 완료 조건은 전체 live/그룹별 산출물 게이트 복구와 메쉬 후보 coverage의 보강·대응 검증이다. 이번 결과로 기존 S1–S6 또는 전체 모듈을 완료 처리하지 않는다.

**[공통 시각화 규약 — 2026-10-27, 신규 실행별 적용]** 무렌더링 실제 PIE에서 개별 RGL·통합 RGL·통합 전처리 3케이스×4센서의 유효성을 먼저 확인하고, 같은 profile을 10센서 실제 씬으로 확대해 시각 자료를 확보한다. live ROS 2 수신 확인 후 RViz2를 직접 구독하며 replay하지 않는다. [공통 규약 §10](../../PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [실험 프로토콜 §3.5](../../EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)의 실행/산출물·게이트를 따르며 기존 stage/test 상태는 이 문서 추가로 변경하지 않는다.

- 상태: [계획]
- 규약: GP-PARALLEL-1
- 대상: worktree GP-divergence, branch feature/divergence-preprocessing
- 소유자: Divergence 모듈 owner. Capture/통합 adapter·공통 field·cross-module 경계는 main owner
- 근거: [01 연구 계획](01_divergence_research-plan.md), [02 핵심 개념](02_divergence_core-concepts.md), [03 문헌 요약](03_divergence_literature-summary.md)과 공통 계약 문서
- 이 문서는 계획·진척 도구다. 문서/HTML 검사, pure Python 도구 테스트, 기존 native return 회귀는 센서 물리 특성의 검증·측정 완료를 뜻하지 않는다.

## 공통 경로 선택·비교 계약 [계획] — 2026-10-24

Divergence 전처리기를 개발·검증할 때 Noise·Intensity는 기존 RGL API로 적용한다. 제안 선택 플래그 `bUseDivergencePreprocessor`는 특성 자체가 활성일 때 `false=RGL API`, `true=CPU 전처리기`를 뜻하며, 물리 특성의 활성/비활성과 분리한다. 전처리기는 문서의 전·후처리 전체를 포함하며 적용 stage를 바꾸지 않는다. 현재 설정·실행 구현이 있다는 뜻은 아니다.

API 기준선과 이 플래그만 전환한 조건의 정확도·성능 비교를 필수로 수행하고, 다른 특성의 API 설정은 고정한다. 동일 특성의 native/CPU 효과만 상호 배타적이며 서로 다른 특성의 병용은 허용한다. `FeaturePath`는 특성별로 기록하도록 확장할 계획이다. 복수 전처리기 조합과 동일 CPU 모델의 독립/통합 비교는 별도 조건으로 둔다.

플래그·snapshot·중립화·지원 불가 조합은 [공통 구현 계획 §5.1–5.2](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), 비교 행렬·측정·판정은 [실험 프로토콜 §2.3](../../EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다. 이 계약을 기존 계약/handoff·통합·A/B 단계에 반영하며, 미지원 조합은 사유와 함께 보류하고 다른 특성을 임의로 끄거나 CPU로 대체하지 않는다. 감쇠 확장은 기존 보류 범위를 유지한다.

**[추가·수정 — 공통 B 구조]** 센서별 CaptureSequence·측정 이력은 World 센서 관리자가 보관·발급하고, 개별 센서와 통합 연산 subsystem은 공통 요청 정보를 사용한다. 전체 센서 등록과 통합 참여 목록을 분리하며 busy 판정 전 번호 발급, snapshot/result의 관리 ID·실험 키·sequence 전달, 안전한 담당 전환·공유 Scene 수명 검증을 추가한다. 기존 연산·ray 재분배·publisher는 유지한다. 정확한 변경 표와 순서는 [공통 구현 계획 §1.6](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따르며 main 소유 구현 과제다. 이 설계 확정으로 현재 stage/test 상태를 승격하지 않는다.

## 1. 문제와 범위

현재 독립 graph는 RGL native beam divergence와 return mode를 기준선으로 사용한다. 참조 전처리 타입 FRGLDivergencePreprocessor는 선언되어 있으나, 소스 확인 시 대응 Private 구현 파일은 없고 통합 graph에 sample 생성·실제 후보 수집·compact 재매핑이 연결되어 있지 않다. PROJECT_STATUS의 판단처럼 센서별 Divergence 특성 보존은 미구현/미검증이다.

목표는 중심 ray와 센서별 보조 ray를 결정적으로 만들고, 각 ray를 실제 Scene 교차 query에 제출해 나온 후보만 원 ray로 묶는 것이다. 중심 hit의 위치를 옆으로 복사하거나 hit 하나에서 가려진 표면을 합성하지 않는다. Noise·Intensity 모델을 구현하지 않는다. native RGL 결과는 비교 기준선이며 한 출력에 native와 CPU 특성을 겹쳐 적용하지 않는다.

## 2. 핵심 개념과 공통 계약

공통 키는 GP-PARALLEL-1을 그대로 소비한다.

- CaptureKey = (StableSensorId, CaptureSequence)
- RayKey = (CaptureKey, LocalRayIndex, DivergenceSampleIndex)
- ReturnKey = (RayKey, ReturnOccurrence)
- DivergenceSampleIndex 0은 center다. ReturnOccurrence는 같은 RGL_FIELD_RAY_IDX_U32가 여러 번 나타나는 출력에서 각 실제 occurrence를 구분한다. 배열 위치는 identity가 아니다.
- FeaturePath는 특성별로 zero, common-native, sensor-cpu 중 하나를 기록하도록 확장할 계획이다. divergence가 있는 출력 경로를 capture별로 기록하고 native divergence와 CPU supplemental sample을 같은 결과에 중복 적용하지 않는다. Divergence 단독 전처리기 비교에서는 Noise·Intensity의 API 적용을 유지한다.
- compact 후 RGL_FIELD_RAY_IDX_U32와 capture별 immutable sidecar로 RayKey를 복원한다. miss는 miss 통계로만 유지한다.
- Unreal 좌표는 cm·왼손, RGL ray 입력은 m·오른손이다. FRGLCoordinateConverter와 센서 원점을 재사용하고 Y 부호 반전을 명시한다. 거리/range는 m, 내부 UE 위치는 cm다.
- UObject, 설정, pose는 Game Thread에서 snapshot한다. worker는 값·배열 복사본만 받는다. process-global Scene의 update/run/release 순서를 별도 보장하고 graph 실행 중 handle을 수정·파괴하지 않는다.
- 현재 busy 계약은 DropNewest, pending depth 1이다. 변경은 공통 owner 승인과 dropped/completed scan·latency 비교를 선행한다.

CPU reference에서 H/V는 전각이며 `alpha_h=H/2`, `alpha_v=V/2`를 사용한다. 후보 반축 제안은 `A(r)=r*tan(alpha_h)`, `B(r)=r*tan(alpha_v)`다. native RGL과의 등가성은 주장하지 않고 기준선 대응 검토를 별도로 둔다. S0에서 N은 중심 ray에 추가할 supplemental 수로, sample key·seed 재현성만 고정했다. 실제 배치 알고리즘·경계 포함 규칙·기본 N은 S1 fixture 전에 결정한다. 안정 sample 식별에는 StableSensorId, CaptureSequence, LocalRayIndex, DivergenceSampleIndex와 model tag가 필요하다.

### 다이어그램 1 — 공통 pipeline과 소유 경계

설명: 세 모듈 순서는 공통 계약이다. Divergence owner는 sample/candidate 계약을 제공하고 main은 capture fan-in, 통합 adapter, publisher 경계를 소유한다. 점선은 미연결 계획 단계다.

~~~mermaid
flowchart LR
  N1["Noise angular-ray<br/>Noise owner"] --> D["Divergence sample + real raytrace<br/>Divergence owner"]
  D --> C["compact + ReturnKey remap<br/>Divergence candidate contract"]
  C --> N2["Noise hitpoint/distance<br/>Noise owner"]
  N2 --> I["Intensity evaluation<br/>Intensity owner"]
  I --> P["sensor-local transform + publish<br/>main adapter"]
  M["main: CaptureKey / unified adapter / shared fields"] -. "contract + integration handoff" .-> D
  M -. "publish and regression ownership" .-> P
  classDef impl fill:#d9ead3,stroke:#38761d,color:#111
  classDef plan fill:#fff2cc,stroke:#bf9000,color:#111
  classDef hold fill:#f4cccc,stroke:#990000,color:#111
  class N1,C,I impl
  class D,N2,P plan
  class M hold
~~~

범례: 녹색은 기준 문서에서 타입/현재 경로가 [구현]으로 기록됨, 노랑은 연결·검증 전 [계획], 빨강은 main의 인터페이스/통합 승인 대기 [보류]다. 색은 이 계획의 실제 실행 상태를 승격하지 않는다.

### 다이어그램 2 — Divergence 데이터·스레드·좌표 흐름

설명: GT에서 immutable capture와 sidecar를 만들고 Worker에는 값만 넘긴다. RGL m/RH 변환 후 얻은 compact ray index로 원 capture의 RayKey를 복원한다. 출력은 원 센서 기준으로 변환한다.

~~~mermaid
sequenceDiagram
  participant GT as Game Thread
  participant D as Divergence CPU reference
  participant W as Worker / RGL shared Scene
  participant R as Readback + candidate grouping
  GT->>GT: UObject/config/pose snapshot; CaptureKey
  GT->>D: cm, sensor-local ray values + settings copy
  D->>D: center index 0 + deterministic supplemental; sidecar RayKey
  D->>W: copied rays; UE cm/LH to RGL m/RH via FRGLCoordinateConverter
  W->>W: actual Scene intersections; no UObject access
  W->>R: compact fields + RGL_FIELD_RAY_IDX_U32
  R->>R: sidecar remap; actual hits only; ReturnOccurrence
  R->>GT: immutable candidate records / completion
  GT->>GT: preserve sensor origin; output fields and publisher handoff
~~~

범례: 실선은 현 계약/참조 경로, raytrace-to-candidate와 publisher 연결은 [계획]. Scene lock/lifetime, compact 시 occurrence 규칙은 통합 전 [보류] 경계다.

### 다이어그램 3 — 단계 의존성과 상태 전이

설명: S1-S4는 Divergence 구현 소유이며 S0/S5의 공통 field와 unified adapter는 main에 handoff한다. 상태와 시험 결과는 별도 축이다.

~~~mermaid
flowchart TD
  S0["S0 main contract note<br/>[구현: 문서]"] --> S1["S1 reference samples + zero identity<br/>[계획]"]
  S1 --> S2["S2 emitted-ray sidecar + compact map<br/>[계획]"]
  S2 --> S3["S3 Scene candidates + lifecycle<br/>[계획]"]
  S3 --> S4["S4 grouping + return policy<br/>[계획]"]
  S0 --> S5["S5 main unified adapter + publisher fields<br/>[보류]"]
  S4 --> S5
  S5 --> S6["S6 I-C/U-C + sequential GPU measurement<br/>[보류]"]
  T["test status: not_run / passed / failed / blocked"] -. "각 stage별 별도 기록" .-> S1
  classDef plan fill:#fff2cc,stroke:#bf9000,color:#111
  classDef hold fill:#f4cccc,stroke:#990000,color:#111
  class S1,S2,S3,S4 plan
  class S0 impl
  class S5,S6,T hold
~~~

범례: S0의 [구현: 문서]는 versioned contract note 작성만을 뜻하며 공통 consumer code나 기능 검증은 포함하지 않는다. 다른 단계에서 [구현]은 source 존재, [검증]은 기능 기준 통과, [측정]은 protocol 실행 결과, [보류]는 선행 합의/증거 부족을 뜻한다. test status는 이 상태와 독립된 not_run/passed/failed/blocked 값이다.

## 3. 단계별 구현·검증 계약

모든 새 파일은 Divergence worktree의 Docs/PhysicalModels/divergence/**에 한정한다. 아래 C++/adapter 경로는 후속 구현 권한이 생길 때만 사용하며 이번 문서 작업에서 수정하지 않는다. 허용 module 경로는 policy의 소유 범위를 따른다. 공통 파일과 통합 adapter는 main에서만 수정한다.

| 단계 / owner | 선행조건·입력 | 처리와 출력 산출물 | 허용 경로 |
|---|---|---|---|
| S0 계약 handoff / main | GP-PARALLEL-1, key·FeaturePath·unit 계약 | [DVG-S0 계약 v1](DVG-S0-interface-v1.md)에 input/output provenance, sidecar 수명, 오류 의미, publisher 범위와 Strongest handoff 경계를 확정. 결과: 버전 계약 문서와 review test ID | main: 공통 문서·adapter·shared fields/tests; 이 문서 작업은 Divergence 문서 범위에서 계약을 기록 |
| S1 reference samples / Divergence | S0 key/unit 확정; `FRGLPhysicalRay`/settings; 전각 설정 확정 | 중심 + supplemental 결정 생성, zero identity, deterministic mapping; S0에서 N의 의미·키만 고정. 배치 알고리즘·경계 포함·기본 N은 S1 test fixture 전에 결정 | Divergence public header, Private/RGLDivergencePreprocessor.cpp, Private/Tests/RGLDivergence/Reference/** |
| S2 emitted rays + sidecar / Divergence | S1 sample ID 확정, main이 sidecar consumer 계약 제공 | emitted index→RayKey immutable map; unique sample key; 결과: mapping test와 metadata fixture | 위 Divergence 코드/전용 tests |
| S3 Scene candidate lifecycle / Divergence와 main Scene owner | S2 remap, Scene serialization/lifetime 순서 확정 | 실제 query hit/miss, raw fields/Scene entity provenance, pending work drain; 결과: scene fixture와 candidate records | Divergence 전용 코드/tests; shared Scene 변경은 main handoff |
| S4 grouping + return / Divergence, Strongest는 Intensity owner와 main 협의 | S3 실제 후보, ReturnKey occurrence 계약 | RayKey별 실제 후보 grouping; First/Last/Second/dual은 후보 존재 수만큼만 반환. duplicate/tie deterministic rule 확정 | Divergence 전용 code/tests; shared ReturnMode enum는 main owner |
| S5 unified adapter/publisher / main | S0-S4 handoff 승인, Noise/Intensity interface와 ordering 고정 | 특성별 FeaturePath 단일값과 선택 플래그, PointCloud raw fields와 ROS2 fields, sensor/topic/frame 분리; 결과: 통합 adapter와 cross-module tests | main 통합 source/config/tests만 |
| S6 정확도·성능 / main + module owners | S5 기능 회귀 통과, scene/conditions/tolerance frozen | I-N/native, I-C, U-Z, U-C와 조합 시험; sequential GPU complete/readback/CPU times; 결과: 새 run ID별 raw + manifest + 판정 | Docs/Reports run-ID 경로와 실험 raw output만, 덮어쓰기 금지 |

S1의 순수 참조 샘플 테스트는 `Private/Tests/RGLDivergence/Reference/`에 둔다. `MeshGuided/`의 기하·조준 테스트와 통합 fixture는 해당 구현 단계에서 검증한다.

DVG-S0 계약은 사용자 결정에 따라 [구현] 상태의 문서 산출물로 기록한다. 이는 C++/adapter 구현이나 기능 검증 완료를 뜻하지 않는다. DVG-S0 review test는 자동화되지 않았으며 `not_run`이다. S1의 참조 타입/설정 선언은 확인되지만 대응 private `.cpp`와 전용 자동화 test는 확인되지 않았다. S1 순수 계산 완료를 주장하지 않으며 S2-S6는 [계획]/[보류]다. 단계와 test 상태는 서로 독립적으로 progress 자료에 기록한다.

## 4. 자동화 test matrix와 판정

현재 확인된 자동화 test는 RGL.Sensor.ReturnModeCandidateSelection (Private/Tests/RGLReturnModeTests.cpp)이며 native RGL return 기준에 속한다. divergence 전용 test ID는 아직 등록되지 않았다. 제안 ID는 아래처럼 미실행으로 기록하고, 실제 IMPLEMENT_SIMPLE_AUTOMATION_TEST 등록 전에는 실행 가능한 테스트처럼 표시하지 않는다.

| 제안 ID / test status | 내용·성공 기준 | 실패 기준 | 실행 명령·환경 |
|---|---|---|---|
| DVG.Ref.ZeroIdentity / not_run | disabled 또는 H=V=0에서 sample 1개, index 0, input ray/key/range 보존 | 누락·추가 sample, key/값 변형 | 계획: Editor automation filter 추가 후 UnrealEditor-Cmd.exe GP.uproject -ExecCmds="Automation RunTests RGL.Divergence.Ref.ZeroIdentity;Quit"; UE 5.8 |
| DVG.Ref.Determinism / not_run | 동일 입력/key/seed에서 sample 방향·sidecar byte-equivalent | 순서/값/키 변동 | 위와 동일, pure CPU test |
| DVG.Remap.Compact / not_run | RGL_FIELD_RAY_IDX_U32 순서가 섞여도 original RayKey 복원, duplicate ray index는 별도 occurrence 보존 | array offset 추정, 누락/충돌/다른 센서 귀속 | 제안 filter RGL.Divergence.Remap.Compact; Scene integration |
| DVG.Scene.RealCandidates / not_run | 얇은 전경+후면 평면에서 서로 다른 sample의 실제 entity/distance candidate 회수 | hit 복제, 없는 Second 생성, wrong entity | 제안 filter RGL.Divergence.Scene.RealCandidates; Editor/RGL/GPU 환경 |
| DVG.Return.Grouping / not_run | First/Last/dual은 실제 candidate 수 이내, key별 안정 ordering; Strongest는 authoritative intensity field 합의 후 실행 | 존재하지 않는 candidate, 불안정 tie/duplicate 처리 | 제안 filter RGL.Divergence.Return.Grouping; main+Intensity handoff 후 |
| DVG.Lifecycle.DropNewest / not_run | pending depth1에서 신규 capture drop, drain/shutdown 뒤 Scene handle 사용 없음 | use-after-free/race, depth 증가, drop count 불일치 | 제안 filter RGL.Divergence.Lifecycle.DropNewest; Editor+shared Scene integration |
| DVG.AB.I-C-U-C / blocked | 독립 CPU candidate(I-C)와 unified CPU candidate(U-C) 정합·비용을 동일 조건에서 비교 | key/geometry mismatch 또는 실행 조건 불일치 | main unified adapter와 schedule 결정 후; GPU/CUDA/RGL/UE, 10초 warm-up, 30–60초 측정, 조건당 최소 3회 |
| DVG.Native.ReturnBaseline / not_run | 기존 RGL.Sensor.ReturnModeCandidateSelection native baseline | 기존 자동화 assertion 실패 | 현재 전체 RGL 범위: Scripts\\Run-RGLSceneTests.cmd; ROS2/CUDA/OptiX/UE 설치 필요, NullRHI 기능 시험 |
| DVG.Tool.Progress / passed (도구 전용; 물리 모델 시험 아님) | schema, DAG, evidence, HTML 정상 렌더 의미 검증 | 잘못된 schema/cycle/missing evidence/빈 UI | python Docs/PhysicalModels/divergence/tools/test_divergence_progress.py -v; 표준 Python, 네트워크 불필요 |

Run-RGLSceneTests.cmd는 이름과 달리 RGL.* 전체 테스트와 FPS 시험을 포함하는 장시간 실행 명령이다. 계획/도구 문서 작업에서는 실행하지 않는다. DVG native baseline 전용 filter는 현재 스크립트에서 바로 선택할 수 없으며, 위 전체 명령은 향후 통합 회귀용이다.

## 5. 허용오차 확정 시점과 성공/실패 게이트

PROJECT_STATUS는 Divergence 보조 ray/candidate/remap을 미검증으로 기록한다. EXPERIMENT_PROTOCOL은 fixed target tolerance를 요구하지만 numeric tolerance는 아직 없다. 수치를 임의로 넣지 않는다.

- S1 pure sample: zero identity의 sample count/key 보존은 exact equality. 방향 단위화 허용오차는 구현 및 float precision 확인 뒤 DVG.Ref 테스트 등록 전에 protocol/테스트 fixture에 확정한다.
- S2 mapping: CaptureKey/RayKey/ReturnKey와 FeaturePath는 exact match, 중복·누락 0건. occurrence 번호 안정 규칙은 test fixture 생성 전에 확정한다.
- S3 geometry: distance/position/entity tolerance는 baseline native와 동일 Scene의 반복 정밀도, RGL field precision, Scene scale을 측정해 본 test run 전에 기록한다. 그 전에는 test blocked.
- S4 return: 실제 후보 count/key/type exact; 동률 거리 epsilon과 duplicate sample 처리 우선순위는 구현 전 보류 상태를 해소한다.
- S6 accuracy: 조건별 tolerance, scan drop 상한, warm-up, 반복 수, 하드웨어/소프트웨어 manifest를 run ID 발급 전에 freeze한다. 미달이면 [검증]/[측정]으로 승격하지 않는다.
- 성공: miss가 hit로 바뀌지 않고, 같은 key에 실제 존재한 candidate만 출력되며, integration에서 sensor/ray 재분배 오류 0건. 실패: key mismatch/누락, 잘못된 candidate, hidden return 합성, non-finite point, 설정/경로 provenance 손실.

## 6. 상태와 진척 확인

모델 상태는 [계획]/[구현]/[검증]/[측정]/[보류], 자동화 시험 상태는 not_run/passed/failed/blocked로 독립 기록한다. 문서·GUI가 완성돼도 physical model status는 바뀌지 않는다.

- 진척 데이터: progress.json. 각 stage에 owner, preconditions, inputs, outputs, allowedPaths, acceptance, toleranceGate, evidence, tests를 둔다.
- 도구: tools/divergence_progress.py. 루트는 __file__ 위치 기준, 네트워크/UE/GPU 호출 없음.
- 재생성: python Docs/PhysicalModels/divergence/tools/divergence_progress.py --output Docs/PhysicalModels/divergence/divergence-progress.html
- 점검: python Docs/PhysicalModels/divergence/tools/divergence_progress.py --check; 자체 검증: 같은 경로에 --self-test; unittest: python Docs/PhysicalModels/divergence/tools/test_divergence_progress.py -v.
- 완료 근거는 구현 소스/test ID/실행 결과를 경로와 run ID로 연결한다. 현재 신규 run ID/raw path는 none이며 원시 실험 기록은 만들거나 덮어쓰지 않았다.

## 7. 미결정 handoff와 제한

1. main: 계약 v1을 실제 공통 adapter/shared fields consumer로 구현하고, versioned interface에 맞는 통합 test를 등록한다. Divergence branch는 shared subsystem/adapter를 수정하지 않는다.
2. main + Intensity owner: Strongest가 참조할 authoritative intensity/reflectivity field, material/entity 우선순위, 후보 selection 시점을 합의한다. S0에서는 후보 비교값·출처·유효성 전달 경계만 정했다.
3. Divergence owner + main: duplicate sample, 같은 distance/entity 후보, float tie epsilon의 deterministic policy를 test 전에 정한다.
4. main Scene owner: process-global Scene update/run/release serialization, pending drain, World shutdown/lifecycle 책임을 확정한다.
5. main + Noise owner: fixed pipeline에서 Noise angular-ray가 sample 생성보다 앞에 오도록 interface 순서를 확인한다.
6. main + all owners: I-C/U-C definition, native/CPU exclusion and combination matrix, publish on/off, serial GPU completion/readback timing, sample N matrix, repeat schedule를 freeze한다. GPU batch concurrency 금지/순차 비교 정책을 main이 결정한다.
7. `Docs/EXPERIMENT_PROTOCOL.md`의 numeric geometric tolerances와 allowed scan-drop rate는 각 자동화 fixture/성능 run 이전에 protocol owner가 승인·기록한다. CPU divergence angle은 전각으로 고정했으며 native와의 대응 검토는 별도다. sample algorithm, boundary rule, default N은 S1 test fixture 전에 결정한다.

이번 범위는 문서·진척 도구다. Divergence implementation source, Unreal build, physical-model automation, ROS2, GPU experiment, commit/merge는 수행하지 않았다. 실센서와 비교 전 Sim-to-Real 검증 완료라고 표현하지 않는다.

## 논문 근거와 구현 단계 연결

기록일: 2026-10-18. 기존 `01/02/03`에 적힌 source-to-decision을 아래 단계에 연결했다. **논문 내용, 프로젝트의 해석, 구현 계약을 구분한다.** 원문이 없는 항목은 제목·서지 또는 초록의 확인 범위 안에서만 인용한다. 이는 단계·수식·완료 기준을 새로 승인하는 변경이 아니다.

[전체 추적표](../../References/Papers/implementation-citation-map.md) · [기계 판독 목록](../../References/Papers/implementation-citation-map.json)

| 논문·확인 범위 | 기존 계획에서 채택한 내용 | 관련 단계 | 관련 기존 시험 ID |
|---|---|---|---|
| [D-P01 · Alexander N. Morozov (2006)](../../References/Papers/divergence/2006_Morozov_Beam_Divergence_Meter.md) / 기존 제목·서지 범위; 본문 미확인 | divergence를 단위 있는 각도 측정량으로 취급한다. CPU H/V 전각은 사용자 결정이며 문헌이 이를 결정한 것은 아니다. native와 CPU 대응은 별도 검증한다. | DVG-S0, DVG-S1 | DVG.Contract.Handoff, DVG.Ref.ZeroIdentity |
| [D-P02 · David J. Harding (2005)](../../References/Papers/divergence/2005_Harding_Carabajal_ICESat_Footprint.md) / 원문 PDF의 관련 절·식 확인 | 한 중심 hit를 footprint 전체의 관측으로 대신하지 않고 공간적으로 다른 표면의 실제 후보를 수집한다. 얇은 전경·후면·경계 장면으로 coverage와 후보 분포를 확인하는 설계 동기로 사용한다. | DVG-S1, DVG-S3, DVG-S6 | DVG.Scene.RealCandidates, DVG.AB.I-C-U-C |
| [D-P03 · M. A. Hofton (2000)](../../References/Papers/divergence/2000_Hofton_Minster_Blair_Waveform_Decomposition.md) / 기존 제목·서지 범위; 본문 미확인 | 여러 return을 하나의 원 ray에 대응하는 관측 성분·후보 집합의 문제로 보고 후보 수집과 return 선택을 분리한다. 실제 후보가 없는 Second/Last를 생성하지 않는다. | DVG-S3, DVG-S4 | DVG.Scene.RealCandidates, DVG.Return.Grouping |
| [D-P04 · Yaotao Luo (2023)](../../References/Papers/divergence/2023_Luo_LESS_LiDAR_Ray_Tracing.md) / 원문 PDF의 관련 절·식 확인 | center+supplemental reference에서 실제 Scene 교차 후보를 수집하고 sample 수별 coverage·return 개수·추가 ray 배수·처리시간을 비교한다. native/CPU와 독립/통합 비교는 별도 조건으로 둔다. | DVG-S1, DVG-S3, DVG-S6 | DVG.Ref.Determinism, DVG.Scene.RealCandidates, DVG.AB.I-C-U-C, DVG.AB.SequentialGPU |

각 논문 카드에는 원문 위치(확보본의 PDF 쪽·절·식), 기존 `01/02`의 반영 절, 설계 해석, 직접 가져오지 않은 알고리즘·수치, 남은 공백을 기록했다. 시험 ID는 `progress.json`에 이미 있는 식별자를 사용하며 실제 Automation 등록·실행 여부와 구분한다. 논문이 해당 시험을 정의하거나 통과를 보장한다는 의미가 아니다.

**근거 경계:** Morozov·Hofton은 현재 주제 동기 수준의 인용이며 정량 알고리즘 채택은 [보류]다. 타원 반축 식·center index 0·sidecar·RGL return enum·tie-break는 프로젝트 또는 RGL 계약이다. stratified sampling의 일반 원리는 논문이 아닌 PBRT 기술서에서 참조했다. LESS의 Gaussian 에너지 가중치·scattering·waveform 구현이나 성능 수치는 채택하지 않았다.
# main 소유 통합 작업 추가 — 2026-11-01

`DVG-MAIN-01` [구현]: 세 variant를 main 공통 snapshot/실제 query/sidecar/선택/publish 경로에 연결하고 단계별 검증한다. [구현 기록](stage-records/DVG-MAIN-01.md)의 제한과 실행 결과를 기준으로 삼는다. 기존 S1–S6 완료를 대체하지 않으며 테스트 순서는 1→2→3이다.

`DVG-RETEST-12` [측정·부분 검증]: 방안1·2의 Noise OFF 전체 성능과 direct Native RGL 발산을 비교했다. 두 World×3반복의 기록·수신은 통과했고 성능/coverage 목표는 미달했다. 조건·수치·한계 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_RETEST_12_2026-11-01.md`)를 따른다. Noise 결합은 사용자 요청으로 생략했으며 전체 모듈 완료는 아니다. [새 비교 경로·담당 지시](stage-records/DVG-RETEST-12.md)를 따르며, 이 재시험은 1→2 직렬이고 3번은 제외한다. 이전1→2→3은 완료된 기능 세션 이력으로 보존한다.


## 2026-11-08 FrustumMask 순차 개선 [계획]

문자열 원 ray 키를 GUID·uint64 capture·local ray 구조체 키로 대체(비트 32), FIRST 선택의 불필요한 정렬 생략, query 배열 예약·결과 이동 순으로 하나씩 구현·검증한다. 각 단계는 직전 채택 마스크와 같은 바이너리로 고정 pose 4센서의 선택 리턴 및 원본 ROS 2 payload exact 비교를 먼저 통과해야 한다. 이어 후보 B 3회 종료 후 기준 A 3회, 매회 World 재생성·10초 예열·30초 측정, Noise OFF·FIRST·10센서×1,224ray·H/V 전각 0.15°·보조 한도 57·FrustumMask·NullRHI PIE를 유지한다. 처음 기준은 XYZ 발행 마스크 14다. 각 단계 최대·p95·100 ms 이상 배치, 완료·누락·Worker 세부 시계를 기록한 후 다음 변경에 착수한다. Sample 식별자·중복/유효성 검사·동률 우선순위·실제 교차·좌표·native 동기화 계약은 유지한다. 원시 자료는 Artifacts/DivergenceRuntime/frustum-followup-20261108-01 및 고유 실행 ID에 보존하며 실센서·모듈 전체 완료를 판정하지 않는다.


### 2026-11-08 RGL range 경계의 float 반올림 [구현·검증]

이동 재생성 진단에서 RGL float hit를 double로 검증한 anchor가 100 m 상한보다 0.091 mm 큰 입력을 재현했다. Propose의 probe 범위 검사에만 `16 * float epsilon * max(1 cm, max range cm, abs(origin cm), abs(hit cm))`의 변환 오차 예산을 둔다. 기존 0.1 cm 공선성 검사는 유지한다. 실제 BVH/clipping 범위·query range·hit XYZ·거리·리턴은 확장하거나 clamp하지 않는다. 세 메쉬 경로의 경계 허용·실제 범위 초과 거부·범위 밖 삼각형 제외를 회귀 검사한다. 실패 실행 key/keydiag 원시는 보존하고 성능 집계에서 제외한다.


### 2026-11-08 순차 검증 결과 [측정·일부 보류]

[DVG-MESH-KEY-01](stage-records/DVG-MESH-KEY-01.md)과 [DVG-MESH-FIRST-01](stage-records/DVG-MESH-FIRST-01.md)은 각3회 World 재생성·exact fixture와 원본 ROS 검증을 통과했다. 비트32는 GUID·uint64 capture·local ray 중복 키를 구조체로 저장하고 관리 ID가 다른 중복도 거부한다. 비트64는 비 Native 호환 FIRST에서 사용하지 않는 정렬을 생략하지만 모든 후보 유효성·중복·중심·거리 동률 sample 우선순위는 유지한다. [DVG-MESH-STORAGE-01](stage-records/DVG-MESH-STORAGE-01.md)의 비트128은 query·중심 요청·raw 후보의 배열 용량 예약과 임시 hit/return 이동이며 실제 교차·miss·메쉬 참조를 보존한다. 출력 검증은 통과했으나 기준GPU 부하와 재시도 유휴 실패로 성능 비교는 보류했다. 사용자 지시로 현재 결과를 정리하고 추가 계측을 종료했다. 비교권장110, 보류238, 기본0이며 실행 runner는0..255 마스크를 수용한다. 경계 검증의 float 허용오차는 probe에만 적용하고 query/clipping 범위·출력은 유지한다. 반복별 수치·실패·재현 명령 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md`).

## 릴리스 유지 단계

`release`의 단일 EC 교차 단계는 [DVG-RELEASE](stage-records/DVG-RELEASE.md)에서 관리한다. 위 단계는 연구 시점의 계획 및 이력이다.
