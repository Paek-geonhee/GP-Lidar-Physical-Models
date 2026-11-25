# DVG-MESH-BOUNDS-BLOCKER-01 구현 기록

**종결 (2026-11-21).** 이 기록은 복원 전 실행 이력이다. VisibleSurface 후속 최적화의 성능 채택에 실패해 이 단계의 런타임 변경을 회수했다. 최종 판정과 복원 검증 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_CLOSEOUT_2026-11-21.md`)

- 모듈·소유자는 Divergence·main이다.
- 실행 ID는 `bounds-blocker-20261121-01`이다. 선별까지 `[측정]`, 기본 적용은 `[보류]`다.

## 핵심 개념과 설계

`-RGLDvgVisibleRangeCull`은 실제 중심 hit가 확보된 빔의 초기 후보 검색에 적용한다. 센서 원점을 메시 로컬로 옮기고, 각 축의 AABB 최소·최대 오프셋과 스케일의 절댓값으로 거리 하한과 상한의 제곱을 구한다. FIRST는 하한이 중심 거리보다 1 cm 넘게 멀고, LAST는 상한이 1 cm 넘게 가까울 때 기각한다. 기존 shortlist의 1 mm 개선 기준과 동률 처리도 같은 식으로 적용한다. 엔티티 루트와 하위 메시 경계에서 이 검사를 쓴다. 엔티티 루트만 비교하는 진단은 `-RGLDvgVisibleRangeEntityOnly`로 분리할 수 있다.

엄격 비교와 1 cm 여유는 원뿔 솔버의 삼각형 반공간 tolerance, 안쪽으로 최대 0.02 cm 이동하는 조준 보정, 좌표 변환의 수치 오차를 고려한다. 보수적 여유를 적용할 수 있도록 절대 스케일 0.25~4, 최단 월드 높이의 하한 2 cm, 단위 쿼터니언 및 위치·범위 100,000 cm 제한을 둔다. 최단 높이는 불변 메시 빌드에서 계산하고, 변환·경계 인증은 캡처의 엔티티마다 한 번 계산한다. 중심 miss나 인증을 통과하지 못한 메시에는 기존 탐색을 적용한다. 가림 검사나 재조준에서 거리 기각을 사용하지 않는다.

`-RGLDvgVisibleReuseBlockerRay`는 같은 광선의 월드·로컬 slab에서 원점의 축별 여유 계산용 값과 평행 여부를 준비한다. 메시 로컬 삼각형의 주축·부축과 shear 계수는 첫 삼각형 검사에서 계산해 같은 로컬 광선의 뒤쪽 검사에 쓴다. 기존 나눗셈, 교차 범위, 가장 가까운 거리 갱신과 entity/triangle 동률은 보존한다. 두 플래그는 독립적이며 기본값은 OFF다. `distance_rejected_nodes`, `prepared_blocker_rays`를 배치 CSV에 연결했다. 선행 비용 분석 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_CANDIDATE_COST_2026-11-21.md`)

## 트러블슈팅

첫 Editor 빌드에서 MSVC C4702가 템플릿 분기 뒤 도달 불가능한 반환을 탐지했다. `if constexpr`의 반대 경로를 명시하고 재빌드했다. 캡처 앵커의 메시 엔티티 인증은 광선 반복에서 캡처 스냅샷 준비로 옮겼다.

## 자동화 테스트 결과

독립 C++ 14/14 그룹을 통과했다. 스케일이 다른 AABB의 FIRST/LAST 거리와 동률 경계, 중심 miss, 음수·0·비정규화 방향, 가변 최근접 거리에서 준비한 slab·삼각형 교차식을 확인했다.

Editor/Game Win64 Development 빌드와 공통 RGL 28개가 통과했다. 기준·거리·블로커의 실제 기하 32조건은 일치했다. 추가 4센서 통합 실제 RGL의 중심 miss·부분 가림 8조건과 오류·종료 회귀를 각각 통과했다. 고정 4센서 원본의 대응 payload는 거리 기각 128개, 블로커 재사용 140개가 기준과 일치했다. 10센서 완료 428배치의 원본 4,280개를 모두 수신했다. 상세 결과 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_BOUNDS_BLOCKER_2026-11-21.md`)

## 커밋 확정 근거

이 단계의 기하·4센서·오류·종료·선별을 통과한 실행을 보존했다. 블로커 계산 재사용에서 가시성 작업 합과 평균은 낮아졌으나 선별 기준을 충족한 후보는 없었다. 기본 적용은 보류하고 조건부 3쌍은 실행하지 않았다. 커밋은 수행하지 않았다.
