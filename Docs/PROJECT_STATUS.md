# 프로젝트 현황

## release 브랜치 검증

Win64 Development Editor·Game 빌드 통과. 실제 헤드리스 PIE를 포함한 RGL Automation 9건 통과. 4센서의 원본 PointCloud2 비어 있지 않은 수신 수는 [3, 3, 3, 3]이며 좌표·거리·intensity·ray_idx와 map 프레임을 확인했다. 확인 그래프의 성공 제출 16건을 기록했다. 4센서 회귀는 FIRST/LAST와 이동 가림, 원본 방향 혼합, 후보 없는 배치의 0회 및 나머지 배치의 단일 교차를 검사한다.

실행 ID `release-ec-20261205-01`. 이 작업 트리의 `Saved/Automation/release-ec-20261205-01/tests/index.json`, `editor.log`, `beam/`, `ros.json`에서 확인할 수 있다. [릴리스 실행 안내](../README.md)

아래는 연구 브랜치에서 수행한 측정 이력이다.

본문의 Git 보존 경로는 [자료 복원 안내](MATERIAL_ARCHIVE.md)에서 확인한다. 과거 시각화 판정은 실행 당시의 결과이며 로컬 대표 자료를 안내에 기록했다.

[검증] 전체 빔 중심 교차 생략의 StreetCanyon 고정 4센서 헤드리스 출력 대조에서 공통 반환점의 XYZ·거리가 모두 1 mm 이내인 비율은 FIRST 99.78%, LAST 99.19%였다. 최대 XYZ 차이는 FIRST 4.60 m, LAST 49.42 m이며 LAST에서 기존에만 반환된 점은 303개였다. 외부 ROS 2 원본 4토픽을 확인했고 초기 1–2 캡처는 구독 수신 기록에서 빠졌다. 출력 대조·실행 ID ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_SKIP_CENTER_2026-11-24.md`)

[구현·검증] 전체 빔 CPU에 실행 옵션 `-RGLBeamSkipCenter`를 추가했다. 확정된 자세에서 가시 FIRST/LAST 방향을 찾아 원래 자세가 필요한 광선과 한 공유 그래프로 확인한다. 고정·변형 4센서 각각 64/64 정답이며, 공통 여섯 장면의 정답 엔티티·실제 XYZ·sample 키가 기존과 일치했다. Native 각도 노이즈 조건은 기존 중심 교차에서 실제 자세를 회수했다. 10센서 성능 교차와 기본 적용 판정은 보류했다. 구현 및 실행 ID ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_SKIP_CENTER_2026-11-24.md`)

[측정·검증] 빠른 LAST 기준에서 보조 교차의 메시 경로는 배치당 약 11,629회·0.67 MiB 복사됐다. 경로 소유권 이전 실험은 세 seed 모두 복원 구간을 단축했고 합산 평균은 2.81→2.13 ms였다. 추가 역순에서는 복원 2.48→2.58 ms로 절감이 재현되지 않았다. 세 seed 본 비교의 전체 평균은 76.09→75.14 ms였으나 p99 87.77→103.07 ms, 완료 897→890/900, 100 ms 이상 0→11건으로 기본 적용을 보류했다. 고정 4토픽 148/148, 고정·변형 기하 각각 48/48, 원본 10토픽과 단계별 통합 제출을 확인했다. [분해 계측·성능·기능 회귀](PhysicalModels/divergence/stage-records/DVG-QUERY-PATH-MOVE.md)

[측정·검증] 2026-11-22 마스크 17·수확 후 발행 워커에서 가시 후보 탐색을 고정하고 LAST 선택기 옵션만 교차했다. StreetCanyon 10센서 세 seed의 선택 평균 5.06→2.89 ms, 전체 평균/p95 79.95/85.61→78.21/83.51 ms, 완료 894→899/900이었다. 한 seed의 최대 악화는 역순에서 재현되지 않았다. 원본 4토픽 공통 메시지 152건 해시 일치, 고정·변형 장면 각각 48/48 정답, 원본 10토픽 수신·단계별 통합 제출을 확인했다. 실험 옵션과 검증 범위 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/RETURN_SELECTION_CROSS_2026-11-22.md`)

[검증·측정] 발산의 현재 체크포인트는 전체 빔 가시 표면 CPU 경로와 버퍼 재사용 마스크 17, 수확 후 전용 워커 발행 조합이다. 최초 Frustum Mask·레거시 EC부터의 기하 정답, 성능, 탈락·롤백 사유와 현재 재현 조건은 [빔 발산 구현 회고](Reports/BEAM_DIVERGENCE_CHECKPOINT_2026-11-22.md)에 모았다.

[측정] 발행 워커 분리 후 고정 4센서의 공통 37시퀀스 × 원본 4토픽 해시가 기존 마스크 17과 모두 일치했다. StreetCanyon 10센서 3개 seed에서 기존 대비 busy-drop 36→7, 완료 864→893/900, 전체 평균/p95/최대 83.94/90.36/98.35→81.36/87.72/96.50ms였다. 직전 발행 워커 실행 중 다음 요청 수락은 2건, 인계 후 발행 기동 전 수락은 별도 1건이었다. 남은 7건은 수확 전 드롭이다. 원본 8,930/8,930건, 예열 포함 1,187배치에서 중심·보조·발행 각 1회를 확인했다. seed별 비교와 해석 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/PUBLICATION_WORKER_HANDOFF_2026-11-22.md`)

[구현·검증] 비동기 통합 캡처는 결과 버퍼를 World 전용 발행 워커에 인계할 때 계산 busy를 해제한다. 고정 4센서에서 앞선 발행을 멈춘 채 다음 캡처를 수락하고, 세 번째 동시 요청은 드롭하며, 이후 두 배치가 모두 정상 완료되는 것을 확인했다. Win64 Editor·Game 빌드와 발행 오류·복구·종료·다음 World 및 5센서 모드 전환 회귀를 통과했다. 계측 필드와 검증 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/PUBLICATION_WORKER_HANDOFF_2026-11-22.md`)

[측정] 2026-11-22 같은 StreetCanyon 10센서 새 World에서 스냅샷 단독과 리턴 선택·발행 버퍼 추가를 세 seed로 교차했다. 스냅샷＋발행 버퍼(`-RGLBufferReuse=17`)를 이 경로의 기준 조합으로 채택했다. 전체 평균/p95/최대 83.94/90.36/98.35ms, 완료 864/900, busy-drop 36, 미발급 0건이다. 스냅샷 단독은 858/900, 리턴 선택 추가는 835/900을 완료했다. 4센서 원본 해시가 두 조건 각각 148개 일치했고, 10센서 예열 포함 3,422배치에서 실제 중심·보조·발행 각 1회였다. 채택 근거와 seed별 원시 자료 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/SNAPSHOT_REUSE_PAIRS_2026-11-22.md`)

[측정] 2026-11-22 버퍼 재사용 6개 단독 조건과 전체 조합을 StreetCanyon 10센서 새 World 27회에서 비교했다. 스냅샷 단독은 준비 5.23→2.68ms, 세 seed 모두 전체 평균 개선 및 900/900배치 완료였다. 전체 조합의 인접 세 쌍은 완료분 평균 77.93→76.78ms, p95 90.15→89.06ms였으나 busy-drop이 7→24건으로 늘어 기본 적용을 보류했다. 27회 전체 원본 10토픽 수신 80,670/80,670건, 예열 포함 10,729배치에서 중심·보조·발행 각 1회를 확인했다. 단계별 실험·원시 기록 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BUFFER_REUSE_CROSS_2026-11-22.md`)

[검증·측정] 2026-11-22 CPU 발산과 native 후처리 혼합 경로의 센서별 제출을 제거했다. 4센서의 각도·거리 조합 3종에서 원본 토픽·오류·종료 회귀를 통과했다. 10센서 완료 1,190건(예열 포함) 모두 중심·보조·후처리·발행 각 1회였다. 측정 894건의 평균/p95/최대는 85.09/96.01/179.43ms, busy-drop 4, 미발급 2, 원본 수신 8,940/8,940이다. 실행별 결과 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_POST_NOISE_BATCH_2026-11-22.md`)

2026-11-22 [측정] 표면적 분할＋축별 상자 검사를 전체 빔 CPU 참조 프리셋으로 채택했다. StreetCanyon 10센서 세 seed에서 예열 후 전체 배치 평균 86.40 ms, p95 93.01 ms, 최대 100.87 ms, 100 ms 이상 1/834배치였다. busy-drop 66, 미발급 0, 원본 수신 8340/8340건이다. 채택 실행 3회의 예열 포함 1120배치 모두 실제 중심·보조 교차와 통합 발행이 각각 1회였고 센서별 추가 제출은 0건이었다. 검증 이력 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_100MS_STABILITY_2026-11-22.md`)

2026-11-22 [측정]. 전체 빔 CPU 참조의 최종 조합은 첫 가시 표면 검사, 완전 차폐 뒤 표적 기각, 월드 BVH의 4측면 검사다. 고정·변형 4센서에서 FIRST/LAST 각각 48/48. 10센서 세 seed에서 직전 조합 대비 후보 준비 66.39→50.28 ms, 전체 평균 112.25→95.52 ms, p95 119.16→101.57 ms, 최대 128.73→111.94 ms였다. 900슬롯 중 완료 684, busy-drop 216, 미발급 0, 원본 수신 6,840/6,840건. 평균 60 ms·최대 약 80 ms와 지속 10 Hz는 미달이다. 최종 판정·재현 명령 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_BATCH_OPTIMIZATION_2026-11-22.md`) · 시도별 원장 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_BATCH_ATTEMPT_LOG_2026-11-22.md`)

2026-11-22 [검증·측정]. 전체 빔 CPU 참조의 가시선 검사에서 StreetCanyon 636,480빔의 조준점 첫 교차 불일치가 47,827→0건이었다. 고정·변형 4센서 FIRST/LAST 각 48/48, 보관한 가림 충돌 빔과 통합 발행 오류·종료 회귀를 통과했다. 가시선 검사와 전체 차폐 뒤 표적 기각을 적용한 4차 조합은 10센서 세 seed에서 후보 준비 66.04 ms, 전체 평균 111.86 ms, p95 118.77 ms, 최대 125.80 ms, 완료/busy-drop/미발급 457/443/0, 원본 수신 4,570/4,570건이었다. GPU 보조 분류는 지연이 늘어 기각했다. 시도별 판정과 한계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_BATCH_OPTIMIZATION_2026-11-22.md`) · 실행 이력 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_BATCH_ATTEMPT_LOG_2026-11-22.md`)

2026-11-21 [측정]. StreetCanyon CPU 참조의 세부 계측 3회·421배치에서 후보 준비는 평균 145.99 ms였다. 워커 비중으로 배분한 탐색·가시 영역 분할·LAST 조준의 배치 경과 기여는 63.85·61.38·14.70 ms였다. 4센서의 반환점·보조 샘플·제출 기록은 이전과 동일했다. 구간 정의와 GPU 배치 검토 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_REFERENCE_CANDIDATE_COST_2026-11-21.md`)

2026-11-21 [측정]. StreetCanyon 새 World 10센서, 3쌍 교차에서 레거시 EC·새 CPU 참조의 후보 준비 평균은 12.16·144.66 ms, 전체 배치 평균은 82.19·191.86 ms였다. 예정 900배치 중 890·429배치를 완료했고 완료분의 원본 10토픽 메시지는 모두 수신했다. seed별 성능과 누락 회계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_REFERENCE_STREETCANYON_CROSS_2026-11-21.md`)

## 빔 전체의 가시 표면 CPU 참조 경로 [구현]

2026-11-21 [검증]. Noise OFF 고정 4센서에서 중심 miss·다른 엔티티·부분 가림의 FIRST/LAST 정답은 CPU 참조(경로 4) 24/24, Native 16/24, 레거시 EC(경로 2) 8/24였다. 대조 장면을 포함해 CPU 참조 반환 32점 모두 가시 첫 앞면에 있었고, 빔 반경의 1 μm 진단 여유를 초과한 점은 2개였다. 실제 Raytrace 제출 52회 모두 네 센서가 참여했다. 4센서 결과와 판정 범위 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_VISIBILITY_FOUR_SENSOR_COMPARISON_2026-11-21.md`)

## 2026-11-21 EllipticalCone의 물리 표면과 리턴 검출 [구현·검증]

활성 EC의 Noise 적용 전 출력은 센서 쪽을 향한 실제 첫 교차점이다. 4센서 × 8장면에서 반환 16점과 무리턴 16건이 기하 정답과 일치했다. 같은 메시의 2 mm 표적에서 FIRST/LAST 정답 검출은 수정 전 6/12, 수정 후 12/12, 직접 Native 2/12였다. 다른 엔티티·중심 miss 18조건에서는 EC의 정답 표적 검출이 0건이었다. 실행 조건과 원시 결과 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/ELLIPTICAL_CONE_PHYSICAL_SURFACE_2026-11-21.md`)

## 2026-11-21 복원 경로 10센서 재측정과 발산 표면 정확도 [측정]

EllipticalCone·통합 발행에서 기존 3개 seed의 900/900배치를 완료하고 10토픽 원본 9,000/9,000개를 수신했다. 전체 평균/p95/최대는 11월 17일 82.92/95.50/114.07 ms에서 72.60/80.04/90.92 ms로 바뀌었다. 별도 정지 기하 시험의 2 mm 표적 30조건에서 실제 Native만 올바른 표면을 고른 경우 4개, Cone만 고른 경우 5개였다. 경사면·부분 가림 12조건의 표면 일치는 Native 12개·Cone 10개였다. 성능·누락 회계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/ELLIPTICAL_CONE_ROLLBACK_REPRO_2026-11-21.md`) · 가시 표면·리턴 판정 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/ELLIPTICAL_CONE_NATIVE_RETURN_ACCURACY_2026-11-21.md`)

## 2026-11-21 통합 발행 기준선 복원 [구현·검증]

VisibleSurface CPU 탐색 최적화를 성능 채택 실패로 종결했다. 11월 17일 통합 발행 실행의 모듈 소스 88개와 현재 소스의 SHA-256이 일치한다. 운영 성능 기준은 EllipticalCone all·LAST·보조 상한 57과 통합 발행이다. 당시의 기본 VisibleSurface는 기하 비교용으로 보존했다. 복원 빌드에서 관련 Unreal 회귀 28개와 발행 오류·종료 회귀를 통과했고, 고정 4센서 원본 120/120개를 수신했다. 11월 17일과 대응한 원본 메시지 120개의 해시가 모두 일치했다. 아래 방문 순서·후보 최적화의 구현과 검증은 복원 전 이력이다. 결정·검증 범위·측정 근거 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_CLOSEOUT_2026-11-21.md`)

## 2026-11-21 VisibleSurface 후보 탐색 재사용 [검증·측정]

Editor/Game 빌드, 실제 RGL 기하 32조건·4센서 중심 miss 및 부분 가림 8조건, 오류·pending 종료와 공통 회귀 28개를 통과했다. 두 후보는 대응 고정 4센서 원본 payload가 기준과 각각 152개 일치했다. 10센서 새 World 독립 선별에서 완료 450배치의 원본 4,500개를 모두 수신하고 단계별 공유 Raytrace와 통합 발행을 확인했다.

빔 후보 공유로 초기 경계 방문이 54.4%, 표면 경계 재사용으로 재조준 노드 방문이 41.2% 줄었다. 전체 평균은 기준 180.87 ms, 빔 공유 173.14 ms, 표면 경계 174.87 ms였다. 두 안 모두 평균 5% 진입 기준에 미달해 교차 검증과 기본 적용을 보류했다. 실행 조건과 원시 데이터 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_SEARCH_REUSE_2026-11-21.md`)

## 2026-11-21 VisibleSurface 거리 기각과 블로커 광선 계수 [검증·측정]

보수적 거리 경계 기각과 블로커의 광선별 계수 재사용을 기본 OFF 옵션으로 구현했다. Editor/Game 빌드, 실제 RGL 기하 32조건과 4센서 중심 miss·부분 가림 8조건, 오류·pending 종료·공통 회귀 28개를 통과했다. 고정 4센서 원본 payload는 거리 기각 128개, 블로커 재사용 140개가 대응 기준과 일치했다. 10센서 완료 428배치에서 단계별 공유 Raytrace와 분할 후 발행 1회를 유지했고 원본 4,280개를 모두 수신했다.

새 World 독립 선별에서 전체 평균은 기준 187.86 ms, 거리 기각 193.52 ms, 블로커 재사용 182.26 ms였다. 블로커 재사용은 후보 준비 평균을 6.53 ms 줄였으나 전체 평균 개선은 3.0%에 그쳤고 p95와 최대 지연도 늘었다. 두 안 모두 선별에 미달해 3쌍 교차와 기본 적용을 보류했다. 기능·성능·원시 기록 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_BOUNDS_BLOCKER_2026-11-21.md`)

## 2026-11-21 VisibleSurface 후보 준비 분해와 선별 [검증·측정]

같은 캡처의 탐색·최근접 블로커·재조준을 분리하고 병렬 실행 경과와 결과 조립을 기록했다. 가까운 노드 우선 ON 별도 10센서 진단 1회에서 후보 준비 132.44 ms 중 병렬 구간이 130.07 ms였다. 병렬 작업 누적은 탐색 819.71 ms, 블로커 491.33 ms, 재조준 187.80 ms였다. 세 누적을 배치 벽시계로 합산하지 않는다.

기본 방문 순서의 독립 10센서 선별에서 전체 평균은 기준 181.23 ms, 프러스텀 평면 재사용 177.64 ms, 재조준의 표면별 가지치기 187.44 ms였다. 재사용은 2.0% 감소와 최대 2.44 ms 증가를 기록했다. 두 안 모두 성능 선별을 통과하지 못해 기본 적용을 보류했다. 새 Editor/Game 빌드, 실제 기하 32조건, 대응된 4센서 원본 payload, 오류·pending 종료, 공통 RGL 회귀 28개를 통과했다. 네 10센서 회차 모두 완료 579배치·원본 5,790개 수신과 단계별 공유 그래프 회계를 확인했다. 외부 UE 감지 시 대기·재검사했으며 해당 시도는 집계에서 제외했다. 원시 근거·다음 실험 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_CANDIDATE_COST_2026-11-21.md`)

## 2026-11-21 재개 후 VisibleSurface·PIE·RViz2 재검증 [검증·측정]

기존 기능 게이트와 소스 88파일·Editor/native DLL·맵의 동일성을 확인한 바이너리에서, strict-v1 유휴와 다른 UE Editor의 주기적 감시를 적용했다. 상주 워커·비동기 H2D·Angular-ray 선계산 OFF, CPU Noise 3종·통합 발행 ON으로 운영 경로와 방문 순서를 각각 3쌍 비교했다. 새 World 12회에서 완료 2,210배치·원본 22,100개를 모두 수신했고 처리 실패·기대 stamp 누락은 0건이었다. 완료 배치의 중심·보조 query 2회와 발행 1회를 확인했다. 다른 UE Editor 관측은 0건이며 모든 자원 경합을 배제한 연속 추적은 아니다. 11월 20일 잠정 수치와 합산하지 않았다.

같은 VisibleSurface 방문 순서 OFF/ON의 합산 평균은 188.06→179.19 ms, p95는 208.83→200.96 ms, 관측 최대는 222.48→210.25 ms였다. 후보 준비는 148.11→138.79 ms, 가림·재조준 누적은 832.21→711.30 ms였다. 세 쌍 모두 평균은 감소했으나 seed 130363의 p95가 2.21 ms 증가해 기본 OFF를 유지한다. 예정 900슬롯의 busy-drop+미발급은 472→460이었다. 전체 평균 60 ms·관측 최대 약 80 ms 목표는 미달이다.

새 실제 RGL 기하 32조건·고정 4센서 원본 144개 일치, 양쪽 오류·pending 종료·복구와 RGL 28개 회귀를 통과했다. 실제 NullRHI PIE에서 4→10센서 OFF/ON의 원본 토픽을 RViz2가 직접 구독하고 각 8개, 총 32개 live 프레임·PNG/GIF/MP4 QA를 확보했다. TF만 실제 정지 pose에서 만들었으며 원본 점군 재발행·좌표 수정은 하지 않았다. 시각 실행은 성능과 분리했고 전체 모듈의 3실행 경로 검증으로 승격하지 않는다. 사용자 후속 지시에 따라 결과는 마크다운으로 기록했다. 조건·회차·실제 스크린샷·한계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_REVALIDATION_2026-11-21.md`) · [전체 검증 연결](../Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/final-validation.json)

## 2026-11-20 사용자 요청 중단 [보류]

사용자가 같은 머신에서 다른 UE 작업이 진행 중임을 알려 작업을 중단했다. 이번 세션의 성능 수치는 자원 경합의 영향을 분리하지 못한 잠정 자료로 보존하며, 독립적인 성능 개선·채택 판정을 보류한다. 코드·원본 수신·오류·종료 회귀 기록과 실행별 원시 데이터는 보존한다. 기본 OFF인 방문 순서 옵션도 성능 채택 보류 상태다. 재개 시 다른 UE 작업이 종료된 환경에서 새 실행 ID로 다시 비교해야 한다. [중단 기록](../Artifacts/DivergenceRuntime/visibility-order-20261120-01/user-stop.json)

## 2026-11-20 VisibleSurface 계측·방문 순서 검증 [측정]

main에 검증용 캡처 시각·발행 회계·오류 주입을 연결하고 entity BVH 구축, 가림 검사와 병렬 묶음 비용을 CSV로 전달했다. UE 5.8.4·MSVC 19.44.35229에서 Editor/Game 빌드, 독립 CPU 12그룹, 실제 RGL 32조건과 고정 4센서 원본 동등성, 오류·pending 종료·관련 RGL 28개를 통과했다. 과거 같은 경로와의 원본 비교는 VisibleSurface 128개·Cone 152개, 방문 순서 OFF/ON 비교는 152개 메시지가 일치했다.

통합 발행·CPU Noise 3종 ON, 상주 워커·비동기 H2D·Angular-ray 선계산 OFF의 새 World 운영 경로 3쌍에서 Cone 평균/p95/최대는 74.73/80.16/88.78 ms, VisibleSurface는 179.90/186.86/208.29 ms였다. 완료는 900/448배치, busy-drop은 0/449건, 미발급은 0/3건이었다. VisibleSurface 후보 준비 평균 145.13 ms에 비해 BVH 구축은 1.69 ms였고, 가림·탐색의 병렬 누적 시간이 비슷했다.

가림에서 가까운 BVH 노드를 먼저 방문하는 기본 OFF 옵션 `-RGLDvgVisibleNearFirst`를 구현했다. 같은 바이너리 OFF/ON 각 3회에서 전체 평균은 188.46→174.42 ms, p95는 207.64→182.76 ms, 가림 누적은 839.33→700.82 ms였다. 완료는 420→448배치, busy-drop+미발급은 480→452/900슬롯이었다. 관측 최대가 254.15→298.94 ms로 증가해 기본 적용은 보류한다. 이상 배치의 보조 교차 서비스는 97.57 ms였으며 실제 커널 시간·원인은 미확정이다.

seed 104729 추가 ON→OFF 1쌍에서도 OFF 대비 ON 평균은 194.39→171.03 ms, p95는 220.00→181.52 ms였다. 측정 중 GPU 최대는 ON/OFF 17/69%로 부하 차이가 남았다. 최초 3쌍과 추가 1쌍을 분리했다. 전체 14회·2,502개 완료 배치에서 원본 10토픽 메시지 25,020개를 모두 수신하고 교차 query 2회·통합 발행 1회를 확인했다. 평균 60 ms·관측 최대 약 80 ms 목표, 동일 한도 비교·FIRST 확대와 실센서 검증은 남았다. 조건·회차·판정·원시 근거 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_2026-11-20.md`) · [전체 회계 검증](../Artifacts/DivergenceRuntime/visibility-order-20261120-01/final-validation.json)

## 2026-11-20 후속 최적화 준비 [계획]

2026-11-17 보존 기록을 재확인했다. VisibleSurface의 실제 RGL 기하 32조건과 LAST·CPU Noise 3종·통합 발행 고정 4센서 원본 수신, 오류 복구·pending PIE 종료 회귀는 통과했다. 기대 원본 메시지는 EllipticalCone 120/120개, VisibleSurface 100/100개였다. VisibleSurface 기능 실행에는 busy-drop 5건이 있었고 양쪽 시작 유휴 기준은 미달했다. 후보 준비 평균 4.99/60.26 ms는 해당 기능 실행의 관측값이며 정식 성능 판정은 보류한다. 10센서 교차는 사용자 요청으로 중단되어 완료 0/6회다. [고정 4센서 근거](../Artifacts/DivergenceRuntime/visible-surface-cross-20261117-01/gates-summary.json) · [중단 회계](../Artifacts/DivergenceRuntime/visible-surface-cross-20261117-01/attempts.jsonl)

[검증·도구 범위] 저장된 CSV와 원본 수신·query/발행 회계, 검증용 DLL·맵 및 모듈 소스 88파일의 일치를 오프라인으로 확인했다. 검증용 fixture와 main의 차이는 4파일이며, VisibleSurface 내부 가림 계측의 capture CSV 전달과 묶음별 대기는 구현 과제다. 신규 GPU·PIE·성능 실험은 수행하지 않았다. 후속 순서는 10센서 운영 경로 비교 → 후보·가림·병렬 대기 분해 → 측정된 병목의 단일 변경 A/B다. 실행 시점은 사용자 후속 지시를 따른다. 계획과 자료 조사 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NEXT_OPTIMIZATION_PLAN_2026-11-20.md`) · [오프라인 준비 결과](../Artifacts/DivergenceRuntime/optimization-preparation-20261120-01/readiness-checked.json)

신규 오프라인 교차 분석기에 원본 기대 메시지의 수신 완전성 판정과 p99를 추가했다. 기존 10센서 300배치 수신 수락, 메시지 수 감소 거부, 토픽별 누락 stamp 거부와 중단 cohort의 미완료 판정 4/4를 통과했다. 이 검증은 보존 자료와 분석 도구의 범위다. [도구 회귀 근거](../Artifacts/DivergenceRuntime/optimization-preparation-20261120-01/offline-validation.json)

## 2026-11-17 10센서 발행 그래프 교차 비교 [측정]

상주 워커·비동기 요청 H2D OFF와 시작 유휴 기준을 적용해 StreetCanyon 10센서 새 World에서 기존·신규를 각각 3회 교차했다. 발행 그래프 제출은 10→1회였다. 완료 배치 기준 발행 준비 평균은 5.42→5.04 ms, 첫 발행 제출→네이티브 완료 평균은 22.08→7.03 ms, 전체 배치 평균·p95는 94.95→82.92 ms·109.23→95.50 ms였다. Busy-drop은 실제 발급에서 141/900→77/889건, 미발급은 0→11건이었다. 완료한 모든 배치의 원본 10토픽을 수신했다. 신규 마지막 회차의 CPU 최대는 78.2%였고 전체 성능 목표는 미달했다. 회차별 지연·자원 및 원시 데이터 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/PUBLISHER_BATCH_CROSS_2026-11-17.md`)

같은 seed 155921의 신규→기존 추가 1쌍에서 시작 전 유휴 기준을 통과했고, 기존 대비 신규의 제출→네이티브 완료 평균은 19.04→5.99 ms, 전체 배치 평균·p95는 85.85→71.08 ms·94.97→77.37 ms였다. 양쪽 모두 300배치 완료, busy-drop·미발급 0건, 원본 10토픽의 3,000개 메시지 수신을 확인했다. 측정 중 평균 CPU 차이는 2.8%p, GPU 차이는 3.3%p였고 신규 CPU 최대는 48.2%였다. 역순 재실행 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/PUBLISHER_BATCH_CROSS_2026-11-17.md`)

## 2026-11-16 통합 결과의 센서별 배치 발행 [검증]

교차 결과 회수와 후처리를 마친 점군을 전역 광선 인덱스와 센서의 대응으로 한 번 순회해 분할한다. 기존 센서별 토픽을 하나의 RGL 발행 그래프에서 실행하고 배치 완료를 한 번 기다린다. 점이 있는 센서가 한 개일 때는 해당 발행 노드에서 직접 완료를 확인하고, 모든 점군이 비어 있으면 발행을 건너뛴다. 새 경로가 기존 센서별 그래프 실행과 해당 실험 플래그(마스크 비트 8·16, `-RGLDvgLastPublisherDirectWait`)를 대체한다. [발행 실행 코드](../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp)

UE 5.8 Win64 Development Editor와 Game 빌드가 통과했다. 설치된 RGL 0.21.0의 C API로 padding만 지정한 공통 완료 노드에서 두 입력의 완료·점 수, 입력 갱신, 분리, 단일 입력 실행, 재연결과 해제를 확인했다. [Editor 빌드](../Artifacts/unified-publish-editor-20261116-211731.log) · [Game 빌드](../Artifacts/unified-publish-game-20261116-211553.log)

고정 4센서 새 PIE World에서 기존의 센서별 범위 순회·개별 제출·XYZ Yield와 신규의 한 번 분할·공통 완료 그래프를 동일 검증용 Editor와 배포 RGL DLL로 비교했다. 실제 원본 ROS 2 토픽 4개에서 동일 캡처 번호로 대응된 PointCloud2 101개의 frame·필드 레이아웃·payload 해시가 모두 일치했다. 네 토픽 공통으로 대응된 캡처는 25개였고 발행 그래프 제출은 완료 배치당 4→1회, 교차 query는 두 조건 모두 2회였다. 두 경로에서 예열 후 완료한 26개 배치는 모든 토픽에 수신됐다. 신규의 첫 예열 캡처에서는 3개 토픽의 메시지가 수신 기록에 없었다. 시작 GPU 최대가 98~99%인 기능 검증이다. [토픽별 비교](../Artifacts/DivergenceRuntime/publisher-batch-261116/gate-a2/comparison.json) · [수신과 유휴 회계](../Artifacts/DivergenceRuntime/publisher-batch-261116/gate-a2/receipt-accounting.json)

발행 분기의 입력 연결을 끊어 제출 검증 오류를 주입했다. 실패 계상과 같은 World의 다음 캡처 복구, 빈 배치, 센서 해제·재등록, 진행 중 캡처가 있는 PIE 종료 및 새 World 발행을 통과했다. 일반 RGL 회귀 28개도 통과했다. [발행 오류·수명 회귀](../Artifacts/DivergenceRuntime/publisher-batch-261116/lifecycle-a2/automation/index.json) · [일반 회귀](../Artifacts/DivergenceRuntime/publisher-batch-261116/regression-a2/result.json) · [10센서 교차 측정 계획](EXPERIMENT_PROTOCOL.md#2026-11-16-센서별-발행-그래프-교차-측정-계획)

## 2026-11-16 Native raytrace 요청 H2D 유휴 조건 재시험 [측정]

동일 DLL·상주 워커 OFF에서 `strict-v1` 유휴 기준을 적용해 이동 10센서 새 World를 3쌍 교차했다. 원본 10토픽 수신과 회계를 모두 통과했다. 호스트 업로드 평균은 8.230→0.032 ms, 실제 첫 CUDA 커널 평균은 15.361→15.526 ms였다. 첫 쌍의 후보 회차는 측정 중 CPU 최대 95.2%를 기록했고, 부하가 비슷한 나머지 두 쌍에서는 전체 평균과 첫 커널의 변화 방향이 엇갈렸다. GPU 최대는 1초 표본에서 30%였다. 회차별 성능 및 시스템 자원 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_RAYTRACE_REQUEST_H2D_RETEST_2026-11-16.md`)

첫 seed 104729의 추가 1쌍에서는 첫 커널 평균 15.438→14.339 ms, 전체 배치 평균 89.20→86.64 ms였다. 측정 중 CPU 최대는 기존 복사 83.0%, 후보 41.3%였고 양쪽 모두 원본 10토픽을 수신했다. 같은 seed 재실행 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_RAYTRACE_REQUEST_H2D_RETEST_2026-11-16.md`)

같은 seed의 역순 1쌍은 비동기 H2D→기존 복사 순서로 첫 커널 평균 15.653→15.512 ms, 전체 배치 평균 90.95→87.98 ms를 기록했다. 측정 중 평균 CPU 차이는 1.0%p, GPU 차이는 2.2%p였다. 양쪽 모두 원본 10토픽 수신과 회계를 통과했다. 역순 재실행 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_RAYTRACE_REQUEST_H2D_RETEST_2026-11-16.md`)

[측정] 같은 역순 실행의 완료 배치 572개(281/291)에서 각각 `rgl_graph_run` 12회, `optixLaunch` 2회, ROS 2 `publish()` 10회를 확인했다. EllipticalCone 경로는 센서 전체의 중심 광선을 함께 추적하고, 그 결과로 생성한 보조 광선도 센서 간 하나의 배열로 묶어 제출한다. 중심·보조 두 단계 모두 통합 교차 제출 규약을 충족했다. 센서별 발행 그래프 10개는 캡처 사이에 재사용되며 점군 포맷·발행·완료 확인을 담당한다. 첫 발행 제출부터 배치 완료까지 평균은 비동기 H2D 21.05 ms, 기존 복사 20.39 ms였다. [통합 실행 기준](EXPERIMENT_PROTOCOL.md#21-실행-구조) · 역순 실행 기록 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_RAYTRACE_REQUEST_H2D_RETEST_2026-11-16.md`)

## 2026-11-15 메쉬 가시 표면 선택 [구현]

별도 `VisibleSurface` FIRST/LAST 경로에서 CPU가 같은 빔의 표면을 검색하고 가림을 검사한 뒤, 원 광선당 보조 방향 0~1개를 공통 RGL 교차 배치로 보낸다. 독립 C++ 검사 12개 그룹과 실제 RGL 32조건을 통과했다. 4센서 PIE FIRST·CPU Noise 3종에서 원본 ROS 2 토픽 12개와 배치 회계를 확인했다. 완료 U-C 배치에서 기준 광선 대비 보조 제출률은 94.7~95.2%였다. 10센서 성능은 사용자 요청으로 보류했다. [구현과 테스트 기록](PhysicalModels/divergence/stage-records/DVG-MESH-SURFACE-01.md)

## 2026-11-15 Native raytrace 요청 컨텍스트 H2D [검증·측정]

격리 DLL에서 pinned 요청 컨텍스트의 비동기 H2D와 OptiX를 같은 스트림에 제출하는 기본 OFF 옵션을 구현했다. 고정 4센서 원본 148개와 선택 리턴 4,636개가 일치했고, 오류 직후 CUDA drain과 Scene·센서 등 UE 회귀 27개가 통과했다. 상주 워커 OFF의 새 World 10센서 교차 3쌍에서 호스트 업로드 평균 8.203→0.032 ms, Yield CPU 대기 11.659→3.500 ms, CUDA 이벤트 대기 5.356→13.660 ms였다. 실제 첫 CUDA 커널 평균은 15.429→15.572 ms였고 전체 평균·p95는 88.98→89.20 ms·98.21→100.44 ms였다. 모든 회차에서 원본 10토픽을 수신했다. 실험 결과와 배치별 근거 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_RAYTRACE_REQUEST_H2D_2026-11-15.md`)

## 2026-11-15 Native GraphRunCtx 상주 워커 [검증·측정]

격리 DLL의 기본 OFF 옵션으로 graph별 상주 워커를 구현했다. 오류 재조회·치명 오류 후 drain·Scene 및 센서 회귀 27개를 통과했다. 고정 4센서에서 원본 PointCloud2의 레이아웃 및 payload 해시(추적 ON 148개, OFF 152개)와 선택 리턴 4,636개의 바이트가 일치했다. 이동 10센서 새 World에서 Native 추적을 켠 3쌍은 발행 첫 노드 p95 18.60→0.22 ms와 보조 첫 CUDA 커널 평균 15.62→15.57 ms를 기록했다. 추적을 끈 3쌍의 전체 평균은 87.62→75.65 ms, p95는 98.05→88.71 ms, 최대는 106.19→106.83 ms, busy-drop은 6→5건/900건이었다. 두 비교의 모든 회차에서 원본 토픽 10개를 수신했다. 프로젝트 지연 목표는 미달했다. 단계 보고서 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_GRAPH_WORKER_2026-11-15.md`)

## 2026-11-15 Native 그래프 시작 지연 Unreal Insights 추적 [측정]

EllipticalCone all LAST 단일 순회·CPU 노이즈 3종 ON·선계산 OFF의 10센서 World 재생성 3회를 수행했다. 발행 그래프 8,660개의 스레드 생성 호출 평균은 0.043 ms, 제출 반환→자식 함수 진입 평균은 10.930 ms였다. 보조 교차의 첫 관측 CUDA 커널까지 평균 15.437 ms였고, 그중 요청 컨텍스트 복사·동기화 호출은 평균 8.209 ms였다. 권한상 OS Ready→On-CPU 구간은 미계측이다. 원본 ROS 2 수신, 고정 4센서 출력 일치 및 추적 시계 정렬을 확인했다. 결과와 후속 개선 방안 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceNativeScheduling_2026-11-15/README.md`)

## 2026-11-15 EllipticalCone LAST의 CUDA·ROS 2 분리 계측 [측정]

CPU 노이즈 3종 ON·선계산 OFF·LAST 단일 순회에서 10센서 World 재생성 3회를 완료했다. 계측 전용 Native RGL 빌드에서 최대 128.01 ms, busy-drop 218/900건이었다. 보조 교차 결과 대기는 평균 17.53 ms였고 그 안에서 관측된 CUDA 커널은 1.22 ms였다. 발행 완료 대기는 평균 23.51 ms였으며 긴 배치에서는 첫 Native 발행 노드 실행이 늦었다. 고정 4센서 원본 148개와 리턴 4,636점이 일치했고 10센서의 원본 10개 토픽 수신을 모두 확인했다. 구간별 결과와 드롭 분석 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceNativeService_2026-11-15/README.md`)

## 2026-11-15 캡처 제출 뒤 Angular-ray 전용 스레드 [검증]

`RGLAngularNoisePrefetch=2`가 현재 캡처 제출 직후 다음 캡처의 로컬 Angular-ray를 월드별 전용 스레드에서 준비한다. 이동 센서 ray의 bit 일치, DropNewest 회계, Editor·Game, 회귀 27개와 4·10센서 원본 ROS 2를 검증했다. 10센서 기능 진단에서 완료 배치의 준비 177건이 발행 시작 전에 끝났고, 다음 요청 적중 53건과 sequence 공백으로 인한 미스 124건이 관측됐다. [단계 기록](PhysicalModels/noise/stage-records/N-AR-PREFETCH-DISPATCH-01.md)

[측정] EllipticalCone `all` LAST와 CPU 노이즈 3종의 10센서 World 재생성 3쌍에서 0→2의 메인 스레드 Angular-ray 준비가 평균 1.417→0.478 ms, 전체 평균 90.20→88.94 ms, p95 96.88→96.53 ms, 최대 114.53→115.11 ms, busy-drop 39/900→35/900이었다. 적중률은 95.95%였고 전체 p95는 세 쌍 중 첫 쌍에서 낮아졌다. 반복별 측정 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConeAngularPrefetch_2026-11-15/README.md`)

## 2026-11-15 EllipticalCone LAST 발행 직접 대기 [검증·측정]

`-RGLDvgLastPublisherDirectWait`는 센서별 배치 발행의 완료를 ROS 2 발행 노드에서 확인한다. 고정 4센서 원본 메시지 152개와 선택 리턴 4,636점이 일치했다. CPU 노이즈 3종·선계산 OFF의 이동 10센서 World 재생성 교차 3쌍에서 전체 p95 103.74→100.03 ms, 최대 182.15→156.21 ms, busy-drop 44/900→69/900을 관측했다. 발행 대기 평균은 20.30→20.77 ms였다. 36.04 ms 배치 분석과 반복별 결과 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePublish_2026-11-15/README.md`)

## 2026-11-15 EllipticalCone LAST 단일 순회 [검증·측정]

`-RGLDvgLastSelection`으로 EllipticalCone `all`의 단일 LAST를 선택한다. 최대 거리 동률의 높은 sample index 규칙과 고정 4센서의 원본 ROS 2 클라우드 152개·선택 리턴 4,636점이 일치했다. CPU 노이즈 3종 ON·선계산 OFF의 10센서 World 재생성 교차 3쌍에서 선택 평균 9.29→6.58 ms, 전체 p95 107.14→102.17 ms, 최대 132.14→135.56 ms, busy-drop 137/900→56/900이었다. 실행과 지표 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConeLast_2026-11-15/README.md`)

[검증] 센서별 CPU 발산 운영 경로를 공통 capture, Scene snapshot 및 통합 발행에 연결했다. 독립 Editor/Game 빌드, 실제 RGL·ROS 2와 상호 운용을 검증했다. 운영 단계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceRuntime_2026-11-14/README.md`)

2026-11-14 [측정] StreetCanyon 10센서의 Legacy·FrustumMask·EllipticalCone을 World 유지·재생성에서 각 3회 비교했다. 원본 ROS 2 수신·capture 회계·World 식별과 기하 fixture를 확인했다. Legacy 대비 검사 삼각형과 전체 평균이 줄었고, Native 대비 성능과 중심 miss의 coverage 목표는 남았다. 측정·판정 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/UNIFIED_AB.md`)

## 2026-11-14 EllipticalCone / FrustumMask 교차 비교 [측정]

동일 마스크 110의 World 재생성 3쌍에서 EllipticalCone all은 평균/p95/최대 72.21/80.30/95.36 ms, FrustumMask는 73.73/82.25/99.14 ms였다. 비대칭 빔과 부분 가림에서 보조 한도 57의 실제 리턴 표면 일치는 FIRST 양쪽 6/6, LAST 4/6 대 3/6이었다. 세로로 넓은 부분 가림에서는 양쪽 모두 후면을 놓쳤다. [반복별 측정과 품질 결과](PhysicalModels/divergence/stage-records/DVG-MESH-CROSS-01.md)

## 2026-11-14 EllipticalCone 최적화 모드 [측정]

Editor·Game 빌드, 여덟 원뿔 모드의 기능 회귀 26건씩, 실제 RGL fixture CSV와 4센서 원본 ROS 2 출력 일치를 확인했다. 공통 마스크 110의 이동 10센서 World 재생성 3회에서 `all`은 기준 재측정 대비 전체 평균 70.62 → 68.24 ms, 후보 구성 11.18 → 8.80 ms였다. 같은 바이너리의 FrustumMask는 평균 72.92 ms였다. 경로 간 비교는 순차 실행이며 후보·리턴 품질의 채택 판정은 남아 있다. [단계 기록](PhysicalModels/divergence/stage-records/DVG-MESH-CONE-MODES-01.md)

## 2026-11-08 Unreal Insights 스레드 진단 [측정]

Noise ON·FrustumMask110의 cache OFF/ON을 각각 새 World에서 1회 추적했다. capture Worker 동시1개, 메쉬 chunk scope 중첩 최대13/12개, Game Thread 포함 누적 참여 합집합14/13개를 관측했다. Angular 선계산291회는 발행 scope 안에서 실행됐다. Windows 권한으로 contextswitch를 얻지 못해 OS 실제 동시실행·native DLL 내부 스레드 수는 미확인이다. Editor/Game·회귀26개·원본 수신·capture당192 chunk 검산을 통과했다. 반복1회 추적은 성능 개선 판정과 분리한다. 추적·타임라인·한계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/RGL_THREAD_INSIGHTS_2026-11-08.md`).

## 2026-11-08 Angular cache 순서 교차 결과 [측정]

같은Noise ON·FrustumMask110에서ON→OFF/OFF→ON/ON→OFF로3쌍을재측정했다. OFF/ON전체평균86.25/86.29ms·p95 95.21/97.70ms·최대110.93/141.53ms·busy-drop25/40batch로,전체지연·busy-drop개선을확인하지못했다. GT준비감소약0.98ms가Worker증가약1.10ms로상쇄됐다. Editor하네스빌드·회귀26/26·새원본ROS게이트·6실행수신/회계와반복별seed·순서검사는통과했다. 기본OFF를유지한다. 표·자원계측·제한 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/ANGULAR_NOISE_PREFETCH_CROSS_2026-11-08.md`).

## 2026-11-08 Angular-ray 선계산 [구현·검증·측정]

현재 발행 중 다음 local Angular Noise를 준비하는 값 전용 캐시를 연결했다. 동일 키·현재 pose·무효화·busy-drop/번호 보존·정리 회귀를 포함한26/26과 Editor/Game,4→10센서 원본ROS 수신·회계를 통과했다. Noise ON 새World A/B를 두 세트 수집했고 다음 준비의 실제 발행 중첩과 GT 준비 감소를 확인했다. 두 번째 세트 평균 배치94.42→92.89ms·p95 102.41→99.34ms였으나 OFF의 시스템GPU사용률이 더 높아 전체 차이를 모두 캐시 효과로 해석하지 않는다. 기본OFF이며 명시적opt-in이다. 전체모듈·최대100ms 미만·실센서 완료로 승격하지 않는다. 설계·원시자료·반복·한계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/ANGULAR_NOISE_PREFETCH_2026-11-08.md`).

## 2026-11-08 FrustumMask 순차 개선 [측정·일부 보류]

[측정] 2026-11-14 Query 배열 예약·결과 이동 110↔238을 EllipticalCone all과 FrustumMask에서 새 World 조건으로 각 3쌍 교차했다. 고정 4센서의 선택 리턴 및 원본 ROS 2 payload가 경로별로 일치했다. CPU 부하가 달랐던 타원 원뿔 한 쌍의 재측정을 반영하면 평균은 각각 62.65→57.79 ms, 70.81→62.88 ms였다. 최초 12실행과 재측정 쌍을 함께 보존했다. 조건·출력·성능 근거 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceStorage_2026-11-14/README.md`)

2026-11-08 FrustumMask 후속 개선은 원 광선 키(14→46)와 FIRST 선택(46→110)의 각 3회 World 재생성 A/B를 완료했다. 배치 평균은 각각 74.60→64.06 ms, 65.27→63.57 ms였고 p95·최대와 원본 출력·계측 회계를 확인했다. 배열 예약·결과 이동238은 기능26/26·fixture CSV9개·4센서 리턴4637행·원본 ROS payload 동일성은 통과했으나 대조군 3회차 GPU 부하로 정식 성능 비교를 보류했다. 238의 정상3회는 평균58.13/p95 63.29/최대77.92 ms·≥100 ms 0개였으며 통제된 개선율로 해석하지 않는다. 재시도 유휴3회 실패 후 사용자가 현재 결과까지만 정리하도록 지시했다. Editor/Game 빌드는 통과했다. 권장 비교 마스크110과 보류 후보238은 명시적 플래그로 선택하며 기본값0은 유지했다. 전체 수치·원시 실행·한계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md`).

- 문서 상태: 현재 소스와 기존 검증 기록을 대조한 현황 문서
- 기준일: 2026-11-01 (Divergence main FIRST 기능·원본 ROS·전체 live 검증 추가; 전체 stage 완료 미승격)
- 판정 원칙: 구현과 검증을 구분하며, 기존 초안의 계획·미측정 수치를 검증 결과로 승격하지 않는다.
- Git 상태: 공통 기준 문서와 세 물리 모듈 문서는 이 worktree의 문서 동기화 커밋에 포함되어 추적된다.

## 1. 요약

### 2026-11-07 FrustumMask Worker 계측과 발행 완료 A/B [측정]

동일 바이너리에서 기존 XYZ `14`와 완료용 Intensity `30`을 World 재생성으로 3회씩 비교했다. 고정 pose 4센서의 리턴 4,637행과 4개 ROS 2 payload가 일치했고, 이동 10센서 양쪽의 원본 수신·계측을 검증했다. 합산 p95는 101.48 → 104.48 ms, 최대는 112.34 → 129.67 ms, 100 ms 이상 배치는 63/859 → 117/848이었다. Worker 잔차에서 원 ray·설정 검증 11.13–11.31 ms와 첫 Scene 시간 설정 4.35–4.66 ms를 분리했다. [구현·실행 기록](PhysicalModels/divergence/stage-records/DVG-MESH-YIELD-01.md).

### 2026-11-06 메쉬 발산 최적화 [구현·측정]

Spacing 자료구조 생략은 출력 일치를 확인했고, 10센서 진단에서 속도 이득은 확인되지 않았다. 타원 원뿔의 모서리 거리 구간 검사는 삼각형 처리 평균 70.80 → 62.66 ms를 기록했다. 평면 마스크는 첫 분류를 기각한 뒤 수정안에서 75.14 → 69.94 ms였다. FrustumMask의 순차 A/B에서 CPU 병렬화는 후보 구성 118.56 → 15.39 ms, 발행 대기 분리는 Native 발행 서비스 44.00 → 24.32 ms였다. 최종 Editor/Game 빌드, 기능 15/15, 4/10센서 원본 수신을 확인했다. 선택 조합은 실행 옵션 `-RGLDvgOptimization=14`에서 사용할 수 있다.

10센서 조합 A/B는 World 유지·재생성에서 조건별 3회씩 완료했다. 반복 평균의 평균은 유지 **229.17 → 127.13 ms**, 재생성 **166.90 → 91.42 ms**였다. 재생성 최적화군은 배치 최대 111.90–131.63 ms, 정상 계측 중 발급된 요청의 완료 9.40–10.00 Hz였다. 시작 유휴와 원본 수신·계측 회계를 통과했고, 두 World 사이에는 계측 중 시스템 부하 차이가 있었다. [단계별 비교와 실행 근거](PhysicalModels/divergence/stage-records/DVG-MESH-OPT-01.md).

2026-11-14 [측정] EllipticalCone 공통 마스크 0↔14의 새 World 교차 3쌍, 실제 RGL 및 4센서 ROS 출력 일치를 확인했다. 전체 평균은 184.85→81.93 ms, 최대는 226.52→105.58 ms였다. 재검증 결과 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/README.md`)

타원 원뿔의 최초 재생성 최적화군은 평균 배치 지연 99.39 / 102.56 / 150.91 ms를 관측했다. 세 번째 반복의 시스템 GPU 평균은 69%였다. 기존 타원 원뿔은 시작 유휴 검사를 통과하지 못해 성능 계측 전에 종료했다. [타원 원뿔 부분 측정과 FrustumMask 대조](PhysicalModels/divergence/stage-records/DVG-MESH-OPT-01.md#타원-원뿔-world-재생성-부분-측정).

### 2026-11-06 메쉬 발산 논문 경로 [구현·부분 검증]

`main`에서 기존 MeshGuided, BVH 평면 마스크, 타원 원뿔 교차를 내부 선택으로 연결했다. UE Editor/Game 빌드, 관련 기능 13/13, 4→10센서 원본 ROS 수신·계측 검사를 통과했다. 10센서 Noise OFF·World 유지·보조 한도 57의 단일 반복에서 배치 평균은 기존 512.60 ms, 마스크 195.43 ms, 타원 206.67 ms였다. 마스크의 실제 RGL fixture 결과는 기존과 동일했다. 타원 경로는 FIRST/LAST를 지원하며 grazing FIRST의 조준 miss와 중심 miss·다른 entity coverage 한계가 남았다. [구현과 실행 근거](PhysicalModels/divergence/stage-records/DVG-MESH-CONE-01.md).

### 2026-11-02 로컬 자료 정리 [도구·파일 보존 확인]

사용자 요청으로 캐시·빌드 중간물·일회성 스크립트와 이전 실행의 점·광선 원시 덤프 등 45.778 GiB를 삭제했다. 검증 목적별 최신 raw와 과거 보고서·요약·manifest·소스 snapshot·계측 회계는 보존했다. 아래 과거 기록의 모든 raw 파일이 현재 로컬에 남아 있다는 뜻은 아니며 삭제된 실행의 점 단위 재검산에는 새 수집이 필요하다. 핵심 431개 파일 내용·기존 Git staging 보존 및 하네스 21/21을 확인했다. 구현·물리 검증·측정 상태는 변경하지 않았다. 범위·삭제 목록·한계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/PROJECT_CLEANUP_2026-11-02.md`)를 따른다.

### 2026-11-01 고정 링 CPU 최적화 [측정·한정 검증]

1번 전용capture의불필요adaptive SampleLookup을생략하고같은H/V의raw float각도pattern을capture안에서재사용했다. Editor/Game·자동화14/14(legacy4188sample bit exact,Native7x9,Scene/Sensor)·4센서/두World10센서각1회·원본ROS/회계검사를통과했다. sample58·ray709920·query1·리턴/좌표/key는유지했다. 이전1회와관측차이는통계성능판정이아니며전체모듈·기존성능/coverage미달을승격하지않는다. 전후수치·raw ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NATIVE_OPT_2026-11-01.md`).


### 2026-11-01 CPU/GPU 서비스 구간 재계측 [측정·한정 검증]

사용자 정의 graph 제출 직전~결과 field 회수 완료 구간과 그 밖 CPU 경과 시간을 추가했다. Noise OFF/10센서/전각0.15°/FIRST/원본ROS, 두 World·세 경로를 각1회 재측정하고 빌드·공통회귀6/6·원본ROS·분할 회계 검사를 통과했다. 발행 native 서비스에는 ROS CPU 처리가 포함되어 raytrace GPU 구간과 구분한다. 순수 kernel/OS thread CPU 시간·통계 성능 gate 통과가 아니며 이전3반복과 합치지 않는다. 새 수치·실행·한계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_SERVICE_TIMING_2026-11-01.md`).

### 2026-11-01 동일 pose 4센서 Divergence 응답 [구현·부분 검증]

사용자 요청의4센서 한정 조건에서 pose·121ray를 같게 두고 Noise OFF/H=V전각0.05·0.15·0.5°·Off의 실제 통합 Asynchronous FIRST/LAST를 검사했다. 최종 고정 링`dvg-colocated-native4-20261101-03`·메쉬`dvg-colocated-mesh4-20261101-01`는 각 실제PIE1/1·원본48topic·입력/반복/자기후보선택 검사를 통과했다. 고정 링1936쌍의 개별Native 대비 거리차0/XYZ성분최대0.49mm이고, 가는 판 FIRST의 전경 수는12/24/63/7개다. 메쉬는8/9/27/7개로 후보 coverage 차이가 남았다. Editor/Game 및 main/Scene/Sensor회귀6/6 passed. 별도 RViz live는 후속 창 생성 실패로 미완료이며 분석 그림을 live로 승격하지 않는다. 전체 모듈·성능·10센서·실센서 완료가 아니다. 조건·전체결과·raw·PPT 근거 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_COLOCATED_4_2026-11-01.md`), [단계](PhysicalModels/divergence/stage-records/DVG-COLOCATED-04.md).

### 2026-11-01 Divergence main 공통 adapter [구현·부분 검증]

세 variant를 main의 immutable snapshot→실제 query→원 ray 후보 선택→후처리·발행 경로에 연결했다. 기존 Noise 작업은 보존한다. native-reference/mesh-guided/spacing(단일 생성·결과 기반 추가 query)을 1→2→3 순차 실행하고 각 4→10센서 FIRST의 실제 이동 owner PIE, 원본 ROS 12→30 topic, 세 route 전체 RViz live 및 PNG/GIF/MP4 QA를 통과했다. native-reference Noise=0은 190,709개 exact key 대응에서 원래 거리/XYZ/intensity 허용치를 통과했다. Editor/Game 및 최종 공통·Scene·Sensor 회귀 6/6도 통과했다. 이는 경계·가는 표적 정확도 향상, 모든 return/수명 조합, 그룹별 시각 산출물, 예열·반복 성능 또는 전체 모듈 완료 판정이 아니다. main은 아직 미커밋 작업 트리이며 실행별 source snapshot·hash와 남은 범위는 [DVG-MAIN-01](PhysicalModels/divergence/stage-records/DVG-MAIN-01.md)에 기록한다. 아래 이전 진척 집계는 10월 31일 기준이다.

[측정·부분 검증] main 공통 계측·소스 통합과 최종 Editor/Game 빌드 후, 방안1 종료·자원 해제→방안2 순서로 Native 발산 직접 비교를 수행했다. 사용자 요청으로 Noise 결합은 중단·생략하고 Noise OFF/H=V전각0.15°/10센서×1,224ray/10Hz계획에서 World 유지·재생성 각10초예열+30초×3반복을 수집했다. 10센서 batch 전체 평균은1번520.38/517.29ms,2번320.30/340.20ms, 각 Native 기준46.93/51.67ms 및46.62/49.50ms였다. CPU 두 경로 모두 +10%·추가drop 없음 목표와 요청 cadence를 충족하지 못했다. 2번 상세 후보 생성285.16ms 중clipping238.42ms, 중심 miss/다른entity/삼각분할 의존성 한계도 실제 재현했다. 공통profile10센서에서Native만 있는hit key450개, 공통hit 거리차이median2.08cm/p9527.47cm이며 이는 물리 정답 대비 오차가 아닌 후보/표면 선택 차이다. 2번 계약6/6·이종/공통4→10센서 기능/원본ROS·최종공통회귀6/6은 통과했다. 새 live·실센서·전체모듈 완료는 아니다. 전체 조건·수치·raw·개선 우선순위 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_RETEST_12_2026-11-01.md`), [stage 기록](PhysicalModels/divergence/stage-records/DVG-RETEST-12.md).

### 2026-10-31 native 발산·신호 + full Noise 결합

[검증] Native 발산H/V0.5°·FIRST·intensity100/alpha0.1을 유지한 N10(native10graph)/C10(CPU10graph참조)/U1(운영통합CPU)에서 기능·의도성·관련 회귀9/9,405cells/405만고유표본, 원본ROS60phase를 통과했다. U1 독립참조2582389점의 최대XYZ오차0.030711mm/distance0, Native/CPU mean-only 최대XYZ0.794156mm/distance0.799179mm·hit불일치0이다. Native 신호 원본 보존과 발산·신호 설정의 출력 반영을 확인했다.

[측정] 두World×3routes×3반복의18조건,10초예열+30초·정상54000요청 raw 감사를 통과했다. U1/N10 p95지연은42.17%/42.56% 감소했고95%구간이 감소를 지지했으며 U1 drop은0이었다. 평균지연 감소는 구간이0을 포함한다. 동일10graph C10/N10의 +10% 상한·drop gate는 World유지에서 충족하지 못했다. Native FIRST_LAST는 실행되지만 운영CPU는 거부하므로 전정책 호환성은 미완료다.

[검증 범위 한정] 새 NullRHI PIE 원본6phase의4→10센서3케이스 whole RViz48frame/PNG/GIF/MP4·갱신/디코딩 QA를 통과했다. 그룹별분리PNG는 미수행이므로 전체 시각 산출물 gate는 미완료다. N-NATIVE-FIRST는 `[구현]`으로 유지하고 기존 미완료 stage도 보존했다. C10은 시험용 참조이며 독립 운영 후처리 완료가 아니다. 전체 조건·수치·실행·한계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NOISE_NATIVE_COMPATIBILITY_2026-10-31.md`).

현재 프로젝트에는 RGL Scene 등록, 단일 센서 실행, 다중 센서 통합 실행, ROS 2 PointCloud2 발행 기반이 있다. CPU Angular-ray 프로토타입(N-AR-01)에 이어 실제 센서 컴포넌트·통합 subsystem의 Angular-ray adapter와 World capture 관리자를 연결하고 기능·정확도를 검증했다(N-AR-02). 전체 Noise·Divergence·Intensity의 센서별 특성 보존과 전체 성능 목표는 완료되지 않았다.

실센서 데이터와 비교한 Sim-to-Real 검증 완료로 표현할 근거는 없다.

### 2026-10-31 구현·검증 진척 점검

[정적 점검: 위 결합 시험 전] main HEAD `5799fec`와 당시 미커밋 작업 트리를 구분했다. 당시 최신 Noise 측정 manifest의 소스·설정·Editor/native DLL·map 58개 SHA-256이 점검 시점 파일과 일치하고, 최종5개 실행의 Automation 및 원본 수신192phase를 확인했다. 이 정적 점검 자체는 새 물리 시험이 아니며 이후 위 결합 시험에서 소스·바이너리와 근거를 새로 기록했다. 핵심 Noise 소스·운영 adapter는 여전히 미커밋이므로 HEAD 단독으로 최신 구현을 재현할 수 없다.

기록상 Noise는 20개 stage 중 `[검증]/[측정]`이면서 관련 시험 전체 passed인 stage가 10개다. 시험 104개는 passed82/not_run17/blocked5다. Divergence는 8stage·11시험(not_run5/blocked6), Intensity는 8stage·12시험(not_run10/blocked2)이며 두 CPU 모듈에는 기능 검증 완료 stage가 없다. 단계별 범위·가중치가 다르므로 이를 구현 완료율로 환산하지 않는다. N-AR-03의 `[측정]`도 유효 U-native 시험 하나가 blocked인 부분 측정이다.

[남은 범위] Noise의 독립 CPU Hitpoint/Distance adapter, 운영 native Angular-hitpoint 연결, FIRST 외 return/sample 재매핑 및 특성별 API/CPU 동등 성능 비교가 미완료다. 현재 순수 계산·통합 FIRST 정확도·분포·CPU 계산 절감 근거를 전체 Noise 완료로 승격하지 않는다. Divergence/Intensity는 선언·계획 범위이며, 특히 Intensity가 요구하는 Noise 전 trace 거리·입사각·양수 minimum range와 Strongest score 경계를 실제 필드로 전달하는 작업이 남아 있다.

[계획: 사용자 호환성 요구] 최종 Noise CPU 전·후처리는 native 발산·교차·return 선택·신호 처리와 함께 동작해야 한다. 현재 주요 Noise fixture는 발산0/FIRST이며, 비영 native 발산·복수 return·native 신호 보존의 결합 gate를 완료한 것이 아니다. native 신호는 Noise 후 측정 거리로 재감쇠하지 않는다. 요구와 시험 경계는 Noise 01·02·04, 공통 구현 계획 및 실험 규약의 2026-10-31 절에 기록했으며 새 stage/test 통과로 표시하지 않았다.

[도구 검증] 이번 진척 도구 시험은 Noise13/15·Divergence5/5·Intensity6/6이다. Noise의 main 출처/evidence scope 인식과 추가 stage 목록 정합성에 실패 2개가 남았다. 이는 물리 시험 실패와 다르며 과거 도구 통과 기록을 삭제하거나 현재 통과로 취급하지 않는다. 상세 점검·남은 검증 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/IMPLEMENTATION_AUDIT_2026-10-31.md`)을 따른다.


### 2026-10-30 공통 hash 캐싱·중복 기하 제거 [측정: FIRST/10센서]

N-OPT-HASH 뒤 N-OPT-GEOMETRY를 구현했다. capture별 불변36byte prefix를 저장해 v1 suffix/RNG 순서를 유지하며, HP direction의 중복 정규화와 Worker 초기 방향 계산을 제거했다. scalar 각360000케이스와 실제4674328점에서 난수/XYZ/signed distance bit 동일, C direction 오차 최대4.44e-16, 원본ROS192phase/기존회귀7개 및 Editor/Game 빌드를 통과했다. 같은 바이너리의 A/B/C를 새로 측정했다. 순수 계산4.9366→3.4573→3.1795ms로 합산35.60% 감소(95%구간32.32–38.72%). 실제 postprocess는 keep3.5402→2.9444→2.6039ms, recreate3.9810→2.9909→2.6428ms로 감소했다. 정상54000요청 completed54000/drop0, source58파일/World/key 감사 passed. 전체지연은 keep50.5167→54.1833→53.0500ms, recreate56.5833→53.0167→53.3000ms이며 감소율 구간이0을 포함해 개선을 입증하지 못했다. 수치는 반복별 median 평균이며 paired 감소율은 별도log-ratio로 계산했다. [hash](PhysicalModels/noise/stage-records/N-OPT-HASH.md), [geometry](PhysicalModels/noise/stage-records/N-OPT-GEOMETRY.md). native API/고밀도/전체 Noise/Sim-to-Real 완료는 아니다.

### 2026-10-30 API 재현성·Angular-ray 결합 정확도

- [검증] pinned DLL direct native API 36개 mean-only/pose/거리 조합에서 CPU 대비 XYZ max .098888mm, distance max .020862mm. 정상 분포216개 단위(N10000/3반복)에서 native std 상대오차 max1.778663%, CPU1.819225%, 두 경험분포 std 차 max2.916457%, KS max.0259. native RNG는 uncontrolled이며 표본별 bitwise 복제가 아니다.
- [검증] actual StreetCanyon의 올바른 per-sensor transform native AR→HP→D graph와 통합 CPU, sigma0 controls8조건의92760점에서 maxXYZ .505661mm/distance .495911mm, hit mismatch0. 실제 기존 unified native는 같은 목표와 동등하지 않았다(XYZ median.580276m/p95 5.017314m/max59.298088m). 원점/공통설정/HP 미연결 진단이며 API 일반 결함으로 확대하지 않는다.
- [검증] 실제4/10센서 AR OFF/ON×post4조건과32개 phase의 원본 ROS 수신 passed. 독립 trace+같은 CPU reference 2875372점에서 XYZ/distance max0, ray pose max0. 원래 ray key330480개(Off 포함), 활성54각도 단위 각N11016에서 std max2.766780%로 통과했다. [근거](PhysicalModels/noise/stage-records/N-API-RAY-ACCURACY.md).
- [구현 차이] native는 Distance 입력 field를, CPU는 XYZ-원점 기하 거리를 사용한다. 0/음수/불일치 입력의 처리와 zero identity도 다르므로 정상 domain의 모델/분포 재현과 모든 입력의 API 복제를 구분한다.
- [측정] 새8조건×3회×두 World의48phase를 완료했다. 정상144000요청 전부 완료, 실패/drop0, 직접 원본 ROS48phase·World1/24·source54파일·sequence 감사 passed. 세 Noise 모두 CPU의 latency median 반복평균은 유지45.867ms/재생성48.717ms, 후처리3.420/3.574ms다. OFF 대비 paired median 변화 평균+8.013%/+17.053%이며 반복 범위·p95를 별도 보존했다. native API 대비 성능 gate 통과를 뜻하지 않는다. [측정 기록](PhysicalModels/noise/stage-records/N-AR-HPD-MATRIX.md). GPU/CPU/Chrome 부하가 섞인 이전 시도는 진단으로 보존·제외했다.

### 2026-10-30 운영 통합 async Hitpoint/Distance 및 4조건 측정

- [구현] CPU Angular-hitpoint→Distance를 실제 통합 worker의 compact/readback 후·publish 전에 연결했다. GT 센서별 snapshot/원 ray sidecar, 거리/XYZ 동시 갱신, native Distance 중복 효과 차단, CPU 계산 중 native lock 해제와 publish 시 capture 시각 복원을 구현했다. 새 route는 기본false이며 FIRST만 지원한다.
- [검증] 최종 Editor/Game 빌드, 실제 StreetCanyon 4센서→10센서 각4조건 기능1/1·ROS8phase, 기존 실행모드/계산 회귀6/6 passed. pure reference 대응 오차0m, Off exact 및 hit count 보존을 확인했다.
- [측정] `hpd-runtime-keep-20261030-01` / `hpd-runtime-recreate-20261030-01`: 10센서×1224 rays, 10Hz, 10초 예열+30초 측정×3회×4조건×2 World 방식. 정상72000센서요청 completed72000/failed0/drop0. 예열에는40개busy-drop이 있어 따로 보존했다. batch당11596 points 고정, source/sequence/GPU/외부 topic 검사 passed.
- [측정] CPU 후처리 median의3반복 평균: Hitpoint2.584–2.599ms, Distance1.430–1.432ms, Both3.602–3.615ms. 전체 capture median 평균은 keep OFF48.217/H48.817/D47.467/Both48.550ms, recreate OFF47.900/H48.967/D48.150/Both49.650ms. 개별 반복·p95/원시 자료는 [N-HPD-RUNTIME](PhysicalModels/noise/stage-records/N-HPD-RUNTIME.md)에 보존했다. OFF 증분 실험을 native/CPU 성능 동등 판정으로 승격하지 않는다.
- [검증] 성능과 분리한 `hpd-runtime-live-20261030-02`에서 4/10센서 네 조건의 실제 RViz 원본16PNG와 비교 PNG/GIF/MP4, frame/decode QA를 확보했다. 시각 자료 (당시 자료 · `Artifacts/NoiseRuntime/hpd-runtime-live-20261030-02/rviz-10-comparison.png`). 기존 native 3경로 시각 누락을 소급 해소한 것은 아니다.
- [보류] 독립 CPU 후처리, 다른 return 정책의 실제 sample/slot, native Angular-hitpoint/Distance 대응 A/B·원점, 고밀도/센서 수 sweep, 전체 Noise 및 Sim-to-Real은 완료하지 않았다.

### 2026-10-30 Hitpoint/Distance 순수 계산 검증 보충

- [구현] 입력 distance=0 exact bypass를 helper에 반영했다. 비활성/zero·miss 불변 및 출력 음수 보존은 유지한다.
- [검증] `hpd-calculation-20261030-01`: Editor/Game 빌드, 신규 계산 2/2·기존 계산 회귀 4/4·최종 단축/mean-only 계약 1/1 passed, warning 0. full-width key vector·worker replay·단축 회전·0/음수/양수 기하를 확인했다.
- [검증] 4개 합성 센서 × 2개 거리 × 3 seed, 각 고유 ray 10,000개. 96개 분포 평가 단위의 최대 정규화 평균 절댓값 .025745584, 최대 std 상대오차 2.000112%, 최대 슬롯 간 abs(r) .021682963. 거리 480,000개 중 음수 93,629개를 포함했다. 독립 raw 재계산 passed, 최대 signed-distance/XYZ 오차 1.907347e-6 m. [단계 기록](PhysicalModels/noise/stage-records/N-HPD-CALC.md), [raw](../Artifacts/NoisePrototype/hpd-calculation-20261030-01/).
- [보류] pure snapshot 계산에 한정한다. N-01 전체 계약·N-UT-02 GUID 저장/등록수명, 실제 compact/return 연결, 운영 adapter, 10센서 실제 씬, native A/B·성능 및 RViz export는 완료되지 않았다. N-02 전체와 기존 시각 gate를 승격하지 않는다.

### 2026-10-27 Hitpoint Angular·Distance CPU 프로토타입

- [구현] `FRGLNoisePreprocessor`에 compact hit 이후의 Angular-hitpoint와 Distance 계산을 추가했다. 입력은 UObject/native graph가 아닌 값 snapshot이며 hitpoint 각도 회전은 센서-local origin 주위에서 위치·방향·거리와 동기화한다. Distance는 입력 방향을 따라 bias+range-dependent Gaussian을 적용하고 signed 거리 및 XYZ를 함께 저장한다.
- [검증] `GPEditor Win64 Development` 빌드 성공. `RGL.Noise.HitpointDistance.HitpointContract` 및 `DistanceContract` 통과. 실제 RGL transient PIE fixture에서 hit 363개를 생성, zero/hitpoint/distance/combined PointCloud2 네 topic을 발행했다. ROS 2 Jazzy 독립 subscriber가 topic마다 5개 메시지를 받아 frame, fields, count, ray index 및 PIE CSV의 XYZ/distance와 일치를 확인했다. 전체 자동화 결과와 raw는 [N-HPD-PROTOTYPE](PhysicalModels/noise/stage-records/N-HPD-PROTOTYPE.md), [실행 산출물](../Artifacts/NoiseVisuals/manual-run/)에 있다.
- [검증 범위] offscreen PIE render-target의 zero 대비 Hitpoint/Distance/combined 점군 차이를 이미지로 확인했고, RViz2 네 topic launch 로그에는 OpenGL 4.6 초기화가 기록됐다. RViz 창의 실제 viewport 캡처는 사용자 인터럽트 이후 컴퓨터 UI 조작을 중단했기 때문에 미완료이며 RViz 화면 검증은 보류로 둔다.
- [보류] 이 프로토타입은 Noise N-02 전체 통계 게이트, 10센서, 운영 경로 adapter, 독립/통합 A/B·성능 측정을 완료하지 않았다. N-02 및 Noise module 완료 판정은 유지한다.

### 2026-10-30 Angular-hitpoint API 가용성 정정

- [확인: 정적 소스/바이너리 조사] 고정 `core.h:1140`에 `rgl_node_gaussian_noise_angular_hitpoint`가 선언되어 있고, 번들 `RobotecGPULidar.dll` PE export에도 같은 함수가 있다. 앞선 API 부재 설명은 오류다. 실제 제한은 해당 native 기준선 하네스·운영 adapter가 미구현/미검증이라는 점이다. API 호출 동작·좌표 의미·성능이 검증됐다는 뜻은 아니다.
- [당시 미측정; 후속 N-HPD-RUNTIME에서 4조건 측정] API 가용성 정정 시점에는 CPU Angular-hitpoint 및 Distance의 운영 결합 성능 결과가 없었다. 현재 범위는 위의 운영4조건 측정과 새8조건 측정 기록을 따른다. N-HPD-CALC의 자동화 실행 시간은 CSV·assert·통계 비용을 포함하므로 처리 성능으로 사용하지 않는다. 과거 Angular-ray 성능 결과를 두 hit 후처리의 비용으로 대체하지 않는다.

### 2026-10-30 Distance 3경로 시각 검증

- [검증] `hpd-threecase-20261030-04`: 실제 RGL plane을 쓰는 offscreen PIE automation 1/1 성공. 4개 co-located 논리 센서가 각각 561 rays를 발사해 363 hits를 얻었고, 개별 RGL Distance API(센서별 σ 0/.02/.2/.8 m), 통합 graph의 공통 RGL API(모두 σ=.1 m), 통합 graph의 센서별 CPU 전처리(σ 0/.02/.2/.8 m)를 비교했다.
- [검증] 독립 ROS 2 checker가 PIE 원본 `/rgl/hitpoint_distance_compare/...` 12개 PointCloud2 topic을 각각 5회 수신했다. 모든 cloud는 363 points, `map` frame, 필수 XYZ/intensity/distance/ray index field, finite XYZ/distance 및 sensor-local ray index 중복 없음으로 통과했다. 세 RViz2 창은 실제 live topic을 직접 구독했고 CUA 화면에서 표시 상태를 확인했다. replay/relay 및 좌표 수정은 사용하지 않았다.
- [산출물 범위] 비교용 GIF/PNG는 PIE render-target 이미지 세 장을 나란히 배열한 보조 자료이며 RViz viewport 캡처가 아니다. 실제 RViz 창의 화면 파일 저장과 frame별 변화 QA는 완료하지 못해 [N-HPD-RVIZ-EXPORT](PhysicalModels/noise/progress.json) gate는 blocked로 유지한다. 실행 raw·manifest·receipt·점군 CSV는 [실행 폴더](../Artifacts/NoiseVisuals/hpd-threecase-20261030-04/)에 있다.
- [검증 범위] Angular-hitpoint는 기존 transient PIE prototype의 zero 대비 CPU 전처리 비교 이미지만 별도로 제공한다. 이는 native API/개별·통합 3경로 비교가 아니다. Distance 3경로 보조 GIF (당시 자료 · `Artifacts/NoiseVisuals/hpd-threecase-20261030-04/distance-three-case-pie-comparison.gif`)와 Angular-hitpoint CPU-vs-zero 보조 이미지 (당시 자료 · `Artifacts/NoiseVisuals/hpd-threecase-20261030-04/angular-hitpoint-cpu-vs-zero.png`)를 구분해 보존했다.
- [보류] 이 세 경로 비교는 Distance만 대상으로 한다. Angular-hitpoint native API를 이 하네스에 연결하지 않아 API 기준선과 비교하지 않았으며, 기존 CPU-vs-zero PIE 프로토타입도 native 3경로 비교로 간주하지 않는다. 10센서/실제 씬, N-02 통계 최소 표본·반복, 운영 adapter, A/B 성능은 미완료다.

### 2026-10-25 운영 Angular-ray 기능 검증

- [구현] `URGLSensorManagerSubsystem`의 World별 관리ID·저장GUID·sequence, busy 이전 번호 소비, Stop/Start·경로 전환 보존. GT 값 snapshot과 process-global native 실행/Scene 갱신/해제 잠금·drain을 연결했다.
- [검증] `runtime-accuracy-regression-20261025-07`: Editor/Game 빌드 및 전체 `RGL.*`9개 통과. 실제 StreetCanyon 2,505 entity, 10센서×1,224ray, 서로 다른 pose·sigma0..5°, 180cells/1,982,880각. 최대 std 오차1.94864%, 평균.0262289σ. I-Z/U-Z 및 같은 키 I-C/U-C 대응324,523hit의 XYZ/distance 최대차0m. 외부 ROS2 10topic 수신 passed.
- [보류] 기존 U-native 원점/축 진단 최대2.6742667m/5.6483803°로 동등 기준선 실패. U-N/U-C 성능 동등 판정에 사용할 수 없다. CPU Angular-ray+비영 native Distance는 원점 adapter가 없어 명시적 거부한다.
- 성능의 두 World 조건·실행 ID·판정은 [N-AR-03 기록](PhysicalModels/noise/stage-records/N-AR-03.md)에 별도 기록한다. 위 기능 통과로 +10% latency/추가busy-drop 없음 달성을 추정하지 않는다.
- [검증] 최종 `runtime-accuracy-regression-20261025-10`도 전체9회귀/경고0·외부10topic passed. 180cells/1,982,880각에서 최대std오차2.355342%, 평균.0225862σ, 같은키324,523hit의 XYZ/distance0m. 새 외부 checker는 DDS source timestamp와 명시적 World 경계로 시뮬레이션 시각을 검사한다. 성능은 GPU 고부하 프로세스 제보 후 clean run으로 재측정했으며 기존 수치를 최종 gate에 사용하지 않는다.
- [측정] GPU 부하 모니터링 재측정 `runtime-perf-keep-20261025-clean-02` / `runtime-perf-recreate-20261025-clean-01`:10초 예열·30초 측정·3반복·두 World 조건의 I-N/I-C6회 모두 latency median/p95 +10% 이하 및 센서별 추가busy-drop 없음 passed. 총72,000정상요청의 실패/미완료/drop0. 시작GPU0%, 정상구간max2%, graphics clock1,605MHz. U-C는 I-C 대비 median+67.36..79.35%로 증가. U-N/U-C는 여전히 blocked. [근거 및 PDF/PPT](PhysicalModels/noise/stage-records/N-AR-03.md).

근거: [N-AR-02 단계 기록](PhysicalModels/noise/stage-records/N-AR-02.md), `Artifacts/NoiseRuntime/runtime-accuracy-regression-20261025-07/analysis.json`. 아래 계획 작성 시점의 운영 adapter 부재 설명과 충돌하면 이 dated 증거 범위를 우선한다.

### 2026-10-25 사용자 정의 세 케이스 종합 평가

- [측정] ①개별 async+센서별 native, ②기존 통합 async+ray 병합 뒤 공통 native Noise API(.1°), ③통합 async+센서별 CPU Angular-ray. 새 실행 `three-accuracy-20261025-01`, `three-rendered-keep-20261025-01`, `three-rendered-recreate-20261025-01`의 raw와 분석을 보존했다. ②는 Noise OFF나 수정된 동등 기준선이 아니다.
- [측정] 두 World 조건×3반복, 10초 예열+30초 측정, 실제 D3D12 offscreen World frame 계측. 케이스별 전체10센서 완료 latency 평균/FPS는 ①62.73ms/27.96, ②53.34ms/32.66, ③54.59ms/32.37. busy-drop은 각각50/18000(0.28%),300/18000(1.67%),110/18000(0.61%). ③은 latency-12.97%·FPS+15.79%와 drop 증가가 함께 있다. 이전 NullRHI 성능 gate와 별도 조건이다.
- [검증] 정확도180cells/1,982,880각 및 외부20topic. ①·③ profile각60/60·원점0m·최대 거리 오차0.0319/0.0171mm. ②는6/60·원점555.03mm·거리212.73mm로 특성 보존 실패. 기존 연결의 관측 결과이며 API 일반 결함으로 확대하지 않는다.
- [검증] Editor 빌드·전체RGL.*9회귀, raw/sequence/수신 재검사 및 PPT16장 검토 완료. GPU 시작10초0%, 정상구간 관측max6%, clock1,605MHz. FPS는 고정1280×720 SceneCapture가 있는 World 업데이트율이다. [N-AR-04 근거](PhysicalModels/noise/stage-records/N-AR-04.md). 전체Noise·유효U-N/U-C·실센서 검증은 미완료 유지.

## 2. 구현 현황

### 2026-10-25 표준편차 그룹의 실제 PCD 가시성

- [검증] `streetcanyon-grouped-lines-20261025-01`: 실제 StreetCanyon에서 A=.1°×3/B=3°×3/C=10°×3/Off×1을 네 물리 센서 라인으로 분리했다. 진단용 H/V±.1° focused1224ray와 같은축척 카메라로 PCD퍼짐을 비교하며 기존360° 사양과 구분한다.
- [검증] 120cells/2,643,840각에서 std최대상대오차1.14018%·평균최대.0207018σ, 같은 CPU 입력 I-C/U-C660,960hit XYZ/distance0m, Off54captures 점집합exact, 외부30sensor streams/12display groups 통과. 관측한 모든 경로의 그룹X범위가 분리됐고 최소gap53.9101m다.
- [측정] 통합CPU의 센서별 PCD높이std 그룹평균 A .0425604m/B .927888m/C2.630684m/Off .0199386m. 각도σ와PCD공간std는 단위·의미가 다르며 기하·거리에 의존한다. Off도 기본raypattern의 공간폭은 존재한다.
- [검증] Editor 빌드와 최종`grouped-lines-regression-20261025-01`전체RGL.*9회귀·외부수신, 실제PIE/RViz GIF7개/MP4 7개 및 원시PCD 동일축척그림. [N-AR-05 기록](PhysicalModels/noise/stage-records/N-AR-05.md). 운영 비동기 성능·전체Noise·실센서 검증으로 확대하지 않는다.
- [구현·부분 검증] 후속 요청에서 기존360°(72×17 rays, .01–100m)를 보존한 새 grid 배치의 actual StreetCanyon 실행 `streetcanyon-grouped-grid360-20261025-01`을 추가했다. native/개별CPU/통합CPU 120cells·2,643,840각, CPU 경로 matched hit 476,043개 XYZ/distance exact, Off 417점×54회 불변, 실제 zero 기준 PCD 변위 A/B/C median .0557/1.7646/5.2192m·p95 1.0004/19.2387/38.4755m(통합CPU), 전체 RGL.* 9회귀와 외부 ROS 30stream/12그룹 발행은 통과했다. 실제 PIE 전체 10센서 GIF/MP4 및 변위 CDF를 만들었다. 재생 중 실제 RViz2 창을 캡처했으나 viewport가 빈 화면이라 검증 자료로 쓰지 않았다. 이 단계는 완료 승격하지 않는다. 성능 측정이 아니다. [N-AR-06 기록](PhysicalModels/noise/stage-records/N-AR-06.md).

### 2.1 Scene과 좌표

- [구현] `URGLSceneSubsystem`이 RGL Scene과 Unreal Static Mesh Entity를 관리한다.
- [구현] `FRGLCoordinateConverter`가 Unreal cm·왼손 좌표와 RGL m·오른손 좌표 사이를 변환한다.
- [보류] Foliage, ISM, HISM 자동 등록과 병합 전후 hit 동등성은 이 문서에서 검증 완료로 판정하지 않는다.

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLSceneSubsystem.h`, `RGLCoordinateConverter.h` 및 `Docs/INITIAL_STAGE_REPORT_DRAFT.md`.

### 2.2 독립 센서 실행

- [구현] `URGLidarSensorComponent`가 센서별 ray pattern, pose, range, ring ID, return mode와 ROS 2 topic/frame 설정을 가진다.
- [구현] 동기 실행과 ThreadPool 기반 비동기 실행을 지원한다.
- [구현] 비동기 실행 중 pending 작업이 있으면 새 capture를 버리는 DropNewest 정책과 depth 1을 사용한다.
- [구현] 현재 독립 그래프 순서는 ray 생성 → angular noise → raytrace → compact → distance noise → 좌표 변환 → format/publish다.
- [구현] RGL native graph에서 angular noise, distance noise, beam divergence, return mode, default intensity와 reflectivity alpha를 설정한다.

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLidarSensorComponent.cpp`.

### 2.3 통합 센서 실행

- [구현] `URGLUnifiedLidarSubsystem`이 등록 센서의 ray를 하나의 작업 배열과 RGL graph로 결합한다.
- [구현] 통합 경로의 동기·비동기 실행, 단일 topic·센서별 topic publication 모드, pending 작업 정리와 센서 등록 해제를 지원한다.
- [구현] `RGL_FIELD_RAY_IDX_U32`를 yield field로 요청하여 compact 이후 결과 재분배에 사용한다.
- [구현] 통합 경로는 현재 subsystem 전역 설정으로 angular noise, distance noise, beam divergence, return mode와 intensity를 구성한다.
- [구현·범위 한정] CPU Noise는 센서별 설정·GUID·seed·capture snapshot을 사용한다. Angular-ray는 독립/통합, Angular-hitpoint·Distance는 통합 FIRST에서 연결·검증했다. 기존 native 통합 경로와 Divergence·return·Intensity 설정은 여전히 subsystem 공통값이며, 모든 특성의 센서별 보존이 완료된 것은 아니다.
- [구현·부분 검증] 2026-10-25 N-AR-02에서 독립/통합이 공유하는 `URGLSensorManagerSubsystem`의 관리 ID·GUID·capture sequence와 요청/완료/drop 기록을 연결했다. 직렬화 roundtrip·normal/PIE duplication·경로 전환 시 ID 보존은 runtime fixture에 있으나, 실제 asset 저장/재로드·등록 순서 요구까지 N-UT-02 전체가 통과한 것은 아니다. 2026-10-24의 관리자 부재 조사는 과거 상태이며 현재 상태로 사용하지 않는다. 계약은 [공통 구현 계획 §1.6](SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따른다.

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp`, `RGLUnifiedLidarSubsystem.h`.

**2026-10-25 graph 대조와 후속 범위:** [구현] 독립 native graph는 angular noise 뒤 `RayTransformNode`로 월드 pose를 적용하고 기존 통합 native는 world-space ray에 angular noise를 적용한다. H(Y)→V(X) 순서는 같지만 입력 frame이 다르다. 이후 N-AR-02/N-API-RAY-ACCURACY에서 비영 pose와 고정 DLL을 비교해 기존 통합 native의 원점·방향 불일치를 진단했다. CPU 경로의 원점 보존 검증과 기존 U-native 수정 완료는 구분하며, U-native를 동등 기준선으로 승격하지 않는다. 열람 RGL checkout과 고정 DLL의 전체 구현 일치도 별도다. 상세 계약은 [Noise 구현 계획 §3.6](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#36-각도-노이즈의-rgl-축-회전-재현--a-방식-계획-설계-결정-확정-구현-전)을 따른다.

### 2.4 물리 특성 참조 모듈

- [구현] `FRGLNoisePreprocessor::ApplyAngularRay`는 전체 sensor-local rigid pose와 명시적 GUID/seed/capture/ray key를 입력받는 CPU 계산으로 구현했다. Angular-hitpoint·Distance helper도 이후 N-HPD-CALC에서 계산을 구현했고, 통합 worker는 N-HPD-RUNTIME에서 연결했다. 독립 CPU 후처리/전체 Noise 완료는 별도다.
- [구현] Divergence 보조 ray/sample 메타데이터 계약을 `FRGLDivergencePreprocessor`와 `FRGLPhysicalRay`에 정의했다.
- [구현] Intensity 입력·출력 계약을 `FRGLIntensityPreprocessor`와 `FRGLPhysicalHit`에 정의했다.
- [구현·범위 한정] Noise의 전·후처리 연결과 native Angular-ray/Distance 중복 효과 차단은 위 N-AR-02·N-HPD-RUNTIME·N-API-RAY-ACCURACY 근거 범위에서 확인했다. Divergence `BuildSamples`와 Intensity `Apply`는 선언만 있고 정의·운영 호출은 확인되지 않았다.
- [구현·보류 구분] Angular-ray 경로 선택과 통합 Hitpoint/Distance 개별 선택은 구현됐다. 독립 Hitpoint/Distance CPU 선택, 운영 native Hitpoint 대체 경로, Divergence/Intensity CPU 선택 및 특성별 공통 `FeaturePath` 전달은 미완료다. 전체 API/CPU 비교 의무는 [구현 계획 §5](SENSOR_MODEL_IMPLEMENTATION_PLAN.md#5-실행-모드와-기준선)와 [실험 프로토콜 §2.3](EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 유지한다.

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h`, `RGLNoisePreprocessor.h`, `RGLDivergencePreprocessor.h`, `RGLIntensityPreprocessor.h`.

### 2.5 Angular-ray 프로토타입 N-AR-01 — 2026-10-25

- [검증] 비영 위치·자세10센서: `posed-10-20261025-03`과 실제 StreetCanyon `streetcanyon-10-20261025-02`에서 같은 canonical float world snapshot의 개별10graph/통합1graph CPU 결과가 XYZ·distance0m·hit 집합/귀속/count exact였다. StreetCanyon은2,505entities, sensor당1,224rays·통합12,240rays, sigmaH/V0/.01/.03/.1/.25/.5/1/2/3/5°다. native/CPU120cells·2,643,840각의 최대 std 상대오차1.39390%, 평균오차.0207025σ, 원시 noisy626,336hit 대응·외부30streams·PIE/RViz 비교를 검증했다. 평면도120cells·1,211,760각과 noisy268,676hit 대응을 통과했다. 보조 OpenField도 별도 기록했다. 초기 local/GPU와 world/CPU 수치 경계 혼합의1mm 초과 실패는 보존하고 canonical 입력 경계로 수정했다. [정확한 범위·로그·시각화·한계](PhysicalModels/noise/stage-records/N-AR-01-posed-scenes.md). 운영 adapter/기존 U-native 원점 수정/성능 완료는 아니다.
- [검증] 통합 이종 profile 시각화 `unified-extreme-20261025-02`: 동위치4센서 sigmaH/V=0/.01/1/5°를 개별native·통합 공통native(모두.1°)·통합CPU로 비교했다. CPU 한2,244-ray graph는 요구 profile을 보존하고 공통native는 공통값만 적용되는 진단 결과를 보였다. 전체 입력각72cells/727,056개 재집계의 적용sigma 대비 최대 std 상대오차2.04464%, 평균오차0.0315092σ, 동일입력 I-C/U-C의 XYZ·distance 차이0m와 hit 귀속/count exact다. 실제 PIE648PNG·RViz세창 각20frames·GIF8개·외부12topic 수신을 보존했다. [설정·원시 데이터·한계](PhysicalModels/noise/stage-records/N-AR-01-unified-visual.md). 운영 CPU adapter·비영 센서 원점 문제·성능 판정은 미완료다.
- [검증] 후속 시각화 실행 `angular-visual-20261025-04`: native/extension 실제 오프스크린 D3D12 PIE 각60 PNG, RViz2 실제 창 각24프레임을 캡처하고 개별4개·비교2개 GIF를 생성했다. 초기 재질 준비10프레임을 제외한 PIE50프레임과 RViz24프레임을 사용한다. 별도 VisualCapture 시험1개 및 이후 NullRHI 전체 RGL.*8개를 통과했다. [시각 자료 기록](PhysicalModels/noise/stage-records/N-AR-01-visual.md). 이는 시각 근거이며 통계/성능 완료 판정을 추가하지 않는다.
- [검증] UE sensor-local pose 전체에 `C^-1 Rx(v) Ry(h) C`를 적용한다. disabled/zero exact identity, 비영 평균, 전체 축·offset 길이, 유효성 거부, 전체 128비트 GUID/64비트 seed·sequence를 반영하는 결정론적 키와 값 복사 Worker 재생을 검사했다.
- [검증] CPU/native 각각 센서 10개×축 2개×반복 3회×축당 원래 ray 10,000개(각 600,000 scalar angle)를 검사했다. 최대 평균 오차/설정 sigma는 CPU 0.026907·native 0.023193, 최대 표준편차 상대오차는 CPU 2.7071%·native 2.0069%로 기존 5% 기준을 충족했다. native는 public seed 제어 없이 fresh graph를 사용했다.
- [검증] `UnrealEditor-Cmd -NullRHI`의 실제 PIE에서 native 단축/복합 결정론적 회전·비영 센서 pose, 경계 hit→miss, compact 이후 immutable sidecar 기반 10센서 I-Z/U-Z 및 I-C/U-C 대응을 검사했다. CPU 경로에는 native angular node를 생성하지 않는다. fixture의 Divergence/return/Intensity는 native API 설정이다.
- [검증] 외부 Jazzy subscriber가 10개 topic에서 각각 3개 이상 수신했다. `map` frame, timestamp 비감소·양수, field/byte/point count(59), finite 값과 `(topic sensor, ray_idx)`별 GPU XYZ·거리 1mm 대응을 확인했다. 정적 snapshot 재생이며 native clock timestamp 확인이지 운영 capture timestamp/sequence 검증이 아니다.
- [검증] Editor/Game Development 빌드 및 최종 전체 `RGL.*` 8개(실패·미실행 0), 원시 CSV의 Python 재집계가 통과했다. FPS 회귀는 NullRHI 기능 회귀이며 렌더링 성능 판정이 아니다.
- [보류] 운영 B 구조 관리자·GUID 영속화·busy-drop sequence, 컴포넌트/통합 adapter·경로 플래그, 기존 U-native 원점 수정, dual-return·후처리, 두 World 조건의 latency/drop 성능 A/B는 이 프로토타입에 포함하지 않는다. N-01~N-06 전체를 완료로 승격하지 않는다.

실행 ID: `angular-ray-20261025-final-01`, 기준 HEAD `62ba44cc5a39efca3f8029a0bf37dfac56c6006a` + manifest의 소스 SHA-256. 환경: UE 5.8, RGL 0.21.0, CUDA 12.8, RTX 4070 Laptop/596.36, ROS 2 Jazzy/Fast DDS/domain 42. [단계 기록](PhysicalModels/noise/stage-records/N-AR-01.md), [원시 분석](../Artifacts/NoisePrototype/angular-ray-20261025-final-01/analysis.json).

## 3. 검증 현황

### 3.1 자동화 테스트가 다루는 범위

- [구현] `RGL.Sensor.FiveSensorExecutionModes` 테스트가 return mode 매핑, 기본 ray pattern, 5개 센서의 동기·비동기·통합 등록 및 결과 publication, 비동기 busy-drop, 통합 ray 수와 결과 분배를 검사한다.
- [구현] `RGL.Sensor.FpsBenchmark` 테스트가 센서 수와 실행 모드별 FPS 측정 경로를 제공한다.
- [구현] Scene subsystem, return mode, FPS display 관련 테스트가 별도로 존재한다.

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/`.

이 문서 작성 작업에서는 Unreal Editor 자동화 테스트와 GPU 실행을 재실행하지 않았다. 위 항목은 테스트 코드가 검사하도록 작성된 범위이며, 이번 실행의 통과 결과를 의미하지 않는다.

### 3.2 기존 문서에 기록된 검증

`Docs/INITIAL_STAGE_REPORT_DRAFT.md`에는 다음 결과가 기록되어 있다.

- [검증 기록] RGL ROS 2 extension 빌드·링크 및 Unreal 로드
- [검증 기록] CUDA raytrace에서 ROS 2 PointCloud2 실제 메시지 수신
- [검증 기록] RViz2 subscriber 연결
- [검증 기록] Win64 Development 전체 빌드
- [검증 기록] 일부 Scene 등록 및 PointCloud field/byte 정합성 확인

위 기록은 해당 초안의 실행 기록이며, 이 현황 문서 작성 시점에 재현한 결과가 아니다. 실행 ID와 원시 데이터가 연결된 통계·성능 결과는 확인되지 않았다.

## 4. 미검증 및 남은 범위

- [부분 검증] Angular-ray 운영 및 통합 FIRST Hitpoint/Distance의 계산·분포·field 동기화는 위 dated 실행 근거를 따른다. 전체 Noise의 모든 경로·표적·return 조합을 검증한 것은 아니다.
- [미완료] 독립 CPU Hitpoint/Distance, FIRST 외 정책의 실제 return/sample 재매핑, 비영 local ray offset과 비영 native Angular-ray를 병용하는 후처리 원점 검증
- [미검증] 센서별 Divergence 보조 ray 생성, 후보 수집, return 선택과 ray index 재매핑
- [미검증] 센서별 Intensity 차이와 PointCloud/ROS 2 field 일치
- [부분 검증] Angular-ray의 독립/통합 정확도 A/B는 N-AR-02에서 확인했다. Hitpoint/Distance 독립 CPU adapter와 동등한 native 전환 A/B는 별도 미완료다.
- [부분 측정] 10센서·고정 예열/반복의 4조건·8조건·최적화 A/B는 기록돼 있다. +10% API/CPU 기준과 전체 지연 개선, 고밀도 포화 처리량, publish 구간 세부 비용은 미확정이다.
- [부분 검증] Noise 실행의 외부 ROS 2 frame/timestamp/point count/topic 검증은 각 receipt 근거를 따른다. Divergence/Intensity 추가 필드와 복수 return의 원본 수신 검증은 미완료다.
- [보류] 실제 센서 rosbag 또는 실측 데이터와의 calibration
- [보류] Sim-to-Real 검증 완료 판정

## 5. 기준 문서 상태

이번 확인에서 다음 기준 문서를 작업 트리에 생성했다.

- [구현] `Docs/README.md`: 문서 진입점과 판정 규칙
- [계획] `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`: 센서 특성 모델의 데이터·좌표·스레드 계약
- [계획] `Docs/EXPERIMENT_PROTOCOL.md`: 비교 조건·측정·원시 데이터·판정 기준
- [검증] `Docs/PROJECT_TACTICS_SOURCE.md`: 사용자가 기준으로 지정한 GP Tactics.md의 원문·경로·SHA-256 및 후속 설계와의 경계를 기록했다. 이는 문서 근거 확인이며 물리 모델 검증이 아니다.

공통 문서와 세 물리 모듈 문서는 이 worktree의 문서 동기화 커밋으로 함께 보존된다. 원문 작성자·최초 작성일과 GJC 최초 입력 프롬프트는 확인되지 않았다.

2026-10-18 통합 확인:

- [구현] 세 모듈의 `04_*_integrated-implementation-plan.md`, `progress.json`, Python 진척 시각화 도구와 HTML/SVG 보기를 `main`에 병합했다.
- [구현] `Scripts/GPHarnessVisualizer.py`가 세 모듈의 계획 문서와 `progress.json`을 읽어 단계 의존성, 설계 상태, 근거 수, 시험 상태를 중앙 GUI에서 시각화한다.
- [구현] Codex PreToolUse와 `.githooks/pre-commit`의 `GP-STAGE-COMMIT-GATE`가 모듈 구현 source/test 커밋에 progress 갱신, `[검증]`/`[측정]` stage, 관련 test 전체 `passed`를 요구한다.
- [구현] 같은 게이트가 stage 기록 문서의 필수 네 절(`핵심 개념과 설계`, `트러블슈팅`, `자동화 테스트 결과`, `커밋 확정 근거`)과 `progress.json`의 documentation 연결도 확인한다.
- [검증] `main`에서 진행판 자동화 테스트 26개(Noise 15, Divergence 5, Intensity 6), 세 JSON 검사와 HTML 생성을 통과했다. 이는 문서·도구 검증이다.
- [보류] 진척 자료의 예정 검사 45개는 `not_run` 36개, `blocked` 9개다. 센서 물리 모델 구현·기능·통계·성능 완료로 승격하지 않는다.
- [검증] 세 feature worktree의 병합·검증·미커밋 변경 확인 후 feature worktree와 병합 완료 branch를 회수했으며, 현재 `main` worktree와 `main` branch만 유지한다.
- [구현] 이후 worktree는 충돌 없는 동시 구현·자료 조사에 필요한 경우에만 생성하고, 완료·검증 직후 `main`에 병합한 뒤 회수하는 생명주기를 `GP-PARALLEL-1`에 추가했다.

커밋·병합·검증 근거는 [세 워크트리 통합 기록](Reports/WORKTREE_INTEGRATION_2026-10-18.md)에 기록했다.

현재 문서 간 역할은 다음과 같이 분리한다.

- `PROJECT_STATUS.md`: 현재 구현·검증·미검증 현황
- `PROJECT_ROADMAP.md`: 목표·단계·완료 조건
- `SENSOR_MODEL_IMPLEMENTATION_PLAN.md`: 구현 데이터·좌표·스레드 계약
- `EXPERIMENT_PROTOCOL.md`: 실험 비교와 판정 기준
- `PROJECT_TACTICS_SOURCE.md`: 기획 원문 보존·근거 추적과 후속 설계의 경계

## 6. 근거 파일

2026-10-18 공유 도구 확인:

- [구현] `Scripts/Export-GPHarnessBundle.py`와 `Scripts/GPHarnessBundleViewer.html`이 현재 작업 트리의 실제 훅·7개 스킬·기준 문서·세 모듈 계획/진척·문헌 인용 추적 자료를 조회용 ZIP으로 묶는다. 기본 진입점은 `START_HARNESS.cmd`이며 오프라인 브라우저 뷰어는 Python·Git·Codex·Unreal 설치가 필요 없다. 기존 Tkinter 시각화 도구도 포함한다.
- [검증] 패키지 테스트 3개, 기존 중앙 시각화 테스트 3개와 self-test, 훅 테스트 11개를 통과했다. 별도 한글·공백 경로에 ZIP 해제 후 manifest의 파일 해시를 확인하고, Git이 없는 PATH 조건에서 기존 Python 시각화 self-test를 통과했다.
- [검증] 오프라인 Chrome에서 관계도·실제 훅/스킬 원문·파일 검색/저장·3모듈 23단계 상세·10편 논문 인용 연결·390px 화면 폭을 확인했다. JavaScript 오류와 페이지 외부 네트워크 요청은 0건이었다. 이는 문서·공유 도구 검증이며 물리 센서 시험이 아니다.
- 공유 범위·실행·재생성 방법은 [하네스 공유 안내](HARNESS_SHARE_GUIDE.md)를 따른다. 조회 자체가 공유 PC의 Codex 훅 설치·Git hooksPath·MCP 연결을 설정하거나 검증하지 않는다.

2026-10-18 원본 Git 훅 연동 확인:

- [구현] 원본 `START_HARNESS.cmd`가 `Sync-GPHarnessLive.py`로 로컬 뷰어를 초기화한다. `pre-commit`은 기존 단계 게이트의 판정·이유를, `post-commit`은 실제 새 HEAD와 작업 트리 자료를 `Artifacts/HarnessLive/state.json`·`state.js`에 게시한다. 브라우저는 이 경로를 5초마다 읽으며 선택한 파일·단계 상세를 유지한다.
- [구현] 생성물은 Git에서 제외하며, 수동 갱신은 검사 통과를 만들지 않는다. 실제 staged 검사와 작업 트리 표시를 구분하고 대응 patch 근거가 없는 커밋을 통과 검사와 연결하지 않는다. 뷰어 오류는 기존 게이트 종료 코드를 바꾸지 않는다.
- [검증] 실시간 연동 4개·공유 패키지 3개·중앙 시각화 3개·기존 훅 11개, 총 21개 테스트 및 중앙 self-test를 통과했다. 한글 경로의 Git 출력은 UTF-8로 처리한다.
- [검증] 임시 QA 저장소의 실제 커밋을 브라우저를 열어 둔 채 실행해 새 HEAD·단계 제목·post-commit 정보의 자동 반영, 선택 유지, 상태 파일 읽기 실패 시 마지막 값 보존과 동일 revision 복구를 확인했다. 외부 요청·페이지 JavaScript 오류는 0건이었다. 기록은 `Artifacts/HarnessLiveQA/browser-qa.json`에 남겼다.
- 원본 `main`에는 테스트용 커밋을 만들지 않았고 물리 모듈의 단계·시험 상태를 변경하지 않았다. 위 결과는 하네스·조회 도구 검증이다.

- `AGENTS.md`
- `Docs/PROJECT_ROADMAP.md`
- `Docs/README.md`
- `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`
- `Docs/EXPERIMENT_PROTOCOL.md`
- `Docs/PROJECT_TACTICS_SOURCE.md`
- `Docs/INITIAL_STAGE_REPORT_DRAFT.md`
- `Config/DefaultRGLUnified.ini`
- `Plugins/RGLUnreal/Source/RGLUnreal/Public/`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/`
