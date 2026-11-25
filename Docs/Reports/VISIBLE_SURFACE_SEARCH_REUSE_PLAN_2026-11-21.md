# VisibleSurface 후보 탐색 재사용 비교 계획

**종료 (2026-11-21).** 두 안 모두 선별에 미달해 실험 구현을 회수했다. 아래 실행 절차는 보존한 실험 스냅샷에 해당한다. [실패 판정과 기준선 복원](VISIBLE_SURFACE_OPTIMIZATION_CLOSEOUT_2026-11-21.md)

이 문서는 10센서 비교 전에 정한 조건과 판정 기준이다. 실행 결과와 기본 적용 판정은 별도 기록으로 남겼다. [실제 검증 및 선별 결과](VISIBLE_SURFACE_SEARCH_REUSE_2026-11-21.md)

## 설계 재검토

선행 분해에서 10센서 후보 준비 132.44 ms 중 병렬 구간은 130.07 ms였다. 탐색 819.71 ms와 재조준 187.80 ms는 여러 워커의 경과 시간 합이다. 직전 선별의 거리 기각은 배치당 평균 노드 약 48개를 기각하는 데 그쳤다. 이번에는 같은 경계를 여러 번 순회하는 초기 탐색과, 이미 결정된 표면을 찾기 위해 전체 메시를 다시 걷는 재조준을 각각 줄인다. [후보 분해](VISIBLE_SURFACE_CANDIDATE_COST_2026-11-21.md) · [직전 선별](VISIBLE_SURFACE_BOUNDS_BLOCKER_2026-11-21.md)

| 조건 | 줄이려는 작업 | 수명과 입력 | 남는 비용 |
| --- | --- | --- | --- |
| 기준 | 광선마다 Scene·메시 BVH 순회. 부분 가림 시 해당 메시 BVH 재순회 | 기존 VisibleSurface | 대조군 |
| 빔 간 후보 공유 | 같은 경계의 노드 접근과 AABB 중심·반폭 준비를 최대 4개 빔이 공유 | 동일 캡처·워커 묶음. Angular-ray가 적용된 각 빔의 원점·기저·전각·near/far | 빔별 평면 판정, 정밀 삼각형 조준, 블로커, leaf 목록 저장 |
| 메시 세대별 표면 경계 | 재조준할 표면을 포함하는 원래 BVH 노드와 삼각형만 순회 | LOD0 메시 세대·표면 ID. 기존 불변 SurfaceGroups와 함께 보관 | 최초 인덱스 구축·메모리, 빔별 마스크, 초기 탐색과 최근접 블로커 |

빔 공유가 인접 빔의 중심이나 적중점을 공통으로 쓰면 중심 miss와 부분 가림을 보존할 수 없다. 구현은 빔별 활성 비트·평면 마스크로 Scene BVH, 엔티티 박스, 메시 BVH의 기존 판정을 같은 순서로 수행한다. 가지를 통과한 빔에만 원래 mesh leaf의 범위를 전달하며 빔별 정밀 후보 입력과 삼각형 순서를 유지한다. 캡처 간 후보나 블로커를 저장하지 않는다. 동시에 처리할 빔이 하나뿐이거나 묶음의 leaf 참조가 8,192개를 넘으면 기존 순회로 돌아간다. 기존 거리 기각이 켜진 실행도 기존 순회를 사용한다. 5° 간격의 기준 패턴과 빔별 Angular-ray 오차가 있는 조건에서는 하위 노드 공유가 적을 수 있어, 공유량과 메모리 비용을 실제로 확인해야 한다.

장면 이동이나 메시 교체 뒤 월드 경계를 재사용하면 오검출이 발생할 수 있다. 표면 옵션은 기존 로컬 AABB와 같은 세대의 표면별 경로만 보관하고, 현재 캡처의 엔티티 변환으로 빔 마스크를 매번 계산한다. 경로는 해당 표면의 삼각형을 가진 leaf와 모든 조상으로 구성한다. 원래 노드 경계·순서를 사용하며 leaf에서 대상 표면의 삼각형만 원래 순서로 검사한다. 더 작은 새 상자로 정밀 경계 후보를 기각할 경우의 수치 위험도 피한다. 인덱스가 없거나 세대가 맞지 않으면 원래 메시 순회를 사용한다. 메시당 100만 경로 레코드를 초과하면 인덱스를 폐기한다. 냉간 구축은 기존 Scene 스냅샷 준비에서 발생하며 CI 또는 PIE에서 별도로 계측할 비용이다.

두 안 모두 CPU에서 보조 광선 방향을 고른다. 중심·보조 단계마다 전체 센서의 광선을 모아 각각 공유 그래프 한 번에 제출한다. 보조 광선이 없으면 중심 제출만 있다. RGL의 실제 리턴·강도와 원래 센서·캡처·로컬 광선·샘플 ID를 유지한다. 전체 결과를 확보한 뒤 센서별로 분할하고 발행 그래프를 한 번 제출한다. [적용 stage와 계약](../PhysicalModels/divergence/stage-records/DVG-MESH-SEARCH-REUSE-01.md)

## 검증 순서

1. **빌드와 기하.** Win64 Editor/Game을 빌드한다. 같은 바이너리에서 기준·빔 공유·표면 인덱스의 `RGL.Divergence.MeshGuided.VisibleSurfaceActual`을 각각 실행하고 기존 32행의 실제 리턴·제출 수·선택 표면을 비교한다. 세 조건 모두 `-RGLDvgBoundsBlockerFourGeometry`를 전달해 중심 miss·별도 엔티티 부분 가림 8조건에서 4센서 공동 제출을 확인한다. A에서 한 빔만 far가 짧은 묶음과 4빔 방문 감소를, B에서 동일 엔티티의 부분 가림 재조준과 불일치 메시 세대 fallback을 확인한다. 메시 transform 이동·음수/비균일 스케일, 접선/near·far, 메시 해제·재등록, 혼합 활성 빔과 leaf 예산 초과는 필요 fixture를 추가해 원본과 비교한다. 전체 공통 회귀와 `RGL.Publication.BatchLifecycle`의 오류·복구·빈 배치·재등록·pending PIE 종료도 포함한다.
2. **고정 4센서 NullRHI PIE.** A/B/C/Off 노이즈 프로파일과 동일 pose·seed로 기준·A·B를 각각 실행한다. 원본 PointCloud2의 topic/frame·필드·point count·payload hash를 동일 센서 키와 캡처 번호로 비교한다. 비교할 공통 메시지를 20개 이상 확보하고 모든 공통 payload가 일치해야 하며 계측 구간의 완료 메시지 누락은 0이어야 한다. 단계별 Raytrace 제출과 발행 회계, 정상 drain을 함께 확인한다.
3. **10센서 독립 선별.** StreetCanyon 새 World에서 기준·A·B 각 1회, seed 104729. 3/3/3/1 프로파일의 센서 10개, 1,224 rays/센서, 10 Hz, 10초 예열·30초 계측, H/V 0.5°, LAST, 보조 1, 마스크 238, CPU Noise 3종과 통합 발행 ON을 고정한다. 다른 최적화와 상주 워커·비동기 H2D·Angular-ray 선계산은 OFF다. 다른 UE가 진행 중이면 기다린 뒤 strict-v1 유휴 표본 10개에서 CPU 최대 15%, GPU 최대 5%를 확인한다. 실행 중 CPU·GPU와 UE 프로세스 표본을 보존하고 타 UE가 관측된 회차는 독립 비교에 사용하지 않는다.
4. **선별 통과 안만 3쌍.** 각각 새 기준을 쓰고 seed 104729에서 기준→후보, 130363에서 후보→기준, 155921에서 기준→후보로 실행한다. 후보는 실제 사용 카운터가 양수이고, 전체 평균이 기준 대비 5% 이상 낮아지며 p95·관측 최대·busy-drop과 미발급의 합이 늘지 않아야 선별을 통과한다. 3쌍은 반복별 지연·누락 비악화와 p99를 함께 확인한다. 두 옵션 결합, FIRST 성능 확대와 공통 3실행 경로의 시각화 검증은 이 선별과 별도다.

## 계측과 준비된 실행 경로

- `candidate_bounds_tests`는 빔별 초기 경계 판정 호출 수다. `candidate_bound_visits = candidate_bounds_tests - beam_packet_lane_tests + beam_packet_nodes`는 패킷을 한 번의 경계 방문으로 센 값이다. Scene 노드·엔티티·메시 노드가 모두 포함된다. `beam_packet_rays`와 `beam_packet_fallbacks`는 완료된 묶음과 기존 경로로 되돌린 빔을 구분한다. 기존 `mesh_visited_triangles`로 정밀 검사 이전 입력량을 비교한다.
- `reaim_nodes_visited`는 재조준에서 판정한 메시 노드, `reaim_indexed_calls`는 세대 인덱스를 실제 사용한 재조준 횟수다. B가 재조준 밖의 초기 후보 수를 줄이리라고 가정하지 않는다. 별도 상세 회차에서 `-VisibleStageProfile`로 블로커·재조준·삼각형 비용을 나누고, 냉간에는 `RGL_VisibleSurface_BuildReaimNodes` CPU scope와 첫 캡처 준비, 예열 뒤에는 준비·후보·발행 지연을 비교한다. 상세 계측 회차는 선별·교차 지연 집계에서 분리한다.
- 전체 요청→native 발행 완료 평균·p95·p99·최대와 예정 슬롯, 완료, 실패, busy-drop, 미발급을 비교한다. 원본 10토픽 수신 stamp가 완료 배치의 stamp와 일치해야 한다. 노드·시간 카운터는 센서별 행의 복사본을 한 배치로 집계하고 병렬 워커 합을 전체 지연과 합산하지 않는다.

다음 명령은 승인 이후 실행할 조건 예시다. 새 실행 ID마다 세 모드를 따로 호출한다.

```powershell
$env:RGL_GP_PERSISTENT_GRAPH_WORKER = '0'
$env:RGL_GP_ASYNC_RAYTRACE_REQUEST = '0'
$env:FASTDDS_BUILTIN_TRANSPORTS = 'UDPv4'
$common = @{
    Variant = 2; WorldMode = 'recreate'; CPUNoise = $true; LastReturn = $true
    MeshPath = 'visible'; MeshBudget = 1; MeshOptimization = 238
    MeshCpuProfile = $true; IdlePolicy = 'strict-v1'
}
.\Scripts\Run-RGLDivergenceRetest.ps1 @common -RunId search-reuse-four-beam-a1 `
    -VisibleReuseMode beam-packet -Gate -StaticGate
.\Scripts\Run-RGLDivergenceRetest.ps1 @common -RunId search-reuse-screen-beam-a1 `
    -VisibleReuseMode beam-packet -ProfileRun -RepeatIndex 0 -MeshGateRunId search-reuse-four-beam-a1
```

`VisibleReuseMode`은 `baseline`, `beam-packet`, `surface-bounds`를 지원한다. `RepeatIndex` 0/1/2를 각 seed에 연결한다. 10센서 실행 전 세 게이트의 `analysis.json`에서 `visibleReuse.payloadBySensorSequence`를 비교한다. 실행별 로그·source/Editor/native DLL/map 해시·부하·build 명령·CSV·원본 수신을 별도 경로로 보존한다. [실행 스크립트](../../Scripts/Run-RGLDivergenceRetest.ps1) · [실험 프로토콜](../EXPERIMENT_PROTOCOL.md) · [단계 기록](../PhysicalModels/divergence/stage-records/DVG-MESH-SEARCH-REUSE-01.md)
