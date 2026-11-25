# DVG-MESH-CANDIDATE-COST-01 구현 기록

**종결 (2026-11-21).** 이 기록은 복원 전 실행 이력이다. VisibleSurface 후속 최적화의 성능 채택에 실패해 이 단계의 런타임 변경을 회수했다. 최종 판정과 복원 검증 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_CLOSEOUT_2026-11-21.md`)

2026-11-21, Divergence·main, `[측정]`. 원시 실행 ID `candidate-cost-20261121-01`. 플래그의 기본 적용은 `[보류]`다.

## 핵심 개념과 설계

하나의 빔에서 계산한 월드 FrustumMask 평면을 엔티티 로컬 변환에 재사용하는 `-RGLDvgVisibleReuseFrustum`과, 재조준에서 불변 표면 ID 범위로 대상 표면이 없는 메시 노드만 기각하는 `-RGLDvgVisibleSurfaceIndex`를 독립 구현했다. 표면 인덱스는 캡처의 mesh·surface groups 쌍에만 유효하다. 중심 miss와 가장 가까운 블로커, 거리 동률, 재조준 순서, 원 광선당 보조 0~1개와 단계별 센서 전체의 공유 RGL 제출을 보존한다.

`-RGLDvgVisibleProfileStages`는 기존의 통합된 가시성 측정을 최근접 블로커와 재조준으로 나눈다. 작업 시간 합을 담당 묶음별로 기록하고, 병렬 처리 경과와 결과 조립을 배치 단위로 별도 저장한다. 계획과 데이터 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_CANDIDATE_PLAN.md`) · 측정 결과 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_CANDIDATE_COST_2026-11-21.md`)

## 트러블슈팅

시작 유휴 미달과 외부 UE가 감지된 시도는 원시 파일을 유지하고 각각 제외했다. 외부 UE가 종료된 뒤 같은 조건에서 새 ID로 재측정했다. 표면별 가지치기 성능 회차에서 최대 381.27 ms 배치 중 후보 병렬 처리 335.59 ms를 관측했다. 이번 단일 회차에서 원인까지 확정하지 않았다. 가림 내부 시간은 상세 타이머 ON에서만 기록하며 성능 비교는 OFF로 맞췄다.

## 자동화 테스트 결과

- Editor/Game 빌드 passed. UE 5.8.4, VS 2026 설치의 MSVC 19.44.35229와 SDK 10.0.22621.0. 실행 폴더의 `build-editor.log`, `build-game.log`.
- 세 조건의 실제 RGL 기하 32조건 및 발행 오류·복구·빈 배치·센서 재등록·pending 종료 passed. 두 변경 모두 기하 결과 CSV가 기준과 정확히 같았다. 공통 RGL 회귀 28/28 passed.
- 고정 4센서 원본의 layout+payload는 동일 요청 번호에서 프러스텀 재사용 104개, 표면 가지치기 88개, 상세 진단 116개가 기준과 일치했다. 측정 완료 메시지 누락 0.
- 10센서 기준·프러스텀·표면·분해 각 1회에서 완료 579배치, 원본 5,790/5,790 수신, 처리 실패 0. 배치마다 공통 교차 query 2회와 통합 발행 1회를 확인했다.
- 상세 진단에서 후보 준비 132.44 ms, 병렬 처리 130.07 ms. 병렬 작업 누적에서 초기 탐색 819.71 ms, 블로커 491.33 ms, 재조준 187.80 ms를 관측했다. 실행당 계측 경계와 누적 시간을 구분한다.

## 커밋 확정 근거

이 단계의 범위는 세부 계측과 구현한 두 독립 조건의 기능·선별 측정이다. 두 조건 모두 사전 선별을 통과하지 못해 기본 적용과 3쌍 확증은 보류했다. 프로젝트 지연 목표를 충족한 Stage로 해석하지 않는다. 커밋은 수행하지 않았다.
