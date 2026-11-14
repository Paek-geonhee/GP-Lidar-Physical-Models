# EllipticalCone과 FrustumMask 종합 평가

기준 2026-11-14, main, 공통 최적화 마스크 110. 비교 대상은 EllipticalCone에 자체 최적화 세 가지를 켠 `all`과 FrustumMask `110`이다.

측정 바이너리는 당시 main 작업 트리로 빌드했다. 문서와 측정 근거를 저장소에 보존했으며, 구현 소스 커밋은 동일 경로에 연결된 `DVG-MESH-STORAGE-01`, `DVG-MESH-OPT-01`, `DVG-MESH-CONE-01`의 미완료 검증과 선행 공통 코드의 커밋 범위를 해소한 뒤 진행한다. [단계 상태](../PhysicalModels/divergence/progress.json), [측정 바이너리 정보](DivergenceComparison_2026-11-14/performance-provenance.json)

**EllipticalCone은 FIRST/LAST 전용 후보로 우선 검토할 근거가 있다.** 교차 3쌍에서 CPU 후보 구성은 매번 3.31–3.56 ms, 전체 평균은 0.75–2.33 ms 낮았다. 비대칭 경사면의 거리 오차도 더 작았다. 두 경로에 남은 가장 큰 품질 문제는 좁은 수평 빔에서의 후면 LAST 누락이다. 단일 씬의 FIRST 성능과 제한된 품질 fixture를 근거로 기본 경로를 전환하는 판단은 보류한다. [교차 측정과 품질 실행 기록](../PhysicalModels/divergence/stage-records/DVG-MESH-CROSS-01.md), [저장소에 보존한 근거](DivergenceComparison_2026-11-14/README.md)

## 기능과 실제 동작

두 방식은 중심 광선을 RGL로 쏘고, 중심 hit가 속한 entity의 mesh-local BVH에서 CPU가 보조 광선의 조준점을 만든다. RGL이 해당 방향의 실제 첫 교차를 반환하면 원 광선별로 그룹화하고 FIRST/LAST는 실제 교차 중 최소·최대 거리를 고른다. 중심이 빗나가면 양쪽 모두 메쉬 조준점을 만들 수 없으며, 중심 hit와 다른 entity는 현재 조준 검색에 포함되지 않는다. 보조 광선이 다른 entity를 실제로 맞힐 수는 있다. [통합 런타임](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp)

| 항목 | FrustumMask 110 | EllipticalCone all |
| --- | --- | --- |
| BVH 탐색 | 타원 단면에 내접하는 16각형의 평면으로 노드 검사. 부모 노드가 완전히 안쪽인 평면을 자식에서 생략 | 타원을 감싸는 외접 16각형 평면으로 노드를 보수적으로 검사. 남은 삼각형은 연속 타원 원뿔과 교차 계산 |
| 삼각형에서 조준점 결정 | 빔 평면으로 삼각형을 자른 다각형의 정점 평균. 인덱스 순서로 검사하다 한도를 채우면 종료 | 정점·모서리·평면·거리 경계에서 조준 후보를 계산. 센서 원점으로부터의 거리로 상위 K개를 유지하고 동률은 삼각형 인덱스로 결정 |
| 리턴 정책 적용 | 조준점 구성에서 FIRST/LAST 거리순을 사용하지 않음. 공통 리턴 선택기가 RGL 실제 결과에 적용 | 조준 후보부터 FIRST는 가까운 쪽, LAST는 먼 쪽을 우선. 현재 지원은 FIRST와 LAST 단독 모드 |
| 자체 최적화 | 활성 평면에서 다각형이 전부 안쪽이거나 바깥이면 불필요한 clipping 생략 | 외접 측면으로 leaf 조기 기각, 깊이 범위 분류, 원뿔 안쪽 모서리의 측면 근 풀이 생략 |

FrustumMask의 대표점은 다각형의 정점 평균이라 빔 경계의 거리 극점을 직접 겨냥하지 않는다. EllipticalCone은 연속 경계를 사용하지만 제한된 기하 후보에서 순위를 매긴다. 조준점에서 예측한 거리 순위는 앞 표면의 가림 때문에 실제 리턴 순위와 달라질 수 있다. [메쉬 조준 구현](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLMeshGuided.cpp), [타원 원뿔 교차 구현](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLEllipticalConeIntersection.cpp)

## 성능 비교

StreetCanyon 이동 10센서×1,224 원 광선, Noise OFF, FIRST, H/V 전각 0.15°, 보조 한도 57, 목표 10 Hz. 같은 Editor 바이너리·RGL DLL·맵에서 타원→마스크 / 마스크→타원 / 타원→마스크 순으로 새 Editor와 World를 열었다. 쌍별 seed와 설정을 맞추고 10초 예열·30초 계측을 적용했다. [실험 프로토콜](../EXPERIMENT_PROTOCOL.md), [반복별 집계](DivergenceComparison_2026-11-14/performance-summary.json)

| 지표 | EllipticalCone | FrustumMask | 관측 차이 |
| --- | ---: | ---: | --- |
| 전체 평균 / p95 / 최대 | 72.21 / 80.30 / 95.36 ms | 73.73 / 82.25 / 99.14 ms | 평균 −1.52 ms(−2.1%) |
| CPU 후보 구성 평균 | 9.07 ms | 12.46 ms | 약 −3.40 ms(−27%) |
| RGL 요청부터 결과 회수까지 | 10.02 ms | 10.01 ms | 비슷한 수준 |
| Native 발행 서비스 | 21.95 ms | 21.70 ms | 타원 +0.25 ms |
| 실제 제출 광선 / 배치 | 약 40,515 | 약 40,770 | 타원 약 0.6% 적음 |
| 완료 배치 / 미발급 | 896 / 4 | 897 / 3 | 약 9.96 / 9.97 Hz 순으로 완료 |
| 100 ms 이상 배치 / busy-drop | 0 / 0 | 0 / 0 | 완료 배치와 요청 기록 기준 |

전체 지연은 요청부터 Native 발행 완료까지다. CPU 후보 구성은 병렬 작업을 포함한 경과 시간이며, RGL 요청~회수는 대기와 복사를 포함한다. 구간별 평균 차이를 단순 합산해 전체 차이를 설명할 수 없다. Native 발행 완료 시각과 외부 ROS 2 구독자의 도착 시각은 별개이며, 원본 수신은 기능·회계 검사로 확인했다.

## FIRST/LAST 품질

비대칭 H/V 전각 0.60°/0.20°와 0.20°/0.60°, 경사면, 같은 entity의 부분 가림, 서로 다른 entity의 부분 가림을 사용했다. 기준은 같은 타원 영역에서 31,417개 방향을 실제 RGL로 추적해 얻은 첫 교차의 최소·최대 거리 및 표면이다. 부분 가림은 앞면 10 m, 후면 12 m로 동일 entity 안에서도 깊이를 구분했다. 각 예산에서 양 경로가 실제 제출한 광선 수도 조건별로 일치했다. [품질 결과](DivergenceComparison_2026-11-14/quality-summary.json)

| 보조 광선 한도 | EllipticalCone FIRST / LAST 표면 일치 | FrustumMask FIRST / LAST 표면 일치 |
| ---: | ---: | ---: |
| 1 | 6/6 · 3/6 | 6/6 · 2/6 |
| 8 | 6/6 · 4/6 | 6/6 · 3/6 |
| 57 | 6/6 · 4/6 | 6/6 · 3/6 |

- **경사면:** 한도 57에서 양쪽 모두 올바른 표면을 맞혔다. EllipticalCone은 네 조건의 FIRST/LAST 거리에서 기록 정밀도 내로 기준과 일치했다. FrustumMask 거리 오차는 7.35–35.34 mm였다.
- **가로가 넓은 부분 가림:** 한도 57에서 EllipticalCone은 두 장면의 LAST 모두 후면을 반환했다. FrustumMask는 앞뒤가 같은 entity인 장면에서 후면을 반환했다.
- **세로가 넓은 부분 가림:** 양쪽 모두 두 장면의 LAST에서 약 2 m 가까운 앞면을 반환했다. 한도 8과 57의 실제 제출 수가 같았으므로 한도만 높여서는 추가 방향이 생기지 않았다.
- **동일 조건의 거리 오차:** 한도 57에서 양 경로가 모두 올바른 표면을 선택한 9조건의 평균 절대 오차는 타원 0.00 mm, 마스크 9.41 mm였다. 표면이 틀린 약 2 m 오류는 표의 표면 일치에 반영한다. 직접 Native는 이 fixture의 12/12 표면을 맞혔으며 동일 CPU 광선 예산으로 평가한 경로는 아니다.

## 데이터의 타당성과 채택 범위

| 평가 항목 | 근거와 해석 |
| --- | --- |
| 비교 통제 | 같은 바이너리·맵·공통 마스크와 새 World·실행 순서 교차를 사용했다. 유휴 미달 세 시도는 제외했고, 유효 실행의 시작 GPU 평균은 0%, 측정 중 시스템 GPU 평균은 2.00–2.41%였다. 원본 ROS 2 수신과 배치 회계도 통과했다. |
| 반복성과 변동 | 전체 평균과 후보 구성은 타원이 세 쌍 모두 낮았고, p95는 두 번째 쌍에서 마스크가 0.33 ms 낮았다. 독립 반복은 경로당 3회다. 배치 896개·897개를 독립 반복으로 취급하거나 시스템 CPU·스케줄 차이를 모두 알고리즘에 귀속할 수 없다. |
| 품질 기준 | 고밀도 참조는 실제 가시 표면을 찾는 이산 샘플 근사다. 0.00 mm는 기록 정밀도에서의 결과다. 세 고정 장면을 예산별로 반복했으며, 각 예산의 12조건은 같은 형상을 재사용한다. 실센서 파형·반사 강도·측정 잡음까지 확인하려면 별도 자료가 필요하다. |
| 병목 해석 | 두 경로의 RGL 요청~회수 시간은 거의 같았고, 가장 일관되게 줄어든 구간은 CPU 후보 구성이다. 타원 전용 최적화 실험에서는 외접 평면 기각을 켜면 `FindTarget` 진입이 약 18.1만에서 7.7만으로 줄었고, 깊이 분류를 더한 `leaf-depth`와 `all`의 후보 구성은 모두 약 8.80 ms였다. 이 계측은 이번 경로 비교와 별도로 해석한다. [모드별 최적화 기록](../PhysicalModels/divergence/stage-records/DVG-MESH-CONE-MODES-01.md) |

FIRST/LAST가 목표인 실험에서는 EllipticalCone을 우선 비교 후보로 두고 FrustumMask를 대조 경로로 유지한다. 실제 채택 판단에는 좁은 수평각에서 후면 조준 후보를 확보하는지, 중심 miss 및 중심 hit 밖의 entity까지 탐색할 때 커버리지와 전체 p95가 어떻게 달라지는지 확인이 필요하다. Noise ON과 LAST의 성능 계측 및 실센서 비교는 후속 검증 범위다. [후속 자료 조사와 우선순위별 설계](DIVERGENCE_MESH_NEXT_OPTIMIZATION_2026-11-14.md)
