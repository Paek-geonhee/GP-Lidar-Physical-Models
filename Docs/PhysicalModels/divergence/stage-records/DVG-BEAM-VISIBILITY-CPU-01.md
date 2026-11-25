# DVG-BEAM-VISIBILITY-CPU-01 · 빔 전체의 가시 표면 CPU 참조 경로

2026-11-21 [구현·검증] · 고정 4센서 가시 표면과 단계별 공유 제출 확인. 빔 경계 정밀도에 잔여 오차가 있으며 처리시간은 미측정이다.

## 핵심 개념과 설계

**탐색 입력은 중심 광선의 명중 엔티티가 아니라, 전체 장면 스냅샷과 빔의 원점·기저·발산각이다.** `SetDivergencePreprocessor(true, ERGLDivergenceMethod::MeshGuided, EMeshGuidedPath::BeamVisibilityReference)`로 선택한다. 실행 옵션은 경로 4(`-RGLDvgMeshPath=4`, PowerShell 하네스 `-MeshPath beam-reference`)다. 기존 EC는 2(`cone`), 기존 VisibleSurface는 3(`visible`)이다. 새 경로가 사용하는 보조 광선은 원 빔당 최대 1개다. 0 예산에서는 중심 광선만 사용하고, 영각·비활성은 기존 identity 경로를 따른다.

1. Worker가 기존 엔티티·메시 BVH를 순회한다. 검색은 센서 원점부터 시작한다. 실제 타원 빔과 겹친 삼각형을 앞뒤 모두 수집하므로 근거리 한계 안쪽이나 뒷면인 물체도 차폐물로 작용할 수 있다. 기준 좌표는 UE 빔 로컬 cm, +Z 전방이며 판정 거리는 원점에서의 방사 거리다.
2. 표적 삼각형에서 각 차폐물의 그림자 영역을 뺀다. 그림자는 센서 원점과 차폐 삼각형의 세 변이 만드는 세 반공간 및 차폐 삼각형 평면 뒤쪽의 교집합이다. 이 네 평면으로 표적을 순차 분할하면, 빔 단면으로 투영했을 때 동일 방향이고 차폐물보다 먼 부분만 제거된다. 두 면이 교차해 깊이 순서가 바뀌는 경우도 같은 계산을 쓴다. 동일 깊이에서는 차폐를 강제하지 않으며 최종 동률의 실제 첫 교차는 RGL 결과에 따른다. 차폐 순서는 엔티티·삼각형 번호로 고정한다.
3. 남은 볼록 조각을 삼각 분할하고 타원 원뿔과 유효 거리 구간에서 FIRST 또는 LAST 방향을 고른다. 기울어진 면과 비대칭 빔에서는 타원 둘레 거리의 정지점을 반각 치환 4차식으로 추가 검사한다. 부동소수점 제출이 가림 경계를 넘는 문제를 줄이기 위해 조각 안쪽으로 줄인 삼각형에서도 조준 가능성을 확인한다. 꼭짓점 이동량은 최대 0.2 mm이며, 이를 출력 거리의 보장 오차로 해석하지 않는다. 입력 삼각형·가시 조각·예산으로 인해 한 점만 남는 극단적인 접선, 공면 중첩, 얇은 틈에서의 실제 동작은 검증 대상이다.
4. 실제 각도 Noise가 반영된 중심 pose는 모든 센서의 첫 공유 교차에서 얻는다. 중심 miss도 보조 탐색 대상으로 유지한다. 선택된 조준 방향은 모든 센서에 대해 한 배열에 합치고 두 번째 공유 RGL 그래프로 확인한다. 보조 방향이 0개이면 해당 단계는 생략한다. RGL의 실제 첫 교차에 앞면·반전 변환 검사를 적용하고 실제 world m XYZ만 반환한다. 예측한 엔티티·삼각형·조준점과 실제 엔티티·교차점은 기존 sample sidecar의 별도 필드에 남는다. 그 뒤 원래 센서·ray 식별자를 복원하고 기존 Noise 후처리와 통합 발행을 따른다. [런타임](../../../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp) · [가시 영역 차집합 구현](../../../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLBeamVisibilityReference.cpp)

기술 선택의 근거는 Heckbert·Hanrahan의 직접 빔 가시 영역 분할과 Emre·Kanak·Steinberg의 연속 타원 원뿔 교차다. 이번 구현은 첫 논문의 가시 영역을 센서 원점 기준 반공간으로 표현하고, 두 번째 연구의 기하 모델을 프로젝트의 거리 범위 및 실제 RGL 리턴과 결합했다. 논문의 성능 수치를 이 경로에 적용하지 않았다. 열람일 2026-11-21. [Heckbert·Hanrahan, SIGGRAPH 1984](https://my.eng.utah.edu/~cs6958/papers/p119-heckbert.pdf) · [Emre 등, Computer Graphics Forum 2025, DOI 10.1111/cgf.70230](https://ssteinberg.xyz/2025elliptical_cones/2025_elliptical_cone_tracing.pdf) · 대안 비교 및 평가 기준 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_VOLUME_SURFACE_SELECTION_2026-11-21.md`)

## 트러블슈팅

가장 가까운 차폐물을 찾기 전에 검출 최소 거리로 BVH를 자르면 센서 앞의 불투명 물체가 사라질 수 있다. 탐색용 거리와 리턴용 거리를 분리했다. 빔과 겹칠 수 있는 엔티티의 토폴로지가 누락되면 참조 결과를 오류로 처리한다. 표면 후보 수에 임의 상한을 두지 않으므로 한 빔에 겹친 삼각형·부분 가림 조각이 많으면 CPU 시간과 메모리 사용량이 커질 수 있다.

## 자동화 테스트 결과

최종 작업 트리에서 UE 5.8 Win64 Development의 GPEditor·GP 컴파일 및 링크가 통과했다. [Editor 빌드](../../../../Artifacts/DivergenceRuntime/beam-volume-cpu-20261121-01/GPEditor-checked.log) · [Game 빌드](../../../../Artifacts/DivergenceRuntime/beam-volume-cpu-20261121-01/GP-checked.log)

실행 `beam-four-20261121-01`에서 실제 PIE 36캡처·144건을 채점했다. CPU 참조는 핵심 세 장면 24/24와 대조 장면 24/24, 반환점 가시 앞면 32/32, 공유 교차 중심 12회·보조 8회를 확인했다. 모든 제출에 4센서가 포함됐다. LAST 두 점의 횡방향 반경 초과가 1 μm를 넘었다. 외부 ROS 2 수신·성능은 미측정이다. 비교 보고서와 원시 결과 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_VISIBILITY_FOUR_SENSOR_COMPARISON_2026-11-21.md`)

## 커밋 확정 근거

고정 장면의 표면·거리·공유 제출 판정은 통과했다. 1 μm 빔 여유 검사에서 미통과 사례가 남아 구현 커밋과 Native 대체 판정은 보류한다.
