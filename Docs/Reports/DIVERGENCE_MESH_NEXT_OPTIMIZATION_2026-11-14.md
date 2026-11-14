# 메쉬 발산 후속 최적화 조사와 설계

2026-11-14 확인. 대상은 FrustumMask `110`과 EllipticalCone `110 + all`이다. 아래 우선순위와 방법은 [계획]이다. 기존 모드와 교차 결과의 저장소 기준은 `e99bd71`, `a441ca6`이다. 소스와 과거 실험 링크는 현재 GP 작업 트리 기준이며, 최근 교차·모드 비교 집계는 저장소에 보존했다. [두 경로 종합 평가](DIVERGENCE_MESH_PATH_EVALUATION_2026-11-14.md), [실험 기준](../EXPERIMENT_PROTOCOL.md)

## 비용과 개선 위치

| 위치 | 현재 동작과 관측 결과 | 후속 판단 |
| --- | --- | --- |
| RGL query 입력·회수 뒤 매핑 | 공통 코드. `238`은 저장 공간 예약과 결과 이동을 사용한다. 과거 FrustumMask 부분 진단에서 query CPU 10.97 → 4.84 ms, 결과 매핑 9.32 → 3.58 ms. 대조군 한 회에 GPU 부하가 올라 대응 성능 효과는 보류 | 양 경로에서 `110↔238`을 먼저 재측정 |
| CPU 메쉬 후보 구성 | 교차 비교에서 FrustumMask 12.46 ms, EllipticalCone 9.07 ms. FrustumMask는 내접 평면 clipping, EllipticalCone은 외접 기각 후 연속 교차 및 상위 K 후보 유지 | 각각 다른 계산을 줄이고 결과 일치를 확인 |
| 가림 경계의 후보 방향 | 좁은 수평각의 부분 가림에서 두 경로 모두 약 2 m 앞쪽을 LAST로 선택. 고정 fixture에서 한도 8과 57의 실제 제출 수는 동일 | 실제 보이는 후면 방향을 확보하는 품질 개선이 필요 |
| Native 발행과 CPU 분리 | 교차 결과의 Native 발행 21.70–21.95 ms. CPU 쪽은 센서마다 전체 결과 인덱스를 훑어 자기 점을 모음 | CPU 분리와 Native 완료 비용을 따로 계측 |
| 메쉬 병렬화 | 기존 64광선 묶음의 `ParallelFor`를 공용 작업 풀에서 실행. 현재 CPU 후보 구성은 병렬 구간을 포함한 벽시계 | 느린 묶음이 끝을 지연시키는지 먼저 확인 |

[교차 성능 집계](DivergenceComparison_2026-11-14/performance-summary.json), [저장 공간 부분 진단](DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md#저장-공간-개선-후보의-단계별-비용-부분-진단), [런타임](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp), [센서별 발행 루프](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp)

## 자료 출처와 적용 범위

| 자료 | 핵심 | GP 적용 |
| --- | --- | --- |
| U. Emre, A. Kanak, S. Steinberg, *High-Performance Elliptical Cone Tracing* (2025), DOI `10.1111/cgf.70230`, §3.1.4, §4.1–4.2. [원문](https://onlinelibrary.wiley.com/doi/full/10.1111/cgf.70230) | 값싼 기하 검사부터 순서대로 적용한다. 정확한 cone–AABB 거리 계산은 노드 수가 줄어도 비용이 컸고, 좁은 빔에서는 완전 포함 검사나 추가 leaf 검사가 손해일 수 있었다. | EllipticalCone은 값싼 상자 거리 경계부터 실험한다. 논문 순위는 빔 축 깊이이며 GP는 센서 원점에서의 유클리드 거리를 사용한다. |
| U. Assarsson, T. Möller, *Optimized View Frustum Culling Algorithms*, 기술보고서 §2.1.4. [저자 원문](https://www.cse.chalmers.se/~uffe/vfc.pdf) | 부모 경계 상자가 완전히 안쪽인 평면을 하위 노드에서 건너뛸 수 있다. 마스크 관리 자체에도 비용이 든다. | 이미 도입한 마스크에 남은 평면을 leaf에서 활용하는 근거다. 평면 검사를 추가했을 때 절감한 clipping 횟수와 추가 분류 비용을 함께 잰다. |
| B.-O. Schneider, *Accelerating Polygon Clipping* (1992). [IBM Research의 원 논문 초록](https://research.ibm.com/publications/accelerating-polygon-clipping) | Sutherland–Hodgman clipping의 비용은 교차 계산과 데이터 이동에 집중된다. | FrustumMask에서 삼각형 전체를 기각할 수 있는 경우와 임시 다각형 복사가 필요한 경우를 분리한다. |
| L. Winiwarter 외, *Virtual laser scanning with HELIOS++* (2022), DOI `10.1016/j.rse.2021.112772`. [출판본](https://doi.org/10.1016/j.rse.2021.112772), [저자 원고 §3.4](https://arxiv.org/html/2101.09154v1#S3.SS4) | 유한 폭의 빔을 여러 방향으로 나누고 각 보조 광선의 실제 교차를 수집한다. 빔 영역의 다른 부분이 서로 다른 표면을 맞힐 수 있다. | GP의 고정 한도 안에서 방향 분산을 시험할 근거다. 분산 방향의 선택 규칙과 FIRST/LAST는 아래의 GP 설계이며 HELIOS++ 파형 모델과 별개다. |
| I. Wald, S. Boulos, P. Shirley, *Ray Tracing Deformable Scenes Using Dynamic Bounding Volume Hierarchies* (2007), §3.2. [논문 원문](https://www.cs.cmu.edu/afs/cs/academic/class/15869-f11/www/readings/wald07_packetbvh.pdf) | 가까운 방향들을 묶고 보수적 겹침 검사에서 묶음 전체가 벗어난 경우 탐색을 생략한다. | 같은 entity에 맞은 인접 광선이 많고 단일 광선 최적화 후 BVH 순회가 남을 때 실험할 수 있다. |
| M. Pharr, W. Jakob, G. Humphreys, *Physically Based Rendering*, 4판 §7.3. [저자 공개본](https://www.pbr-book.org/4ed/Primitives_and_Intersection_Acceleration/Bounding_Volume_Hierarchies) | BVH 분할·노드 배치·자식 방문 순서가 탐색 비용을 좌우한다. | 우선 기존 트리에서 방문 순서와 leaf 비용을 잰다. 새 BVH 구조는 두 경로의 비용이 기존 트리 순회에 묶일 때 검토한다. |

## 구현 우선순위와 설계

### 1. 공통 query 저장 공간 재검증

**[측정]** 두 경로에서 110↔238 교차를 완료했다. 출력 일치와 query CPU 감소를 확인했다. 타원 세 번째 쌍의 CPU 부하가 높아 같은 순서로 양쪽을 추가 실행했으며 최초 결과도 보존했다. [측정과 원본 근거](DivergenceStorage_2026-11-14/README.md)

동일 바이너리에서 각 경로별로 `110↔238`을 각각 3회씩 교차한다. EllipticalCone은 원뿔 모드 `all`을 두 조건에 같이 적용한다. 측정 전 4센서 고정 pose의 조준·실제 hit·선택 리턴과 원본 ROS 2 payload 일치를 확인한다. 용량 예약과 결과 이동은 현재 구현을 재사용한다. query 입력 구성, 필드 회수, CPU 결과 매핑과 전체 p95를 각각 비교한다. 기준군 부하가 다시 달라지면 조건별 원시 시간을 보존하고 효과 판정을 보류한다. 결과 매핑 비용이 남으면 중심·보조 query의 필드·배열 복사를 먼저 분해한 뒤, 후보 provenance와 publish에서 실제 읽는 필드가 무엇인지 확인한다. [기존 코드와 실험 근거](DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md#query-배열-예약과-결과-이동-상세)

### 2. 부분 가림의 LAST 후보 방향 보강

두 경로 공통의 독립 옵션으로 실험한다. 중심 hit가 있는 LAST 광선에서 기존 메쉬 표적이 한도에 못 미치는 경우, 먼저 미사용 슬롯 최대 2개를 빔의 좌우에 배치한다. 좌표는 정규화한 타원 단면에서 `(u,v)=(±0.95,0)`으로 시작하고, 실제 방향은 `normalize(D + u·tan(H/2)·Right + v·tan(V/2)·Up)`으로 만든다. 이 값은 시험용이며, 여러 가림 폭과 방향에서 성능·품질을 본 뒤 확정한다. 보조 방향은 같은 보조 RGL 배치에 넣고, 실제 RGL hit에서 LAST를 다시 고른다.

미사용 슬롯 실험 뒤 한도 1·8에서 좌우 또는 상하 방향을 예약하는 고정 개수 비교를 한다. 슬롯이 한 개라 방향을 하나만 쓸 경우에는 좌우를 각각 독립 실험으로 둔다. 한도를 모두 쓴 경우의 방향 교체와 결과를 본 뒤 재발사하는 방식은 각각 별도 실험으로 둔다. 표적 없는 방향에도 원 ray·sample ID를 붙이고 메쉬 ID는 실제 조준 표적이 있을 때만 기록한다. 좁은 수평각의 두 후면 사례, 경사면, 빔 가장자리, 가림 위치를 좌우로 옮긴 사례와 완전 가림을 포함한다. 판정은 실제 제출 수, 뒤 표면 적중, 잘못된 표면의 약 2 m 오류, 정상 FIRST 회귀, 10센서 LAST 조건 p95 순서로 본다. 중심 miss 또는 다른 entity를 의도적으로 검색하는 기능은 scene BVH 범위 확대 실험으로 둔다. [HELIOS++ 저자 원고](https://arxiv.org/html/2101.09154v1#S3.SS4), [기존 가림 결과](DivergenceComparison_2026-11-14/quality-summary.json)

### 3. FrustumMask의 leaf 기각과 clipping 버퍼

현재 상속된 활성 평면에서 삼각형의 세 정점이 같은 평면의 바깥에 충분히 벗어난 경우 즉시 기각한다. 세 정점이 모든 활성 평면 안쪽이면 원래 정점 순서로 동일한 평균을 계산한다. 경계·접선·부동소수점 허용범위는 기존 clipping에 넘긴다. 이 조기 분류는 다른 모드에서 이미 쓰는 기하 원리를 FrustumMask의 내접 평면에 적용하는 후보다. 기존 정점·변환 연산을 유지한 상태에서 활성 평면 수, 조기 기각, 전체 포함, clipping 진입, 실제 교차 수를 기록한다. [Assarsson·Möller 저자 원문](https://www.cse.chalmers.se/~uffe/vfc.pdf), [Schneider](https://research.ibm.com/publications/accelerating-polygon-clipping)

비용이 남으면 혼합 부호일 때만 두 개의 고정 용량 버퍼를 번갈아 사용한다. 작은 버퍼 용량은 최대 활성 평면 수와 가능한 정점 수를 근거로 정하고 경계의 중복 정점까지 처리한다. 온전한 기존 알고리즘으로 되돌아갈 수 있게 한 변경씩 켠다. 동일 삼각형 순서·연산 순서·조준점과 sample ID를 유지한다. 교차·고정 ROS 2 출력의 동일성을 통과한 변경만 이동 씬에서 비교한다. [FrustumMask 조준 소스](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLMeshGuided.cpp)

### 4. EllipticalCone의 상위 K 탐색 중 가지치기

현재는 외접 마스크를 통과한 leaf의 삼각형 목록을 먼저 모으고, 교차 계산 뒤 순위 heap에 올린다. 실험에서는 동일 leaf 검사와 heap 비교 규칙으로 노드를 방문하며 삼각형을 평가한다. heap에 K개가 찬 뒤, 노드 전체에서 FIRST 후보의 거리 제곱 하한이 현재 최하위보다 확실히 크거나 LAST 후보의 거리 제곱 상한이 확실히 작으면 가지를 건너뛴다. 처음에는 로컬 상자를 월드에서 감싸는 상자를 사용한다. 하한은 센서와 월드 상자의 최근점, 상한은 각 축에서 센서로부터 더 먼 끝점으로 만든 꼭짓점의 거리 제곱이다. 변환·좌표 반올림 여유를 둔 엄격 비교로 동률과 삼각형 인덱스 우선순위를 보존한다. 정확한 cone–AABB 교차를 먼저 매번 풀지 않고, 거리 경계는 **CPU 조준점 순위**에만 적용한다. [Emre 외 §4.1](https://onlinelibrary.wiley.com/doi/full/10.1111/cgf.70230), [현재 후보 순위 구현](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLMeshGuided.cpp)

한도 1·8·57별 heap 포화율, 새 상자 계산 비용, `FindTarget` 호출 감소, 후보 구성 경과와 전체 p95를 확인한다. 후보·조준 방향·실제 리턴 일치를 확인하고, near/far, 경사면, 비균일·음수 스케일, 삼각형 인덱스 동률을 따로 검증한다. 넓은 빔에서 노드 전체 포함이 자주 나타날 때에만 포함 빠른 경로를 재검토한다. 논문의 축 깊이 극점 공식을 GP FIRST의 유클리드 최근점에 그대로 적용할 수 없다. [Emre 외 §3, §4.2](https://onlinelibrary.wiley.com/doi/full/10.1111/cgf.70230)

### 5. 발행 준비와 병렬 대기의 분리 계측

발행 전 CPU 분리를 별도 시계로 재고, 센서마다 전체 결과를 순회하는 대신 불변 센서 ray 범위와 원 ray 식별자로 결과를 한 번만 센서별 배열에 분배하는 경로를 붙인다. 같은 센서의 포인트 순서와 dual return 반복 인덱스, 좌표·거리·강도, topic/frame/stamp를 유지한다. 빈 센서·혼합 활성화·중복 리턴·범위 오류를 각각 확인한다. 발행 그래프의 제출/완료와 구독자 수신은 별도로 기록하고, 그래프·입력 버퍼를 완료 때까지 보존한다. 기존 XYZ→Intensity 완료 필드 변경은 지연을 악화시킨 기록이 있다. [발행 구현](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp), [기존 Yield A/B](../PhysicalModels/divergence/stage-records/DVG-MESH-YIELD-01.md)

CPU 메쉬에서 느린 묶음이 p95를 끌어올리는 것으로 확인될 때 64광선 묶음을 32·128과 비교한다. 메쉬 준비 시간, 각 묶음의 완료 시각과 마지막 묶음 대기, 후보 합치기 시간을 계측하고 출력 순서는 원 광선 순으로 재결합한다. 전담 스레드 추가에 앞서 현재 UE 작업 풀에서 시간 편차가 줄어드는지 확인한다. 묶음 단위 동시 BVH 탐색과 wide BVH는 출력 보존형 변경 이후에도 순회 비용이 두드러질 때의 후보다. [현재 병렬 계측](RGL_THREAD_INSIGHTS_2026-11-08.md), [Wald 외](https://www.cs.cmu.edu/afs/cs/academic/class/15869-f11/www/readings/wald07_packetbvh.pdf)

## 검증 순서

출력 보존을 목표로 하는 변경은 동일 입력에서 조준·실제 hit·리턴·원본 ROS 2 payload를 대조한 뒤 이동 10센서에서 비교한다. 결과가 바뀌는 가림 개선은 동일 광선 예산과 고밀도 RGL 기준에서 표면 일치, 올바른 표면의 거리 오차, 실제 제출 수를 각각 평가한다. 성능은 동일 바이너리에서 새 World, 예열 10초, 계측 30초, 조건당 3회 순서 교차를 기본으로 한다. 배치 평균·p95·최대·100 ms 이상 배치·busy-drop·미발급과 각 최적화의 대상 구간을 함께 남긴다. FIRST와 LAST, Noise OFF와 ON의 수치는 각 조건으로 해석한다. [프로토콜](../EXPERIMENT_PROTOCOL.md), [공통 구현 계약](../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)
