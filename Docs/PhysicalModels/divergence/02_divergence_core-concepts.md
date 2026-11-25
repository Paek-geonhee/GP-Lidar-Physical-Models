# Divergence 핵심 개념 요약

`-RGLBeamSkipCenter`에서 Worker는 CPU 각도 노이즈가 반영된 원점·기저와 센서별 전각·범위로 장면 스냅샷을 검색한다. 가시 영역의 FIRST/LAST 극점이 원래 축에 있고 그 방향이 첫 표면을 맞히면 원래 pose와 중심 sample 0을 사용한다. 축 밖 극점은 확인 sample 1, 발산 OFF·영각·예산 0은 원래 pose와 sample 0이다. 가시 후보가 없는 활성 빔은 제출을 생략한다. 모든 확인·원래 광선의 단일 배열을 공유 RGL FIRST 그래프에 제출하고 원본 인덱스와 불변 sidecar로 센서·광선·sample을 복원한다. 표적 메타데이터와 실제 교차 XYZ를 별도로 유지하며, 선택된 sample 키를 기존 노이즈 후처리로 전달한다. [공통 데이터·수명 계약](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)

교차 결과 복원 시 RGL ray index가 제출한 요청을 유일하게 가리키는지 확인한다. 검사가 끝나면 target mesh 경로의 문자열 버퍼를 결과로 이전할 수 있다. 후보와 실제 교차의 귀속 및 선택 결과의 경로 소유권은 보존한다. [메타데이터 수명 회귀](stage-records/DVG-QUERY-PATH-MOVE.md)

입력 배열과 그래프의 저장 공간을 다시 쓸 때 중심 결과·광선 키·선택된 표적은 별도로 소유한다. 병렬 탐색에서 후보 면의 저장 공간은 작업 묶음마다 분리하고 한 빔이 끝날 때 논리적 길이를 지운다. 이 변경은 중심 miss·가림·FIRST/LAST 판정과 단계별 통합 제출을 보존한다. 소유권과 회귀 조건 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BUFFER_REUSE_CROSS_2026-11-22.md`)

월드 BVH의 표면적 기준 분할은 순회 순서만 바꾸고 원본 엔티티·삼각형 번호를 보존한다. 축별 상자 검사에서 각 축 반경은 최대 축방향 깊이와 해당 축 타원 반경의 곱으로 상한을 잡는다. 잎에서는 기존 타원·삼각형 및 가림 검사를 수행한다. FIRST/LAST 동률은 sample index 오름차순에서 각각 처음과 마지막을 선택한다. 실제 출력은 원본 RGL 교차점이다. 100 ms 안정화 비교 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_100MS_STABILITY_2026-11-22.md`)

2026-11-22 [구현]. GPU는 캡처 전체 센서의 빔과 위치·방향 스냅샷을 입력받아 빔별로 빈 후보, 유일한 후보 삼각형, CPU 정밀 탐색 필요 중 하나를 반환한다. 투영 사각형이 삼각형에 완전히 포함되고 그 삼각형 전체가 다른 후보보다 엄격히 가까운 경우에도 하나의 후보를 반환할 수 있다. 거리 정책과 앞면 여부는 CPU 참조가 확정하고, XYZ는 통합 RGL의 실제 교차에서 회수한다. 좌표·보수적 기각·수명 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_BATCH_OPTIMIZATION_2026-11-22.md`)

전체 빔 CPU 참조의 FIRST/LAST 승자는 센서 원점에서 조준점을 향하는 선분이 원래 앞면을 먼저 맞을 때 갱신한다. 더 앞의 불투명 면은 차폐하며 센서 원점과 조준점 사이의 검사는 노이즈 후처리 전에 이뤄진다. 가장자리에서 같은 가시 조각의 안쪽으로 옮겼다면 그 방향도 검사한다. 월드 삼각형 인덱스의 소유권은 World·장면 세대에 있으며 워커는 캡처의 불변 참조를 보유한다. 깊이 경계로 표적의 조준을 생략한 면도 다른 표적을 가릴 수 있다. 충돌 빔 재현·정확도·거리 경계 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_BATCH_OPTIMIZATION_2026-11-22.md`)

2026-11-21 [구현]. 참조 경로는 센서와 차폐 삼각형의 세 변이 만드는 평면 및 차폐면의 뒤쪽을 이용해 후보 표면에서 가려진 조각을 뺀다. 실제 RGL 재교차와 XYZ 앞면 판정은 통합 단계에서 수행한다. [좌표·선택·제출 계약](stage-records/DVG-BEAM-VISIBILITY-CPU-01.md)

**중심 독립 경로 [계획].** 장면 내 삼각형과 빔이 겹치는 영역, 그중 가려지지 않은 영역, RGL의 실제 첫 교차를 따로 기록한다. 한 센서의 중심 miss도 장면 탐색을 생략하는 조건이 될 수 없다. 센서별 방향은 같은 교차 단계의 단일 배열·공유 그래프로 모으며, 레거시 EC와 새 경로의 설정값 및 실험 기록을 구별한다. 기하·통합·수명 계약 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_VOLUME_SURFACE_SELECTION_2026-11-21.md`)

활성 EC에서 앞면의 기준은 원 광선 중심축이 아니라 해당 샘플의 실제 진행 방향이다. 기하 법선과 그 방향의 내적이 음수인 표면을 허용하며 반전 인스턴스는 법선 부호를 먼저 바로잡는다. RGL이 회수한 최초 교차가 뒷면이면 그 샘플은 리턴을 내지 않는다. 경계 조준을 삼각형 내부로 옮겨도 모든 출력 XYZ는 실제 교차에서만 얻는다. 좌표 계약과 가림 시험 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/ELLIPTICAL_CONE_PHYSICAL_SURFACE_2026-11-21.md`)

**2026-11-21 히트포인트 판정.** Native 선택 거리의 중심축 XYZ와 Cone의 실제 보조 교차 XYZ를 구분한다. 같은 표적의 가시 표면·정책별 거리 극값을 기준으로 양쪽 모두를 대조하며, 후면과 앞면이 같은 엔티티이면 깊이도 확인한다. 광선 배치·표면별 결과 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/ELLIPTICAL_CONE_NATIVE_RETURN_ACCURACY_2026-11-21.md`)

**현재 구현 경계 (2026-11-21).** 11월 17일 기준선의 기본 VisibleSurface를 복원했다. 아래 빔 묶음, 세대별 표면 경계, 거리·블로커 재사용 및 방문 순서 변경은 회수한 실험 설계다. 적용 경로와 종료 결정 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_CLOSEOUT_2026-11-21.md`)

## VisibleSurface 빔 묶음과 세대별 표면 경계 [구현·검증]

Angular-ray 적용 뒤 각 빔의 cm 단위 원점·기저와 유효 near/far, 수평·수직 전각에서 프러스텀을 만든다. 같은 캡처의 최대 4개 빔으로 BVH 경계를 방문하면서 빔별 평면 비트와 mesh leaf 순서를 보존한다. 가림 뒤 재조준은 원래 BVH의 전위 순서와 로컬 경계를 그대로 재사용하고 메시·표면별 멤버십으로 탐색량을 줄인다. 인덱스는 캡처의 현 세대와 일치해야 하며 출력은 기존 보조 sample ID와 실제 RGL 리턴이다. [수명·오류 대체·계측](stage-records/DVG-MESH-SEARCH-REUSE-01.md)

## VisibleSurface 거리 경계와 블로커 광선 계수 [구현·측정]

거리 경계는 실제 중심 hit가 있는 초기 탐색에서만 적용한다. 메시 로컬 AABB에 절대 축 스케일을 적용하고, FIRST/LAST에 맞는 거리 상·하한을 cm 단위의 중심 거리와 비교한다. 인증되지 않은 변환·삼각형과 중심 miss는 기존 탐색으로 처리한다. 블로커 재사용은 월드·로컬 slab의 축별 계수와 메시 로컬 삼각형의 광선 투영 계수를 해당 광선 안에서만 공유한다. 두 옵션은 보조 sample 식별자와 RGL 반환 필드, 단계별 중심·보조 공유 제출을 보존한다. [보수 조건·기능 검증](stage-records/DVG-MESH-BOUNDS-BLOCKER-01.md)

## VisibleSurface 후보 준비 세부 구간 [구현·측정]

초기 탐색은 외접 프러스텀과 조준·shortlist를 포함한다. 가시성 구간은 가장 가까운 블로커와 차폐 뒤의 재조준을 따로 계측한다. 작업별 경과 시간 합과 배치 병렬 경과에는 다른 시간 경계가 적용된다. 실험 플래그는 같은 프러스텀 계수 또는 대상 표면이 없는 노드의 기각만 적용하며 센서별 메타데이터·Scene 세대·기존 기하 선택과 단계별 공유 query·통합 발행을 유지한다. [입출력과 검증](stage-records/DVG-MESH-CANDIDATE-COST-01.md)

## 2026-11-21 현재 검증 범위 [검증·측정]

단계별 전체 센서의 공통 중심/보조 query와 최종 점군 확보 후 분할·발행 1회 계약을 유지했다. 소스 88파일·DLL·맵이 이전 게이트와 일치하는 바이너리에서 새 기하 32조건·4센서 원본 144개, 오류·pending 종료와 28개 회귀를 확인했다. 12회 성능 완료 배치의 원본 기대 메시지는 22,100/22,100개였다.

방문 순서 변경은 평균과 가림·재조준 누적을 줄였지만 한 쌍의 p95 비악화 조건을 통과하지 못해 기본 OFF다. 이 효과를 후보 탐색 전체를 제거했거나 CUDA 첫 커널이 개선된 결과로 표현하지 않는다. 실제 NullRHI PIE 4→10센서의 현재 통합 CPU OFF/ON을 RViz2 원본 직접 구독·32 live 프레임으로 확인했다. 전체 3실행 경로·모든 모듈 검증은 별도이며, 11월 20일 성능은 경합 가능성이 있는 잠정 자료로 분리한다. 측정·시각 자료·남은 범위 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_REVALIDATION_2026-11-21.md`)

## 2026-11-20 후속 최적화의 검증 경계 [구현·측정]

VisibleSurface의 보조 한도 0~1, 중심 miss·다른 entity 검색, 실제 RGL hit와 조준점 구분, capture별 불변 Scene과 단계별 공통 제출을 보존한다. 내부 가림 profile을 CSV로 전달하고 entity BVH 구축과 병렬 묶음 비용을 나눠 측정했다. 같은 경로의 출력 보존 변경에는 선택 리턴·원본 payload 일치와 오류·종료 회귀를 요구하며, EllipticalCone과 VisibleSurface의 서로 다른 표면 선택은 기하 기대값으로 평가한다. 계획 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NEXT_OPTIMIZATION_PLAN_2026-11-20.md`) · 실제 계측·회귀·판정 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_2026-11-20.md`)

`DVG-MESH-VISIBILITY-ORDER-01`은 entity/mesh BVH의 가림 검사 순서만 바꾸는 구현이다. 기존 slab 함수의 보수적 진입 거리와 갱신되는 가장 가까운 blocker 거리를 사용하고, 같은 거리의 entity·triangle 우선순위를 보존한다. 비정규화 local 방향의 ray parameter도 유지한다. `-RGLDvgVisibleNearFirst` 기본 OFF와 ON을 같은 바이너리에서 검증·측정한다. 빔 후보 탐색과 실제 RGL 제출은 공통 경로를 사용한다.

실제 기하 32조건과 고정 4센서 원본 152개가 OFF/ON에서 일치했다. 세 쌍 모두 평균·p95가 감소했지만 최초 반복군의 관측 최대는 254.15→298.94 ms로 증가했다. 같은 seed의 추가 역순 쌍도 평균 감소를 보였으나 부하 차이가 남아 기본 OFF를 유지한다. 전체 목표와 동일 예산·FIRST·시각/실센서 검증은 별도다.

## 소수 보조 광선을 위한 메쉬 표면 선택

[구현] 별도 `VisibleSurface` 경로에서 보조 광선 양의 설정값을 유효 상한 1로 제한한다. 활성 capture의 Worker가 entity BVH를 구성해 후보 작업에서 공유하며 mesh-local BVH는 기존 Scene cache를 사용한다. 연결·공면·동일 section 삼각형의 표면 ID는 새 경로가 처음 필요로 할 때 mesh cache에 준비한다. 중심 거리 대비 1 mm를 넘는 정책상 개선이 있는 방향을 선별하며, 중심 miss는 유효 후보 전부를 비교한다. 한 기준 광선의 CPU 가시성 검사는 4회까지로 제한한다. Scene BVH refit 재사용과 여러 차폐 표면의 완전한 가시 영역 계산은 설계상 후속 후보이다. [구현과 테스트 기록](stage-records/DVG-MESH-SURFACE-01.md)

[구현] 가림 우회는 연결된 차폐 표면의 메쉬 로컬 경계 상자를 빔 평면에 투영해 얻은 외곽을 우선 사용한다. 외곽 밖에서 후보를 찾기 어려우면 실제로 가린 삼각형의 변을 사용한다. 경계 상자는 재조준의 힌트이며 가시성은 CPU 선분 검사와 실제 RGL 교차로 확인한다. RGL pose 양자화에서 모서리 교차가 빠지는 경계를 줄이기 위해 목표 삼각형 내부 쪽으로 정점을 최대 0.2 mm 이동한 영역을 먼저 검사한다. 가시 후보를 얻지 못하면 초기 탐색에서 원래 삼각형도 확인한다.

[계획] 중심 광선의 교차를 기준 후보로 사용한다. 같은 capture의 빔 영역과 거리 범위 안에서 메쉬 삼각형을 찾고, 빔과 겹치는 위치와 센서 방향에 대한 표면 법선을 평가한다. 법선과 입사각은 조준 후보를 좁히는 기하 정보로 사용한다. 가림과 양면 표면의 처리 기준은 RGL 실제 교차와 비교해 정한다. 중심 광선이 빗나가거나 다른 물체가 빔에 걸치는 경우에는 중심 교차 물체만 검색하는 현재 경로의 범위를 별도로 검증한다.

FIRST는 가까운 표면, LAST는 먼 표면을 CPU에서 우선한다. 위치·법선이 비슷한 인접 삼각형이 같은 표면을 나타내는 경우를 고려해 그 표면의 조준점 하나를 선택한다. 중심 교차를 대체할 만한 후보가 없으면 보조 광선을 추가하지 않는다. 추가 후보가 있으면 첫 설계 비교에서는 선택한 한 방향만 재추적한다. RGL이 반환한 실제 첫 교차와 거리·강도를 같은 원 광선에 연결하고, 중심과 보조의 실제 hit에서 리턴을 정한다. 보조 광선이 앞 표면에 막혔을 때 차순위 방향까지 재시도할지와 그 상한은 미결정이다.

FIRST/LAST의 최종 순위는 실제 교차 거리로 정하고 선택된 교차의 실제 강도를 보존한다. STRONGEST에서는 실제 강도가 비교 기준이다. 위치·법선으로 고른 후보 하나의 실제 강도만으로는 검사하지 않은 표면의 강도까지 비교할 수 없으므로 소수 광선에서의 강도 후보 선정과 검증은 별도 설계 항목으로 둔다.

### 1차 설계 범위와 데이터 계약 [계획]

- 지원 범위는 센서별 발산이 켜진 단일 FIRST/LAST다. **기준 광선당 추가 GPU 광선은 0개 또는 1개**로 제한한다. 삼각형·표면 탐색 및 CPU 가시성 검사 횟수는 GPU 제출 수와 독립적으로 관리한다. 발산 Off와 운영 기본값은 기존 경로를 기준으로 검증한다.
- 입력은 Angular-ray 적용이 끝난 센서 원점·광선 기저, 수평·수직 전각, 검색 거리, 리턴 정책, 중심 RGL 결과, 같은 capture의 불변 Scene snapshot이다. Worker는 snapshot의 entity transform과 mesh-local BVH를 읽는다. Game Thread가 UObject·LOD0·transform을 수집하며 기존 native Scene 수명·잠금 계약을 사용한다. 중심 miss에서도 빔 후보 검색은 가능해야 한다.
- 월드/메쉬 입력 좌표는 UE cm, 기하 계산의 거리 제한도 같은 단위로 변환한다. RGL 요청과 회수에는 기존 좌표 변환과 m를 사용한다. 원점 `O`, 정규직교 빔 기저에 대한 좌표 `(x,y,z)`, 전각의 절반에 대한 `a=tan(H/2), b=tan(V/2)`를 쓴다. 실제 원뿔 조건은 `z>0`이고 `(x/a)^2+(y/b)^2≤z^2`다. 리턴 후보의 거리는 축 깊이 `z`와 구분해 `|P−O|`로 비교한다.
- CPU 조준점에는 의도한 entity·mesh 세대·표면/삼각형 ID, 3D 점, 센서 기준 방향, 예상 거리, 기하 선택 사유를 기록한다. 실제 RGL hit에는 별도 entity·XYZ·거리·강도·유효성을 기록한다. `RGL_FIELD_RAY_IDX_U32`로 capture별 불변 sidecar를 복원하고 원 ray·sample을 연결한다. 중심 sample 0, 추가 sample 1이다. 유효한 ray index·식별자를 복원할 수 없으면 기존 capture 실패 계약을 적용한다.

### CPU에서 확인할 표면과 가시성

1. **빔과 겹치는 물체 검색.** Scene snapshot의 mesh root bounds를 월드 좌표로 변환한다. 소형 fixture에서는 entity bounds 전수 검사로 대조하고, 10센서 경로에서는 같은 Scene snapshot에서 공유하는 entity BVH를 사용한다. 이후 기존 mesh-local BVH를 순회한다. 센서·광선마다 Scene BVH를 다시 만들지 않는다. 등록·해제·메쉬 변경은 구조 갱신, transform 변경은 경계 갱신 대상으로 분리하고 snapshot 세대와 맞춘다. 중심 교차 entity는 우선 방문할 수 있지만 다른 entity를 검색에서 제외하는 조건으로 삼지 않는다. [현재 Scene snapshot](../../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLSceneSubsystem.cpp#L304)
2. **삼각형 기각과 입사 조건.** FrustumMask의 **외접** 평면으로 빔 바깥 노드를 보수적으로 기각한다. RGL 거리의 보수적인 축 깊이 구간은 `[rMin/sqrt(1+max(a,b)^2), rMax]`로 둔다. 후보 점의 실제 거리는 별도로 확인한다. 삼각형의 기하 법선은 같은 좌표계의 변환된 정점에서 구한다. 입사 방향 `d=normalize(P−O)`에 대해 `dot(n, -d)`를 계산한다. 퇴화 삼각형은 제외한다. 뒤쪽 면을 만나는 방향이나 스치는 방향은 진단에 남기며, RGL과 단면 교차 규칙이 일치한다고 확인한 표면에만 방향 기반 기각을 허용한다. 법선은 가시성·강도에 관한 보조 정보다.
3. **표면 단위로 후보 모으기.** mesh cache를 만들 때 공유 변으로 연결되고 공면으로 판정된 삼각형에 같은 표면 ID를 부여하는 방안을 사용한다. 원본 인덱스·section 경계를 확인할 수 있는 범위에서만 결합한다. 연결되지 않은 면, 깊이가 다른 면, 다른 entity 및 확인된 재질 경계는 분리한다. 삼각분할이 다른 시험에서는 ID 자체 대신 해당 점이 놓인 기하 표면과 거리를 비교한다. 그룹은 후보 정리에 사용하며 실제 교차용 원래 삼각형·틈·구멍은 보존한다. 면 그룹에는 거리 극점과 빔 안쪽의 대체 조준점을 남길 수 있다.
4. **정책 우선 조준점 만들기.** EllipticalCone의 삼각형 교차를 재사용해 FIRST의 가까운 쪽, LAST의 먼 쪽 조준점 초안을 얻는다. 기존 `FindTarget`의 반환점은 검사한 기하 후보 중 극값이므로 연속 표면의 실제 가시 거리 극값은 검증 대상으로 둔다. 조준점은 삼각형 표면, 원뿔, 실제 거리 제한을 모두 통과해야 한다. 경계에서 수치 여유가 있는 대체점은 빔 정규화 좌표의 중심에 가까운 점이나 차폐 윤곽 밖의 점에서 찾는다. 거리가 같은 후보는 빔/차폐 경계 여유, 입사각, 안정적인 표면·좌표 순서로 고정한다. CPU 후보 순위와 최종 RGL 리턴 동률 규칙을 구분한다.
5. **선택한 방향의 가림 확인.** 원점에서 조준점 바로 앞까지 기존 mesh-local BVH를 사용하는 제한된 CPU 선분 교차를 수행한다. geometry가 완전하고 수치 경계가 확실한 구간에서 앞 표면과 교차하면 그 방향을 가려진 것으로 분류한다. 후보점 자체와 일치하는 교차는 가림으로 세지 않는다. 교차 구간 시작점과 표면의 양면 여부는 RGL range 계약·fixture로 대조한다. 현재 Scene에서 native에만 등록되고 CPU topology가 없는 물체를 잠재 차폐자로 검출하면 `불확실`로 분류한다. CPU의 가림 판정 범위는 검사한 방향이다.
6. **부분 가림에서 같은 표면의 다른 방향 찾기.** 차폐 표면이 확인되면 블로커와 목표 표면을 정규화 빔 평면 `(x/(za), y/(zb))`에 투영한다. 가까운 차폐 부분이 덮는 영역 밖과 목표 표면의 교집합에서 다음 조준 방향을 만든다. 초기 구현에서는 확실히 앞선 블로커 삼각형의 투영 변 바깥으로 작은 수치 여유를 둔 영역만 검사한다. 후보 방향을 원래 목표 삼각형 평면과 다시 교차시키고 빔·거리·가림을 재확인한다. 여러 블로커, 앞뒤 순서가 교차하는 표면, 거의 접하는 경우에는 같은 단순 차집합으로 면 전체를 탈락시키지 않고 CPU 검사 예산 내에서 `불확실`로 기록한다. 완전한 투영 영역 분할은 복잡한 장면의 기준 또는 후속 대안이다.

초기 비교 설정은 **CPU 가시성 검사 4회 이내, 추가 GPU 광선 1개 이내**다. CPU 한도에는 차폐 윤곽에서 만든 대체 방향 검사도 포함한다. 시작 후보는 정책 점수가 좋은 표면 위주로 모으되, 한 표면의 삼각형이 다른 표면의 검사 기회를 모두 차지하지 않게 한다. 검사는 FIRST/LAST 거리 우선순위로 진행하며 재조준점은 계산된 거리로 다시 비교한다. 초기 성능 튜닝은 진단에서 CPU 한도 1·2·4의 품질과 비용을 비교한다. 4는 검증용 출발값이며 운영 기본값이나 정확성 보장이 아니다. 방문 노드·삼각형 수는 별도 계측한다. 거리 가지치기를 추가하면 AABB에 대한 거리의 보수적 하한/상한으로만 가지치기한다. 현재의 중심 실제 교차나 CPU에서 확인한 후보가 그 경계를 엄격하게 앞설 때만 적용하고, 가림이 남은 미확인 조준점만으로는 검색을 종료하지 않는다.

### RGL 제출과 실제 리턴 확정

| CPU 판정 | 보조 광선 제출 | 실제 결과 처리 |
| --- | --- | --- |
| 발산 Off, 또는 중심 결과를 개선할 후보 방향이 없음 | 0개 | 기존 중심 hit/miss를 유지한다. |
| CPU에서 가시적인 유효 후보 방향 확보, 중심 miss 또는 정책 개선 가능 | 1개 | 원래 센서 원점에서 해당 방향으로 제출한다. |
| 검사 예산 소진·가림 불확실·모든 조준점 차폐 | 기본 비교는 0개 | 정상 중심 결과가 있으면 유지하고, 없으면 miss로 남긴다. 미해결 사유를 기록한다. |
| 요청/결과 식별자 불일치, 잘못된 snapshot 세대나 비유한 필수 결과 | 유효 리턴으로 사용하지 않음 | 기존 capture 오류와 정상 miss를 구분한다. |

선택한 방향은 capture의 보조 광선 배열에 모아 RGL의 추가 교차 호출을 최대 한 번 수행한다. 배열이 비면 추가 호출을 건너뛴다. RGL은 각 방향에서 처음 만난 실제 hit와 강도를 반환한다. CPU가 의도한 표면과 실제 hit가 달라도 실제 hit가 정상이고 정책상 더 적합하면 최종 후보가 될 수 있다. 이 경우 조준 일치 실패와 최종 리턴 결과를 별개로 기록한다. 강도는 선택한 실제 hit에서 가져오며 CPU 입사각을 강도 값으로 발행하지 않는다. 고정 강도/텍스처 등 RGL 강도 설정은 대조 경로와 일치시킨다. 이후 Noise 후처리·센서 좌표 변환·ROS 2 발행은 공통 경계를 따른다.

구현 연결은 Scene snapshot과 조준 계산, RGL 제출을 분리한다. Scene snapshot에는 불변 entity bounds와 mesh별 표면 그룹을 준비한다. Worker는 기준 광선 하나당 선택한 조준점 최대 하나를 공통 요청 배열에 넘긴다. 기존 비교 경로의 설정과 분리해 새 경로를 선택하며, 요청 사전 할당과 worst-case 한도 계산에도 이 경로의 유효 보조 상한 1을 사용한다.

STRONGEST는 실제 강도 관측이 있는 후보의 순위만 확정할 수 있다. CPU에서 법선·재질 등으로 강한 후보를 예약하는 안은 별도 실험으로 두고, 얇고 강한 표면과 넓고 약한 표면의 교차 fixture로 비교한다. 단일 보조 광선의 관측 우위를 전체 빔의 강도 우위로 판정하지 않는다. Dual return과 차순위 GPU 재시도는 초기 범위 밖이다.

### 재사용 경계

| 구성 | 판단과 근거 |
| --- | --- |
| FrustumMask | 월드/로컬 평면 변환과 마스크 순회를 **외접 broad phase**에 재사용한다. 기존 FrustumMask 독립 경로는 내접 16각형을 써 타원 경계의 일부가 잘리므로 새 검색에 그대로 연결하지 않는다. 기존 정점 평균은 조준 품질과 비용의 대조로 사용한다. [평면 구현](../../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLMeshFrustumMask.cpp) |
| EllipticalCone | 외접 기각 뒤 후보 삼각형의 **정밀 겹침·거리 조준점 계산**에 재사용한다. 전체 기존 경로는 중심 entity 제한·가시성 부재·삼각형당 조준 제출 구조가 있어 표면 선택 및 제출은 별도로 연결한다. [원뿔 교차 구현](../../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLEllipticalConeIntersection.cpp) |
| 제한된 CPU 선분 교차 | 현재 두 방식에 없는 기능이다. 새 외부 엔진을 설치하기 전에 기존 BVH 경계와 Woop 등 방식의 안정적인 삼각형 교차를 조합해 독립 기능 fixture에서 확인한다. 가려짐을 판정할 geometry 스냅샷의 범위·CPU 검사 비용을 함께 기록한다. [알고리즘 근거와 검증 계획](01_divergence_research-plan.md#표면-선택-알고리즘과-검증-계획) |

EllipticalCone `all`의 LAST 단일 순회와 센서별 배치 발행에서 `-RGLDvgLastPublisherDirectWait`는 ROS 2 발행 노드에 결과 크기 조회를 건다. 고정 RGL에서 이 호출은 노드 CPU 실행과 CUDA 이벤트 완료를 기다리므로 완료용 XYZ Yield 없이도 발행 완료 경계를 보존한다. 수락한 센서 그래프의 완료를 모두 확인한 뒤 공통 Scene 잠금과 포인트 버퍼를 놓는다. PointCloud2 포맷과 frame·topic·QoS는 동일한 발행 노드 설정을 사용한다.

EllipticalCone `all`의 단일 LAST는 최대 교차 거리를 선택한다. 유효 hit의 최대 거리가 같으면 가장 큰 sample index를 선택하며 강도는 동률 판정에 쓰지 않는다. `-RGLDvgLastSelection`은 sample index 오름차순의 기존 검증 이후, 거리가 현재 최댓값 이상이면 선택을 갱신한다. 모든 hit의 거리와 authoritative intensity 유효성, 중복 key·중심 sample 검사 및 실제 hit의 좌표와 slot 0 계약을 유지한다. Native 호환과 다른 리턴 정책은 기존 선택 경로를 사용한다.

2026-11-08 문서 정리: 현재 주력 FrustumMask의 BVH 평면 마스킹, clipping 조기 판정, 64 ray 병렬화, 발행 대기 분리, 구조체 키·FIRST 선택의 역할과 검증 결과는 구현·최적화 정리 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_OPTIMIZATION_SUMMARY_2026-11-08.md`)를 따른다. 새로운 계산·좌표·식별자 계약을 추가한 문서는 아니다.

## 주력 알고리즘과 비교 기준선 — 2026-11-03 [계획·사용자 결정]

1번 고정 링 CPU 모방안은 추가 개선을 중단하고 비교 기준선으로 보존한다. 2번 메쉬 기반 적응형 표적 생성을 주력 개선 대상으로 삼는다. 이 결정은 개발 우선순위 변경이며 데이터·좌표·스레드·리턴 계약이나 기존 완료 기준의 변경이 아니다. 과거의 후보 우선순위 제안보다 이 결정을 우선한다.

2번의 메쉬 표적은 교차 후보를 제안하는 좌표이며 실제 hit는 추가 RGL raytrace로 확인한다. 개선은 BVH/footprint 기각·clipping 비용과 중심 miss·다른 entity·삼각분할 의존성을 함께 다룬다. Native 일치도는 호환성 비교로, 기하 fixture의 후보 coverage는 품질 비교로 구분하고, 새로운 알고리즘이라는 이유만으로 물리적 우위를 주장하지 않는다.

같은 조건에서 후보 품질과 전체 처리비용을 비교해 진척을 판단한다. 개선이 정체되거나 coverage 보완 비용이 성능 이득을 상쇄하면 다른 후보를 재검토한다. 구체적인 실험 범위·예산·전환 판정은 후속 실행 전에 고정하며, 이번 결정으로 새 구현이나 시험을 수행한 것으로 기록하지 않는다. [계획과 전환 조건](01_divergence_research-plan.md#개발-우선순위-전환--2026-11-03-계획사용자-결정).

2026-11-06 자료 조사에서는 `빔과 겹치는 삼각형`, `삼각형 위의 조준점`, `RGL이 반환한 실제 교차점`을 구분한다. FIRST/LAST의 조준 순위에는 거리와 가림 가능성을 반영하고, 최종 리턴은 실제 교차 후보에서 고른다. 타원 원뿔 교차·각도 투영·BVH 기각 방법과 검증 범위는 문헌 요약 §0에 기록했다. [2번안 자료 조사](03_divergence_literature-summary.md).

[구현·부분 검증] 마스크 경로는 기존 16각형의 plane 순서와 정점 평균 목표점을 재사용한다. 타원 원뿔 경로는 후보점을 센서 원점으로부터의 거리로 순위화하고 실제 closest hit를 회수한다. 지원 리턴은 FIRST/LAST이며, 현재 타원 원뿔 경로의 탐색 entity는 중심 hit에 한정된다. [계산과 검증 경계](stage-records/DVG-MESH-CONE-01.md).

[검증] 타원 원뿔 모드의 측면 분류는 빔 좌표에서 세 정점이 같은 외접 평면의 바깥일 때만 삼각형을 기각한다. 축 깊이 분류는 기존 near/far 절단 평면을 쓰며, 전방 볼록 원뿔 내부에 두 끝점이 충분히 들어간 모서리에서는 측면 근 풀이를 생략할 수 있다. 여덟 모드에서 기존 기하 fixture와 실제 교차·고정 원본 출력이 일치했다. [모드와 입력·출력](stage-records/DVG-MESH-CONE-MODES-01.md)

## 고정 링 pattern 재사용 계약 — 2026-11-01

[측정·한정 검증] capture-local H/V key별 factory pattern은 raw float DX/DY/DZ를 저장하고 원 ray마다 기존 float FMA 순서로 basis를 적용한다. 센서 pose·원점·sample 식별자는 공유하지 않는다. 고정 링 전용 capture만 adaptive SampleLookup을 생략하며 다른 방법은 유지한다. zero/off·Native 대응·host/GPU 경계는 바꾸지 않는다. [검증·한계](stage-records/DVG-NATIVE-OPT-01.md).


기능14/14·4센서 readiness 후 두 World의 유효1회를 측정했다. 전후 수치·검증·남은 한계 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NATIVE_OPT_2026-11-01.md`).

## GPU 서비스 구간과 CPU 분할 — 2026-11-01

[측정·한정 검증] query의 graph_run 직전부터 마지막 field copy까지를 사용자 정의 GPU 서비스 경과 시간으로 측정한다. 입력·graph 구성과 sample metadata 매핑은 해당 구간 밖 CPU 경과 시간으로 분리한다. 후보 생성/선택은 CPU, graph 파괴는 별도다. 발행의 graph_run→completion 구간은 native CPU 작업도 포함하므로 발행 native 서비스로 구분한다. ms·monotonic clock·원 capture/sample 식별자를 유지하며 kernel busy 시간이나 외부 subscriber latency로 해석하지 않는다. [계약·단일 반복 조건](stage-records/DVG-SERVICE-TIMING.md).

새 단일 반복 결과·계측 경계·원시 자료 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_SERVICE_TIMING_2026-11-01.md`). 이전 성능·coverage 미달 및 전체 모듈 미완료는 유지한다.

## 동일 입력 응답 검증 경계 — 2026-11-01 [구현·부분 검증]

[DVG-COLOCATED-04](stage-records/DVG-COLOCATED-04.md)의 실제4센서는 같은 pose·원 ray와 Noise OFF를 유지하고 전각만 달리한다. 동일 원 ray에서 FIRST/LAST가 자기 실제 교차 후보의 최소/최대 거리를 선택하는지 검사하고, Off의 동일 경로 FIRST/LAST·반복 exact와 경로 간 Native 허용오차를 구분한다. 전체point 수가 같아도 선택한10m/20m 표면이 다르므로 원 ray별 거리 분류로 시각화한다. 기존 알고리즘·좌표·metadata 계약을 변경하지 않는다. 메쉬의 후보 coverage와 전체 live gate는 별도이며 구현 완료로 승격하지 않는다.

## 고정 RGL을 CPU에서 단순 모방하는 설계 자료 [계획] — 2026-11-01

source 확인 사실은 짝 문서의 「고정 RGL source·플러그인 교차 조사」를 따른다. 아래는 구현되지 않은 비교용 reference 설계다. mesh-guided·Δ refinement 후보를 대체하는 최종 채택안이 아니라 고도화 효과를 대조할 기하 기준선이다. source 정적 확인을 물리/성능 검증으로 승격하지 않는다.

### 원 ray 하나의 native sample 생성식

RGL ray pose의 forward는 local +Z다. CPU H/V는 전각 radians로 변환하고 아래 식을 쓴다. UE 센서의 +X forward에 그대로 Rx/Ry를 적용하면 다르므로 기존 FRGLRuntimeRays::Pose의 beam basis 변환 뒤 RGL pose에서 계산하거나 동등한 켤레 변환을 사용해야 한다.

```text
emit(basePose, sample=0)
if H == 0 and V == 0: return      # zero identity는 center 하나
require H > 0 and V > 0         # native-compatible reference의 domain
for layer in 0..2:                # outer -> inner
    scale = 1 - layer / 3.0      # 1, 2/3, 1/3
    for vertex in 0..18:
        phi = 2*pi*vertex/19
        h = (H/2) * scale * cos(phi)
        v = (V/2) * scale * sin(phi)
        offset = Rx(v) * Ry(h)
        sample = 1 + layer*19 + vertex
        emit(basePose * offset, sample)
```

열벡터 연산 순서에서는 Ry(h)를 먼저, Rx(v)를 나중에 적용한다. RGL 좌표의 local 방향은 `(sin(h), -sin(v)*cos(h), cos(v)*cos(h))` 가 된다. 이는 각도 공간의 ring이며, 임의 거리 평면에서 정확한 기하 타원을 면적 균등 sampling하는 식이 아니다. 기존 `normalize(d + a*tan(H/2)*u + b*tan(V/2)*v)` 제안식과도 유한 각도에서 다르다. native 호환 비교에는 위 rotation 곱을 사용하고 기존 제안식은 별도 project pattern으로 취급한다.

중심 0, 바깥 링 1..19, 중간 링 20..38, 안쪽 링 39..57이며 총 58개다. 이 native-compatible reference에서만 N=57을 고정한다. 운영 CPU 기본 N과 고도화 알고리즘 결정은 S1에 남긴다. native API는 한 축만 0인 입력을 거부하므로 H-only/V-only는 CPU 확장 비교 조건이며 native exact-match domain 밖이다.

### 한 capture를 한 graph로 처리하는 제안

```text
GT: sensor configs/pose/capture key/Scene generation snapshot
Worker: 원 ray의 angular-ray 처리 완료 pose를 입력으로 받음
Worker: 센서별 H/V로 center+57개 pose 및 emitted-index sidecar 생성
common raytrace: divergence=(0,0), native return=FIRST
compact/yield: actual per-sample hit/miss, distance, intensity, ray index 등 회수
CPU: emitted ray index -> original RayKey/sample -> 원 ray별 reducer
출력 정책: actual-hit 좌표 또는 별도 native-center-axis 비교 좌표
후속 noise/intensity stage -> sensor 변환/publish
```

단일 graph batch는 원래 ray 수 B에 대해 총 58B explicit input ray를 제출한다. sidecar에는 StableSensorId, 관리 SensorId, CaptureSequence, original local ray, sample index, 원래 center pose/origin, emitted index를 보존한다. runtime ring/channel ID는 원 ray의 값을 물려받고 layer index로 덮어쓰지 않는다. compact 후 배열 위치로 mapping하지 않는다. miss는 sample 통계와 output compact 결과를 구분하고 잘못된 sidecar index·필수 식별자 누락은 capture 실패로 처리한다.

모든 emitted ray의 native divergence를 꺼야 이중 발산을 피한다. native return을 FIRST로 고정하면 각 sample의 정상 closest-hit을 얻고, 원 ray의 목표 return mode는 별도 sensor snapshot에서 읽는다. Layer/sample pattern 자체에 난수는 없다. 비교 재현성 키는 sample ID와 원 ray/capture ID를 포함하고, seed를 쓰는 다른 후보들과 비교할 때 배치·원래 각도 noise realization을 고정한다.

### Native return reducer와 출력 좌표

First는 유효 sample의 최소 거리, Last는 최대 거리, Strongest는 최대 native intensity다. sample 강도는 native default/texture 신호에 해당 sample의 실제 입사각 영향을 적용한 값이다. CPU 단순 모방은 이 field를 회수해 비교하며 Intensity 계산을 재정의하지 않는다. API/CPU 최종 Strongest 계산·선택 ownership은 기존 S4 handoff에서 확정한다.

정확한 source 호환성에는 단순 정렬 이상의 세부사항이 있다. reducer는 처음 hit한 sample로 first/second/last/strongest/secondStrongest를 모두 초기화하고 엄격한 <, >만 사용한다. 동률은 앞선 sample을 유지하고 distinct 후보가 없거나 초기값이 갱신되지 않는 경우 second/secondStrongest 및 dual slot이 같은 sample을 가리킬 수 있다. sample 순서·초기화까지 옮겨야 source 동작을 모방한다. 일반적인 “서로 다른 두 return” 프로젝트 정책은 이 동작과 다를 수 있으므로 S4에서 별도로 결정하며 원본 source를 임의로 수정했다고 간주하지 않는다.

모든 sample이 miss면 native는 중심 ray의 non-hit 거리를 슬롯들에 기록하고 hit=false로 표시한다. 프로젝트 compact는 이를 output에서 제거한다. 유효 hit 한 개가 있으면 native dual이 같은 실제 후보를 두 slot에 저장할 수 있다. 이것을 서로 다른 두 표면을 발견한 것으로 보고하면 안 된다.

native는 선택 sample의 실제 XYZ를 그대로 출력하지 않는다.

```text
candidateRawXYZ = O_sample + d_selected * u_sample    # divergence=0 explicit query의 실제 교차
nativeStyleXYZ  = O_center + d_selected * u_center    # native saveReturnAsHit 방식
```

실제 교차 후보 raw와 최종 측정 좌표를 나눠 보존해야 한다. nativeStyleXYZ는 거리 축약에 따른 측정 위치이며 mesh 위 실제 hit라는 보장이 없다. 현 프로젝트 계약은 actual candidate를 보존하는 방향이므로 이 출력 정책을 운영 기본으로 바꾸지 않는다. 동일 후보에 두 좌표를 기록하는 비교용 제안과 최종 출력 정책 결정을 구분한다. noise 후처리 이전의 center ray 기준을 사용하고 motion distortion은 초기 reference에서 꺼 두며 별도 모델로 검토한다.

**Mesh-guided 후보에 직접 미치는 영향:** native divergence를 켠 결과 XYZ와 선택 sample의 entity/normal로 중심 표면을 찾으면, XYZ가 해당 triangle 위가 아닐 수 있다. geometry anchor가 필요하면 divergence=0 center probe의 실제 hit를 쓰거나 explicit sample의 actual raw intersection을 사용한다. native-projected XYZ를 topology containment query의 진실값으로 삼지 않는다.

### 결과 field·좌표·소유권

최소 후보 field는 hit 여부(또는 compact에서 제외된 miss를 추적할 수 있는 emitted list), XYZ, distance, intensity, RAY_IDX다. mesh 후보는 ENTITY_ID 및 필요 시 NORMAL/INCIDENT_ANGLE을 추가 요청해야 한다. 기존 일반 yield에는 entity/normal/return type이 없으며, 요청하지 않은 field가 자동 전달된다고 가정하지 않는다. 복원한 sample provenance·return slot은 내부/raw에 보존하고 ROS 2 PointCloud2 기존 필드는 유지한다.

현 FRGLRuntimeRays::Pose는 UE sensor +X를 native ray-local +Z forward로 옮긴다. World pose와 Y 반전·cm→m는 기존 converter 경계에서 한 번만 적용한다. Worker는 GT에서 snapshot한 값/array만 읽고 UObject를 탐색하지 않는다. process-global native lock, pending graph drain, Scene generation과 immutable sidecar 수명은 공통 계약을 유지한다. 새로운 shared adapter는 main 소유 후속 작업이다.

### GPU 비용과 검증할 불변식

원 native beam은 단일 host optixLaunch 안의 raygen에서 center+57 optixTrace를 수행하고 GPU reduction을 한 번 붙인다. CPU expansion은 host launch 수를 본질적으로 줄이지 않는다. 또한 native divergence=0에서도 58 슬롯/입력 ray를 resize·초기화·reduction하므로 explicit 58B 입력은 source상 3364B 내부 sample 슬롯을 요구한다. 실제 소요시간·메모리 peak는 미측정이다. 입력을 늘리기 전에 이 구조를 반드시 비용 가설에 포함한다.

| 후속 fixture [계획] | 확인할 내용 |
|---|---|
| sample pattern | 58개, index 순서, 세 ring scale 1·2/3·1/3, source matrix와 방향 대응 |
| zero/native domain | H=V=0 identity, 양 축 양수 native 대응, 한 축 0 native 거부와 CPU 확장의 명시적 분리 |
| 큰 평면·경사면 | selected 거리/normal/intensity와 raw XYZ, native center-axis XYZ를 따로 비교 |
| 작은 전경 + 후면 | center miss/보조 hit, 여러 sample의 closest-hit 간 First/Last; 가려진 all-hit 합성 금지 |
| reducer 경계 | no-hit/1-hit/동률/오름차순 거리/내림차순 intensity/Second/dual 동일 sample 재사용 |
| sensor 혼합 | 서로 다른 H/V·return·pose에서 original/capture/sample/return slot 오귀속 0 |
| noise 순서 | 원 ray noise→확장 보장. 확장 뒤 per-sample native noise 적용과의 차이 기록 |
| 비용 | input B/58B, 내부 logical slots, 실제 VRAM·CPU preprocess·완료 trace/readback·선택·발행·drop·p95 |

이 표는 새 test 등록/실행/통과 기록이 아니다. 허용오차와 실행 ID/raw는 구현 전 protocol과 stage 문서에서 고정한다. 기존 project actual-hit output 계약, native 호환 mode의 중복 return/출력축, mixed API noise pipeline 비용은 아직 남은 결정이다.


**[공통 시각화 규약 — 2026-10-27, 신규 실행별 적용]** 무렌더링 실제 PIE에서 개별 RGL·통합 RGL·통합 전처리 3케이스×4센서의 유효성을 먼저 확인하고, 같은 profile을 10센서 실제 씬으로 확대해 시각 자료를 확보한다. live ROS 2 수신 확인 후 RViz2를 직접 구독하며 replay하지 않는다. [공통 규약 §10](../../PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [실험 프로토콜 §3.5](../../EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)의 실행/산출물·게이트를 따르며 기존 stage/test 상태는 이 문서 추가로 변경하지 않는다.

- 상태: **[계획·설계 입력]**
- 선행 문서: [`01_divergence_research-plan.md`](01_divergence_research-plan.md)
- 이 문서는 구현·측정 완료 보고서가 아니다. 확정된 S0 인터페이스와 아직 결정할 S1 설계값을 구분한다.

## 공통 경로 선택·비교 계약 [계획] — 2026-10-24

Divergence 전처리기를 개발·검증할 때 Noise·Intensity는 기존 RGL API로 적용한다. 제안 선택 플래그 `bUseDivergencePreprocessor`는 특성 자체가 활성일 때 `false=RGL API`, `true=CPU 전처리기`를 뜻하며, 물리 특성의 활성/비활성과 분리한다. 전처리기는 문서의 전·후처리 전체를 포함하며 적용 stage를 바꾸지 않는다. 현재 설정·실행 구현이 있다는 뜻은 아니다.

API 기준선과 이 플래그만 전환한 조건의 정확도·성능 비교를 필수로 수행하고, 다른 특성의 API 설정은 고정한다. 동일 특성의 native/CPU 효과만 상호 배타적이며 서로 다른 특성의 병용은 허용한다. `FeaturePath`는 특성별로 기록하도록 확장할 계획이다. 복수 전처리기 조합과 동일 CPU 모델의 독립/통합 비교는 별도 조건으로 둔다.

플래그·snapshot·중립화·지원 불가 조합은 [공통 구현 계획 §5.1–5.2](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), 비교 행렬·측정·판정은 [실험 프로토콜 §2.3](../../EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다. 이 계약을 기존 계약/handoff·통합·A/B 단계에 반영하며, 미지원 조합은 사유와 함께 보류하고 다른 특성을 임의로 끄거나 CPU로 대체하지 않는다. 감쇠 확장은 기존 보류 범위를 유지한다.

**[추가·수정 — 공통 B 구조]** 센서별 CaptureSequence·측정 이력은 World 센서 관리자가 보관·발급하고, 개별 센서와 통합 연산 subsystem은 공통 요청 정보를 사용한다. 전체 센서 등록과 통합 참여 목록을 분리하며 busy 판정 전 번호 발급, snapshot/result의 관리 ID·실험 키·sequence 전달, 안전한 담당 전환·공유 Scene 수명 검증을 추가한다. 기존 연산·ray 재분배·publisher는 유지한다. 정확한 변경 표와 순서는 [공통 구현 계획 §1.6](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따르며 main 소유 구현 과제다. 이 설계 확정으로 현재 stage/test 상태를 승격하지 않는다.

## 1. 근거 경계

저장소의 `RGLPhysicalFeatureTypes.h`, `RGLDivergencePreprocessor.h`, `RGLUnifiedLidarSubsystem.h/.cpp`, `RGLidarSensorComponent.h/.cpp`, `RGLLidarReturnMode.h`, `RGLReturnModeTests.cpp`, `RGL_Multi_Lidar_Initial_Testbed.md`, `PROJECT_ROADMAP.md`, `Config/DefaultRGLUnified.ini`를 조사했다. native API의 직접 근거는 `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h:901-911, 932-942`이다. 이 주석은 divergence가 hit 거리의 beam width 계산에 쓰이고 radians를 받으며, 0이면 multi-return을 끄고 양수여야 multi-return query를 사용할 수 있다고 말한다.

초기에는 온라인 URL fetch에 실패했으나 2026-11-01 GitHub connector에서 고정 commit의 내부 source를 확보했다. source 위치·접근일·플러그인/DLL 식별은 짝 문서의 교차 조사 절을 따른다. 공통 기준 문서 `Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`의 사실·측정·완료 상태는 이 조사로 승격하지 않는다.

## 2. Beam footprint 모델(제안)

원 ray 방향을 \(d\), hit 거리 \(r\), CPU reference의 수평·수직 divergence 전각을 \(H,V\)라 둔다. CPU footprint는 \(\alpha_h=H/2,\alpha_v=V/2\)에서 계산한다. 2026-11-01 source 조사로 native도 입력 전각을 반으로 나눔을 확인했다. 다만 native의 회전 곱 ring과 아래 tan 기반 domain mapping은 유한 각에서 같지 않으므로 별도 기준선으로 비교한다. API-independent 후보 경로에서는 중심선에 수직인 직교기저 \(u,v\)를 만들고 footprint 내부 정규 좌표 \((a,b)\)를 이용해 sample 방향을 생성한다.

- 샘플 domain: \(a^2+b^2\le1\)인 타원 또는 명시한 deterministic lattice.
- 각도 오프셋은 대략 \(a\theta_h/2, b\theta_v/2\)로 제한하고, 최종 방향을 정규화한다.
- `DivergenceSampleIndex=0`은 원 중심 ray를 보존한다. supplemental은 1 이상이다.
- 보조 ray 수 `N`은 center 외에 추가할 ray 수다. `N`, 배치 알고리즘, 경계 포함 규칙은 S1 fixture를 만들기 전에 정하며, 측정 전 기본값이나 최적값으로 주장하지 않는다.
- H/V가 모두 0이면 footprint를 만들지 않고 입력 ray를 byte-level이 아닌 의미적으로 동일하게 한 개만 전달한다(원점·방향·range·metadata identity).

### 샘플 배치 구현 후보 범위 [계획] — 2026-10-31

S1에서 검토할 API-independent sample 배치 후보는 아래 네 종류로 제한한다. 이는 비교 대상 목록이며 현재 채택 알고리즘·기본 N·성능 우위를 뜻하지 않는다.

| 후보 | 배치 원리 | 주요 비교점/비용 |
|---|---|---|
| 고정 동심원 링 | 중심 외 여러 반경 ring에 angular sample을 고정 배치 | 간단한 reference, ring 사이 빈 영역·각도/방향 편향, 고정 ray 비용 |
| 균일 격자/층화 | footprint 정규 domain을 규칙 격자 또는 strata로 나누어 분산 배치 | coverage, 격자 방향 편향, 경계 포함 및 domain mapping 비용 |
| 저불일치 수열 | 결정론적 2D sequence를 footprint domain으로 mapping | prefix별 coverage, 중복, key/seed 재현성, sequence 변환 비용 |
| 적응형 추가 샘플링 | 초기 실제 후보 분포를 바탕으로 제한된 추가 sample을 선택 | 검출 개선 대 추가 query·동기화·복잡도, 최대 ray budget 및 miss 한계 |

native RGL divergence는 비교 기준선이며 위 CPU 후보에 포함하지 않는다. 대표 ray 변형, 파형·에너지/산란 전파, analytic cone-geometry intersection, 별도 CUDA sampling kernel은 이번 구현 후보 범위 밖이다. 적응형 방식은 두 번째 query와 수명·동기화 경계를 요구하므로 나머지 세 방식보다 높은 위험의 stretch 후보로만 평가한다.

## 2.1 각 후보의 구체 구조와 RGL API 제어범위 [계획]

### 공통 ray 생성 계약

후보 알고리즘은 sample 배치만 바꾼다. 설정된 CPU 전각 `H,V`, sensor-local 중심 방향 `d`, 안정적인 수직 basis `u,v`에서 정규화 footprint 점 `(a,b)`를 다음 제안식으로 direction에 mapping한다.

```text
(a,b) ∈ D,  D = {(x,y) | x²+y² ≤ 1}
d_sample = normalize(d + a*tan(H/2)*u + b*tan(V/2)*v)
```

중심 ray는 `DivergenceSampleIndex=0`으로 항상 한 번 출력하고, sample pattern에는 중심 중복을 넣지 않는다. Angular Ray Noise가 활성인 경로에서는 noisy 중심 방향을 기준으로 footprint sample을 만든다. 이 식과 sample은 기하 후보 근사이며 실제 광학 강도나 waveform의 모델이 아니다. 각 candidate ray의 실제 교차는 RGL Scene query로 얻고, 원 ray·capture·sample key는 compact 후에도 sidecar와 `RGL_FIELD_RAY_IDX_U32`로 복구한다.

### A. 고정 동심원 링

**구성:** 정규 disk `D` 안에서 반경 `ρ_j`인 ring을 선택하고, 각 ring에 `M_j`개의 azimuth 위치 `φ_jk=2πk/M_j+phase_j`를 둔다. 위치는 `(ρ_j cos φ_jk, ρ_j sin φ_jk)`다. `ρ_j`, `M_j`, phase, footprint 경계 포함 여부는 모두 S1 비교 변수이며 현 문서에서 개수나 기본값을 정하지 않는다.

**RGL API 제어범위 보완:** native API에서 caller가 설정하는 것은 node의 H/V divergence이며, sample ring 수·반경·방위 개수·sample key를 지정하는 항목은 header API에 없다. 링 방식은 이 설정을 프로젝트 CPU 쪽에서 명시해 sensor profile과 원 ray provenance를 직접 연결한다. HELIOS++ 문서도 beam sample quality에 따라 concentric subray ring을 제어하는 공개 사례를 제공한다. 다만 그것은 HELIOS full-waveform 구현이지 RGL 내부 구현의 설명은 아니다.

**장점/한계:** sample 수가 고정되면 raytrace 비용 예측이 쉽고 샘플 위치가 설명 가능하다. 반면 ring 사이와 특정 방위각 방향에 coverage 공백이 생길 수 있어, 넓은 footprint에서 얇은 표적 검출을 보장하지 않는다. 중심 ray와 외곽 경계를 반드시 넣을지, 같은 예산에서 ring 수와 둘레 sample 수 중 무엇을 우선할지는 비교해야 한다.

### B. 균일 격자와 층화 샘플링

**균일 격자 구성:** 정규 disk의 bounding square에 lattice를 두고 disk 바깥 점은 버리거나, footprint를 직접 tile하는 mapping을 쓴다. 격자 간격이 공간 coverage를 통제하지만 원형 경계의 점 밀도와 방향에 따른 aliasing을 검토해야 한다.

**층화 구성:** footprint parameter domain을 strata로 분할해 각 구역에서 한 점을 만든다. jitter를 쓸 경우 난수 키에 `StableSensorId`, `CaptureSequence`, `LocalRayIndex`, sample index, model tag를 포함해 실행 간 재현성을 유지한다. 계층 구조를 고정하면 random jitter 없이도 반복 가능한 pattern을 비교할 수 있다. 원/타원 domain 경계에 걸친 cell의 대표점과 포함 규칙은 fixture 전에 고정한다.

**RGL API 제어범위 보완:** 격자 해상도, strata별 대표점과 deterministic/jitter 정책을 호출자가 직접 정해 API가 노출하지 않는 domain coverage trade-off를 제어할 수 있다. 층화가 sample clumping을 줄이는 원리는 일반 sampling 문헌 근거다. 이 원리를 적용했다고 해서 geometry 경계나 LiDAR return이 unbiased하거나 정확해지는 것은 아니다.

**장점/한계:** 같은 sample 예산에서 한쪽 영역에 우연히 뭉치는 것을 억제하고, 실험 장면과 sample 위치를 시각적으로 검토하기 쉽다. 규칙 격자는 패턴 방향에 민감할 수 있고, jitter 층화는 seed에 따라 결과 분포가 바뀐다. 유한한 strata는 표적보다 크게 비어 있으면 표적을 놓칠 수 있다. [PBRT 층화 샘플링](https://www.pbr-book.org/4ed/Sampling_and_Reconstruction/Stratified_Sampler)은 영역별 coverage, jitter와 aliasing trade-off를 설명하지만 광선 교차 정확도나 최적 sample 수를 결정하지 않는다.

### C. 저불일치 수열 기반 배치

**구성:** Sobol 등 2D 저불일치 수열에서 연속 점 `(x_i,y_i)∈[0,1)^2`를 생성해 원형/타원 footprint domain으로 변환한다. disk 변환 후보의 한 예는 `ρ=sqrt(x_i)`, `φ=2πy_i`, `(a,b)=(ρ cos φ,ρ sin φ)`이다. 이는 점을 원판 면적 기준으로 균일하게 mapping하는 parameterization 제안이며 최종 선택·경계 중복 규칙은 S1에서 검증한다. sample index는 sequence index와 일대일 대응해야 하고, 필요 시 고정 key 기반 scrambling을 사용한다.

**RGL API 제어범위 보완:** sample 개수를 단계적으로 늘리고 어떤 point들이 추가되는지 sequence index로 기록할 수 있다. 같은 ray에 대해 prefix `N1 < N2` 실험을 비교해 coverage가 어떻게 개선되는지 재현할 수 있다. 이것은 native API가 제공하는 설정이 아니라 CPU 전처리기의 sampling contract다.

**장점/한계:** pseudorandom 점보다 domain coverage를 체계적으로 비교할 수 있고, sequence prefix를 통해 점진적 예산 실험이 가능하다. 다만 low discrepancy는 샘플 domain의 균일한 점 배치에 관한 성질이지, 불연속적인 hit/miss 응답에서 얇은 물체를 반드시 찾는다는 뜻은 아니다. square-to-disk 변환·scrambling이 edge와 orientation 편향을 만들지 확인해야 한다. [PBRT Sobol 문서](https://www.pbr-book.org/4ed/Sampling_and_Reconstruction/Sobol_Samplers)는 elementary-interval stratification과 scrambling을 설명한다. 문헌의 적분 성질을 scene-hit 성능 보장으로 일반화하지 않는다.

### D. 적응형 추가 샘플링

**구성:** 첫 단계에서 center와 제한된 coarse pattern을 query한다. 1차 결과를 정규 footprint cell/sample adjacency에 되돌려 놓고, 이웃 간 hit/miss 전이, entity 불일치, 거리 차이 등 미리 등록한 기준으로 refinement cell을 고른다. 선택 cell만 새 위치에서 추가 ray를 생성하고 2차 query를 실행한다. 전체 추가 sample 수와 refinement round 수는 capture/sensor별 hard cap을 둔다. 기준, 거리 임계값, cell 분할, cap은 S1 fixture 전에 정하며 여기서는 값을 확정하지 않는다.

**RGL API 제어범위 보완:** 초기 결과에 따른 위치별 후속 ray 선택, per-ray 추가 예산, refinement provenance를 프로젝트 경로에서 구현할 수 있다. 단일 divergence angle + return mode 설정은 이런 단계별 caller feedback 정책을 표현하지 않는다.

**장점/한계:** 평탄한 영역에 모든 beam을 같은 밀도로 쏘지 않고, 초기 후보에서 변화가 감지된 곳에 계산을 집중할 수 있다. 그러나 2차 이상 query와 결과 의존 scheduling, 동기화·queue latency가 추가된다. 첫 단계의 모든 sample이 놓친 가는 표적은 변화 신호가 없어 보강하지 못할 수 있으므로 miss율 보장은 아니다. refinement는 hit를 만들어내지 않으며, 모든 추가 결과는 실제 Scene intersection이어야 한다. 적응형 방식은 정적 세 방식이 기준 정확도·비용을 먼저 확보했을 때만 stretch로 구현·측정한다.

### 네 방식 공통의 미해결 한계

이 네 방식은 RGL API가 caller에게 맡기지 않은 sample layout/count/provenance/refinement를 제어하게 하지만, RGL GPU raytrace 자체의 교차 semantics·Scene 전역 lifecycle·GPU queue/readback 비용은 바꾸지 않는다. CPU sample 추가는 전체 ray 수를 늘리며 비동기 실행은 그 총 연산량을 없애지 않는다. 또한 이 방법들은 기하학적 후보 수집만 정의한다. return 선택은 후보 그룹 안에서 별도 처리하고, Strongest intensity 비교 계약은 확정된 handoff 전까지 미결정으로 유지한다.

이 모델은 단순히 하나의 hit point를 옆으로 복사하지 않는다. 각 샘플은 RGL Scene에 별도 ray로 제출되어 실제 geometry 교차 후보를 생성해야 한다.

## 2.2 Mesh topology lookup과 footprint 공간 검색 [계획·리서치] — 2026-10-31

### 현재 확보 경로와 부족한 결과 field

현재 `URGLSceneSubsystem::CreateMesh`는 `UStaticMesh::GetRenderData()`의 LOD0에서 `PositionVertexBuffer`와 `IndexBuffer`를 읽어 `rgl_mesh_create`에 전달한다. `MeshCache`는 `UStaticMesh`별 RGL mesh handle/reference count를 공유한다. 따라서 Scene 등록 시점에는 CPU에서 RGL과 같은 LOD0 triangle 목록을 읽는 경로가 이미 존재한다. 다만 현재 `FMeshEntry`는 RGL handle 중심이며 divergence spatial query용 CPU BVH/topology를 저장하지 않는다.

RGL 결과 field에는 `RGL_FIELD_ENTITY_ID_I32`와 `RGL_FIELD_NORMAL_VEC3_F32`가 있다. EntityId는 triangle topology가 아니라 entity/component 식별자이고, normal은 hit mesh triangle의 면 법선이다. 고정 header의 point field enum에는 triangle index field가 없다. 또한 현재 individual/unified yield의 일반 field 목록은 XYZ, intensity, distance, ray index 중심이며 EntityId/normal을 요청하지 않는다. 따라서 향후 surface-guided 경로는 `EntityId + hit XYZ + ray/sample sidecar`를 결과와 함께 요청·보존하고, entity→mesh cache/transform 연결을 capture snapshot에 만들어야 한다. normal은 선택적으로 기하 검증/기준면 보조에 쓸 수 있다.

현재 entity registry는 EntityId에서 등록 StaticMeshComponent를 찾고, component별 transform 및 공유 mesh key를 보유한다. 현재 Scene rebuild에서 `UInstancedStaticMeshComponent`는 명시적으로 제외된다. 그러므로 첫 구현 범위는 **등록된 일반 StaticMeshComponent와 RGL이 사용하는 LOD0 topology**로 제한한다. ISM/HISM, skeletal/변형 mesh, procedural geometry 지원은 이 리서치에서 보장하지 않는다.

### 추천할 공간 인덱스 구조

가장 현실적인 CPU 경로는 **mesh asset 단위 immutable triangle BVH cache**다. 동일 `UStaticMesh`를 여러 entity가 쓰면 local-space BVH를 한 번만 만들고 공유한다. BVH leaf는 원본 triangle index와 AABB를 가리키고, internal node는 child bounds를 가진다. 구축 시 vertex/index data를 복사해 두어 worker가 UObject나 stream 가능한 render resource를 건드리지 않게 한다. CPU memory 증가와 asset registration/build 지연은 계측한다.

검색은 broad phase와 narrow phase로 나눈다.

1. hit의 `EntityId`에서 capture에 미리 snapshot한 `{MeshTopologyKey, EntityTransform, LOD/Generation}`을 찾는다.
2. hit position과 beam footprint bound를 entity transform 역변환을 이용해 mesh-local 좌표로 변환한다. 비균일 scale·회전에도 보수적인 bound를 유지하고, 좌표/단위는 `FRGLCoordinateConverter`와 공통 좌표 계약을 따른다.
3. `BVH.QueryAABB` 또는 footprint-volume query로 주변 triangle 후보를 빠르게 줄인다. 첫 정확성 prototype은 hit point 주변 보수적 AABB/radius query를 사용할 수 있지만, 이를 footprint 경계의 정확한 교차 판정이라고 부르지 않는다.
4. 후보 triangle만 footprint와의 overlap/distance, barycentric hit containment, 실제 beam-volume intersection으로 narrow-phase 검사한다. candidate target point는 유효 overlap 내부에서 생성한다.
5. 각 target은 sensor origin에서 향하는 새 ray의 조준점으로만 사용한다. RGL로 실제 raytrace를 다시 수행하고, 그 결과로 반환된 실제 hitpoint/entity/distance/intensity만 candidate로 채택한다.

삼각형을 매 capture마다 전부 순회하는 O(T) 검색은 작은 mesh fixture의 reference 구현으로는 가능하지만, 센서 ray 수가 많으면 geometry 수 T에 비례하는 CPU 비용이 반복된다. BVH는 query마다 전체 triangle을 검사하지 않도록 설계하는 표준 broad-phase 후보이며, 실제 시간복잡도/이득은 mesh 분포와 overlap candidate 수로 측정해야 한다. 새로운 dependency를 추가하지 않는 단순 array BVH를 우선 검토한다. Unreal render-data 자체의 RTAS는 RGL이 소유한 acceleration structure와 동일하지 않으므로 직접 재사용할 수 있다고 가정하지 않는다.

### Footprint bound와 sample 생성

hit point `P`, mesh-face normal `n`, beam origin `O`, 중심 방향 `d`로 국소 tangent plane `Π: n·(X-P)=0`을 만든다. surface footprint 후보 domain은 개념적으로 발산 beam volume과 `Π`의 교차이며, 센서에서 먼 방향의 표면에서는 입사각에 따라 긴 축이 커진다. triangle BVH broad phase는 이 영역을 감싸는 보수적 AABB/OBB를 사용하고, narrow phase에서 실제 footprint/triangle overlap을 확인한다. grazing incidence에서 bound가 과도하게 커질 수 있으므로 max range/footprint size 및 angle guard는 S1 fixture 전에 정한다.

overlap triangle 내부 조준점은 다음을 비교한다.

- triangle vertex: 모서리/경계 검사가 쉽지만 공유 vertex 중복과 메쉬 분할 의존성이 크다.
- triangle centroid: 구현이 단순하지만 큰 triangle 내부의 footprint coverage를 대표하지 못할 수 있고 tessellation에 의존한다.
- clipped overlap의 area-weighted/stratified point: 삼각형 크기와 footprint 겹침 면적을 반영할 수 있으나 clipping과 sample density 계약이 필요하다.

세 방식은 모두 sample proposal이다. return mode 자체가 vertex/centroid 중 하나를 지정하지 않는다. First/Last는 실제 재-query candidate의 distance로 선택한다. Strongest는 실제 candidate의 authoritative intensity 비교값으로 선택하며, normal·triangle 면적만으로 Strongest를 대체하지 않는다. Dual mode는 선택 결과가 둘일 수 있으므로 “최종 한 점” 가정은 단일 return에만 적용한다.

### 비용·정확성 경계와 안전한 snapshot

- 기준 ray query 후 surface lookup을 하므로 기본적으로 최소 2단계 query가 된다. 일반 57 sample을 모두 먼저 raytrace한 뒤 같은 영역을 추가 query하면 비용 절감이 아니라 추가 비용이다. surface-guided 방식은 초기 ray budget을 낮추고 실제 개선이 있는 부분만 추가 query할 때만 성능 가설이 생긴다.
- center hit이 miss이면 entity/mesh가 없으므로 이 방법만으로 후보를 시작할 수 없다. 첫 샘플이 얇은 전경/경계를 놓치면 topology refinement trigger도 놓칠 수 있다. 사용 불가 조건에서의 fallback/실패 경로는 명시해야 하며 추측한 entity remap을 금지한다.
- 중심 hit의 entity 주변 triangle만 검색하면 다른 entity 뒤의 표면을 직접 찾지 못한다. 실제 추가 raytrace는 가림을 반영하지만 Last/dual candidate를 만들려면 해당 ray에서 필요한 다중 교차 결과를 얻는 query semantics가 별도로 맞아야 한다.
- vertex/centroid 빈도는 mesh tessellation과 triangle 면적에 편향된다. surface distribution을 평가할 때 triangle 수만 세지 말고 footprint 겹침 면적과 area-weight를 보고한다.
- Unreal 5.8 `FStaticMeshLODResources` 문서는 stream-out 시 CPU-readable LOD data가 사라질 수 있음을 경고한다. render resource에서 매 ray마다 topology를 읽지 말고 등록 시 안정적인 복사본/cache를 만든다. mesh rebuild/LOD generation/entity 제거 때 cache generation을 갱신하고 pending capture가 끝난 뒤 해제한다.
- Game Thread에서 UObject·mesh resource·component/entity lookup과 transform snapshot을 끝낸다. Worker에는 immutable topology/BVH data reference, POD transforms, stable mesh generation key만 전달한다. Worker에서 UObject를 다시 조회하지 않는다.

### Target strategy 후보 비교 [계획·조사] — 2026-11-01

mesh 기반 아이디어는 구현 후보로 유지하되, “어떤 표본점을 고르나”와 “어떤 return을 선택하나”를 분리한다. 앞 단계의 fixed ring/grid/stratified/low-discrepancy는 **발산 domain 안에 proposal을 배치하는 pattern**이다. 아래 target strategy는 그 proposal이 조준할 표면/위치를 정한다. 각 경우 supplemental ray는 `normalize(targetPoint - rayOrigin)` 방향으로 만들어 실제 RGL Scene에 query한다. targetPoint, triangle vertex, centroid는 그 자체로 hit도 return도 아니다.

| 전략 | 입력/처리 | 얻는 점 | 주의점 / 추가 비용 | 구현 후보 판단 |
|---|---|---|---|---|
| **Beam-space pattern-only** | 중심 방향의 정규 basis와 H/V 전각으로 정의한 footprint domain에서 기존 ring/grid/Sobol 방식으로 방향 offset을 생성한다. | 가장 짧은 경로, 중심 hit 유무와 무관하게 사전 후보를 만든다. | 후보 ray 수에 따라 GPU intersection/readback이 증가한다. geometry-aware 정밀도는 sample budget에 의존한다. | 기본 비교 기준. |
| **접평면 ellipse target (A)** | center hit의 `P`, mesh normal `n`, sensor origin `O`에서 local tangent plane을 구성한다. beam과 plane의 footprint ellipse 안에서 기존 pattern으로 target point를 뽑고 `O→target` 보조 ray를 생성한다. | 주변 topology/BVH 없이 표면의 입사각·range에 따른 비등방 footprint를 근사한다. OPALS의 footprint 문서는 beam과 target tangent plane의 교차를 타원으로 계산하고 incidence가 90°에 가까울 때 근사가 부정확하다고 명시한다. [OPALS](https://opals.geo.tuwien.ac.at/html/nightly/preCalcFootprint.html) | center hit, entity/normal field가 필요하다. grazing-angle guard가 필요하며, 중심 surface의 국소 근사이므로 다른 entity·가려진 표면을 모델링하지 않는다. center hit을 조건으로 삼아 실제 beam pattern보다 중심 visible surface에 편향될 수 있다. target마다 실제 재-query가 필요하다. | 적은 topology 비용으로 surface-aware 후보를 검증할 **첫 prototype**. 중심 hit 없는 ray의 별도 beam-space fallback을 비교조건으로 둔다. |
| **Triangle-footprint BVH target (B)** | center entity의 local-space footprint bound를 BVH에 query하고, footprint와 겹친 triangle 영역에서 target point를 추출한다. 먼저 triangle 후보를 겹침 면적으로 가중하고, triangle 내부는 area-uniform barycentric 또는 층화 좌표를 검토한다. | 접평면 하나에 맞지 않는 여러 triangle 경계/곡면을 후보에 반영한다. 인접 mesh의 실제 기하를 target proposal에 이용한다. | GPU Scene 후보 생성 이후 CPU geometry lookup이 들어가므로 대체로 2단계다. local BVH memory/build/invalidation, transform, grazing footprint, tessellation/area bias를 관리해야 한다. 조회 entity 주변만으로는 이웃 entity나 중심 ray가 놓친 전경을 찾지 못한다. center hit topology를 이용하므로 center-visible entity에 candidate가 편향될 수 있다. | **도전적 후보**로 유지. 단순 vertex/centroid 목록은 triangle 크기·분할에 종속되므로 기본 sampling 규칙으로 채택하지 말고 overlap clipping/barycentric sampling과 비교한다. |
| **Coarse-to-fine result-guided target (C)** | beam-space에서 제한된 첫 batch를 query한 뒤 footprint cell/sample adjacency의 hit/miss 전이, entity/range/normal 변화가 큰 곳에만 두 번째 batch를 만든다. second batch의 위치는 기존 pattern 또는 A/B로 정할 수 있다. | scene 결과 변화가 관측된 경계에 ray budget을 집중한다. BVH topology cache 없이 가능하다. | 2차 query, GPU scheduling/readback, 결과 기반 지연이 발생한다. 초기 모든 ray가 얇은 표적을 놓치면 refinement trigger도 생기지 않아 보장된 보정이 아니다. | 정적 baseline을 확보한 뒤에만 **stretch 후보**로 둔다. |

#### A/B 후보 생성의 최소 계약

1. center query의 `RGL_FIELD_RAY_IDX_U32`와 immutable capture sidecar로 `RayKey`를 복원한다. A/B target generation에 필요한 `EntityId`, XYZ, triangle normal 및 transform/mesh generation은 capture snapshot에 명시적으로 보존한다. 누락·범위 오류는 해당 capture 실패로 처리하고 위치순 추측 재매핑은 하지 않는다.
2. A는 hit triangle normal로 국소 plane을 정한다. B는 같은 entity의 mesh-local BVH에서 `footprint bound → triangle candidates → exact overlap` 순으로 줄인다. 실제 RGL 쿼리만 candidate hit을 만든다.
3. A/B 모두 `pattern index`, target provenance(A의 plane-basis 좌표/B의 mesh key·triangle index·barycentric/overlap source)를 내부 raw/sidecar에 남긴다. 기존 ROS 2 `PointCloud2` 필드는 그대로 둔다.
4. First/Last/Strongest 정책은 A/B의 target type이 아니라 새 query에서 얻은 실제 candidate 집합에 적용한다. First/Last는 거리 기준이며 Strongest의 authoritative 후보별 비교값·선택 시점은 기존 미결정 계약대로 후속 S4에서 정한다.
5. 비교는 동일 center ray·H/V·initial/total ray budget·scene에서 수행한다. A/B 적용 전후 hit/miss, 다른 entity와의 교차, thin target miss, entity/range 분포 및 `preprocess → query → readback → second query` latency를 따로 기록한다. 기존 네 pattern 후보와 geometry strategy 결과를 혼합해서 우열 결론을 내지 않는다.

**선택 규칙 제안:** 첫 비교는 beam-space pattern-only 대 A로 제한하는 편이 낫다. A가 평면·완만한 표면에서 유효하면서 추가 비용이 허용되는지 확인하고, 곡면/접합부에서 실패가 분명할 때 B를 구현 검토한다. 이는 후보 우선순위 제안일 뿐 최종 알고리즘 채택이나 정확도·성능 우위 판정이 아니다. C는 sampling pattern의 한 종류라기보다 두 번째 pass를 여는 adaptivity이므로 별도 비용 축으로 남긴다.

### 최대 공간 간격으로 sample 추가하기 [계획·사용자 방향] — 2026-11-01

이 전략의 목적은 **footprint의 특정 영역에서 이웃 조준점 간격이 허용값 `Δ`보다 커지는 경우에만 추가 target/ray를 만든다**는 것이다. 이는 고정 sample 수를 바로 정하는 대신 coverage resolution을 입력으로 삼는 방식이다. 아직 `Δ` 단위/기준면, boundary, 최대 sample count, default 값은 결정하지 않는다.

#### 거리 기준을 어디서 잴지

- 두 target 간 거리는 ray origin의 방향 벡터 사이 거리로 재지 않는다. 공통 좌표계의 **reference footprint domain**으로 ray 방향이나 target을 투영한 다음 그 domain에서 잰다.
- mesh-guided 방식은 hit 주변 surface/triangle footprint에 놓인 target coordinate를 쓴다. geometry를 모르는 beam-space 방식은 지정 reference range의 plane/footprint coordinate를 쓴다.
- 기준면/거리를 고정하지 않으면 range가 달라질 때 같은 `Δ`가 다른 각도 간격을 뜻한다. 중심 hit range에 맞춰 sample을 만들면 hit이 있는 ray에 한정되며, max-range 기반으로 만들면 no-hit에서도 쓸 수 있지만 과샘플할 수 있다. 둘은 다른 조건으로 비교한다.
- hitpoint 사이 간격만으로 trigger를 만들면 miss ray에는 위치가 없다. 따라서 trigger 입력은 sample target 좌표 또는 고정 footprint cell이어야 하며, ray result는 cell의 refinement 필요 여부를 판단하는 보조 신호로 쓴다.

#### 제안 알고리즘과 상한

1. footprint를 deterministic pattern으로 초기 partition하고 center ray `sampleIndex=0`과 초기 supplemental target을 만든다.
2. 모든 target을 reference footprint coordinates에 기록한다. 구현 시 단순한 방법으로 cell 내부/경계 또는 이웃 target pair를 비교해 간격이 `Δ`를 넘는 cell/edge를 표시한다. 전체 Delaunay triangulation이나 복잡한 geometric optimizer는 필요성·비용이 입증되기 전에는 요구하지 않는다.
3. 표시된 영역의 midpoint/cell center를 target proposal로 만들고 mesh-guided 조건이면 triangle-footprint overlap 내부로 제한한다. 각 신규 proposal은 stable key에서 결정론적으로 생성하고 unique sample index를 받는다.
4. 1-pass 방식은 고정 range/domain으로 추가 여부를 raytrace 전에 계산한다. result-guided 방식은 1차 hit/miss/entity/range 변화까지 보아 refine 여부를 정한 후 두 번째 query를 한다. 두 방식은 ray count가 같아도 query count·latency가 다르므로 별도 평가한다.
5. capture/sensor별 `maxSupplementalSamples`, `maxRefinementRounds`에 해당하는 hard cap이 필요하다. 어느 상한을 넘으면 결정론적 우선순위로 candidate cell을 자르거나 capture 설정 오류로 처리할지 정해야 하며, 무제한 refinement는 금지한다. 구체 cap/overflow 정책은 S1 전에 결정한다.

균일한 2D footprint에서 `Δ`를 줄이면 필요한 proposal 수가 대략 footprint 면적 대 `Δ²`의 비율에 따라 증가한다. 이는 ray budget이 해상도와 함께 급증할 수 있음을 보여주는 근사이며, 실제 생성 수는 footprint 경계, 기존 sample, mesh overlap, miss와 cap에 따라 달라진다. 그러므로 `Δ`를 낮게 둘수록 무조건 좋다고 보지 않는다. 정확도 개선이 saturation되는 지점과 추가 비용의 Pareto를 측정한다.

#### 메쉬 target과 결합

두 전략은 별도 경쟁안만이 아니다. 결합안에서는 BVH로 footprint와 겹친 triangle을 찾고, 각 overlap/cell 안의 target 좌표가 `Δ`보다 멀리 떨어질 때에만 보충한다. triangle centroid/vertex 간격을 그대로 coverage 기준으로 삼으면 tessellation과 면적 편향이 생기므로, triangle vertex 간격 대신 **footprint 내부 sample 좌표** 또는 triangle/footprint overlap 영역을 분할해야 한다. 한 triangle의 좁은 모서리 접촉이 많은 sample을 만들지 않도록 minimum overlap area와 grazing guard도 실험 변수로 둔다.

#### 비교 조건

같은 H/V, center ray, reference surface/range, pattern seed 아래에서 다음을 분리한다.

| 조건 | target 생성 | query 형태 |
|---|---|---|
| Fixed-N reference | 기존 고정 링/grid/low-discrepancy, 고정 N | 1 batch |
| Δ one-pass | 사전 정의한 reference footprint에서 최대 간격 보완 | 1 batch |
| Δ result-guided | 초기 query 결과로 빈 간격/불연속 cell refine | 2 batch 이상 |
| Mesh + Δ | BVH overlap 영역에서만 Δ 제약 적용 | 초기 hit 조회 + 보조 query 또는 계획된 batch |

raw에는 H/V, `Δ`, 단위, reference range/plane, pattern·seed, 실제 center/supplemental 수, refinement rounds, cap 도달 여부, miss와 actual hit coverage를 남긴다. CPU preprocess, GPU graph 실행, sync/readback, 추가 batch latency를 분리 측정한다. 이 전략은 후보 설계이며 fixed-N이나 RGL native보다 정확/빠르다고 입증된 상태가 아니다.

### UE 내장 area-weighted sampling과 BVH의 역할

UE 5.8 `FStaticMeshLODResources`는 section 별 triangle을 면적에 따라 선택할 수 있는 `AreaWeightedSectionSamplers`를 노출한다. 이는 전체 mesh/section에서 triangle을 뽑는 데 유용한 참고점이다. 공개 API 문서만으로 특정 hit 주변의 triangle 후보를 spatial query하는 구조라고 볼 수는 없다. local footprint 주변을 반복적으로 찾는 목적에는 BVH/AABB index가 더 직접적인 후보이고, area sampler는 BVH가 반환한 overlap triangle에서 point를 뽑는 후속 단계에 쓸 수 있는지 별도 API 검토 대상으로 둔다.

## 3. 샘플 생성 의사코드

```text
BuildSamples(base, settings):
  assert base.SensorId, base.LocalRayIndex, base.CaptureSequence are captured
  out = []
  if !settings.enabled or (H == 0 and V == 0):
      out.add(base with sampleIndex=0)
      return out
  basisU, basisV = stable_perpendicular_basis(base.DirectionSensorLocal)
  out.add(base with sampleIndex=0)  // center is never dropped
  for (sampleIndex, (a,b)) in deterministic_footprint_points(N, seed):
      if a == 0 and b == 0: continue
      offset = a * tan(H/2) * basisU + b * tan(V/2) * basisV
      candidate = base
      candidate.DirectionSensorLocal = normalize(base.Direction + offset)
      candidate.DivergenceSampleIndex = sampleIndex
      out.add(candidate)
  return out
```

Sample count `N`, seed derivation details, near/far clipping, and whether the boundary is circular/elliptical remain open decisions for S1. The CPU angle convention is fixed to full-angle. Candidate order must not be used as identity.

## 4. Stable metadata 계약

각 emitted ray와 hit sidecar는 다음 키를 갖는다.

| 필드 | 계약 |
|---|---|
| `StableSensorId` | 설정에 저장하는 capture 간 안정적인 실험 식별 GUID. 관리용 runtime `SensorId`와 구분한다. |
| `SensorId` | World 관리자가 발급하는 runtime 관리 식별자. `StableSensorId`와 연결해 sidecar에 보존한다. |
| `LocalRayIndex` | 센서의 원래 ray index. 모든 supplemental이 동일 값을 공유한다. |
| `CaptureSequence` | 한 capture의 불변 sequence. stale async 결과를 거부할 때도 사용한다. |
| `DivergenceSampleIndex` | 0=center, 1..N=supplemental. provenance 용도이며 output ray identity가 아니다. |
| `RGL_FIELD_RAY_IDX_U32` | RGL 결과에서 emitted ray index를 sidecar에 연결하는 field. compact 후에도 이 field를 읽어 재매핑한다. |

실제 hit가 없는 후보도 내부 grouping 통계에서 구별할 수 있도록 hit flag를 유지한다. 최종 point에는 선택된 후보의 거리·position·entity·intensity와 원 ray key를 함께 둔다. 동일 원 ray에 dual/multiple 후보가 나오는 것은 정상이다.

## 5. 후보 grouping과 return-selection 경계

1. emitted ray index로 sidecar를 찾는다.
2. `(SensorId, LocalRayIndex, CaptureSequence)`로 후보를 묶는다.
3. 각 후보의 실제 hit 거리, entity, intensity, sample index를 정렬/분석한다.
4. `First`, `Second`, `Last`, `Strongest` 또는 dual 정책을 **그룹 내부 실제 후보**에 적용한다.
5. 선택된 후보를 sensor output으로 재분배하고 sample index는 provenance로 보존한다.

RGL native return mode는 기준선 또는 공통 정책으로 사용할 수 있으나 센서별 정책을 한 unified node에 몰아 API-independent 계약을 위반하지 않는다. 한 hit point를 복제해서 “last”나 hidden return을 합성하는 후처리는 금지한다. intensity가 선택 기준이면 native intensity/reflectivity 계약과 후보 측정 시점을 별도로 고정해야 한다.

## 6. 좌표·스레드·수명 불변식

- 생성 전 ray는 sensor-local UE(X forward, Y right, Z up), native 입력은 `FRGLCoordinateConverter`를 통해 RGL m/right-handed로 변환한다.
- sensor pose/config/UObject 조회는 Game Thread snapshot; worker는 복사된 POD/배열만 사용한다.
- shared process-global Scene의 update/run/release 순서를 보장하고 pending graph 실행 중 handle을 수정·파괴하지 않는다.
- emitted 배열의 순서, compact 결과의 위치는 identity가 아니다. sidecar와 `RGL_FIELD_RAY_IDX_U32`만 authoritative mapping이다.
- 모든 randomization은 stable SensorId + capture + original ray + sample + model tag에 의해 재현 가능해야 한다.

## 7. Zero-divergence identity와 기타 invariants

- H=V=0 또는 disabled이면 출력 샘플 수=1, sample index=0, 방향/원점/range/metadata가 입력과 의미적으로 동일하다.
- H/V 중 하나만 0이면 해당 축 오프셋은 0이며 다른 축만 변한다.
- center ray는 항상 존재하고 supplemental index는 중복되지 않는다.
- 후보는 실제 Scene query 결과만 반환한다. miss를 hit로 바꾸지 않는다.
- grouping 후 sensor ownership, local ray, capture sequence, 좌표 변환 방향이 보존된다.
- dual 정책은 후보 부족 시 존재하지 않는 return을 만들어내지 않는다.
- 동일 seed·입력·scene은 같은 sample directions와 mapping을 내야 한다.

## 8. 시험 매트릭스(제안)

| 차원 | 조건 |
|---|---|
| Divergence | (0,0), (0.5°,0.5° 기본 설정), H-only, V-only, 큰 값 경계 |
| Sampling method | 고정 동심원 링, 균일 격자, 층화, 저불일치 수열; 적응형 추가는 별도 stretch 조건 |
| Samples | N=0/1/3/5/9 및 후속 선택값 |
| Geometry | 큰 평면, 얇은 기둥, 모서리/가림, 두 깊이 판, 빈 공간 |
| Return | First, Last, Strongest, FirstLast, FirstStrongest |
| Execution | 독립 native(A), 공통 단순 unified(B), 후보 unified(C) |
| Sensor count | 1, 2, 다중; 센서별 서로 다른 H/V와 ray pattern |
| Assertions | hit/miss, 거리/entity, 원 ray별 개수, footprint coverage·방향 편향, CPU/GPU/readback 시간, adaptive 추가 ray/query 수 |

반복 횟수, warm-up, 허용오차, 장비·RGL 버전은 `Docs/EXPERIMENT_PROTOCOL.md`에 정의된 조건을 따른다. 이 문서에는 측정값을 기입하지 않는다.

## 9. 열린 결정

- 네 후보(고정 링, 균일 격자/층화, 저불일치 수열, 적응형 추가)의 fixture별 비교 및 S1 reference 우선순위
- 선택된 후보의 footprint mapping, sample boundary 포함 규칙, N별 정확도-비용 trade-off
- 적응형 후보의 추가 query 비용·상한 및 정적 샘플 후보 대비 검출 개선의 수용 조건
- native RGL divergence 설정과 CPU 전각 설정의 수치 대응 관계
- 후보 중 return 선택을 CPU 후처리로 할지, native return mode를 공통 기준선으로만 둘지
- strongest 비교에 필요한 intensity/reflectivity field의 authoritative source
- non-hit 후보를 언제 compact하고 sidecar를 어떻게 저장할지
- sensor별 divergent profile을 한 graph에 batching하는 API 경계
- GPU 후보 생성으로 확장할 시점(현재 필수 선행 아님)

## 10. 후속 구현자가 만질 수 있는 정확한 표면

구현 승인 후 변경 후보는 다음으로 제한한다.

- `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h`: settings/metadata contract
- `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLDivergencePreprocessor.h` 및 대응 `Private` 구현 파일: 샘플 생성 reference
- `RGLUnifiedLidarSubsystem.h/.cpp`: unified work의 emitted-ray sidecar, grouping, lifecycle 경계
- `RGLidarSensorComponent.h/.cpp`: 개별 센서 snapshot과 profile 전달 경계
- `RGLCoordinateConverter.h/.cpp`: 기존 변환 계약 재사용(새 좌표계 금지)
- 관련 `Private/Tests/RGL*` 자동화 테스트: zero identity, metadata remap, 실제 교차/return 선택

이 목록은 현재 작업에서 수정하지 않는다. 생성된 Content/assets, native third-party binary, `AGENTS.md`, 공통 config는 이 계획의 변경 대상이 아니다. 구현과 검증이 끝날 때까지 본 문서와 `01_divergence_research-plan.md`는 설계 입력으로 인용되어야 한다.

## [계획] 추가 조사: 식·샘플·계약 보강 (2026-10-17)

### 출처 경계와 citation map

아래 출처는 2026-10-17(Asia/Seoul)에 Crossref 초록/서지 또는 원문 기술서를 실제 확인했다. 출처 사실은 제안 API를 검증하지 않으며, 구현·측정 완료 사실이 아니다. 상세 요약은 [`03_divergence_literature-summary.md`](03_divergence_literature-summary.md), 연구 단계와 source-to-decision 표는 [`01_divergence_research-plan.md`](01_divergence_research-plan.md)에 있다.

| refinement | 연결 출처 | 적용 범위와 한계 |
|---|---|---|
| CPU full-angle 명시 | Morozov (2006), DOI 10.1117/12.723042; RGL 고정 헤더 | CPU H/V는 사용자 결정에 따라 전각으로 정하고 내부 반각 H/2,V/2를 사용한다. 이는 프로젝트 계약이다. RGL header는 radians 및 native beam-width 주석의 근거이며 CPU/native 수치 대응은 별도 검증한다. |
| 타원 footprint·거리 스케일 | Harding & Carabajal (2005), DOI 10.1029/2005GL023471 | footprint 내부 구조와 instrument model 비교를 지지한다. 아래 식은 API-independent 설계 제안이며 실제 광학 profile/수신 감도는 모델링하지 않는다. |
| center+supplemental coverage | Pharr, Jakob, Humphreys (2023), pbr-book 4e URL | stratified sampling의 clumping 완화 원리만 적용한다. ray return 확률의 unbiasedness나 최적 N은 주장하지 않는다. |
| 실제 다중 후보·시뮬레이션 | Hofton et al. (2000), DOI 10.1109/36.851780; Luo et al. (2023), DOI 10.3390/rs15184529 | waveform decomposition/ray-tracing simulator의 문헌 사실을 후보 grouping 동기로 사용한다. RGL의 return semantics·성능을 대신 검증하지 않는다. |

### footprint 식과 샘플 의사코드 보정(제안)

설정 `H,V`는 **전각**이며 `α_h=H/2`, `α_v=V/2`로 둔다. 중심 ray에 수직인 정규기저 `u,v`, range `r`에서의 footprint 반축은

```text
A(r) = r * tan(α_h)
B(r) = r * tan(α_v)
q(a,b) = a*A(r)*u + b*B(r)*v,  a²+b² <= 1
direction = normalize(baseDirection + q(a,b)/r)
```

로 정의한다. 이는 원뿔 경계의 소각 근사 대신 tan을 쓰는 **프로젝트 제안식**이며, native beam width나 실제 송수신 감도를 재현한다고 말하지 않는다. H/V 중 하나가 0이면 해당 축 `A` 또는 `B`가 0인 선형 domain으로 퇴화한다.

```text
BuildSamples(base, settings):
  out <- [base with sampleIndex=0]       // center 고정
  if disabled or H==0 and V==0: return out
  points <- deterministic_domain_points(N, seed, stable_sample_key)
  for (i, (a,b)) in points:
    if a==0 and b==0: continue
    d <- normalize(base.direction + a*tan(α_h)*u + b*tan(α_v)*v)
    out.append(base with direction=d, sampleIndex=i+1)
  return out
```

`deterministic_domain_points`는 위 네 후보 중 하나로 구체화하며, 실제 배치 알고리즘과 경계 포함 여부, N 값은 **[S1에서 결정]**이다. 선택 시 domain 면적 coverage, 방향 중복, 얇은 표적 miss율, 후보 수와 비용을 함께 기록한다. center를 supplemental과 동일 확률로 가중한다는 주장은 하지 않는다.

### 후보·grouping·한계 계약

- 각 emitted ray는 `(StableSensorId, SensorId, CaptureSequence, LocalRayIndex, DivergenceSampleIndex, seed/model tag)` sidecar를 가진다. compact 위치나 배열 순서는 identity가 아니다. provenance를 복원할 수 없으면 capture 전체를 실패 처리하고 오류를 기록한다.
- `RGL_FIELD_RAY_IDX_U32`로 sidecar를 재매핑한 뒤 원 ray key `(StableSensorId, CaptureSequence, LocalRayIndex)`로 그룹화한다. 그룹 내부 실제 hit만 First/Second/Last/Strongest에 입력한다.
- miss 후보는 내부 coverage 통계에 남길 수 있으나 output hit로 변환하지 않는다. 한 hit에서 hidden return을 복제·합성하지 않는 기존 규칙을 유지한다.
- Luo의 simulator가 single-ray/multi-ray을 비교했다는 사실은 샘플 수 trade-off의 조사 근거일 뿐이며, 그 수치·모델을 RGL 또는 이 구현으로 일반화하지 않는다. intensity/reflectivity 선택 기준과 수신 waveform은 이 문서 범위 밖이며 `[보류]`다.

### 측정 수용 기준(계획)

native 결과를 정답으로 간주하지 않고, 큰 평면·얇은 기둥·두 깊이 판·모서리/가림·빈 공간에서 hit/miss, entity·거리 일치율, 원 ray별 return 개수, footprint coverage를 기록한다. 비용은 preprocess/graph/readback/postprocess의 중앙값·p95·표준편차와 ray 배수로 분해한다. 반복 횟수·warm-up·허용오차는 `Docs/EXPERIMENT_PROTOCOL.md`를 따르며 측정값을 이 문서에 미리 쓰지 않는다.
# 공통 adapter의 현재 경계 — 2026-11-01 [구현·검증 진행]

[DVG-MAIN-01](stage-records/DVG-MAIN-01.md)에 실제 입력·단위·키·Scene 수명·리턴 정책·raw·실패 경계를 기록한다. 일반 리턴은 실제 서로 다른 sample만 선택하고 native-reference의 명시적 비교 설정만 source의 중복 slot/중심축 투영을 보존한다. 메쉬 proposal은 hit가 아니며 반드시 추가 closest-hit query를 수행한다. Strongest의 현재 점수는 native query intensity이고 S4 물리 규칙의 검증은 남아 있다.

native angular-ray가 적용된 실제 `CenterPoses`의 위치를 후처리 원점으로 사용한다. native 통합 world-space 각도 노이즈가 움직인 원점을 적용 전 snapshot 위치로 대체하지 않는다. native/CPU 후처리 모두 RGL m → sensor-local UE cm 경계를 한 번만 변환하고 signed distance를 보존한다. FIRST 4→10센서의 기능·수신·전체 live 결과는 stage의 실행별 범위이며 모든 return/물리 정확도/성능 완료를 뜻하지 않는다.

[DVG-RETEST-12](stage-records/DVG-RETEST-12.md)의 후속 비교에서는 공통 profile의 direct-native U-N, 센서별 설정의 I-N, 기존 공통 설정 손실 진단을 분리한다. sample 실제 XYZ와 native 중심축 투영은 별도로 보존하고, 모든 조건의 전체 완료 latency와 stage 시간을 같은 정의로 수집한다. 기존 기능 실행의 부분 시간 합계는 새 전체지연 기준선이 아니다. Noise OFF 재시험은 보고서 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_RETEST_12_2026-11-01.md`)의 실행 ID로 수집했고, 두 CPU 경로 모두 성능 목표에 미달했다. 2번의 중심 miss·다른entity·삼각분할 의존성도 재현했다. 후보는 실제 교차로 검증하며, Native 중심축 XYZ와 CPU2 실제 XYZ를 구분한다. 다음 개선 후보인 더 조밀한 BVH 기각·clipping 계수/버퍼 재사용·immutable 입력 병렬화는 아직 구현·효과 측정 전이다. Noise 결합은 사용자 지시로 생략했다.


## 2026-11-08 FrustumMask 순차 개선 [계획]

문자열 원 ray 키를 GUID·uint64 capture·local ray 구조체 키로 대체(비트 32), FIRST 선택의 불필요한 정렬 생략, query 배열 예약·결과 이동 순으로 하나씩 구현·검증한다. 각 단계는 직전 채택 마스크와 같은 바이너리로 고정 pose 4센서의 선택 리턴 및 원본 ROS 2 payload exact 비교를 먼저 통과해야 한다. 이어 후보 B 3회 종료 후 기준 A 3회, 매회 World 재생성·10초 예열·30초 측정, Noise OFF·FIRST·10센서×1,224ray·H/V 전각 0.15°·보조 한도 57·FrustumMask·NullRHI PIE를 유지한다. 처음 기준은 XYZ 발행 마스크 14다. 각 단계 최대·p95·100 ms 이상 배치, 완료·누락·Worker 세부 시계를 기록한 후 다음 변경에 착수한다. Sample 식별자·중복/유효성 검사·동률 우선순위·실제 교차·좌표·native 동기화 계약은 유지한다. 원시 자료는 Artifacts/DivergenceRuntime/frustum-followup-20261108-01 및 고유 실행 ID에 보존하며 실센서·모듈 전체 완료를 판정하지 않는다.


### 2026-11-08 RGL range 경계의 float 반올림 [구현·검증]

이동 재생성 진단에서 RGL float hit를 double로 검증한 anchor가 100 m 상한보다 0.091 mm 큰 입력을 재현했다. Propose의 probe 범위 검사에만 `16 * float epsilon * max(1 cm, max range cm, abs(origin cm), abs(hit cm))`의 변환 오차 예산을 둔다. 기존 0.1 cm 공선성 검사는 유지한다. 실제 BVH/clipping 범위·query range·hit XYZ·거리·리턴은 확장하거나 clamp하지 않는다. 세 메쉬 경로의 경계 허용·실제 범위 초과 거부·범위 밖 삼각형 제외를 회귀 검사한다. 실패 실행 key/keydiag 원시는 보존하고 성능 집계에서 제외한다.


### 2026-11-08 순차 검증 결과 [측정·일부 보류]

[DVG-MESH-KEY-01](stage-records/DVG-MESH-KEY-01.md)과 [DVG-MESH-FIRST-01](stage-records/DVG-MESH-FIRST-01.md)은 각3회 World 재생성·exact fixture와 원본 ROS 검증을 통과했다. 비트32는 GUID·uint64 capture·local ray 중복 키를 구조체로 저장하고 관리 ID가 다른 중복도 거부한다. 비트64는 비 Native 호환 FIRST에서 사용하지 않는 정렬을 생략하지만 모든 후보 유효성·중복·중심·거리 동률 sample 우선순위는 유지한다. [DVG-MESH-STORAGE-01](stage-records/DVG-MESH-STORAGE-01.md)의 비트128은 query·중심 요청·raw 후보의 배열 용량 예약과 임시 hit/return 이동이며 실제 교차·miss·메쉬 참조를 보존한다. 출력 검증은 통과했으나 기준GPU 부하와 재시도 유휴 실패로 성능 비교는 보류했다. 사용자 지시로 현재 결과를 정리하고 추가 계측을 종료했다. 비교권장110, 보류238, 기본0이며 실행 runner는0..255 마스크를 수용한다. 경계 검증의 float 허용오차는 probe에만 적용하고 query/clipping 범위·출력은 유지한다. 반복별 수치·실패·재현 명령 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md`).
