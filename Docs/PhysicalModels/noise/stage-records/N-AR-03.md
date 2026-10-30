# N-AR-03 StreetCanyon 운영 성능 비교와 보고

현재 상태: [측정] 지원하는 Angular-ray 비교와 PDF/PPT 보고를 완료했다. 유효 U-native 기준선은 blocked이며 전체 Noise 완료를 뜻하지 않는다.

## 핵심 개념과 설계

실험 프로토콜 §2.3–2.5·§7.1·§7.8과 Noise01/02를 적용한다. 실제 StreetCanyon 10센서의 I-N/I-C 및 I-C/U-C를 동일한 pose·ray·센서별 profile로 비교한다. U-N-legacy는 원점/축과 이종 profile 보존 실패로 진단 전용이며 유효 U-N/U-C 판정은 blocked다. 선택 경로 외 Distance0·divergence0·FIRST·intensity100/alpha.1을 고정한다. CPU nativeangular 중복 적용은 없다.

World 유지 전환과 조건마다 World 재생성 두 모드를 실행한다. 각 모드4조건×3반복, 조건별10초 예열·30초 정상 측정,10Hz 요청·센서당300정상요청. 두 번째 반복은 경로 순서를 반전한다. 진단 yield는 꺼져 있고 ROS publish는 켜져 있다. 시간 측정 중 빌드·차트·문서 렌더링을 수행하지 않는다. GT 전처리, queue, native 실행, 제출, 완료/readback/pub와 요청→출력준비 latency를 분리한다. 외부 수신 지연을 latency에 더하지 않는다. 모든 요청의 완료/실패/drop과 번호·WorldID를 보존하고 정상 구간 요청 cohort를 종료 후 drain한다.

## 트러블슈팅

기능 검증의 legacy U-native 원점 문제를 정상 기준선으로 재분류하지 않는다. 별도 topic에서 외부 수신 schema를 검증하되 거리/XYZ 불일치는 진단 수치로 남긴다. 실행 성공과 +10%/추가drop 없음 목표 달성을 분리한다. 실패·중단 run을 덮어쓰지 않는다.

`runtime-perf-recreate-20261025-01`은 두 번째 조건에서 종료 예약 중인 기존 PIE World에 새 fixture를 만들면서 접근 오류가 발생했다. 엔진 `FEndPlayMapCommand::Update()`가 RequestEndPlayMap 뒤 즉시 true를 반환하는 것을 확인했다. EndPIE 뒤 `GEditor->PlayWorld==nullptr`까지 기다리는 `FWaitPIEEnded` 장벽을 추가하고, Editor 빌드와 `runtime-accuracy-regression-20261025-08` 전체9회귀를 통과한 뒤 새 실행 ID02로 재측정했다. 실패run01을 삭제하거나 성공 표본으로 포함하지 않는다. 운영 계산 코드는 바뀌지 않았으며 World 유지run01도 보존한다.

재생성run02는 Unreal 시험1passed/48,000요청 기록까지 완료했으나 외부 checker가 World마다 재시작하는 시뮬레이션 timestamp를 이전 World 값과 비교해 실패했다. 이 receipt를 소급 통과로 바꾸지 않는다. 이 환경의 rclpy MessageInfo에는 publisher_gid가 없고 source_timestamp만 있어, GT에서 capture 시작 전 명시적 WorldID/UTC 경계를 receipt-worlds.csv에 기록하도록 했다. checker는 매 메시지 header·DDS source timestamp·schema 결과를 receipt-messages.csv에 보존하고, 수신 순서 대신 송신 시각순으로 World/topic 내 timestamp 단조성을 검사한다. 시뮬레이션 시각0은 유효 시작점이며 음수/잘못된nanosec·동일 World 역행은 실패다. 실제 DDS 회귀 `receipt-clock-20261025-04`는 새 World 시각 초기화 통과/같은 World 역행 거부를 모두 통과했다. 잘못된 MessageInfo 가정을 한 accuracy09/clock02~03도 실패로 보존한다. Editor `editor-receipt-worlds.log` 빌드 통과 뒤 재생성run03을 실행한다. 각 run의 consumer script도 source-snapshot/hash에 추가한다.

## 자동화 테스트 결과

2026-10-25 사용자 후속 제보: 이전 측정 시 GPU 사용량이 큰 다른 프로세스가 실행 중이었다. 이에 기존 `runtime-perf-keep-20261025-01` / `runtime-perf-recreate-20261025-03`의 수치·원시 자료는 보존하되 최종 성능 판정을 유보하고 두 World 조건을 재실행한다. 새 launcher는 시작 전10초 GPU 사용률 최대5% 이하 gate와1Hz 사용률/clock/전력/메모리,5초 간격 compute-process inventory를 기록한다. clock은 고정하지 않는다. WDDM의 per-process 메모리N/A 및 graphics-only workload 목록의 한계도 유지한다. GPU CSV native buffering 때문에 시작 표본을 얻지 못한 clean-01은 벤치마크 시작 전에 종료했고, flush monitor를 추가한 `runtime-perf-keep-20261025-clean-02`의 시작10표본은 모두0%다. CPU/Scene/Noise 운영 source와 비교 조건은 바꾸지 않았다.

최종 실행은 `runtime-perf-keep-20261025-clean-02` / `runtime-perf-recreate-20261025-clean-01`이다. 각 run의 `analysis.json`, `capture-metrics.csv`, `request-schedule.csv`, `receipt-worlds.csv`, `receipt-messages.csv`, `receipt.json`, `manifest.json`, `source-snapshot` 및 GPU telemetry를 보존한다. 두 run 각각48,000전체/36,000정상요청, 총96,000전체/72,000정상요청이며 실패·미완료·정상구간 busy-drop은 모두0이다. World 유지1개에서 센서별sequence0..4,799, 재생성12개에서0..399를 모두 보존했다. Unreal 시험 각1passed, 외부각20topic passed.

I-N/I-C 성능 gate는 두 World 조건6회 모두 passed. 유지 반복별 Δmedian=+1.73746/-3.81680/-3.51563%, Δp95=+1.05263/-3.52698/-5.21921%. 재생성 Δmedian=-.39063/-1.55038/-.96712%, Δp95=-.84746/-2.94737/-1.27893%. 모든 센서 추가busy-drop 없음. 통합 CPU는 같은 profile의 개별 CPU 대비 median+67.36..79.35%, p95+.21..9.90%로 센서별 latency가 커졌다. 이는 별도 구조 효과이며 API/CPU용10% gate를 자동 적용하지 않는다. 유효 U-N/U-C gate는 원점/축 실패로 blocked다.

두 run 모두 시작 전10초 GPU 사용률0%, 정상측정 최대2%, graphics clock1,605MHz였다. 연산 프로세스 목록에는 UnrealEditor-Cmd, EpicGamesLauncher, EOSOverlayRenderer만 관측했다. WDDM/graphics-only 목록 한계와 clock 미고정을 유지한다. 이전의 재생성 성능 미달은 이 재측정에서 재현되지 않았으나 당시 연속 telemetry가 없어 원인을 소급 수치 확정하지 않는다.

최종 기능 회귀 `runtime-accuracy-regression-20261025-10`:9passed/경고0,180cells/1,982,880각, 최대std오차2.355342%, 평균.0225862σ,324,523대응hit XYZ/distance0m, 외부10topic passed. 별도 actual DDS `receipt-clock-20261025-04`도 새 World 초기화 허용/동일 World 역행 거부를 통과했다.

보고서는 [PDF](../../../../output/pdf/GP_AngularRay_Runtime_Report_2026-10-25.pdf)15쪽, [PPT 초안](../../../../output/pptx/GP_AngularRay_Runtime_Draft_2026-10-25_v2.pptx)16장이다. 전체 페이지/슬라이드 렌더링·시각 QA, PPT 내장8table/3chart와 원본2image·내장workbook·font/layout/import 검사를 통과했다. `Artifacts/Reports/NoiseRuntime-20261025/report-qa.json`, `pptx-validation-v2.json`을 따른다. native PowerPoint 앱 열기 검사는 수행하지 않았다.

실제 실행 명령: `Scripts/Run-RGLNoiseRuntime.ps1 -RunId runtime-perf-keep-20261025-clean-02 -Mode keep -MonitorGpu` 및 `-RunId runtime-perf-recreate-20261025-clean-01 -Mode recreate -MonitorGpu`. 분석은 `python Scripts/Analyze-RGLNoiseRuntime.py performance Artifacts/NoiseRuntime/<run-id>`다.

## 커밋 확정 근거

지원하는 개별 API/CPU 성능·CPU I/U 정합성·두 World 측정과 보고는 근거를 확보했다. U-native gate는 blocked이므로 전체 게이트 완료나 전체 Noise 완료로 승격하지 않으며 이 단계 구현 커밋을 하지 않았다. PDF/PPT는 이전 prototype 실제 PIE/rviz2 자료와 이번 운영 NullRHI 측정의 범위를 구별한다. 기존 사용자 변경을 일괄 stage하지 않았다.
