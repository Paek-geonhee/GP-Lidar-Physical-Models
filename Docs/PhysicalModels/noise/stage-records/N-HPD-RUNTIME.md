# N-HPD-RUNTIME 구현 및 4조건 측정 기록

- 모듈: Noise; main / C:/Users/user/Desktop/GP
- 날짜: 2026-10-30; 구현/빌드 폴더: Artifacts/NoiseRuntime/hpd-runtime-20261030-01
- 범위: 실제 통합 비동기 worker의 CPU Angular-hitpoint/Distance 후처리, 사용자 요청 OFF/Hitpoint/Distance/Both 증분 비용. FIRST만 지원한다.

## 핵심 개념과 설계

근거: [01](../01_noise_research-plan.md), [02](../02_noise_core-concepts.md), [04](../04_noise_integrated-implementation-plan.md), [공통 구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)의 2026-10-30 절, [실험 규약](../../../EXPERIMENT_PROTOCOL.md)의 2026-10-30 절.

GT가 sensor 설정과 pose/inverse, immutable ray-owner sidecar·원래 ray origin·StableSensorId/sequence/seed를 snapshot한다. 실제 URGLUnifiedLidarSubsystem::ExecuteUnifiedWork의 native compact/yield/readback 이후 같은 worker에서 sensor-local UE cm↔Noise 내부 m 경계로 후처리한다. Angular-hitpoint 다음 Distance이며 후자는 회전된 방향을 유지한다. 같은 출력에 native Distance와 CPU Distance를 중복 적용하지 않는다. CPU Distance 선택 시 native 파라미터를 zero로 만든다. 목표 OFF 조건의 native Distance도 실험 구성에서 zero다.

RAY_IDX로 sensor/local ray를 찾으며 FIRST slot/sample=0을 key에 넣는다. 중복/out-of-range index는 실패다. dual/strongest 등 다른 정책은 실제 return 역할/sample 연결이 없어 명시적으로 거부한다. 기본 grid ray origin 0을 검증했으며 사용자 정의 offset pattern·비영 native Angular-ray 병용의 원점 정합성을 이 측정으로 검증하지 않는다.

readback 후 native 전역 mutex를 풀고 CPU 계산한 뒤 발행 전에 다시 획득한다. pending future가 결과 배열을 독점하고 설정/해제/World 종료는 drain한다. 재획득 후 capture SceneTime을 복원해 다른 capture가 바꾼 global 시각과 분리한다. 센서별 per-sensor topic/local frame 발행을 유지한다. 신규 CPU route 두 개와 hitpoint 활성 기본값은 false다.

타이밍은 snapshot, initial queue, native mutex 대기 합계, GPU 완료 포함 readback, CPU postprocess, native 발행 포함 publish, requested→worker-ready latency로 나눈다. queue와 mutex 대기·완료 구간은 일부 겹치므로 단순 합산하지 않는다. 하나의 batch timing이 센서 10개 raw에 반복되므로 batch 통계에서는 sequence로 묶어 1회만 집계한다. native publisher 완료와 외부 subscriber 수신은 별도다.

## 트러블슈팅

- 전체 native 잠금을 유지한 채 CPU helper를 삽입하면 Scene·다른 capture 대기를 늘릴 수 있어, native 실행/수집과 CPU 계산·발행 구간을 나눴다. frame 필드를 바꾸거나 relay/replay로 결과를 대체하지 않았다.
- 잠금을 푸는 동안 global SceneTime이 바뀔 수 있어 발행 직전 capture 시각 복원을 추가했다. 최종 코드로 Editor/Game 재빌드와 4/10센서 기능·기존 회귀를 다시 실행했다. 이전 -01 검증도 원시 자료로 보존한다.
- 기존 Angular-hitpoint API 부재 설명은 앞선 정적 조사로 정정됐다. 이 stage는 native Angular-hitpoint API를 연결하거나 API 대응 원점을 검증하지 않는다.
- 입력 거리 0 bypass와 signed 0/음수 보존은 이전 N-HPD-CALC helper를 유지한다. 계산을 위해 CPU가 origin을 world 0으로 대신하지 않는다.

## 자동화 테스트 결과

- 최종 Editor/Game Win64 Development 빌드 passed: [editor-final-build.log](../../../../Artifacts/NoiseRuntime/hpd-runtime-20261030-01/editor-final-build.log), [game-final-build.log](../../../../Artifacts/NoiseRuntime/hpd-runtime-20261030-01/game-final-build.log).
- `Scripts/Run-RGLHitpointRuntime.ps1 -RunId hpd-runtime-functional-20261030-02 -Mode functional`: 실제 StreetCanyon PIE, 4센서→10센서 각 4조건. automation 1/1 passed, warning0; 원 ray/hit count 보존, Off exact, async pending future와 busy-drop·route 변경 drain 검사. snapshot helper reference 대응 XYZ/distance 최대 오차 0 m(허용1mm). [원시 자료](../../../../Artifacts/NoiseRuntime/hpd-runtime-functional-20261030-02/).
- 기능 시험 외부 checker: 준비 완료 후 원본 topic 직접 구독, 8개 phase의 기대 topic마다 >=3 메시지, frame/fields/count/timestamp·유한값·signed geometry 검사를 통과했다. checker payload는 first3/every100th, header/schema는 모든 메시지이며 모든 accepted capture의 외부 도착을 보장했다는 주장은 없다.
- `Scripts/Run-RGLHitpointRuntime.ps1 -RunId hpd-runtime-regression-20261030-02 -Mode regression`: `RGL.Sensor.FiveSensorExecutionModes`, AngularRay Contract/Distribution, HitpointDistance HitpointContract/DistanceContract, HitCalculation Contract 6/6 passed, warning0. [원시 자료](../../../../Artifacts/NoiseRuntime/hpd-runtime-regression-20261030-02/).
- 성능: keep/recreate 각각 4조건×3회, 10초 예열/전환 직후 구간 +30초 정상 구간. 실제 결과와 원시 경로는 아래 최종 측정 보충에 기록한다.

## 커밋 확정 근거

구현과 원시 실행을 이 stage 및 progress.json으로 연결한다. 커밋은 하지 않는다. 기존 광범위한 작업 트리 변경을 보존한다. 이 범위는 통합 경로만이며 독립 CPU 후처리·native/CPU A/B·실제 dual return·4→10 RViz export/media QA·전체 Noise 완료와 Sim-to-Real 판정을 대체하지 않는다. 과거 PIE 이미지를 새 RViz 검증으로 승격하지 않는다.

## 최종 측정 보충 [측정: 요청한 통합 CPU 4조건 범위]

실행: `Scripts/Run-RGLHitpointRuntime.ps1 -RunId hpd-runtime-keep-20261030-01 -Mode keep` 및 `... -RunId hpd-runtime-recreate-20261030-01 -Mode recreate`.
분석: `python Scripts/Analyze-RGLHitpointRuntime.py --raw Artifacts/NoiseRuntime/hpd-runtime-keep-20261030-01 Artifacts/NoiseRuntime/hpd-runtime-recreate-20261030-01 --output Artifacts/NoiseRuntime/hpd-runtime-20261030-01/analysis`.

StreetCanyon, Ryzen 7 8845HS, RAM32GB, RTX4070 Laptop/596.36, UE5.8.3, RGL0.21.0/CUDA12.8/OptiX7.2, ROS2 Jazzy/FastDDS/domain42, NullRHI. 원본 map/DLL/source hash는 각 manifest 및 source snapshot을 따른다. power plan은 균형 조정이며 클럭을 강제로 고정하지 않았다. 관측 graphics clock은 두 실행 모두1605MHz, 전체 GPU 최대 utilisation은 keep1%/recreate2%, 시작10표본은 모두0%다.

10센서(3/3/3/1), 1224rays/sensor, range .1–100m, 10Hz. hitpoint H/V sigma .05/.15/.35deg와 mean .01deg; Distance base .01/.03/.08m, mean .005m, rise .002m/m. Off sensor는 Noise disabled. 각 case의 정상 출력은 batch당11596 points로 동일하며 그중10429 points가 활성 프로파일 센서에 속한다. baseline ray 입력·다른 물리 API·10개 원본 publisher 조건은 고정했다.

각 표 값은 **3반복의 batch 중앙값 또는 p95의 산술평균**이다. raw 센서별 latency와 개별 반복의 min/max/mean/median/p95/p99/std, OFF 대비 signed 변화는 analysis.json과 phase-summary.csv에 모두 보존한다. 평균값 하나로 gate를 판정하지 않는다.

| World | case | CPU post median ms | capture median ms | capture p95 ms | normal drop/requests |
|---|---|---:|---:|---:|---:|
| keep | off | 0.0002 | 48.2167 | 54.3750 | 0/9000 |
| keep | hitpoint | 2.5985 | 48.8167 | 55.2517 | 0/9000 |
| keep | distance | 1.4321 | 47.4667 | 52.8417 | 0/9000 |
| keep | both | 3.6021 | 48.5500 | 53.6400 | 0/9000 |
| recreate | off | 0.0002 | 47.9000 | 52.7050 | 0/9000 |
| recreate | hitpoint | 2.5844 | 48.9667 | 55.0400 | 0/9000 |
| recreate | distance | 1.4295 | 48.1500 | 53.3067 | 0/9000 |
| recreate | both | 3.6145 | 49.6500 | 55.0050 | 0/9000 |

- 정상 구간: 총72000 센서 요청(7200 unified batches), completed72000/failed0/busy-drop0. 각 case×World의 정상 요청은9000개다. World 유지1개/재생성12개의 World ID와 센서 GUID·sequence 연속성을 확인했다.
- 예열 포함 전체96000요청 중 completed95960, busy-drop40(keep30/recreate10), failed0다. 이40개는 예열 구간에만 있으며 final-audit.json에 phase별로 보존했다. 초기화/전환 직후의 drop을 정상 구간의0과 섞거나 버리지 않았다.
- both의 개별 반복 median OFF 대비 변화는 keep -4.7244..+4.5842%, recreate +2.7027..+4.9370%. p95는 keep -10.3647..+4.4671%, recreate +2.4578..+7.4563%. OFF/CPU ablation이므로 이 값으로 native/CPU +10% gate를 통과했다고 표현하지 않는다.
- CPU 후처리는 both 약3.60–3.61ms이며, 전체 latency에는 native publish/demux/완료 비용의 차이도 포함된다. 관측 publish median 평균은 keep OFF42.8262ms/both39.6123ms, recreate OFF42.6622ms/both40.5716ms다. Distance 조건의 일부 낮은 latency를 노이즈가 계산을 가속했다는 결론으로 해석하지 않는다.
- 원본 native ROS 수신 checker는 keep/recreate 각12 phase의 기대10 topic을 통과했다. capture 완료와 외부 수신1:1 보장은 구분한다. 빌드·기능·측정·수신의 source hash를 대조했다.

[분석 JSON](../../../../Artifacts/NoiseRuntime/hpd-runtime-20261030-01/analysis/analysis.json), [비교 그림](../../../../Artifacts/NoiseRuntime/hpd-runtime-20261030-01/analysis/comparison.png), [최종 감사](../../../../Artifacts/NoiseRuntime/hpd-runtime-20261030-01/final-audit.json).

## 별도 actual RViz live 자료와 QA [검증: 사용자 4조건 범위]

`Scripts/Run-RGLHitpointRuntimeLive.ps1 -RunId hpd-runtime-live-20261030-02`로 성능 종료 후 별도 실제 NullRHI PIE를 실행했다. 원래 기능 test를 t.MaxFPS1로 실행해 화면 기록 시간을 확보했으며 이1Hz나 인코딩1fps는 성능 수치가 아니다. 4센서→10센서의 각4조건에 원본 ROS 직접 구독, map→sensor static TF(C*UEBody*C)를 사용했다. 원본 field/XYZ를 표시용으로 수정하지 않고 replay/relay를 사용하지 않았다.

- 실행 -01은 원본 기능/수신을 통과했지만 캡처 사이에 창이 종료돼10센서 화면 일부가 빠졌다. 원본과 부분 캡처를 보존하고 -02에서 다시 실행했다.
- -02 automation1/1, warning0, checker8phase 모두 passed. computer-use의 sky가 반환한 실제 RViz 창을 선택·활성화한 뒤 원본 window PNG16개를 저장했다. phase마다 직접 메시지3개/6개 이상 수신을 확인한 두 시점이다. raw PNG, 시간·window ID·phase는 rviz-capture.json에 연결했다.
- 4/10 각각 4조건 PNG/GIF/MP4를 만들었다. 각 조건2개의 원본 시점이며 GIF/MP4 각각2 frame, decoded frame hash2개가 다름을 확인했다. viewport에 유색 점군 픽셀>100, 활성 조건 두 시점의 pixel 변화>0, native 원본 수신·timestamp 증가를 확인하고 두 비교 PNG를 육안 QA했다. pixel 변화량을 물리 오차 크기로 사용하지 않는다.
- 초기 미디어 생성은 system Python의 imageio 부재로 중단됐다. 기존 프로젝트에 이미 있던 ffmpeg로 인코딩/framemd5 decode를 수행해 완료했다. 새 패키지는 설치하지 않았다.

[10센서 actual RViz PNG](../../../../Artifacts/NoiseRuntime/hpd-runtime-live-20261030-02/rviz-10-comparison.png), [GIF](../../../../Artifacts/NoiseRuntime/hpd-runtime-live-20261030-02/rviz-10-comparison.gif), [MP4](../../../../Artifacts/NoiseRuntime/hpd-runtime-live-20261030-02/rviz-10-comparison.mp4), [미디어 QA](../../../../Artifacts/NoiseRuntime/hpd-runtime-live-20261030-02/media-qa.json).

사용자 요청의 **통합 4조건**에 대한 시각 근거다. 기존 개별 native/통합 native/통합 CPU 3경로 시각 게이트의 누락분을 소급 통과시키지 않는다. 본 stage는 FIRST·기본 zero-origin grid·위10센서 부하에 한정하며, 독립 CPU 후처리/dual return/native A/B/센서 수 sweep/고밀도 ray pattern/Sim-to-Real은 남아 있다.
