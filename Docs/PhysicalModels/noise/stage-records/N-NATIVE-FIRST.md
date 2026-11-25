# N-NATIVE-FIRST 구현·검증 기록

- 모듈: Noise
- 범위: 모든 Noise CPU/native와 비영 native 발산·신호 설정의 FIRST 결합 비교
- 작업 branch/worktree: main / C:/Users/user/Desktop/GP
- 기준 commit: 5799fec392aa68b2347856de97f895a2a2f57ef5 + 미커밋 작업 트리
- 기록일: 2026-10-31

## 핵심 개념과 설계

[Noise 계획](../01_noise_research-plan.md), [핵심 개념](../02_noise_core-concepts.md), [구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md), [실험 규약](../../../EXPERIMENT_PROTOCOL.md)의 native 호환성 절을 따른다. Native H/V 발산0.5°, FIRST, intensity100/alpha0.1은 공통이고 Noise 3종만 전환한다. N10/C10은 동일10graph async 참조, U1은 실제 운영 통합 async다. C10은 독립 센서 운영 adapter 완료를 뜻하지 않는 시험용 참조다.

운영 진단 cloud에 native 원본 XYZ/distance, HP 직후 XYZ, intensity를 선택적으로 보존한다. Worker에는 기존 값 snapshot만 전달하고 진단이 꺼진 정상 경로는 이 배열을 채우지 않는다. Native 물리 신호를 Noise 후 거리로 재평가하지 않는다. native ref graph는 공유 native mutex 안에서 실행·완료·해제하고, UObject와 관리자의 요청/완료 처리는 GT에 둔다.

고정 DLL의 `rgl_node_raytrace_configure_beam_divergence`, `configure_default_intensity`, `configure_reflectivity_alpha` 및 세 native Noise API를 사용한다. 이 기록은 별도 intensity 역제곱 감쇠식의 검증이 아니다. Native RNG seed가 노출되지 않아 서로 다른 경로의 무작위 표본별 일치를 요구하지 않는다.

## 트러블슈팅

- -01 실행: `FFunctional` 이름 충돌로 기존 fixture가 실행됐다. Automation 성공만으로 채택하지 않고 새 고유 산출물 부재로 무효 처리했다. namespace를 명시하고 launcher에 산출물 존재 gate를 추가했다.
- -02 실행: compact 전 diagnostic yield에 IS_HIT과 후속 field가 빠져 graph 실행이 실패했다. yield에 downstream field10개를 유지하고 reference 오류 즉시 중단을 추가했다.
- -03 실행: Windows에서 C++ read와 Python ACK write가 겹쳐 PermissionError로 구독자가 종료됐다. write 공유 충돌만 다음 원본 메시지에서 재시도한다. 수신 기준은 그대로다.
- -04: 기능2개·원본60phase·405만표본 통과. 이후 Native 의도성 및 live fixture를 추가해 최종 DLL로 -05를 재실행했다. 각 실패·무효 raw를 보존했다.
- 성능 keep-01은 GPU 유휴 기준 초과로 UE 시작 전 중단했다. 최종 측정과 섞지 않는다.

## 자동화 테스트 결과

- Editor: `Artifacts/NoiseRuntime/native-compat-20261031-plan-01/editor-build-05.log` passed.
- Game: 같은 production header/subsystem 변경을 포함한 `game-build-01.log` passed. 이후 변경은 Editor 테스트와 실행·분석 도구다.
- 최종 기능: `native-compat-functional-20261031-05`, Automation9/9 passed, direct ROS60phase passed. 실행 명령은 raw `run-tests.cmd`와 `manifest.json`에 보존한다.
- 통계: 3routes×3seeds×9active sensors×5channels=405cells, 각10000개 고유 key. 총4050000개, 평균/표준편차 gate 전체 passed. 독립 Python 재계산도 passed(`native-compat-analysis-20261031-01`).
- U1 독립 참조2582389점: 최대 XYZ0.030711mm, distance0. Native/CPU mean-only hit mismatch0, 최대XYZ0.794156mm/distance0.799179mm.
- Native 신호: intensity 법칙 최대절대오차9.7752e-6, reflectivity 상대오차1.8070e-7. Native Noise 전후 metadata·신호 exact, U1 intensity는 동일 ray의 독립 trace와 exact다.
- 의도성: 발산0→0.5°에서 선택 결과 변화1157개(선택 hit1152→1157), intensity100→50 및 alpha0.1→0.2 배율오차0. 최대 위치 변화58.921m는 경계에서의 표면 선택 변화이며 Noise 수치 오차로 해석하지 않는다.
- ReturnBoundary: native FIRST_LAST2314점/반복ray1157개. CPU 통합은4요청 명시적 거부. 이것은 현재 제한을 검증한 음성 시험이며 dual 호환성 통과가 아니다.
- 성능: `native-compat-keep-20261031-02` / `native-compat-recreate-20261031-01`, 같은DLL로18조건10초예열+30초×3회, 원본각9phase 및 raw/World/key/seed 감사 passed. 정상54000요청 중 completed52429/busy_drop1571/failed0. U1은18000요청 모두 완료했다. N10/C10/U1 mean latency는 keep56.418/58.059/50.975ms, recreate54.089/53.329/48.095ms다.
- 성능 해석: U1 p95는 N10 대비42.17%/42.56% 감소(95%구간이 감소를 지지), 평균 지연 감소율 구간은0을 포함한다. C10/N10은 keep평균+2.94%(상한+25.15%)·drop4.33→8.23%로 공통 +10%/drop gate를 충족하지 못했다. 이 gate를 실패/미입증으로 보존한다.
- live: `native-compat-live-20261031-01`, 실제 NullRHI PIE 원본6phase, Automation1/1,4→10센서3케이스의 whole RViz frame48개, PNG/GIF/MP4와 viewport/디코딩 QA passed. 원본 수신ACK 이후 RViz를 열고4센서 관측 유효성을 기록한 다음10센서로 진행했다. common native는 A 공통값과 HP stage 부재를 진단하며 native/CPU 동등성 통과가 아니다. 이번 표본 receipt에 기하 mismatch는 없었다. 그룹별로 분리한 PNG는 미수행이므로 전체 시각 산출물 gate는 미완료다.
- 전체 수치·명령·source 차이·신뢰구간·한계는 최종 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NOISE_NATIVE_COMPATIBILITY_2026-10-31.md`)에 기록했다. 독립 분석 `native-compat-analysis-20261031-02/analysis.json`은 passed지만 이 값은 raw 감사 통과이며 성능 동등성 gate 통과와 구분한다.

## 커밋 확정 근거

현재 FIRST 기능 통과만으로 최종 native 호환성을 완료 처리하지 않는다. 다른 return/실제sample provenance, 독립 운영 CPU 후처리, 단일 Noise 모델만 전환하는 전체 결합 행렬은 남아 있다. 성능·시각 gate의 진행 상태를 `progress.json`과 일치시킨다. 이번 작업에서 구현 변경을 stage/commit하지 않았으며 기존 사용자 index를 보존한다. 기존 N-02 등 미완료 stage와 그 커밋 gate는 유지한다.
