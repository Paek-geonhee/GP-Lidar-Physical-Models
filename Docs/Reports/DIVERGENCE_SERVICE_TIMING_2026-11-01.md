# CPU/GPU 요청·회수 1회 재계측

[측정·진단] Noise OFF, 상세 계측 ON, 각 조건 예열10초+정상30초 1회. 이전 coarse 3반복과 합치지 않는다.

GPU는 제출 직전부터 결과 field 회수 완료까지의 사용자 정의 서비스 경과 시간이다. CPU API 처리·대기·복사도 포함하며 kernel 실행/점유 시간과 다르다. 발행 native 서비스는 ROS/native CPU 작업도 포함한다. CPU 구간은 서비스 밖 경과 시간이다.

|방안|World|경로|전체 평균 ms|후보 CPU|query CPU|query GPU서비스|선택 CPU|발행 CPU|발행 native서비스|
|---|---|---|---:|---:|---:|---:|---:|---:|---:|
|1|keep|U-Z|42.09|0.00|0.42|3.33|0.00|3.79|33.69|
|1|keep|U-N|43.73|0.00|0.43|4.22|0.00|3.99|34.23|
|1|keep|U-C|471.34|141.54|143.14|65.34|52.88|9.43|34.35|
|1|recreate|U-Z|43.13|0.00|0.42|3.39|0.00|3.89|34.66|
|1|recreate|U-N|43.77|0.00|0.43|4.18|0.00|3.91|34.47|
|1|recreate|U-C|471.80|141.12|145.18|65.03|52.39|9.23|34.87|
|2|keep|U-Z|42.70|0.00|0.41|3.37|0.00|3.85|34.34|
|2|keep|U-N|44.01|0.00|0.41|4.14|0.00|3.94|34.80|
|2|keep|U-C|339.20|260.20|9.94|9.08|6.39|2.40|34.20|
|2|recreate|U-Z|54.65|0.00|0.45|3.97|0.00|4.77|44.58|
|2|recreate|U-N|53.16|0.00|0.46|4.99|0.00|5.23|41.59|
|2|recreate|U-C|383.91|288.04|14.88|9.64|7.76|2.83|41.37|

구간별 합계는 전체 latency가 아니다. GT 준비·Worker/잠금 대기·정체성 검증·배열 정리 등은 별도이며 기존 포괄 clock과 중복 합산하지 않는다. CSV는 상세 지표와 cadence를 포함한다.

정식 성능 판정·1/2번 인과적 speedup·실센서 정확도·Sim-to-Real 검증을 주장하지 않는다. 모든 새 실행은 동일 source/Editor/native/map hash와 원본 ROS·회계·구간 분할 검사를 통과해야 이 보고서를 생성한다.

## 고정 조건·검증 범위

- StreetCanyon, 10센서×1,224 ray, range0.01–100m, H/V전각0.15°, FIRST, intensity100/alpha0.1, Noise OFF, 원본 ROS ON, 실제 PIE NullRHI, 10Hz 계획, DropNewest depth1.
- 동일 최종 Editor/native/map/source로 1번 keep→recreate 종료·해제 후 2번 keep→recreate. 각 U-Z/U-N/U-C 예열10초+정상30초 **1회**. 4센서 readiness는 예열1초+3초 별도 기능 확인이며 정식 수치에 넣지 않는다.
- Ryzen7 8845HS/32GB, RTX4070 Laptop, NVIDIA596.36, UE5.8, RGL0.21.0/CUDA12.8/OptiX7.2, ROS2Jazzy/FastRTPS/domain42. 유휴 relaxed-v2(10표본 평균CPU≤30%,GPU≤10%) 통과. 시작 통과가 실행 중 부하 고정을 뜻하지 않는다.
- Editor/Game 빌드 성공, Scene/Sensor/Divergence 공통 회귀6/6, 두4센서 gate 및 네10센서 실행 Automation·원본 ROS·요청 회계·CPU/GPU 분할 검사 통과. 상세 계측 ON이며 새 시각 검증/실센서/Noise 결합/모든 return 완료가 아니다.

## 구간의 정확한 의미

1. 후보 구성 CPU: 고정 링/메쉬 목표와 요청 배열 구성, 공통 sample lookup 인덱싱. 메쉬는 캐시 BVH 탐색·정렬·월드 변환·18평면 clipping·polygon 정점 평균 및 방향 구성. 공통 sample 인덱싱의 일부는 query 뒤에 실행되므로 전부 순수 전처리라고 부르지 않는다.
2. query CPU: pose/range/ring 배열·graph 구성과 GPU 서비스 종료 후 key 검증·RawSamples 매핑. query GPU 서비스: graph_run 진입 직전부터 최종 field 복사 완료까지. CPU 경로는8fields, Native는4fields이며 결과량·후처리 의미가 같지 않다. span에 포함되는 CPU API 처리·메모리 확보·대기·전송을 CPU열에 다시 더하지 않는다. graph 파괴는 별도 host 경과다.
3. 후보 선택 CPU: key/feature path 검증·원 ray 그룹·sample 정렬·정책 비교·출력 return과 좌표 구성. 실제 측정 정책은 FIRST다.
4. 발행 CPU: capture 시각·센서별 분리·좌표 변환·payload/graph 구성. 발행 native 서비스: 각 graph_run 직전부터 native completion yield 확인까지. ROS 직렬화·native CPU도 포함하므로 raytrace GPU 시간과 별도 열로 둔다. 외부 subscriber 도착 시간은 아니다.
5. CPU열은 서비스 밖 host 경과 시간이며 OS thread CPU 사용 시간·하드웨어 이용률이 아니다. GT 준비·Worker/lock 대기·초기 key 검증·일부 배열 정리 등은 별도다. 기존 포괄 timing/mesh 하위 clock을 중복 합산하지 않는다.

## 중심/보조 query와 나머지 지표

|방안|World|중심 GPU서비스 ms|보조 GPU서비스 ms|GT 준비 ms|graph 파괴 host ms|전체 median/p95 ms|요청 Hz|완료 batch/s|busy-drop %|미발급/300|
|---|---|---:|---:|---:|---:|---|---:|---:|---:|---:|
|1|keep|0.00|65.34|3.87|0.92|472.17/486.77|1.97|1.97|0.00|241|
|1|recreate|0.00|65.03|3.35|0.92|468.58/492.52|2.00|1.97|1.67|240|
|2|keep|3.46|5.62|3.73|1.34|338.46/351.27|2.90|2.90|0.00|213|
|2|recreate|3.81|5.82|4.12|1.69|383.16/408.12|2.57|2.53|1.30|223|

1번은중심 probe 없이 고정sample query1회,2번은중심 probe+보조query2회다. query batch를 CUDA launch 수로 바꾸지 않는다. GPU kernel 점유 시간·전용VRAM·외부 수신 latency는 미계측이다. 각 완료 batch의 센서10행 중복을 독립 반복으로 세지 않으며,1회라 신뢰구간/통계 성능 판정은 만들지 않는다.

## 재현·근거

- `dvg1-service-once-zero-keep-20261101-01`: `Scripts/Run-RGLDivergenceRetest.ps1 -RunId <새ID> -Variant 1 -WorldMode keep -ProfileRun -IdlePolicy relaxed-v2`
- `dvg1-service-once-zero-recreate-20261101-01`: `Scripts/Run-RGLDivergenceRetest.ps1 -RunId <새ID> -Variant 1 -WorldMode recreate -ProfileRun -IdlePolicy relaxed-v2`
- `dvg2-service-once-zero-keep-20261101-01`: `Scripts/Run-RGLDivergenceRetest.ps1 -RunId <새ID> -Variant 2 -WorldMode keep -ProfileRun -IdlePolicy relaxed-v2`
- `dvg2-service-once-zero-recreate-20261101-01`: `Scripts/Run-RGLDivergenceRetest.ps1 -RunId <새ID> -Variant 2 -WorldMode recreate -ProfileRun -IdlePolicy relaxed-v2`

- Editor module SHA256 `14E284F3B5DAE4CB79F3488FB21FCB0A431DC339BED10E7FF229BC1BD050CAC8`
- native DLL SHA256 `2C2FB41E68381740747B5BB6AA37F6A8575998D881941CC0551C1679A9F69312`
- map SHA256 `586D02AB03006632B5D31467CC1F0CD052008F4DAFCB19404351D4E4CA276EA9`

- [상세 JSON](../../Artifacts/DivergenceRuntime/service-timing-20261101-01/summary.json), [단계별 CSV](../../Artifacts/DivergenceRuntime/service-timing-20261101-01/stage-times.csv), [실행 전 조건](../../Artifacts/DivergenceRuntime/service-timing-20261101-01/preregistered-conditions.json), [단계 기록](../PhysicalModels/divergence/stage-records/DVG-SERVICE-TIMING.md). 원시 captures/requests/boundaries/resources/receipt/automation/source-snapshot은 각 run ID 폴더에 보존한다.
