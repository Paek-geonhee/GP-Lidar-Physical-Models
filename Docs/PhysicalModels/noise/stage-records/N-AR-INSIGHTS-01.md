# N-AR-INSIGHTS-01 Unreal Insights 스레드 진단

- 모듈: Noise 및 main 공통 실행 계측. 상태: [측정], 2026-11-08.
- branch/worktree: main / C:/Users/user/Desktop/GP.
- 기준 HEAD: e53544f80545bca9cda1f0c2e6f1141c9b3cddc5, 미커밋 소스 해시는 실행 manifest 기준.

## 핵심 개념과 설계

[01](../01_noise_research-plan.md)·[02](../02_noise_core-concepts.md), [구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md), [실험 기준](../../../EXPERIMENT_PROTOCOL.md)에 따라 알고리즘·capture key·DropNewest·stage 순서를 유지하고 준비/Worker/mesh chunk/선계산/query/선택/발행 CPU scope만 추가했다. 정상 30초는 RGL_Measure region으로 표시하고 runner의 -InsightsTrace로 opt-in한다. 기본 cache OFF도 유지한다. CPU scope 벽시계 중첩을 distinct trace thread 단위로 세며 OS CPU 실행·native DLL 내부·GPU 스레드 계측과 구분한다.

## 트러블슈팅

Windows 권한으로 ContextSwitch가 활성화되지 않아 실제 OS 동시 실행·preemption은 미확인으로 남겼다. headless Insights export의 synthetic frame/GPU track은 분석에서 제외했다. 기본 Session·MemAlloc/RHI 경고와 ON의 끝 transport buffer 경고는 보고서에 보존하고 해당 분석을 통과로 표시하지 않았다. 별도 RGL_Measure 1개와 capture·chunk 수의 raw 일치로 제한된 CPU scope 근거를 확인했다. 전체 progress 기존 오류30개는 별도 보존하며 이번 소스 검증으로 대체하지 않는다.

## 자동화 테스트 결과

- `Artifacts/NoiseRuntime/angular-insights-20261108-01/build.ps1 -Name editor-insights-03`: Editor passed. `-Name game-insights-01 -Target GP`: Game passed.
- `run-contracts.ps1`: noise-insights-contract-20261108-01, 기능 회귀26/26 passed.
- `run-traces.ps1 -Tag 01`: OFF/ON 4센서 게이트 및 10센서 Noise ON 실제 PIE·원본 ROS·회계 passed. 예열10초/계측30초·새 World·seed104729·FrustumMask110.
- `export-trace.ps1 -RunId ...`: 두 headless export passed. `Scripts/Analyze-RGLThreadInsights.py` 자체 계산 검사, `finalize-analysis.py` 소스/DLL/map/원본 계수 검산 passed. OFF/ON 각각287/291 capture와192 chunk/capture를 확인했다.
- 관측 참여 합집합14/13 thread, capture 동시1, 메쉬 scope 중첩13/12, 선계산 동시0/1. ON 291회 선계산 scope의100%가 발행과 중첩했다. 보고서와 원본 링크 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/RGL_THREAD_INSIGHTS_2026-11-08.md`).

## 커밋 확정 근거

제한된 UE CPU scope 계측의 구현·빌드·회귀·원본 수신·계수 검사를 완료했다. 실제 OS 스케줄링과 native 내부 스레드 수는 범위 밖 미확인이다. 반복1회·trace 오버헤드가 있으므로 성능 개선 판정에 사용하지 않고 기본 OFF를 유지한다. 전체 물리 모델 완료로 승격하지 않으며 커밋/staging은 하지 않았다.
