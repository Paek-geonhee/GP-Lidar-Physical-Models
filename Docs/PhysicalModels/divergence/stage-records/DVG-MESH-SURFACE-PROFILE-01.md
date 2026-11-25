# DVG-MESH-SURFACE-PROFILE-01 구현 기록

**종결 (2026-11-21).** 이 기록은 복원 전 실행 이력이다. VisibleSurface 후속 최적화의 성능 채택에 실패해 이 단계의 런타임 변경을 회수했다. 최종 판정과 복원 검증 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_CLOSEOUT_2026-11-21.md`)

- 모듈과 소유자는 Divergence, main이다.
- 시작일은 2026-11-20이다. 상태는 `[측정]`이다.
- 원시 실행 경로는 `Artifacts/DivergenceRuntime/visible-profile-20261120-01`이다.

2026-11-21 갱신: 11월 20일 성능은 사용자 중단·다른 UE 작업 가능성이 있는 잠정 자료로 보존한다. 현재 측정 근거는 `Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01`의 새 운영 3쌍이다. 동일 소스·바이너리에서 기능 게이트를 다시 확인하고 다른 UE Editor의 주기적 감시를 적용했다. 최신 결과 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_REVALIDATION_2026-11-21.md`)

## 핵심 개념과 설계

[연구 계획](../01_divergence_research-plan.md), [핵심 개념](../02_divergence_core-concepts.md), 사전 계획 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NEXT_OPTIMIZATION_PLAN_2026-11-20.md`)을 따른다. 검증용 fixture에서 확인한 캡처 시각·발행 횟수 기록, 출력 대조·오류 주입 및 수명 회귀를 main에 반영했다. 평상시 통합 발행과 센서별 점군의 의미를 보존한다.

VisibleSurface의 entity BVH 구축 경과, 내부 가림 검사 시간·차폐·불확실 건수를 Worker 결과와 캡처 CSV까지 전달한다. 병렬 작업의 실행 시간 합·최대와 dispatch부터 callback 시작까지 최대 지연도 기록한다. 이 시작 지연은 이전 묶음 실행과 스케줄링을 포함한다. 개별 묶음이 OS 큐에서 기다린 시간으로 해석하지 않는다. 작업별 값은 소유 배열에 기록하고 ParallelFor 완료 후 병합한다.

## 트러블슈팅

초기 Editor 빌드는 기본 VS 2022 환경 탐색에서 중단됐다. 현재 UE 5.8.4 설치는 VS 2026을 인식하며, UBT 소스가 지원하는 `-2026 -CompilerVersion=14.44.35207`로 재시도한다. 기존 2026-11-17 성능과 새 환경의 계측을 같은 반복군에 합치지 않는다. 소스·DLL·맵 해시와 실제 UBT 로그를 새 실행 ID에 보존한다.

## 자동화 테스트 결과

Editor/Game 빌드 passed. 실제 RGL 기하 32조건과 오류·종료, 관련 RGL 회귀 28개 passed. 과거 고정 4센서 기록과 VisibleSurface 128개·EllipticalCone 152개 원본 payload가 동일했다. `four-output-comparison.json`, `regression-a1/result.json`.

새 World 10센서 3쌍에서 Cone 평균/p95/최대는 74.73/80.16/88.78 ms, VisibleSurface는 179.90/186.86/208.29 ms였다. Cone은 900배치 완료·busy-drop/미발급 0/0, VisibleSurface는 448배치 완료·449/3이었다. 완료한 모든 배치의 원본 메시지를 받았다. 양쪽에서 교차 query 2회·통합 발행 1회를 확인했다. 후보 준비 평균 10.15/145.13 ms, VisibleSurface BVH 구축 평균 1.69 ms였다. `summary.json`.

위 11월 20일 수치와 합산하지 않은 11월 21일 운영 3쌍은 Cone 평균/p95/최대 80.83/88.73/100.65 ms, VisibleSurface 186.07/194.72/259.84 ms였다. 완료 897/445, busy-drop 3/444, 미발급 0/11이며 원본 기대 메시지를 모두 수신했다. 후보 준비는 10.58/146.37 ms였다. 실제 기하·4센서·오류·종료·28개 회귀와 현재 통합 CPU 경로의 4→10센서 RViz2 검사를 새로 통과했다. `isolated-revalidation-20261121-01/operating-summary.json`, `final-validation.json`.

## 커밋 확정 근거

main의 계측·회계·오류 주입 연결과 고정 4센서 회귀, 새 환경의 10센서 비교를 완료했다. VisibleSurface는 현 조건에서 품질 보완과 비용 증가가 함께 관측돼 성능 채택을 보류한다. 후속 단일 변경은 `DVG-MESH-VISIBILITY-ORDER-01`로 분리했다. 커밋은 수행하지 않았다.
