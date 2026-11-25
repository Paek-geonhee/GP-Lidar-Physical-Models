# 메쉬 기반 발산의 추가 최적화 조사

기준일은 2026-11-06(Asia/Seoul)이다. 아래 후보는 2번안의 `FrustumMask`와 `EllipticalCone`을 대상으로 한다. 두 경로에서 CPU는 빔 안의 삼각형을 찾아 조준점을 제안하고, RGL은 그 방향에서 실제로 맞는 표면을 확인한다. 성능 근거는 StreetCanyon 10센서, 센서당 원 ray 1,224개, Noise OFF, H/V 전각 0.15°, FIRST, 보조 ray 한도 57, 실제 PIE NullRHI와 원본 ROS 2 발행 조건의 경로별 1회 진단이다. [단계별 계측과 원시 기록](DIVERGENCE_MESH_PIPELINE_TIMING_2026-11-06.md).

## 병목과 시간 예산 [측정]

| 완료 배치당 평균 | FrustumMask | EllipticalCone |
| --- | ---: | ---: |
| 전체 지연 | 195.43 ms | 206.67 ms |
| 후보 구성 CPU | 100.58 ms | 104.28 ms |
| 그중 삼각형 변환과 clipping 또는 원뿔 교차 | 61.03 ms | 64.76 ms |
| 발행 전체 | 44.01 ms | 46.86 ms |
| 두 RGL raytrace 요청~결과 회수 | 9.92 ms | 10.72 ms |

다른 구간을 고정하고 삼각형 변환·교차 시간 전부를 빼도 평균은 각각 **134.41 ms / 141.91 ms**다. 이 산술 비교를 기준으로 후보 구성의 다른 비용과 발행을 함께 줄이는 쪽을 우선한다. 두 raytrace 시간은 요청부터 마지막 결과 회수까지의 경과 시간이다. 100 ms는 여기서 개선 폭을 가늠하는 값이며, 정식 판정은 Native 대비 latency median·p95와 busy-drop을 별도로 본다. [실험 프로토콜](../EXPERIMENT_PROTOCOL.md).

## 구현 후보 [계획]

| 순서 | 적용 방법 | 보존할 조건과 확인 항목 |
| --- | --- | --- |
| 1. 공통 경로의 불필요한 작업 제거 | `SpacingResultGuided`의 추가 탐색에서만 읽는 `SampleLookup`을 유효한 추가 탐색이 있을 때 구성한다. 순수 MeshGuided 실행에서는 spacing 상태 배열도 건너뛸 수 있는지 확인한다. 실제 설정을 바꾸지 않고 lookup 생성, 배열 구성, sidecar 기록을 각각 계측한다. | `SpacingOnePass`의 상태·진단과 혼합 경로를 보존한다. 14.30/15.43 ms는 여러 작업이 섞인 후보 구성의 잔여 구간이다. lookup 자체 시간은 따로 재야 한다. 기존 raw sample, ID, 후보 순서와 최종 hit를 비교한다. [공통 런타임](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp#L139). |
| 2A. FrustumMask의 leaf 삼각형 조기 분류 | 상속된 활성 평면만 검사한다. 세 정점이 **같은 평면**의 바깥에 있으면 바로 기각한다. 모든 활성 평면을 안쪽에서 통과하면 clipping용 버퍼 복사 없이 기존 대표점 규칙을 적용한다. 나머지는 기존 clipping으로 보낸다. | 경계값과 대표점 산술 순서를 보존한다. 다른 평면에 걸친 정점이나 접선은 기존 경로에서 검사한다. 기록된 약 18만 건의 삼각형 검사 중 약 16%에서 비어 있지 않은 교차가 기록됐다. 새 검사로 실제로 줄어드는 건수는 별도 집계한다. [MeshGuided 소스](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLMeshGuided.cpp#L113), [Schneider의 공통 반공간 전처리](https://research.ibm.com/publications/accelerating-polygon-clipping). |
| 2B. EllipticalCone의 불필요한 거리 경계 방정식 생략 | 잘린 다각형의 각 모서리에서 센서까지 가능한 거리 제곱의 최솟값과 최댓값을 구한다. min/max 거리 구면의 반지름 제곱이 그 구간 밖에 있으면 해당 구면과의 교차 방정식을 생략한다. 원뿔의 외접 평면은 조기 기각에 사용한다. | 최솟값은 모서리에서 원점에 가장 가까운 점, 최댓값은 두 끝점 중 먼 쪽으로 구한다. 허용오차 안의 접선·짧은 모서리는 기존 계산으로 보낸다. 방정식 생략 건수와 구간 검사 비용을 함께 재고 FIRST/LAST 극점 및 RGL hit를 비교한다. [교차 소스](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLEllipticalConeIntersection.cpp), [Emre·Kanak·Steinberg §3–4](https://onlinelibrary.wiley.com/doi/full/10.1111/cgf.70230). |
| 3. 원 ray 묶음 단위로 후보 구성 병렬화 | 중심 hit 회수 뒤 원 ray를 여러 묶음으로 나눠 순수 CPU BVH 탐색과 표적 계산을 UE `ParallelFor`로 수행한다. 각 작업은 불변 pose·mesh·중심 hit를 읽고 전용 후보 배열을 쓴다. 원 ray·sample 순서로 합친 뒤, 기존 Worker가 보조 ray를 한 RGL 배치로 제출한다. | 첫 비교에서는 기존 Native 잠금 범위를 유지한다. 병렬화 효과는 후보 구성 경과 시간, Native 잠금 보유 시간, GT 잠금 대기, p95와 누락으로 평가한다. 잠금을 CPU 계산 앞뒤로 나누는 실험은 Scene 세대·transform·시간 정합성과 실패 시 폐기 정책을 먼저 검증한다. [Worker 실행 경계](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp#L326), [UE `ParallelFor`](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Core/ParallelFor). |
| 4. 센서별 ROS 2 발행 대기 묶기 | 현재는 센서마다 RGL 발행 그래프를 실행하고 바로 완료를 확인한다. 센서별 입력·그래프를 준비하고 모두 제출한 뒤 완료를 회수하는 순서를 소규모로 비교한다. 여러 그래프가 겹쳐 진행될 수 있는지 고정 RGL 빌드로 먼저 확인한다. | 작업 중인 그래프나 입력 버퍼를 변경·재사용하지 않는다. 중간 실패와 종료에서도 이미 시작한 그래프는 완료까지 정리한다. 첫 제출부터 마지막 완료까지 경과 시간을 재고, 직접 ROS 2 구독으로 topic·frame·stamp·포인트·field를 검사한다. RGL 헤더는 `rgl_graph_run`의 비동기를 명시한다. 그래프 간 동시 실행과 완료 지연 감소는 별도 실험 대상이다. [현재 발행 루프](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp#L687), [고정 RGL API `d615cd5`](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/include/rgl/api/core.h#L1170-L1201). |

**보조 ray 예산은 정확도 실험으로 분리한다.** 현재 한도 `57`과 `8/4/1`을 비교하되, 표적을 전부 계산한 뒤 자르는 실험과 BVH 탐색 중 거리 경계로 상위 K개의 표적만 유지하는 실험을 구분한다. 후자의 가지치기는 기하학적 표적 순위를 보존하는 거리 경계가 있을 때 적용한다. 후보 방향에서 가림 때문에 더 앞쪽의 다른 표면을 맞힐 수 있으므로 최종 FIRST/LAST는 실제 RGL hit로 판정한다. 중심 miss, 다른 entity, 가는 물체, 공유 모서리와 부분 가림에서 표면 선택·거리 오차를 Native, 정답 기하 fixture, 오프라인 고밀도 ray와 비교한다. 현 MeshGuided의 중심 hit entity 제한은 이 비교에서 별도 누락 항목이다. [HELIOS++ §3.4의 서브레이 모델](https://arxiv.org/html/2101.09154v1#S3.SS4), [GP 조준점 품질 검증안](../PhysicalModels/divergence/03_divergence_literature-summary.md#04-후속-검증-순서-계획).

**같은 평면에 속한 삼각형을 한 표면으로 검색하는 방법도 있다.** 도로·벽처럼 인접 공면 삼각형이 많은 정적 메쉬에 한해 mesh-local 캐시를 만들 때 경계가 보존되는 평면 패치를 구성한다. 삼각형 수에 따라 같은 표면의 목표점이 반복되는 현상과 교차 검사 횟수를 함께 줄일 수 있는지 평가한다. 구멍과 서로 떨어진 영역은 각각 보존하고, 공면성과 경계를 판정하기 어려운 부분은 기존 삼각형 경로를 사용한다. 조준용 CPU 캐시에서만 패치를 사용하고, 선택한 점은 실제 RGL 교차와 원래 메쉬로 검증한다. 대표점과 순위가 바뀔 수 있으므로 같은 표면을 다른 방식으로 삼각분할한 fixture에서 비교한다. [CGAL 6.2의 평면 패치 리메싱](https://doc.cgal.org/6.2/PMP_Remeshing/index.html), [현재 조준점 산출 소스](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLMeshGuided.cpp#L207).

**다음 계측에서 비용이 남으면** FrustumMask의 두 clipping 버퍼 재사용과 mesh-local clipping, 노드 검사에 쓰는 값의 캐시를 비교한다. 좌표계 이동은 비균일·음수 스케일과 부동소수점 경계에서 출력 회귀를 확인한다. RGL 결과 매핑은 두 query 합계 9.88–10.43 ms였다. 중심 query와 보조 query를 나눠 필드별 회수·매핑 시간을 먼저 잰다. 진단과 출력에 쓰이는 필드를 확인한 뒤 전송량을 줄이는 실험을 한다. 센서·원 ray 귀속에는 기존 `RGL_FIELD_RAY_IDX_U32`와 capture sidecar를 사용한다. BVH 재구축이나 ray packet 탐색은 leaf의 검사량과 메모리 병목이 남을 때 비교할 후보다. [Assarsson·Möller의 평면 마스킹](https://www.cse.chalmers.se/~uffe/vfc_bbox.pdf), [Wald 외의 BVH ray packet 탐색](https://www.sci.utah.edu/publications/wald07/togbvh.pdf), [공통 데이터 계약](../SENSOR_MODEL_IMPLEMENTATION_PLAN.md).

## 검증 순서 [계획]

1. 동일 capture 입력에서 한 번에 한 변경만 적용한다. 후보의 원 ray·sample ID, 순서, 표적, 실제 RGL hit, 선택 리턴을 비교한다. 후보 경로는 leaf 검사와 실제 교차 호출 수, 발행 경로는 센서별 제출·완료 시각을 남긴다.
2. 기능 시험은 기존 4센서 그룹을 거쳐 실제 10센서로 확대한다. 실제 ROS 2 수신을 확인하고, 비교마다 원 ray·Scene·센서 설정·발행 조건을 고정한다. 예산 변경처럼 후보 집합을 바꾸는 실험은 출력 일치 대신 표면 선택과 거리 오차를 별도로 판정한다.
3. 효과를 확인한 변경만 같은 World 유지·재생성 조건에서 각각 최소 3회 재측정한다. 이전 1회 실행은 병목을 찾은 진단으로 보존한다. 전체 지연 median/p95, 완료 주기, 스케줄 누락, busy-drop, 단계별 시간과 원시 실행 ID를 기록한다. [실험·판정 기준](../EXPERIMENT_PROTOCOL.md), [논문 기반 구현과 기능 검증 기록](../PhysicalModels/divergence/stage-records/DVG-MESH-CONE-01.md).

외부 자료 확인일은 2026-11-06(Asia/Seoul)이다. 후보의 성능 이득과 출력 보존 여부는 후속 구현 및 측정 항목이다.
