# Native 발산·신호 설정과 full Noise CPU/native 비교

2026-10-31, main `5799fec` + 미커밋 작업 트리. **FIRST의 정확도·분포·Native 신호 보존은 통과했다. 통합 CPU의 p95 지연과 관측 drop은 개선됐지만, 평균 지연 개선과 모든 조건의 API 대비 +10% 성능 기준은 입증하지 못했다.** 최종 전정책 호환성 완료가 아니다.

## 비교 조건과 구현 범위

| 경로 | Noise | 실행 구조 | 해석 |
|---|---|---|---|
| N10 | AR·HP·Distance 모두 native | 센서별10graph, 비동기 reference worker | 올바른 sensor-local native 기준선 |
| C10 | 세 Noise 모두 CPU | 같은10graph/worker | 같은 구조의 Noise 처리 위치 비교 |
| U1 | 세 Noise 모두 CPU | 운영 unified async,1raytrace graph | 병합·잠금·발행 구조 차이도 포함 |

C10은 시험용 참조이며 독립 센서 운영 컴포넌트의 CPU 후처리 adapter를 새로 완성한 것이 아니다. N10/C10은 전체 파이프라인을 공유 native mutex로 직렬화하고, U1은 기존 운영 코드대로 CPU 후처리 동안 잠금을 해제한다. N10/U1 차이를 순수 Noise API 교체 비용으로 해석하지 않는다.

모든 경로에 **native H/V divergence0.5°, FIRST, DefaultIntensity100, ReflectivityAlpha0.1**을 적용했다. CPU가 맡는 동일 Noise의 native 효과만 제거했다. native DLL과 기존 level asset은 교체하지 않았다. 운영 진단 cloud에 Noise 이전 XYZ/distance·HP 직후 XYZ·intensity를 선택적으로 보존했다. 진단은 성능 측정에서 OFF다.

여기서 신호/감쇠 범위는 실제 사용하는 native intensity·reflectivity 설정이다. 고정 DLL은 이 장면에서 `I=100cos(incident)`, `reflectivity=alpha×I×physical_distance²`를 산출한다. 별도 `I∝1/d²` 감쇠식의 구현·검증이 아니다. Noise 후의 측정 거리로 native 신호를 다시 계산하지 않는다.

실제 StreetCanyon PIE(-NullRHI),4센서 A/B/C/Off 후10센서3/3/3/1을 사용했다. pattern은1224rays/sensor(72×17), range0.1–100m다.

| profile | AR H/V sigma | HP H/V sigma | Distance base sigma |
|---|---:|---:|---:|
| A | 0.1° | 0.05° | 0.01m |
| B | 3° | 0.15° | 0.03m |
| C | 10° | 0.35° | 0.08m |
| Off | 비활성 | 비활성 | 비활성 |

AR mean0, HP mean0.01°, Distance mean0.005m/rise0.002/m다. zero와 mean-only(AR0.5°/HP0.25°/D0.02m, sigma0) 대조도 별도로 수행했다. 이 profile은 동작을 식별하기 위한 조건이며 실센서 calibration 결과가 아니다.

## 정확도와 의도성

최종 Automation9/9, 직접 원본 ROS60phase 및 Python 독립 재계산을 통과했다. stochastic는3routes×3seeds×9active sensors×5channels의405cells마다 고유 key10000개, 총405만표본이다. AR은 compact 전 전체 ray pose에서 역복원하고 HP는 안정적인 방향 구간/range≥2m에서 회전을 역복원했다.

| 검사 | 결과 | 기준 |
|---|---:|---:|
| 정규화 평균 최대 절대값 | 0.033762 | ≤0.05 |
| 정규화 표준편차의1 대비 최대오차 | 2.123% | ≤5% |
| U1 독립 trace+scalar CPU 참조 | 2,582,389점 | 같은 제출 ray·key |
| U1 최대 XYZ/distance 오차 | 0.030711mm /0 | ≤1mm |
| mean-only Native/CPU 최대 XYZ/distance 오차 | 0.794156/0.799179mm | ≤1mm |
| mean-only hit key 불일치 | 0 | 0 |
| native intensity 법칙 최대절대오차 | 9.7752e-6 | ≤0.001 |
| native reflectivity 법칙 최대상대오차 | 1.8070e-7 | ≤1e-4 |

Native HP/Distance 전후 intensity·reflectivity·return/entity를 보존했고 U1 intensity도 동일 제출 ray의 별도 native trace와 exact였다. Native 무작위 Noise와 CPU의 **난수 실현 자체가 동일하다는 의미는 아니다**. native seed를 공개 API로 고정할 수 없어 분포로 비교했다. KS 값은 원시 분석에 설명용으로 기록했고 사후 합격 기준을 만들지 않았다. 큰 AR sigma에 따른 hit 집합 변화는 의도한 교차 변화이며 동일 점별 오차와 구분한다.

발산0→0.5° 대조에서 selected hit count1152→1157, 대응 hit 변화1157개를 관측했다. 최대위치변화58.921m는 경계에서 다른 표면을 선택한 결과다. intensity100→50에서 intensity0.5배, alpha0.1→0.2에서 reflectivity2배를 확인했으며 두 배율 오차는0이었다. 신호 설정 변경 시 기하는 exact였다.

## 성능

같은 최종 Editor DLL로10Hz, 예열10초+정상30초,3반복 N/C/U→C/U/N→U/N/C를 World 유지/재생성에서 각각 측정했다. 정상 구간은 실제 request timestamp로 분류했다. 총정상54000요청/전체72000요청이며 실패0이다. 아래 시간은 **반복별 평균의 평균**, p95도 반복별 p95의 평균이다. 요청→native publisher 완료 지연이며 외부 구독자 수신 지연이나 렌더링 FPS가 아니다.

| World | 경로 | 평균 지연 ms | p95 ms | 정상 drop/9000 |
|---|---|---:|---:|---:|
| 유지 | N10 | 56.418 | 102.400 | 390(4.33%) |
| 유지 | C10 | 58.059 | 108.555 | 741(8.23%) |
| 유지 | U1 | 50.975 | 59.220 | 0 |
| 재생성 | N10 | 54.089 | 99.345 | 280(3.11%) |
| 재생성 | C10 | 53.329 | 97.367 | 160(1.78%) |
| 재생성 | U1 | 48.095 | 57.285 | 0 |

![측정 요약](../../Artifacts/NoiseRuntime/native-compat-analysis-20261031-02/performance.png)

| 비교 | World 유지: 변화율[95%구간] | World 재생성: 변화율[95%구간] |
|---|---:|---:|
| C10/N10 평균 지연 | +2.94%[-15.33,+25.15] | −1.39%[−7.09,+4.66] |
| U1/N10 평균 지연 | −9.61%[−23.68,+7.05] | −11.14%[−24.58,+4.70] |
| U1/N10 p95 지연 | −42.17%[−55.28,−25.22] | −42.56%[−60.11,−17.30] |

추론 단위는3반복이고 paired log-ratio t구간(df2)이다. 표본이 적고 정규성 가정이 있어 정밀한 일반화에는 제한이 있다. **U1 p95 감소는 두 World 조건에서 지지되며 관측 drop도0이었다. 평균 지연 감소는 구간이0을 포함해 입증되지 않았다.** 동일10graph C10/N10의 +10% 상한 기준은 재생성에서는 충족하지만 유지에서는 충족하지 못했고 drop도 증가했다. 전체 조건의 API/CPU 성능 gate 통과로 표시하지 않는다.

| World | 경로 | GT prepare/batch ms | CPU postprocess ms |
|---|---|---:|---:|
| 유지 | N10 | 0.376 | 약0 |
| 유지 | C10 | 1.588 | 0.258/sensor |
| 유지 | U1 | 1.785 | 2.505/10sensor batch |
| 재생성 | N10 | 0.329 | 약0 |
| 재생성 | C10 | 1.461 | 0.252/sensor |
| 재생성 | U1 | 1.786 | 2.324/10sensor batch |

U1의 publish 구간은 약39–41ms로 후처리보다 크다. N/C의 publish는 센서별 기록이므로 U1 batch값과 그대로 비교하지 않는다. N/C queue는 worker 진입까지, mutex 대기는 execute에 포함한다. reference submit_ms는 미계측0이다. completed scan만의 지연과 전체요청의 drop을 함께 읽어야 한다.

## 근거와 재현

- 조건 사전 기록: `Artifacts/NoiseRuntime/native-compat-20261031-plan-01/preregistered-conditions.json`.
- Editor/Game build: 같은 디렉터리의 `editor-build-05.log` / `game-build-01.log`.
- 최종 기능: `native-compat-functional-20261031-05`, samples/summary/controls CSV, native feature/return boundary JSON, Automation 및 direct receipt.
- 성능: `native-compat-keep-20261031-02`, `native-compat-recreate-20261031-01`. 각 raw의 manifest/source-snapshot, timing/request/boundary CSV, CPU/GPU telemetry, Automation, receipt를 보존했다.
- 독립 분석: `native-compat-analysis-20261031-02/analysis.json`, `performance.csv`. source hash/seed/sequence/World/실제30초구간/원본 수신 감사 passed.
- 실행: `Scripts/Run-RGLHitpointRuntime.ps1 -RunId <새ID> -Mode functional -Filter RGL.Noise.NativeCompatibility.Functional+RGL.Noise.NativeCompatibility.NativeFeatureControls+RGL.Noise.NativeCompatibility.ReturnBoundary`; 성능은 `-Mode keep` 또는 `recreate -Filter GP.Experiments.NativeCompatibility`.
- 분석: `python Scripts/Analyze-RGLNativeCompatibility.py --functional <functional raw> --runtime <keep raw> <recreate raw> --output <새 분석 경로>`.

환경은 UE5.8.3 Win64/RGL0.21.0/CUDA12.8/OptiX7.2/ROS2Jazzy/FastDDS domain42, Ryzen7 8845HS/32GB/RTX4070 Laptop GPU다. 정확한 드라이버·OS·DLL/map/source SHA256은 manifest에 있다. Editor/native/map 및 C++ source는 최종 기능/두 성능 실행에서 동일했다. 성능 중 추가한 checker의 legacy-live 진단 옵션은 성능 실행에서 사용하지 않았으며 스크립트 hash 차이는 분석에 보존했다.

keep-01은 유휴 GPU7–13%로 UE 시작 전 중단했고, 채택한 keep-02와 recreate-01은 각각 CPU최대8.73%/9.31%, GPU최대5%/2%의 신선한10초 gate를 통과했다. -01 fixture 충돌, -02 graph field 누락, -03 ACK 파일 공유 충돌의 실패/무효 raw와 수정은 [단계 기록](../PhysicalModels/noise/stage-records/N-NATIVE-FIRST.md)에 남겼다.

## 남은 범위

Native FIRST_LAST는2314점/반복ray1157개로 실행되지만 운영 CPU 후처리는4요청을 명시적으로 거부했다. 다른 return 정책, 실제 divergence sample provenance, 독립 운영 CPU HP/Distance adapter, 다른 Noise는 native로 두고 한 모델만 CPU로 전환하는 전체 행렬은 미완료다. scene의 기본 신호 외 material별 확대·실센서 비교도 수행하지 않았다.

실제 PIE→원본 수신→live RViz의3케이스×4→10센서 기록은 별도 `native-compat-live-20261031-01`에 둔다. Automation1/1, 원본6phase,48개 window frame과 viewport 갱신 QA,4/10센서 각각 전체 비교 PNG/GIF/MP4 및 영상8frame 디코딩을 통과했다. 케이스는 순차 캡처이며 동시 시점 자료가 아니다. 기존 통합 native는 A 공통 설정을 적용하고 HP stage가 없으므로 센서별 동등성 통과가 아니다. 이번 live receipt의 표본 검사에서는 별도 기하 mismatch가 기록되지 않았으며 이전 기하 문제의 재현을 입증한 것으로 해석하지 않는다. 원본 전체 frame은 `frames`, 설정/TF는 raw 루트, 영상 QA는 `media/media-qa.json`에 있다.

![10센서 실제 RViz 비교](../../Artifacts/NoiseRuntime/native-compat-live-20261031-01/media/RViz2_native_cpu_10sensors.png)

[4센서 GIF](../../Artifacts/NoiseRuntime/native-compat-live-20261031-01/media/RViz2_native_cpu_4sensors.gif), [10센서 GIF](../../Artifacts/NoiseRuntime/native-compat-live-20261031-01/media/RViz2_native_cpu_10sensors.gif), [10센서 MP4](../../Artifacts/NoiseRuntime/native-compat-live-20261031-01/media/RViz2_native_cpu_10sensors.mp4).

전체 화면 시각 유효성은 확인했지만 §3.5의 그룹별로 분리한 PNG는 이번 실행에 없다. 이를 전체 시각 산출물 gate 완료로 승격하지 않는다. +10% 성능 상한·drop 조건도 모든 World에서 충족하지 못했으므로 N-NATIVE-FIRST stage는 `[구현]`으로 유지한다. 이번 작업은 구현 커밋·push를 수행하지 않았다.
