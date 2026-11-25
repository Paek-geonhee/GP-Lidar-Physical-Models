# VisibleSurface 최적화 실패 판정과 통합 발행 기준선 복원

복원 후 추가로 수행한 10센서 새 World 세 seed의 측정은 [성능 재현 결과](ELLIPTICAL_CONE_ROLLBACK_REPRO_2026-11-21.md)에 기록했다.

2026-11-21 결정. **VisibleSurface의 CPU 후보 탐색을 국소적으로 줄여 10센서 실시간 목표에 접근하려던 최적화 작업을 실패로 종결한다.** 빔 경계 방문과 재조준을 줄여도 완료 배치 지연과 누락이 충분히 줄지 않았다. 후속 최적화의 조합과 추가 반복을 중단하고, 운영 성능 비교 기준을 11월 17일에 검증한 EllipticalCone과 통합 발행으로 복원했다.

## 판정 근거

StreetCanyon 이동 10센서, CPU Noise 3종, LAST, 10 Hz, 새 World마다 예열 10초·측정 30초의 기록이다. 전체 배치 지연은 요청부터 네이티브 발행 완료를 포함한 결과 준비까지다. ROS 2 원본 수신은 별도로 확인했다.

| 비교 | 완료 배치 평균 | 해석 |
| --- | ---: | --- |
| 11월 17일, 같은 Cone에서 센서별 발행 → 통합 발행, 3쌍 | 94.95 → 82.92 ms | 발행 제출 10→1회, 제출~완료 22.08→7.03 ms. 세 쌍에서 전체 평균과 p95 모두 개선 |
| 11월 17일, seed 155921 역순 재측정 1쌍 | 85.85 → 71.08 ms | 통합 발행 p95 77.37 ms, 최대 88.63 ms. 양쪽 300/300배치 완료. 위 3쌍과 별도 |
| 11월 21일, 통합 발행에서 Cone 57 → VisibleSurface 1, 3쌍 | 80.83 → 186.07 ms | 각 900슬롯 중 완료 897→445, busy-drop 3→444, 미발급 0→11 |

11월 17일은 UE 5.8.3, 21일은 UE 5.8.4다. 날짜 사이의 수치를 빌드 회귀율로 해석할 수 없다. **같은 환경에서 비교한 21일의 3쌍**이 운영 경로 선택의 근거다. Cone은 중심 hit 엔티티의 메시를 검색하고, VisibleSurface는 중심 광선이 놓친 다른 엔티티와 부분 가림까지 탐색한다. 보조 광선 상한도 각각 57개와 1개다. 따라서 두 경로의 차이에는 서로 다른 물리 동작과 광선 예산이 포함된다. [통합 발행 3쌍과 역순 재실행](PUBLISHER_BATCH_CROSS_2026-11-17.md) · [같은 환경에서의 운영 경로 비교](VISIBLE_SURFACE_REVALIDATION_2026-11-21.md)

| VisibleSurface 내부 변경 | 같은 회차 기준 대비 결과 | 채택 판정 |
| --- | --- | --- |
| 가까운 노드부터 가림 검사 | 3쌍 평균 188.06→179.19 ms. 한 쌍에서 p95 +2.21 ms | 반복별 꼬리 지연 조건 미달 |
| 프러스텀 평면 재사용 / 표면별 가지치기 | 기준 181.23 ms 대비 각각 177.64 / 187.44 ms | 전자는 평균 2.0% 감소·최대 증가, 후자는 평균 증가 |
| 보수적 거리 기각 / 블로커 계수 재사용 | 기준 187.86 ms 대비 각각 193.52 / 182.26 ms | 전자는 평균 증가, 후자는 p95 +5.05 ms·최대 +20.94 ms |
| 빔 간 후보 공유 / 메시 세대별 표면 경계 재사용 | 기준 180.87 ms 대비 각각 173.14 / 174.87 ms | 평균 4.28% / 3.32% 감소. 세 조건 모두 300슬롯 중 150배치만 완료 |

마지막 세 행은 각 안을 기준과 독립 비교한 단일 seed 선별이다. 평균 5% 이상 감소와 p95·관측 최대·예정 슬롯 누락 비악화를 모두 충족한 안은 0개였다. 이 여섯 안의 3쌍 확증은 실행하지 않았다. 빔 공유로 초기 경계 방문이 54.4% 줄어도 삼각형 방문은 배치당 약 151만 회였고, 메시 세대별 재사용으로 재조준 노드 방문이 41.2% 줄어도 초기 탐색이 남았다. 해당 선별의 후보 준비만 139~140 ms로 최종 **배치 전체** 평균 목표 60 ms를 초과했다. 이 근거로 같은 접근을 종료한다. [탐색·가림·재조준 분해](VISIBLE_SURFACE_CANDIDATE_COST_2026-11-21.md) · [거리·블로커 선별](VISIBLE_SURFACE_BOUNDS_BLOCKER_2026-11-21.md) · [후보 공유·표면 경계 선별](VISIBLE_SURFACE_SEARCH_REUSE_2026-11-21.md)

## 복원한 소스와 기능 경계

복원 원본은 `pub-batch-seed155921-reverse-20261117-01-s1-batch-a1`의 실행별 소스 스냅샷이다. 해당 실험은 미커밋 작업 트리로 빌드했으므로 HEAD만으로는 복원할 수 없다. 11월 21일 선별 당시의 해시와 현재 파일을 먼저 대조하고, 달라진 RGLUnreal 모듈 파일 13개만 11월 17일 바이트로 복원했다. 복원 뒤 모듈 소스 88/88개와 공통 INI, 배포 RGL DLL, StreetCanyon 맵의 SHA-256이 기준 실행과 일치했다. 회수한 후보 코드·계측과 실행 원본은 별도 경로에 보존했다. [기준 실행 manifest](../../tmp/dvg-publish-batch-261116/Artifacts/DivergenceRuntime/pub-batch-seed155921-reverse-20261117-01-s1-batch-a1/manifest.json) · [복원 파일별 전후 SHA-256](../../Artifacts/DivergenceRuntime/publisher-baseline-rollback-20261121-01/source-restore.json)

- 운영 비교 프로파일은 EllipticalCone all, 공통 마스크 238, LAST 단일 순회, 수평·수직 전각 0.5°, 보조 상한 57, CPU Noise 3종, 통합 발행이다. 상주 워커·비동기 요청 H2D·Angular-ray 선계산은 OFF다. 비교 프로파일은 실행 시 명시하며 프로젝트 전체의 INI 기본값은 별도로 관리한다.
- 중심·보조 교차는 각각 해당 단계의 모든 광선을 하나의 공유 그래프에 제출한다. 완성된 전체 점군을 센서별로 분할해 발행 그래프 1회로 원본 토픽에 보낸다.
- 복원 원본에는 **기본 VisibleSurface**와 중심 miss·부분 가림 기하 검사가 이미 있었다. 이 기능은 명시적으로 선택하는 비교 경로로 남는다. 운영 Cone을 선택하면 중심 miss 표면까지 확보한다는 보장은 없다.
- 11월 20~21일의 방문 순서와 여섯 후보, 전용 런타임 계측·실행 옵션을 회수했다. 재측정 진입점은 11월 17일 발행 측정기의 LAST·Noise·발행 모드와 센서 로컬 frame 검사를 사용한다. 원시 측정·이전 기하 시험·원본 수신의 성공 기록과 성능 채택 실패를 구분해 보존한다.

## 복원 후 확인

실행 ID는 `publisher-baseline-rollback-20261121-01`이다. UE 5.8.4 Win64 Development Editor·Game을 복원 소스에서 빌드했다. [Editor 빌드](../../Artifacts/DivergenceRuntime/publisher-baseline-rollback-20261121-01/editor-build-a2.log) · [Game 빌드](../../Artifacts/DivergenceRuntime/publisher-baseline-rollback-20261121-01/game-build.log)

| 검사 | 복원 후 결과 |
| --- | --- |
| 기본 VisibleSurface | 독립 CPU 기하 12/12그룹 통과. 실제 RGL 기하 32조건에 중심 miss·부분 가림·FIRST/LAST 포함. [CPU 기록](../../Artifacts/DivergenceRuntime/publisher-baseline-rollback-20261121-01-core/core-test.log) · [실제 교차 결과](../../Artifacts/DivergenceRuntime/publisher-baseline-rollback-20261121-01/regression/raw/visible-surface.csv) |
| Unreal 회귀 | 발산·Scene·Sensor 관련 28/28개 통과. 별도 통합 발행 오류 주입·복구·종료 시험 1/1개 통과. [28개 회귀](../../Artifacts/DivergenceRuntime/publisher-baseline-rollback-20261121-01/regression/automation/index.json) · [발행 수명 회귀](../../Artifacts/DivergenceRuntime/publisher-baseline-rollback-20261121-01/lifecycle/automation/index.json) |
| 고정 4센서 원본 ROS 2 | Cone 57·LAST·CPU Noise 3종·통합 발행에서 측정 구간 30배치의 원본 120/120개 수신. 예열 포함 40개 완료 배치 모두 교차 2회·발행 1회. 11월 17일과 대응하는 센서·캡처의 원본 레이아웃·payload 해시 120/120개 일치. [대조 결과](../../Artifacts/DivergenceRuntime/publisher-baseline-rollback-20261121-01/four-comparison.json) · [원본 수신 기록](../../Artifacts/DivergenceRuntime/publisher-baseline-rollback-20261121-01-four/receipt.json) |

4센서 실행의 시작 CPU 최대는 82.4%, GPU 최대는 0%였다. 유휴 기준을 넘겨 기능·출력 확인에만 사용했다. 위 10센서 수치는 모두 해당 날짜의 실측이다. 복원 빌드의 10센서 지연과 최종 목표인 평균 60 ms·관측 최대 약 80 ms 달성 여부는 이번에 측정하지 않았다. [유휴 기록](../../Artifacts/DivergenceRuntime/publisher-baseline-rollback-20261121-01-four/idle-result.json)
