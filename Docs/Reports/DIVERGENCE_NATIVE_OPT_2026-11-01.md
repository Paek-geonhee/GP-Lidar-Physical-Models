# 1번 고정 링 CPU 최적화·1회 재측정 — 2026-11-01

[측정·한정 검증] 고정 링 전용 capture의 불필요 SampleLookup/적응형 루프를 생략하고, 같은 H/V의 각도 pattern을 capture 안에서 재사용했다. sample 수·순서·float FMA·pose·리턴·native DLL·raytrace query 수는 유지했다. 두 변경의 개별 기여도는 분리 측정하지 않았다.

## 동일 조건과 판정 범위

- StreetCanyon,10센서×1224원ray,H/V전각0.15°,FIRST,range0.01–100m,intensity100/alpha0.1,NoiseOFF,원본ROS ON,PIE NullRHI,10Hz계획·DropNewest depth1.
- U-Z/U-N/U-C를 World 유지·재생성 각각 예열10초+정상30초 **1회**. 상세 계측ON,relaxed-v2 평균CPU≤30%·GPU≤10% 유휴10표본.
- Ryzen7 8845HS/32GB,RTX4070Laptop,NVIDIA596.36,UE5.8,RGL0.21.0/CUDA12.8/OptiX7.2,ROS2Jazzy/FastRTPS/domain42. 동일 새 바이너리/source로 두 World를 직렬 실행했다. 이전1회는 별도 세션·바이너리라 정확한 인과 speedup 또는 정식3반복 gate로 해석하지 않는다.
- GPU 서비스는 graph_run 직전~최종 field 회수 완료(host API·대기·전송 포함). CPU는 그 밖 경과 시간이며 OS thread CPU 사용 시간과 다르다. 발행 native 서비스는 ROS CPU 작업도 포함해 raytrace GPU와 구분한다. 부분 stage 합계는 전체 latency가 아니다.

## 해석

후보 구성 CPU는 World 유지141.54→132.17ms(6.62% 감소), 재생성141.12→129.57ms(8.18% 감소)였다. 반면 전체 평균은471.34→530.49ms(+12.55%),471.80→517.61ms(+9.71%)로 증가했다. query CPU·후보 선택·발행 비용도 늘어 **이번1회 결과로 전체 성능 개선은 확인하지 못했다.**

동시에 최적화 경로가 아닌 Native 기준선도43.73→51.96ms(+18.83%),43.77→53.38ms(+21.97%)로 느려졌다. 따라서 전체 지연 증가를 이 코드 변경의 인과 효과로 단정할 수 없다. CPU query 매핑/선택/발행은 여전히 큰 비용이며, 두 최적화의 개별 절감 기여도나 환경 영향은 이번 측정으로 분리하지 못한다. 실제 query는1회, 명시ray는709920개로 유지했다.

## 변경 전후 CPU·GPU 구간

모든 값은 완료 batch 기준 평균 ms다.

|World|항목|이전1회|최적화후1회|관측 감소율 %|
|---|---|---:|---:|---:|
|keep|전체 완료|471.34|530.49|-12.55|
|keep|후보 구성 CPU|141.54|132.17|6.62|
|keep|query CPU|143.14|174.64|-22.01|
|keep|GPU 요청·회수|65.34|69.69|-6.67|
|keep|후보 선택 CPU|52.88|71.41|-35.03|
|keep|발행 CPU|9.43|11.19|-18.69|
|keep|발행 native 서비스|34.35|41.78|-21.62|
|recreate|전체 완료|471.80|517.61|-9.71|
|recreate|후보 구성 CPU|141.12|129.57|8.18|
|recreate|query CPU|145.18|168.53|-16.08|
|recreate|GPU 요청·회수|65.03|68.15|-4.79|
|recreate|후보 선택 CPU|52.39|69.71|-33.05|
|recreate|발행 CPU|9.23|10.95|-18.66|
|recreate|발행 native 서비스|34.87|42.34|-21.43|

## Native/zero 기준선과 요청 처리

|World|경로|전체 평균 ms|median/p95 ms|요청 Hz|완료 batch/s|busy-drop %|미발급/300|ray/query|
|---|---|---:|---|---:|---:|---:|---:|---|
|keep|U-Z|50.84|50.45/55.89|10.00|10.00|0.00|0|12240/1|
|keep|U-N|51.96|51.66/55.65|10.00|10.00|0.00|0|12240/1|
|keep|U-C|530.49|532.03/569.81|1.80|1.73|3.70|246|709920/1|
|recreate|U-Z|52.66|51.81/60.55|10.00|10.00|0.00|0|12240/1|
|recreate|U-N|53.38|52.77/59.54|10.00|10.00|0.00|0|12240/1|
|recreate|U-C|517.61|522.60/546.63|1.93|1.80|8.62|242|709920/1|

지연·busy-drop·미발급은 함께 보며 미발급과busy-drop을 같은 분모로 합치지 않는다. 실제 요청률이 달라 이전/이후가 동일한 실제10Hz 부하라고 주장하지 않는다. 1회는 신뢰구간이나 통계 성능 판정에 사용하지 않는다.

## 검증과 구현 범위

- Editor/Game 빌드 성공. `dvg1-native-opt-contract-20261101-01` 자동화14/14·경고0. 최적화 전 계산식을 보존한 독립 oracle 대비7각도쌍×12pose의4188sample 원점·방향·sample index bit exact. Native 실제7기하×9리턴·zero/오류·공통Scene/Sensor 회귀도 통과했다.
- `dvg1-native-opt-gate4-20261101-01`의4센서 readiness,두10센서 실행은 실제PIE·원본ROS·capture/요청 회계·CPU/GPU 분할 합계(0.001ms) 검사를 통과했다. 실패capture0.
- pattern은 factory만 수정하는 raw float DX/DY/DZ다. 정확한 double H/V를 key로 단일 Worker capture 안에 저장하며 서로 다른 pose/원점/센서 metadata를 재사용하지 않는다. 다른방법/혼합capture의 기존 adaptive 경로는 유지한다.
- CUDA kernel·외부수신latency·Noise결합·모든동적Scene·실센서·전체모듈완료가 아니다. Native 성능+10%와cadence 목표는 별도이며1회로 통과 선언하지 않는다. 기존 coverage·성능실패 stage도 유지한다.

## 근거·재현

- 첫 keep01은 Native route1 원본 ROS timestamp 검사 실패로 제외했다. keep02~05는 외부GPU경합으로 유휴 검사 단계에서 중단했으며 UE 성능 실행을 하지 않았다. 사용자 GPU 작업 종료 후 새 실행 ID에서 유효1회를 수집했다. 이전/현재 stamp 진단 로그만 추가했고 판정 기준은 유지했다. [실패·부하 기록](../../Artifacts/DivergenceRuntime/native-opt-20261101-01/excluded-diagnosis.json).
- `dvg1-native-opt-keep-20261101-06`: `Scripts/Run-RGLDivergenceRetest.ps1 -RunId <새ID> -Variant 1 -WorldMode keep -ProfileRun -IdlePolicy relaxed-v2`
- `dvg1-native-opt-recreate-20261101-01`: `Scripts/Run-RGLDivergenceRetest.ps1 -RunId <새ID> -Variant 1 -WorldMode recreate -ProfileRun -IdlePolicy relaxed-v2`

- Editor SHA256 `885864EA4969032A40BC3E11E8841FA21F9C232A70EF51E374741A7C36A02FEB`
- native DLL SHA256 `2C2FB41E68381740747B5BB6AA37F6A8575998D881941CC0551C1679A9F69312`
- map SHA256 `586D02AB03006632B5D31467CC1F0CD052008F4DAFCB19404351D4E4CA276EA9`

- [전후 상세JSON](../../Artifacts/DivergenceRuntime/native-opt-20261101-01/summary.json), [새 단계별CSV](../../Artifacts/DivergenceRuntime/native-opt-20261101-01/stage-times.csv), [실행 전 조건](../../Artifacts/DivergenceRuntime/native-opt-20261101-01/preregistered-conditions.json), [이전 1회](DIVERGENCE_SERVICE_TIMING_2026-11-01.md), [단계](../PhysicalModels/divergence/stage-records/DVG-NATIVE-OPT-01.md). 모든 raw/source-snapshot/manifest/receipt/automation/resources는 각 run ID 아래 보존한다. 커밋은 만들지 않았다.
