# 빔 발산 구현 회고와 2026-11-22 체크포인트

**채택한 조합은 빔 전체에서 가시 표면을 찾는 CPU 경로, 단계별 통합 RGL 교차, 스냅샷·발행 버퍼 재사용(마스크 17), 수확 후 전용 워커로 발행 인계다.** 선택 이유는 세 가지다. 중심 광선이 빗나가거나 다른 물체에 맞아도 빔 안에서 보이는 표면을 복원했고, 작은 고정·변형 장면에서 FIRST/LAST 정답을 각각 48/48 맞혔으며, StreetCanyon 10센서에서 측정한 완료 배치 893개가 모두 100 ms 안에 들어왔다. 레거시 EC가 더 빨랐던 실행도 있다. 그 경로가 놓친 표면과 현재 경로에 남은 드롭까지 함께 고려한 체크포인트다. 4센서 정답 대조 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_VISIBILITY_FOUR_SENSOR_COMPARISON_2026-11-21.md`) · 변형 장면 재검증 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_BATCH_OPTIMIZATION_2026-11-22.md`) · 최종 발행 검증 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/PUBLICATION_WORKER_HANDOFF_2026-11-22.md`)

| 같은 마스크 17, 같은 세 seed의 10센서 결과 | 발행까지 계산 busy 유지 | 수확·인계 시 계산 busy 해제 |
|---|---:|---:|
| 완료 / 예정 슬롯 | 864 / 900 (96.00%) | **893 / 900 (99.22%)** |
| busy-drop / 미발급 | 36 / 0 | **7 / 0** |
| 완료분 전체 평균 / p95 / 최대 | 83.94 / 90.36 / 98.35 ms | **81.36 / 87.72 / 96.50 ms** |
| 100 ms 이상 완료 배치 | 0 | **0** |
| 실제 이전 발행 워커 실행 중 다음 캡처 수락 | 0 | **2** |

10센서 성능은 CPU Noise 3종 ON·LAST, 4센서 기하 정답은 Noise OFF에서 측정했다. 마지막 워커 변경에서는 고정 4센서의 원본 출력 해시를 대조했다. 따라서 **표면 정답**, **변경 전후 출력 보존**, **부하를 건 상태에서의 수신·지연**은 각각 별도 실험이 뒷받침한다. 아래 지연은 특별한 표시가 없으면 ms이며, 평균·p95·최대는 완료분의 통계다. 드롭과 미발급은 별도로 센다. 서로 다른 날짜의 수치를 이어서 누적 개선율로 계산하면 장면·부하·발산각·리턴 정책 차이까지 섞인다. [실험 규약](../EXPERIMENT_PROTOCOL.md) · [동일 seed 비교 원본](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/comparison.json)

## 1. 10월 말~11월 8일 · 고정 보조 광선에서 메시 탐색으로

| 시점 | 구현 방향과 관측 | 판단 |
|---|---|---|
| 10월 말~11월 초 | Native는 한 원래 광선에 중심 1개와 3개 고리 × 19개 방향을 사용한다. CPU에서도 고정 패턴, 중심 결과를 활용한 보조 광선, 메시를 보고 조준하는 방식, 표적 간격에 따른 표본 배정을 검토했다. 11월 1일 새 World의 FIRST 비교에서 CPU 고정 58방향 / 중심 교차 후 메시 조준의 평균은 517.29 / 340.20 ms였고, 각 비교의 Native는 51.67 / 49.50 ms였다. | 같은 pose에서 Native 패턴을 재현하는 문제와, 고리 사이에 있는 표면을 찾는 문제를 분리했다. 명시적으로 광선을 늘릴 때의 CPU 후보 구성·서비스 비용이 커서 메시 조준을 우선 조사했다. 12조건 재시험 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_RETEST_12_2026-11-01.md`) · 동일 위치 4센서 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_COLOCATED_4_2026-11-01.md`) · 초기 최적화 이력 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_OPTIMIZATION_SUMMARY_2026-11-08.md`) |
| 11월 1일 · 고정 고리 최적화 | 캡처 안에서 각도 패턴을 재사용하고 불필요한 lookup을 생략해 새 World의 후보 준비는 141.12→129.57이었으나, 전체는 471.80→517.61이었다. 같은 날 Native 기준도 느려졌고 반복은 1회였다. | 이 결과를 고정 패턴의 속도 개선으로 채택하지 않았다. 고정 고리 단독 재시험 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NATIVE_OPT_2026-11-01.md`) |
| 11월 6일 · Frustum Mask·Elliptical Cone 첫 구현 기록 | 두 방식 모두 중심 hit 엔티티의 메시 BVH(삼각형을 공간별로 묶은 탐색 트리)에서 시작했다. Frustum Mask는 타원에 내접한 16개 측면으로 삼각형을 잘라 남은 다각형의 대표점을 쓴다. EC는 외접 경계로 먼저 거른 뒤 정점·모서리·타원 경계의 극점을 구해 FIRST/LAST 거리순 후보를 남긴다. | 한 World 유지 비교에서 초기 메시 / Frustum / EC의 후보 준비는 397.53 / 100.58 / 104.28, 전체 평균은 512.60 / 195.43 / 206.67이었다. 탐색할 삼각형은 약 50.2만→18.1만 개로 줄었다. 이 표의 초기 메시 경로는 이후 ‘레거시 EC’로 부른 타원 원뿔 경로보다 앞선 구현이다. [최초 구현 기록](../PhysicalModels/divergence/stage-records/DVG-MESH-CONE-01.md) · 초기 단계별 계측 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_MESH_PIPELINE_TIMING_2026-11-06.md`) |
| 11월 6~8일 · Frustum 병렬화와 할당 축소 | 불필요한 클리핑 생략, 광선 묶음별 병렬 후보 수집, 센서별 발행을 먼저 제출하고 나중에 완료 대기하는 방식을 시험했다. World 재생성에서 마스크 0→14 전체 평균 166.90→91.42. 별도 비교에서 숫자 광선 키 사용은 74.60→64.06, FIRST 전체 정렬 생략은 65.27→63.57이었다. | 후보 생성과 결과 선택의 비용을 독립적으로 줄일 수 있었다. 14 조건에서는 여전히 874개 중 100개가 100 ms 이상, 최대 131.63이었다. 간격 계산 생략·강도 결과 판독 조정은 일관된 이득이 없었고, 저장공간 예약·배열 이동의 효과는 외부 부하를 통제해 다시 보기로 했다. 이 시기의 발행은 아직 센서별 제출이었다. [병렬화 기록](../PhysicalModels/divergence/stage-records/DVG-MESH-OPT-01.md) · 꼬리 지연 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_TAIL_LATENCY_2026-11-06.md`) · 후속 선별 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md`) |

## 2. 11월 14~17일 · 레거시 EC의 가능성과 통합 제출 규약

**11월 14일 — 동일 조건에서 Frustum과 EC를 재비교했다.** 초기 메시 / Frustum / EC의 새 World 기준 평균은 393.01 / 173.36 / 170.89였다. EC에서는 잎 노드의 측면·깊이 기각과 원뿔 내부 모서리의 근 계산 생략을 시험했다. 공통 최적화를 맞춘 0.15°·Noise OFF·FIRST 세 쌍에서 Frustum→EC의 후보 준비는 12.46→9.07, 전체 평균/p95/최대는 73.73/82.25/99.14→72.21/80.30/95.36이었다. 저장공간 예약·결과 이동은 조회 내부 비용에서 이득이 있었으나 세 번째 쌍의 CPU 부하 차이로 전체 효과에는 불확실성이 남았다. 새 World 기준 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/UNIFIED_AB.md`) · EC 선행 최적화 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/README.md`) · 저장공간 재시험 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceStorage_2026-11-14/README.md`)

31,417방향 고밀도 참조와의 비교에서 FIRST는 두 방식 모두 6/6이었다. 보조 예산 1·8·57개에서 LAST 정답은 Frustum 2/6·3/6·3/6, EC 3/6·4/6·4/6이었다. 연속 타원에서 리턴 정책에 맞는 극점을 겨냥한 것이 유효했다. 그러나 좁게 드러난 후경을 놓쳤고, 중심이 빗나가거나 다른 엔티티에 맞으면 필요한 메시가 탐색 목록에 들어오지 않았다. 고밀도 표본과의 일치는 근사 비교이며, 가시성 정답 장면이 따로 필요했다. 경로별 기하·성능 판정 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_MESH_PATH_EVALUATION_2026-11-14.md`) · 품질·성능 원장 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceComparison_2026-11-14/README.md`)

11월 14일 이동 시험에서는 Native 비교 거리 오차가 최초 1.1654 mm로 허용치 1 mm를 넘었다. 각도 Noise 0에서 센서·광선 pose를 UE에서 먼저 합성해 한 번 변환하도록 고친 뒤 FIRST 190,709쌍의 최대 거리 차이는 0.0229 mm였다. 운영 런타임과 좌표 회귀 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceRuntime_2026-11-14/README.md`)

**11월 15~16일 — 광선 선택, 노이즈, 호스트 대기를 따로 줄여 보았다.** 0.5°·CPU Noise 조건에서 Frustum의 FIRST/LAST 전체 평균은 77.58/79.23, EC는 72.71/72.97이었다. LAST 한 번 순회로 선택 비용은 약 29% 줄었으나 최대 135.56이 남았다. XYZ 판독·발행 대기 변경은 busy-drop 44→69, 각도 노이즈 선계산은 로컬 준비 1.417→0.478에도 전체 꼬리 개선이 일관되지 않았다. FIRST/LAST별 히트포인트 각도·거리 Noise를 독립 전환해 후처리의 증분 비용도 대조했다. 이 시기에는 중심 명중에 의존하지 않는 첫 VisibleSurface 시제품도 별도로 기능 검증했다. Noise 조합별 비교 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NOISE_OPTIMIZATION_REVIEW_2026-11-15.md`) · 후처리 8조건 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergencePostNoise_2026-11-15/README.md`) · LAST ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConeLast_2026-11-15/README.md`) · 발행 대기 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePublish_2026-11-15/README.md`) · 각도 선계산 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConeAngularPrefetch_2026-11-15/README.md`) · [VisibleSurface 최초 기록](../PhysicalModels/divergence/stage-records/DVG-MESH-SURFACE-01.md)

Native 추적에서는 호스트 스레드 생성 호출 0.043에 비해 제출 반환→스레드 진입이 10.930이었고, 440바이트 요청 컨텍스트의 실제 GPU 복사는 약 0.0056이었다. GraphRunCtx 상주 워커는 추적을 끈 비교에서 전체 평균을 11.97 줄였으나 최대는 0.64 늘었다. pinned H2D와 OptiX를 같은 스트림에 제출한 안은 seed 104729 역순 재시험에서 실제 첫 CUDA 커널이 평균 0.14 늦고 전체 평균/p95도 2.98/6.93 늘었다. 이후 경로 비교에서는 두 옵션을 OFF로 고정했다. 현재 ON인 World 발행 워커는 이 GraphRunCtx 워커와 역할이 다르다. 호스트·GPU 계측 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceNativeScheduling_2026-11-15/README.md`) · 상주 워커 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_GRAPH_WORKER_2026-11-15.md`) · H2D 역순 재시험 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_RAYTRACE_REQUEST_H2D_RETEST_2026-11-16.md`)

**11월 17일 — 10회 제출이 발생한 위치를 바로잡았다.** 중심 교차와 보조 교차는 이미 각각 참여 센서 전체를 한 그래프로 처리했다. 10회 제출은 센서별 발행에서 발생했다. 전체 점군 수확 후 원래 센서·광선 귀속으로 분할하고, 10개 원본 ROS 2 토픽의 발행을 한 그래프에 묶었다. 세 쌍에서 발행 제출→완료 22.08→7.03, 전체 평균 94.95→82.92, 완료 759→812/900, busy-drop 141→77, 미발급 0→11이었다. 마지막 seed 역순 재시험은 양쪽 300/300 완료, 평균 85.85→71.08이었다. 단계별 통합 제출을 이후 모든 후보 알고리즘의 비교 조건으로 정착시켰다. 발행 통합 비교와 역순 재시험 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/PUBLISHER_BATCH_CROSS_2026-11-17.md`)

11월 17일 첫 VisibleSurface 고정 4센서에서는 원본 수신이 EC 120/120, VisibleSurface 100/100이었지만 후자에 드롭 5건이 있었고 두 조건 모두 시작 유휴 기준을 넘었다. 그날 중단한 10센서 교차는 완료 0/6회로 남겼다. [17일 기능 게이트](../../Artifacts/DivergenceRuntime/visible-surface-cross-20261117-01/gates-summary.json)

## 3. 11월 20~21일 · 첫 VisibleSurface 최적화 실패와 롤백

첫 VisibleSurface는 중심이 놓친 표면까지 찾아 부분 가림을 처리하려 했다. 다른 UE 작업이 겹친 측정은 분리하고, 유휴 상태에서 4센서 기능·원본 수신과 10센서 PIE·RViz2를 재검증했다. CPU Noise 3종·LAST 세 쌍에서 레거시 EC(보조 예산 57)→VisibleSurface(1)는 전체 평균 80.83→186.07, 완료 897→445/900, busy-drop 3→444, 미발급 0→11이었다. 보조 광선 수를 줄여도 CPU에서 가시 표면을 찾는 비용이 더 컸다. 후보 준비 138.79에서 출발해 별도 계측에서는 벽시계 132.44를 확인했다. 탐색·초기 조준 819.71과 재조준 187.80은 병렬 워커 시간의 합이다. 최적화 조건 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_2026-11-20.md`) · 통제 재검증 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_REVALIDATION_2026-11-21.md`) · 후보 비용 분해 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_CANDIDATE_COST_2026-11-21.md`)

| 시도 | 같은 실험 내 전체 평균 | 판정 |
|---|---:|---|
| 가까운 후보부터 탐색 | 188.06→179.19 | 세 쌍 모두 평균 감소. 합산 p95는 208.83→200.96이었으나 seed 130363의 p95가 2.21 증가해 기본 OFF 유지. |
| 프러스텀 평면 재사용 / 표면별 가지치기 | 181.23→177.64 / 187.44 | 전자는 최대 증가, 후자는 평균 증가. |
| 보수적 거리 경계 / 광선별 블로커 계산 재사용 | 187.86→193.52 / 182.26 | 후자는 배치당 약 45,624검사에 적용됐지만 p95 +5.05, 최대 +20.94. |
| 같은 캡처의 빔 간 후보 공유 / 메시 세대별 표면 경계 재사용 | 180.87→173.14 / 174.87 | 4센서 기능은 통과. 평균 개선 4.28% / 3.32%로 5% 선별선 미달, 각 조건 150/300 완료. 조건부 세 쌍 교차는 진행하지 않았다. |

**11월 21일에 이 최적화 작업을 실패로 종결했다.** 평균 5% 이상과 p95·최대·슬롯 손실 비악화를 함께 만족한 후속 안이 없었다. 모듈 소스 88개의 해시로 11월 17일 기준 복원을 확인했다. 롤백한 EC·통합 발행은 3개 seed에서 900/900 완료, 원본 9,000건 수신, 평균/p95/최대 72.60/80.04/90.92였다. 11월 17일의 82.92/95.50/114.07보다 낮았으나 부하 차이가 있어 롤백 자체의 가속으로 해석할 수 없다. 이때 종결한 VisibleSurface와 다음 절의 전체 빔 CPU 참조는 별도 구현이다. 거리·블로커 선별 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_BOUNDS_BLOCKER_2026-11-21.md`) · 후보·경계 재사용 선별 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_SEARCH_REUSE_2026-11-21.md`) · 공식 종결 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_CLOSEOUT_2026-11-21.md`) · 롤백 재현 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/ELLIPTICAL_CONE_ROLLBACK_REPRO_2026-11-21.md`)

## 4. 11월 21일 · 정답 표면을 정의하고 탐색 출발점을 교체

**Native 광선 사이에 놓인 작은 표적을 레거시 EC가 더 잘 찾는가?** 2 mm 표적 30조건 중 Native만 맞힌 경우가 4건, EC만 맞힌 경우가 5건이었다. 경사·가림 12조건은 Native 12건, EC 10건이었다. 이후 EC에서 뒷면을 제외하고 중심축으로 재투영했던 출력을 실제 교차 XYZ로 바꾸자, 같은 엔티티의 2 mm 표적은 EC 6→12/12, Native 2/12였고 기존 뒷면 반환 12건은 0이 됐다. 그래도 중심 miss 0/6, 다른 엔티티 표적 0/12가 남았다. 표면을 맞힌 뒤 좌표를 올바르게 반환하는 수정으로는 처음부터 검색에서 빠진 물체를 복구할 수 없었다. EC를 레거시로 보존한 이유다. 샘플 사이 표적 대조 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/ELLIPTICAL_CONE_NATIVE_RETURN_ACCURACY_2026-11-21.md`) · 뒷면·실제 XYZ 수정 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/ELLIPTICAL_CONE_PHYSICAL_SURFACE_2026-11-21.md`)

**새 CPU 참조는 빔 전체와 만나는 삼각형을 모으고, 차폐된 부분을 제외한 가시 조각에서 FIRST/LAST를 조준한다.** LAST도 한 방향을 따라 관통한 뒷면을 고를 수 없다. 빔 안의 각 방향에서 실제로 먼저 보이는 표면들 가운데 가장 먼 표면을 겨냥하고 RGL 재교차로 확인한다. 시험 장면은 10 m 전경, 12 m 후경의 정답을 미리 정의했다. 아래 각 칸은 4센서 중 FIRST 정답 수 / LAST 정답 수다. 기술 선정과 가시성 정의 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_VOLUME_SURFACE_SELECTION_2026-11-21.md`) · 장면 치수·판정·실제 제출 원장 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_VISIBILITY_FOUR_SENSOR_COMPARISON_2026-11-21.md`)

| Noise OFF 고정 장면 | 직접 Native | 레거시 EC | 전체 빔 CPU 참조 |
|---|---:|---:|---:|
| 중심이 놓친 얇은 표적 | 2 / 2 | 0 / 0 | **4 / 4** |
| 중심이 별도 엔티티인 배경에 맞음 | 2 / 4 | 0 / 4 | **4 / 4** |
| 전경 틈으로 후경 일부가 보임 | 4 / 2 | 4 / 0 | **4 / 4** |
| 전경이 후경을 완전히 가림 | 4 / 4 | 4 / 4 | 4 / 4 |
| 불투명 뒷면이 앞면을 완전히 가림 | 0 / 0 | 4 / 4 | 4 / 4 |
| 빈 장면 | 4 / 4 | 4 / 4 | 4 / 4 |
| 정답 / 전체 정책·센서 사례 | 32 / 48 | 32 / 48 | **48 / 48** |
| 반환점 중 선택 엔티티의 가시 첫 앞면 위에 있는 점 | 16 / 36 | 24 / 24 | **32 / 32** |

레거시 EC는 반환한 점 24개가 모두 유효했지만 표적이 있는 8건에서 무리턴이었다. 새 CPU 경로는 가시 앞면 32건과 정상 무리턴 16건을 구별했다. 두 LAST 출력에서 빔 경계를 최대 1.971 μm 넘은 원인도 방향·XYZ의 부동소수점 변환까지 추적했다. 이어진 10센서 직접 교차에서는 레거시 EC→새 참조의 후보 준비 12.16→144.66, 전체 평균 82.19→191.86이었다. 새 참조는 완료 429/900, busy-drop 430, 미발급 41이었다. 별도 계측의 후보 145.99 중 병렬 작업 비중으로 환산한 탐색 63.85, 가시 영역 분할 61.38, 조준 14.70을 보고 탐색과 분할을 우선했다. 4센서 경계 오차 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_VISIBILITY_FOUR_SENSOR_COMPARISON_2026-11-21.md`) · StreetCanyon 직접 교차 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_REFERENCE_STREETCANYON_CROSS_2026-11-21.md`) · 후보 시간 분해 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_REFERENCE_CANDIDATE_COST_2026-11-21.md`)

## 5. 11월 22일 · 가시성 정답을 유지하며 100 ms에 접근

아래 값은 각 회차 안의 비교다. 4센서 정답·원본 토픽·단계별 제출을 먼저 확인하고, 10센서 단일 seed 선별과 세 seed 교차를 구분했다. 같은 캡처를 느린 참조와 이중 계산한 진단 실행은 성능 순위에서 제외했다. 회차별 설계와 판정 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_BATCH_OPTIMIZATION_2026-11-22.md`) · 1~6차 전체 실행·실패·원본 링크 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_BATCH_ATTEMPT_LOG_2026-11-22.md`)

| 회차 | 시도와 검증 | 채택 또는 탈락 이유 |
|---|---|---|
| 1 · GPU 일괄 분류와 CPU 단축 | GPU가 빈 빔·단일 후보를 확정하고 나머지를 CPU에 돌려보냈다. 배치당 12,240개 중 평균 12,202.95개가 CPU로 돌아왔다. seed 104729 기준 전체 186.32→274.47, CPU 개선까지 켜도 253.98. CPU만으로 내부 꼭짓점 처리·분할 버퍼·정책 거리 경계를 개선하면 171.70. | GPU 선별 비용을 회수할 만큼 확정되는 빔이 적었다. 이 GPU 시제품을 제외하고 세 seed에서 개선한 CPU 조합을 유지했다. |
| 2 · 잎 노드 각도와 그림자 평면 기각 | 세 seed 전체 평균 190.60→154.49. 깊이만으로 빔 전체 차폐를 판단하거나 중심 hit 깊이로 BVH를 자른 조건은 동일 캡처의 표적 ID가 달라졌다. | 잎·그림자 기각을 선별했다. 불일치 광선을 독립적으로 다시 교차해 보니 한 사례에서는 기존 참조가 선택한 32.625 m 지점도 차폐돼 있었다. 기존 참조와의 일치율만으로 물리적 정답을 판단하기 어려웠다. |
| 3 · 장면 세대별 월드 BVH와 분할 복사 생략 | 모든 센서가 같은 세대의 월드 삼각형 인덱스를 사용했다. 첫 구축 약 0.58초는 예열 후 비용과 분리했다. 경계 조준점을 같은 가시 조각 안쪽으로 5 μm 옮기자 고정·변형 장면 각각 48/48, 각각 1 μm 초과점 2→0. | 장면 세대와 삼각형 귀속을 유지하면서 반복 탐색을 줄였다. 실행 옵션이 반영되지 않은 초기 바이너리 기록은 제외하고 재측정했다. |
| 4 · 실제 첫 표면 확인과 검증된 차폐 기각 | 가시선 확인 단독 141.16→141.61, 검증된 차폐·깊이 기각을 결합해 111.86. 진단한 636,480빔에서 기존 조준의 첫 표면을 확인할 수 없었던 47,827건이 새 검사에서 0건. | 잘못 조준할 수 있는 경로를 고친 뒤 안전한 기각을 결합했다. 47,827은 후보 조준 진단 수이며, 외부 ROS 점군의 오검출 수로 환산할 수 없다. |
| 5 · 표적 순서, 배열 재사용, 차폐면 탐색 | 기준 112.09→거리순 평가 113.95 / 배열 재사용 111.23 / 조합 110.08. 차폐면이 잘리지 않도록 BVH 범위를 넓힌 안은 121.27. | 안전 범위를 복원하면 속도 이점이 사라졌다. 선별 기준을 통과하지 못한 조합의 확대 측정을 중단했다. |
| 6 · 월드 BVH 노드의 빔 범위 검사 | 네 측면 경계가 16측면보다 저렴했다. 세 seed에서 기준→네 측면 전체 평균 112.25→95.52, p95 119.16→101.57, 최대 128.73→111.94. | 네 측면을 채택했다. 완료 684/900, busy-drop 216, 완료분 중 67건이 100 ms 이상이어서 추가 개선이 필요했다. |

**100 ms 안정화.** 장면 세대별 BVH를 12구간 표면적 비용으로 분할하고, 빔 반경을 포함해 확장한 상자와 중심 선분의 교차로 노드를 거르는 조합을 채택했다. 잎에서는 원래의 타원·가림·실제 교차 판정을 유지한다. 평균/p95/최대 86.40/93.01/100.87, 완료 834/900, busy-drop 66, 100 ms 이상 1건이었다. 소수 후보 전용 리턴 선택기는 로컬 비용을 줄였지만 역순에서 최대 108.86이 관측돼 선택 옵션으로 남겼다. 60 ms 평균·약 80 ms 최대는 이상 목표이고, 채택 판단은 100 ms 미만 안정성과 정확성을 기준으로 했다. 독립 선별·교차·역순 결과 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_100MS_STABILITY_2026-11-22.md`)

**센서별 GPU 요청 회귀.** CPU 발산 + native 후처리 Noise 혼용 경로에서도 센서별 파라미터를 보존하며 후처리를 통합했다. 예열 포함 1,190배치에서 중심·보조·후처리·발행이 각각 1회, 측정 완료 894배치에서 원본 8,940건을 수신했다. 평균/p95/최대는 85.09/96.01/179.43이었다. 이 검증은 혼용 경로의 제출 횟수에 대한 근거다. 현재 체크포인트의 CPU Noise 3종 시간에는 이 조건을 섞지 않았다. native 후처리 통합 검증 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_POST_NOISE_BATCH_2026-11-22.md`)

## 6. 11월 22일 · 메모리 재사용과 발행 인계까지

1. **할당을 줄인 여섯 지점을 독립 비교했다.** 스냅샷, 조회용 호스트 배열, 표면 작업 배열, 리턴 선택 그룹, 발행 포장 버퍼, 그래프 재사용을 단독·전체 조합으로 27회 측정했다. 스냅샷 중복 복사 제거는 준비 5.23→2.68, 이 실험에서 단독 900/900 완료였다. 여섯 곳을 모두 켜면 인접 세 쌍에서 전체 평균 77.93→76.78이었으나 busy-drop이 7→24로 늘어 전체 조합은 보류했다. 할당 감사 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/UNIFIED_BUFFER_REUSE_AUDIT_2026-11-22.md`) · 27회 A/B ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/BUFFER_REUSE_CROSS_2026-11-22.md`)
2. **스냅샷 위에 하나씩 추가한 비교에서 마스크 17을 채택했다.** 스냅샷 단독(1)은 858/900 완료·42드롭·최대 120.12, 리턴 선택 추가(9)는 835/900·65드롭, 발행 버퍼 추가(17)는 864/900·36드롭·최대 98.35였다. 마스크 17은 단독보다 평균 0.15 높았지만 완료 수가 늘고 100 ms 이상이 4→0건이었다. 마스크 값은 버퍼 재사용 플래그이며 앞선 메시 탐색 마스크와 독립이다. 세 조합의 고정 출력·세 seed 교차 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/SNAPSHOT_REUSE_PAIRS_2026-11-22.md`)
3. **100 ms 안에 끝난 배치에서도 다음 슬롯을 놓친 이유를 찾았다.** 이전 실행의 드롭 직전 요청 간격은 69.67~86.45(평균 77.16)였다. 요청 36건은 모두 이전 계산 busy 해제 전에 도착했고, 28건은 발행 시작 전, 8건은 발행 중이었다. 명목 10 Hz와 실제 요청 간격이 달랐고 발행 완료까지 busy를 쥐고 있었다. 결과 수확·인계와 발행 완료 시계를 분리한 근거다. 36건의 요청·발행 타임라인 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/SNAPSHOT_MASK17_BUSY_DROP_2026-11-22.md`)
4. **결과 버퍼를 넘기자마자 다음 캡처를 받도록 했다.** 첫 요청→busy 해제 평균 71.31, 전용 발행 워커 실행 평균 10.04, 첫 요청→최종 ready 평균 81.36이었다. 실제 발행 중 다음 요청 수락은 2건, 인계 후 발행 시작 전 수락은 별도 1건이었다. 세 경우 모두 새 계산 워커의 실행은 이전 발행 종료 뒤에 시작했다. 남은 7드롭은 전부 수확 전이었다. 발행 오류·복구, 빈 점군, 종료·새 World, 모드 전환 회귀도 통과했다. 계측 경계·회귀·seed별 결과 ([Git 보존](../MATERIAL_ARCHIVE.md) · `Docs/Reports/PUBLICATION_WORKER_HANDOFF_2026-11-22.md`) · [개별 요청 시각](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/admission-events.csv)

## 체크포인트의 재현 범위와 인계 사항

| 항목 | 기록된 조건과 근거 |
|---|---|
| 현재 설정 | StreetCanyon 새 World, 10센서 × 1,224 = 12,240 원래 광선, 10 Hz. 전체 빔 CPU 가시 표면·LAST, CPU 각도 전처리와 히트포인트 각도·거리 후처리, 통합 발행. 버퍼 재사용 17, 전용 발행 워커 ON, GraphRunCtx 상주·비동기 H2D·각도 선계산 OFF. [실행 manifest·소스 식별](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-0-a1/manifest.json) |
| 장비·반복 | Ryzen 7 8845HS, RTX 4070 Laptop GPU. 실행 직전 유휴 최대 CPU 15%·GPU 5% 게이트, 각 World 10초 예열·30초 측정. seed 104729 / 130363 / 155921. 최종 세 실행의 평균 CPU 37.7~38.1%, GPU 8.0~8.6%. [첫 seed](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-0-a1/manifest.json) · [둘째](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-1-a1/manifest.json) · [셋째](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-2-a1/manifest.json) |
| 데이터 보존과 통합 | 워커 변경 전후 공통 37시퀀스 × 원본 4토픽의 레이아웃·payload 해시 148/148 일치. 10센서 완료분 원본 8,930/8,930 수신. 예열 포함 1,187배치 각각에서 중심 교차 1회, 보조 교차 1회, 발행 1회. 각 단계가 센서 전체를 묶는다. [4토픽 대조](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-four-17-a12/payload-parity.json) · [10센서 시각·스레드 감사](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/timings.json) |
| 채택 판단의 한계 | 같은 seed의 이전 실행과 대조했다. 세 번째 seed에서는 p95 88.10→90.45, 최대 95.19→96.50으로 증가했다. 수락 중첩은 2건, 실제 계산·발행 실행 중첩은 0건이므로 29드롭 감소 전체를 워커 분리 효과로 귀속할 수 없다. [seed별 이전·신규 원본](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01/comparison.json) |

재현할 때는 실행 ID **pub-worker-20261122-01**의 작업 트리 스냅샷과 manifest를 함께 사용한다. 측정 당시 기준 HEAD는 `4cea7f295a829baf5df26ca9743bd15b2a0bdad9`이며 manifest에 작업 트리 빌드로 기록돼 있다. 검증한 모듈의 SHA-256은 `B73D90BD1B8DFE404E787FD9F519EE2FD287B93B609C2333F53B49BC04A200B6`이다. [실행 소스 스냅샷](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-0-a1/source-snapshot/) · [바이너리·맵 식별자](../../Artifacts/DivergenceRuntime/pub-worker-20261122-01-ten-0-a1/manifest.json)

후속 구현이 지켜야 할 기준은 **후보 누락과 잘못된 반환을 따로 세는 것**이다. 중심 miss·다른 엔티티·부분 가림에서는 정답 표면을 찾았는지 확인하고, 반환점마다 그 방향에서 실제 먼저 보이는 앞면 위인지 확인한다. 빈 장면과 완전 차폐에서는 무리턴 자체가 정답일 수 있다. 그런 다음 동일 입력의 출력 해시, 단계별 실제 제출 횟수, 전체 예정 슬롯 중 완료율, 지연 분포를 함께 본다. 이번 기록의 적용 범위는 고정·변형 장면의 FIRST/LAST 기하와 해당 10센서 LAST 운용 조건이다. 다른 장면 분포, STRONGEST·다중 리턴 일반화, 실센서 대응은 별도 근거가 필요하다. [발산 모델 계약](../PhysicalModels/divergence/02_divergence_core-concepts.md) · [실험·판정 규약](../EXPERIMENT_PROTOCOL.md)
