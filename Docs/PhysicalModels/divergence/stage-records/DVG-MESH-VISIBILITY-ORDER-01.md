# DVG-MESH-VISIBILITY-ORDER-01 구현 기록

**종결 (2026-11-21).** 이 기록은 복원 전 실행 이력이다. VisibleSurface 후속 최적화의 성능 채택에 실패해 이 단계의 런타임 변경을 회수했다. 최종 판정과 복원 검증 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_CLOSEOUT_2026-11-21.md`)

- 모듈·소유자는 Divergence·main이다.
- 최종 기록일은 2026-11-21이며 상태는 `[측정]`이다. 기본 적용은 `[보류]`다.
- 현재 근거는 `Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01`이다. 11월 20일 `visibility-order-20261120-01` 성능은 사용자 중단·경합 가능성이 있는 잠정 자료로 분리한다.

## 핵심 개념과 설계

[연구 계획](../01_divergence_research-plan.md), [핵심 개념](../02_divergence_core-concepts.md), [실험 조건](../../../EXPERIMENT_PROTOCOL.md#dvg-mesh-visibility-order-01-가림-bvh-방문-순서-계획)을 따른다. 앞선 10센서 3쌍에서 VisibleSurface의 후보 준비 평균은 145.13 ms였고 BVH 구축은 1.69 ms였다. 가림과 탐색의 병렬 누적 벽시계가 비슷해 가림 BVH의 방문 순서를 단독으로 비교한다.

기존 보수적 ray/box slab 함수가 ray parameter의 진입 거리도 선택적으로 반환한다. 새 경로는 entity/mesh BVH에서 가까운 경계부터 방문하고, 현재 가장 가까운 blocker보다 뒤에 있는 노드를 생략한다. 삼각형 교차 계산과 거리 동률의 entity/triangle 판정은 기존 코드를 공유한다. 비정규화 local 방향과 음수 방향의 진입 거리도 독립 회귀에서 확인한다.

`-RGLDvgVisibleNearFirst`는 기본 OFF다. 같은 바이너리와 같은 VisibleSurface 1/LAST 조건에서 OFF/ON만 전환한다. 원래 빔 후보 탐색·조준점·검사 4회 한도·원 광선과 sample key·공통 실제 Raytrace·Noise 후처리·통합 발행을 유지한다.

## 트러블슈팅

계측에서는 작업별 시간 합과 배치 벽시계가 다르다. 최초 3쌍의 VisibleSurface에서 가림 817.47 ms는 병렬 작업들의 누적 경과이며 전체 배치 평균 179.90 ms에 더하지 않는다. 이번 변경은 방문 순서의 효과만 같은 바이너리에서 측정한다.

재개 시 strict-v1 시작 유휴와 UE Editor의 주기적 명령 인자 식별을 추가했다. 다른 UE 관측은 0건이며 짧은 경합·다른 이름의 실행을 배제하는 연속 추적은 아니다. 시각 실행의 첫 두 시도는 PIE·원본 수신 통과 후 창 준비/검토 확인 시점에서 완료하지 못했다. 실제 창을 확인하고 PIE 수집 종료 후에도 검토 확인을 기다리도록 실행기를 보완한 새 ID에서 통과했다. 이전 raw 판정은 바꾸지 않았다. 사용자 지시에 따라 최종 문서는 마크다운으로 작성했다.

## 자동화 테스트 결과

- 독립 C++ 검사 12/12 그룹 passed. 기존 slab 경계와 비정규화/음수 방향의 진입 거리 회귀를 포함한다. `Artifacts/DivergenceRuntime/visibility-order-core-20261120-01/core-test.log`.
- Editor/Game 빌드 passed(2026-11-20). UE 5.8.4, VS 2026 설치의 MSVC 19.44.35229와 SDK 10.0.22621.0. `visibility-order-20261120-01/build-editor.log`, `build-game.log`. 11월 21일 모듈 소스 88파일·DLL·맵 동일성을 확인해 재사용했으며 새 빌드로 표현하지 않는다.
- 새 실제 RGL OFF/ON 각각 32조건 passed, 결과 CSV 정확 일치. 고정 4센서 같은 sequence 원본 layout+payload 144개 일치. CPU Noise A/B/C 3종 작동·Off identity, 계측 구간 원본 수신 Cone 120/120·OFF 120/120·ON 112/112개.
- OFF/ON 양쪽 발행 오류 복구·빈 배치·센서 재등록·pending PIE 종료·새 World 복구 passed. 일반 RGL 회귀 28/28 passed.
- 새 World OFF/ON 각 3회 passed. 합산 평균 188.06→179.19 ms, p95 208.83→200.96 ms, 최대 222.48→210.25 ms. 세 쌍 모두 평균·p99·최대와 예정 슬롯 누락 비악화를 확인했으나 seed 130363의 p95는 2.21 ms 증가했다. 처리 실패·원본 메시지 누락 0이며, 성능 실행 완료와 기본 적용 판정을 구분한다.
- 실제 NullRHI PIE 4→10센서 OFF/ON 원본 직접 구독·RViz2 창 32프레임·PNG/GIF/MP4·viewport/디코딩 QA passed. 현재 통합 CPU 경로 범위이며 전체 3경로·모듈 통계 완료는 아니다.

전체 결과와 원시 연결 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_REVALIDATION_2026-11-21.md`) · [검증 연결 JSON](../../../../Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/final-validation.json)

## 커밋 확정 근거

기능·출력·오류·종료와 반복 측정·원본 수신 근거를 확보했다. stage의 측정 완료는 방문 순서의 기본 채택을 뜻하지 않는다. p95 비악화와 최종 지연 목표 미달로 기본 OFF를 유지하고 후보 탐색·재조준의 다음 단일 변경을 별도 평가한다. 커밋은 수행하지 않았다.
