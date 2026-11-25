# DVG-MESH-CONE-01 구현 기록

- 모듈과 작업공간은 Divergence, `main`, `C:/Users/user/Desktop/GP`다.
- 기준 커밋은 `e53544f80545bca9cda1f0c2e6f1141c9b3cddc5`이며 실행 소스는 작업 트리다.
- 기록일은 2026-11-06 (Asia/Seoul)이다.

## 핵심 개념과 설계

`FRGLMeshFrustumMask`는 Assarsson·Möller의 AABB와 평면 마스킹을 mesh-local BVH에 적용한다. 내접 16각형과 거리 평면을 빔마다 계산하고, 부모 상자가 완전히 포함된 평면을 자식 검사에서 생략한다. 같은 plane 순서와 triangle index 순서로 기존 정점 평균 조준점을 만든다. 조밀한 1차원 경계에서 오기각을 줄이기 위해 local plane의 support 값에 연산 규모에 비례한 slack을 둔다. [논문 원문](https://www.cse.chalmers.se/~uffe/vfc_bbox.pdf).

`FRGLEllipticalConeIntersection`은 Emre 외의 정점·원뿔–모서리 근·원뿔–평면 축 극점을 이용해 연속 타원 빔 안의 표면점을 제안한다. 외접 마스크로 BVH를 먼저 줄이고, 원 ray마다 유클리드 거리 기준의 bounded heap으로 FIRST 또는 LAST 조준점을 고른다. 수치상 가능한 거리 경계의 교점을 모서리와 후보 간 선분에서도 찾는다. 탐색한 조준점 가운데 순위를 매기며, 연속 표면 전체의 유클리드 거리 극점이나 완전한 가시 영역을 보장하는 풀이에는 해당하지 않는다. [논문 원문](https://onlinelibrary.wiley.com/doi/full/10.1111/cgf.70230).

`FRGLMeshGuided::Propose`의 `EMeshGuidedPath`와 `SetDivergencePreprocessor`의 세 번째 인자에서 `Legacy`, `FrustumMask`, `EllipticalCone`을 선택한다. 기본은 기존 `Legacy`다. GT에서 고른 경로를 capture의 값 스냅샷에 담는다. 대상 entity와 mesh/Scene 세대, 원 ray와 조준점 sidecar, 실제 RGL 결과의 원래 귀속 및 리턴 선택은 기존 계약을 따른다. `EllipticalCone`의 활성 조준은 FIRST/LAST를 지원한다. 중심 miss·다른 entity 검색 확대와 가시 영역 분할은 별도 단계다. [연구 계획](../01_divergence_research-plan.md), [개념](../02_divergence_core-concepts.md), [통합 계획](../04_divergence_integrated-implementation-plan.md), [공통 구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md).

## 트러블슈팅

- 초기 UBT 설정은 삭제된 Visual Studio 2022를 찾았다. 이미 설치된 Visual Studio 2026을 `-Compiler=VisualStudio2026`으로 지정했고 기존 MSVC 14.44 계열을 선택했다.
- 첫 자동화 `dvg2-papers-contract-20261106-01`의 `ConeGeometry`는 radial near 시험의 중심 hit가 허용 거리보다 가까워 정상적으로 입력 거부됐다. 범위 안 100.5 cm 중심 표면을 추가하고, 축 깊이 100 cm에 있지만 방사 거리가 하한을 만족하는 별도 표면을 확인하도록 고쳤다. 유효 후보와 범위 밖 후보가 거리 경계를 사이에 두는 경우 선분의 범위 교점을 추가한다.
- 평면 마스크는 수치상 경계에 걸치는 노드를 하위 검사로 보낸다. 타원 방식은 고정 광선 예산 아래 일부 표면과 공유 모서리에서 목표를 바꿀 수 있으므로 의도한 조준과 실제 교차를 구분해 기록한다.

## 자동화 테스트 결과

- UE 5.8 Editor와 Game Development Win64가 통과했다. 빌드 로그와 계약 runner는 `Artifacts/DivergenceRuntime/mesh-papers-20261106-01/`에 있다.
- `dvg2-papers-contract-20261106-02`에서 `RGL.Divergence.MeshGuided.*`, `RGL.Divergence.Main.*`, `RGL.Scene.*`, `RGL.Sensor.*` 기능 회귀 13/13을 통과했다. 실제 RGL 교차 시험에서 Legacy와 FrustumMask의 query CSV 64행과 sample CSV 451행은 바이트 단위로 같았다. EllipticalCone은 FIRST/LAST에 대해 조준 후보와 실제 교차 귀속을 확인했다. [실행 판정](../../../../Artifacts/DivergenceRuntime/dvg2-papers-contract-20261106-02/runner-result.json).
- grazing FIRST에서 타원 경로가 낸 두 조준점 중 한 방향은 실제 RGL miss가 됐다. 같은 장면의 FIRST 실제 거리는 Legacy 9.9507 m, 타원 9.9871 m, 직접 Native 9.9121 m였다. 반면 grazing LAST는 Legacy 10.0496 m, 타원 10.0995 m, Native 10.0880 m였다. 타원 경계가 연속적이어도 점 하나를 겨냥하는 단계와 실제 hit의 차이는 남으며, 후보 품질이 모든 조건에서 좋아졌다는 근거는 없다. [타원 실제 교차 raw](../../../../Artifacts/DivergenceRuntime/dvg2-papers-contract-20261106-02/mesh-cone-samples.csv).
- StreetCanyon에서 세 경로를 4→10센서 순으로 각각 직렬 실행했다. 10센서는 `10 × 1,224` 원 ray, Noise OFF, H/V 전각 0.15°, FIRST, 0.01–100 m, 원본 ROS, 실제 PIE NullRHI, 보조 ray 한도 57, World 유지다. zero/native/CPU 각각 10초 예열과 30초 계측을 한 번 수행했다. 세 10센서 실행은 동일 C++·Editor DLL·Native DLL·map으로 확인했고, 시작 GPU 평균은 모두 0%였다. 4센서 FrustumMask는 시작 CPU 평균 36.33%로 진단 옵션을 사용했으며 그 구간은 기능 게이트로만 사용했다. [사전 비교 조건](../../../../Artifacts/DivergenceRuntime/mesh-papers-20261106-01/preregistered-conditions.json).
- 실행 ID는 `dvg2-papers-{legacy|frustum|cone}-{gate4|keep}-20261106-01`이다. 여섯 실행에서 Automation·원본 ROS 수신·capture 및 구간 회계를 통과했다. [전체 실행별 수치와 동일성 검사](../../../../Artifacts/DivergenceRuntime/mesh-papers-20261106-01/summary.json).

10센서 통합 CPU 경로의 진단 결과다. 시간은 ms, 삼각형과 광선은 capture당 평균이다.

| 경로 | 배치 평균 | 배치 p95 | 후보 구성 | 삼각형 검사 | 제출 광선 | 요청 Hz | busy-drop |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Legacy | 512.60 | 606.66 | 397.53 | 502,078 | 40,791 | 2.00 | 5.00% |
| FrustumMask | 195.43 | 223.90 | 100.58 | 180,544 | 40,782 | 4.93 | 0.68% |
| EllipticalCone | 206.67 | 245.59 | 104.28 | 180,695 | 40,527 | 4.47 | 8.21% |

Legacy 대비 FrustumMask의 후보 구성은 74.70%, 배치 평균은 61.87% 줄었다. EllipticalCone은 각각 73.77%, 59.68% 줄었다. 두 경로 모두 BVH 탐색 구간 자체는 길어졌고, 삼각형 검사 진입이 약 64% 줄어 clipping/교차 구간이 335.60 ms에서 61.03/64.76 ms로 줄었다. RGL 요청~회수 구간은 10.77/9.92/10.72 ms였고, 실제 ray 제출량은 비슷했다. 두 새 경로의 차이는 이 단일 반복에서 11.23 ms였으며, 직접 Native도 FrustumMask 실행의 50.66 ms에서 EllipticalCone 실행의 70.73 ms로 달라져 두 새 경로의 작은 차이에 대한 인과 판정은 보류한다. 목표 10 Hz 중 미발급 슬롯은 240/152/166개였으며 실제 발급 후의 busy-drop과 분리했다.

동일 원시 계측에서 준비·대기, 중심·보조 query, 후보 구성의 세부 단계, 선택·발행, Worker 잔차를 배치당 한 번씩 재집계했다. 파이프라인 단계별 시간 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_MESH_PIPELINE_TIMING_2026-11-06.md`).

### 2026-11-14 통합 A/B 재검증

2026-11-14 [측정] StreetCanyon 10센서의 Legacy·FrustumMask·EllipticalCone을 World 유지·재생성에서 각 3회 비교했다. 원본 ROS 2 수신·capture 회계·World 식별과 기하 fixture를 확인했다. Legacy 대비 검사 삼각형과 전체 평균이 줄었고, Native 대비 성능과 중심 miss의 coverage 목표는 남았다. 54개 정상 구간의 원본 수신, 10센서 capture·배치 회계, 동일 소스·바이너리와 World 식별을 확인했다. 독립 스냅샷의 Editor·Game Win64 Development 빌드와 기준·최적화 모드별 순수 기하 및 관련 회귀를 통과했다. 빌드·회귀 근거 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/geometry-verification.json`) 통합 A/B 판정 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/UNIFIED_AB.md`)

## 커밋 확정 근거

메쉬 기하·조준점 계산 및 그 순수 자동화의 독립 소스 경계를 사용한다. 새 경로의 후보 비용과 전체 지연은 Legacy보다 낮았으며, 같은 예산의 고정 표적을 실제 RGL 교차로 확인했다. Native 성능 목표·중심 miss coverage와 공통 운영 런타임의 독립 통합은 후속 범위다. 코드의 기본 메쉬 경로는 Legacy다. 통합 A/B 판정 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/UNIFIED_AB.md`)

2026-11-14 [검증] 공통 capture·Scene·통합 운영 소스에 연결했다. 분리한 소스에서 Editor·Game 빌드, RGL 기능 회귀 및 ROS 2 원본 수신을 검증했다. 운영 단계와 재검증 근거 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceRuntime_2026-11-14/README.md`)
