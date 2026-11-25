# RGL 실행 스레드 — Unreal Insights 진단

2026-11-08, main, 기준 HEAD `e53544f80545bca9cda1f0c2e6f1141c9b3cddc5`의 미커밋 작업 트리. [측정] UE CPU scope에 참여한 스레드와 작업 중첩을 확인했다. OS의 실제 on-CPU 동시 실행, native RGL/DDS 내부 스레드, CUDA kernel 스레드 수는 미확인이다.

## 확인된 결과

| 구분 | Angular 캐시 OFF | Angular 캐시 ON |
|---|---:|---:|
| Game Thread 준비 참여 | 1개 | 1개 |
| capture Worker를 맡은 스레드, 30초 누적 고유 수 | 12개 | 11개 |
| 동시에 열려 있던 capture Worker scope | **1개** | **1개** |
| 메쉬 chunk 참여 스레드, 누적 고유 수 | 13개 | 12개 |
| 메쉬 chunk scope 최대 중첩 스레드 | **13개** | **12개** |
| Angular 선계산 참여 스레드, 누적 고유 수 | 0개 | 12개 |
| Angular 선계산 scope 최대 중첩 | 0개 | 1개 |
| 위 역할에 참여한 고유 스레드의 합집합 | **14개** | **13개** |
| GT tick·Scene 동기화·결과 적용까지 포함한 최대 scope 중첩 | **14개** | **13개** |

capture·메쉬·선계산의 스레드는 서로 공유되므로 각 행을 더하면 안 된다. `Async(EAsyncExecution::ThreadPool)` 작업은 여러 capture 사이에서 풀의 다른 스레드를 사용했다. capture 하나 자체가 중간에 다른 스레드로 이동했다는 의미도 아니다. OFF에서는 `Background Worker #0~#11`과 `Background Worker (Standby #0)`, ON에서는 `Background Worker #0~#11`이 메쉬에 참여했다. standby 관측 차이를 캐시의 스레드 절감 효과로 판단하지 않는다.

따라서 현재 구조는 **Game Thread 하나 + 한 번에 하나인 capture 작업 + 그 안에서 병렬 실행되는 메쉬 chunk들**, 캐시 ON일 때 **발행과 겹치는 선계산 작업 하나**다. 스레드 수가 고정된 3개 또는 4개인 구조로 설명할 수 없다. 192개 메쉬 chunk는 스레드 192개를 의미하지 않는다.

## 실제 타임라인과 시간

![Insights CSV의 실제 이벤트를 재구성한 캐시 ON 첫 정상 capture](../../Artifacts/NoiseRuntime/angular-insights-20261108-01/insights-timeline.png)

이 그림은 Insights 화면 캡처가 아니라 원본 CPU 이벤트의 스레드·시작·종료 시간을 그대로 그린 것이다. 회색 capture Worker 안에 query·메쉬·선택·발행이 포함된다. query scope에는 native 호출·GPU 결과 수확 대기가 포함되며 순수 CPU 연산 또는 GPU kernel 시간으로 해석하지 않는다.

| CPU scope 벽시계 평균, ms | OFF | ON | 범위 |
|---|---:|---:|---|
| GT 준비 | 5.775 | 4.848 | capture당 1회 |
| capture Worker | 82.810 | 82.711 | 아래 Worker 단계 포함 |
| RGL query·수확 | 12.985 | 13.889 | capture당 2회, 호출당 평균 |
| 메쉬 chunk | 0.731 | 0.724 | capture당 192회, chunk당 평균 |
| 리턴 선택 | 6.730 | 6.592 | capture당 1회 |
| 발행 구간 | 24.836 | 23.783 | 선계산 제출과 마지막 bookkeeping 포함 |
| 다음 Angular local 준비 | — | 1.582 | 별도 비동기 작업, capture당 1회 |

정상 구간 capture 수는 OFF 287, ON 291이었다. 모든 capture에서 메쉬 chunk가 정확히 192개였고, 총 55,104/55,872개다. `12,240 original ray / 64 ray per chunk`를 올림한 값과 일치했다. 호출자 capture Worker도 chunk를 수행하므로 메쉬 참여 수에 포함된다.

ON의 Angular 준비 291회는 모두 발행 scope 안에 들어갔다. 전체 준비 scope 460.391ms 중 발행과의 교집합은 460.391ms, **100%**였다. 준비가 겹친다는 구조는 확인했지만, CPU 비용이 없어졌거나 전체 지연이 개선되었다는 판정은 아니다. 앞선 [3쌍 교차 A/B](ANGULAR_NOISE_PREFETCH_CROSS_2026-11-08.md)의 기본 OFF 결정을 유지한다.

## 조건과 검증

- UE 5.8.3-58210709, Windows 11 25H2, Ryzen 7 8845HS, RTX 4070 Laptop GPU, RGL 0.21.0·ROS 2 Jazzy/domain42. 상세 DLL·소스·map SHA-256은 실행별 manifest에 보존했다.
- FrustumMask110, FIRST, 보조 예산57, 전각0.5°, Noise ON, A/B/C/Off 센서 3/3/3/1, 센서10개×1,224 ray. 반복 seed104729.
- OFF→ON 각 1회, 매번 새 Editor·World, 실제 PIE `-NullRHI`, 예열10초·측정30초. 각 조건에 앞서 새 바이너리로 4센서 원본 기능 게이트를 수행했다. trace 시작 시각이 다른 것은 프로세스 시작·로딩을 포함하기 때문이다. `RGL_Measure` region만 분석했다: OFF `[30.145431,60.158827]`, ON `[29.966129,59.996625]`초.
- Editor/Game 빌드와 관련 자동화 회귀 **26/26 통과**. OFF/ON의 4센서 게이트와 10센서 원본 ROS 수신·회계 통과. trace capture 수와 raw 완료 batch 수 일치, 모든 capture의 192 chunk 검사 통과. 소스·Editor DLL·native DLL·map 동일성 및 실제 파일 해시 확인.
- scope 시작/종료 시각을 sweep하되 같은 thread의 중첩 scope는 한 번만 세고, 같은 시각에는 종료를 먼저 처리했다. 범위 밖 이벤트를 region 경계로 잘랐고 synthetic GPU/frame track은 제외했다. 누적 참여 스레드와 최대 scope 중첩을 각각 계산했다. 분석기에는 중첩·접경·교집합 계산의 자체 검사가 있다.
- 추적 오버헤드와 반복1회 조건이므로 이번 latency/drop 숫자는 정식 A/B에 합치지 않는다. 진단 raw의 완료/실패/busy-drop은 OFF 287/0/13, ON 291/0/9 batch이며 미발급은 모두0이었다.

## 계측의 한계

Windows가 `ContextSwitch` 활성화를 권한 부족으로 거부했다. CPU scope는 대기·preemption까지 포함하는 벽시계 구간이므로 최대 중첩14/13을 실제 동시 실행 CPU 코어14/13으로 읽으면 안 된다. trace ID는 Insights 내부 식별자이며 OS thread ID로 단정하지 않는다. RGL/DDS DLL 내부가 UE CPU trace를 내보내지 않는 범위의 스레드 개수도 확정하지 않았다.

Insights 로그에는 양쪽 모두 기본 `Session` region 중복/미종료 경고, 종료 시 pending RHI command list, MemAlloc TagTracker 오류25,252개가 있다. ON에는 끝 transport buffer 666bytes 경고도 남았다. 메모리/RHI/기본 Session 분석을 이번 근거로 쓰지 않는다. 별도 `RGL_Measure` region은 각각1개로 export되었고, 해당 CPU 구간의 모든 capture와 192 chunk 계수는 raw와 일치했다. 이 경고를 숨기거나 전체 trace의 무결성·메모리 분석 통과로 확대하지 않는다.

새 알고리즘, native API 순서, DropNewest, capture ID, Noise key·계산, 기본 cache OFF는 변경하지 않았다. 추가된 것은 trace scope·정상 구간 region·옵트인 runner와 분석 도구다. 전체 Noise/Divergence 모듈 또는 실센서 검증 완료를 뜻하지 않는다. 기존 progress 전체 검사의 오류30개는 보존하며 이번 계측의 오류와 구분한다. 커밋은 하지 않았다.

## 원본과 재현

- [OFF trace](../../Artifacts/DivergenceRuntime/noise-insights-l0-trace-20261108-01/capture.utrace), [ON trace](../../Artifacts/DivergenceRuntime/noise-insights-l1-trace-20261108-01/capture.utrace) — Unreal Insights에서 열어 `RGL_Measure` 구간을 확인한다.
- 각 raw의 `insights/threads.csv`, `timers.csv`, `all-rgl-events.csv`, `measure-rgl-events.csv`, `export.log`와 `export.rsp`를 보존했다. CPU analyzer는 전체 trace에서44/45개 thread를 보았으나 UE의 다른 작업도 포함하므로 RGL 참여 수로 쓰지 않는다.
- [최종 분석과 해시](../../Artifacts/NoiseRuntime/angular-insights-20261108-01/thread-analysis-final.json), [수집 명령](../../Artifacts/NoiseRuntime/angular-insights-20261108-01/run-traces.ps1), [headless export 명령](../../Artifacts/NoiseRuntime/angular-insights-20261108-01/export-trace.ps1), [회귀 결과](../../Artifacts/DivergenceRuntime/noise-insights-contract-20261108-01/runner-result.json).
- `Scripts/Run-RGLAngularNoisePrefetch.ps1`에 `-InsightsTrace`를 주면 `cpu,frame,task,bookmark,region,contextswitch`를 요청하고 실행 폴더에 `capture.utrace`를 쓴다. export는 설치된 UnrealInsights.exe의 `-NoUI -AutoQuit -ExecOnAnalysisCompleteCmd="@=<export.rsp>"`를 사용했다. 관리자 권한이 없으면 contextswitch는 이번과 같이 비활성화될 수 있다.

```powershell
python Scripts/Analyze-RGLThreadInsights.py Artifacts/DivergenceRuntime/noise-insights-l0-trace-20261108-01 Artifacts/DivergenceRuntime/noise-insights-l1-trace-20261108-01 --output Artifacts/NoiseRuntime/angular-insights-20261108-01/thread-analysis-new.json
```

API/추적 형식의 근거는 설치 UE의 `Source/Developer/TraceInsights/Private/Insights/TimingProfiler/TimingProfilerManager.cpp`, `ViewModels/TimingExporter.cpp`, `Tests/FunctionalTests/ExportCommandsTests.cpp`, `Source/Runtime/Core/Public/ProfilingDebugging/{CpuProfilerTrace,MiscTrace}.h`와 `Private/ProfilingDebugging/PlatformEvents.cpp`다. 외부 최신 API를 가정하지 않고 현재 설치 소스로 확인했다.
