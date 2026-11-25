# 방안1·2 발산 Native 비교 재시험 — 2026-11-01

[측정·부분 검증] Noise OFF에서 2번은 약 320–340ms로 1번의 약 517–520ms보다 짧게 관측됐다. Native 발산은 약 47–52ms였다. 두 CPU 방안 모두 지연 +10%·추가 busy-drop 없음 목표에 미달했고 실제 요청률도 낮아졌다. 2번의 정확도 향상은 확인되지 않았으며 중심 miss·다른 entity 탐색과 삼각분할 의존성이 실제 시험에서 드러났다. 알고리즘 최적화는 이번 측정 중 적용하지 않았다.

## 조건과 실행 범위

- StreetCanyon, 10센서×1,224 원 ray, range0.01–100m, 수평·수직 전각0.15°, FIRST, intensity100/alpha0.1, Noise OFF, 원본 ROS2 발행 ON, 실제 PIE -NullRHI.
- U-Z: 원 ray/native 발산0. U-N: 원 ray/direct Native 발산. U-C1: CPU 고정58 sample/Native 발산0/CPU 리턴. U-C2: 중심 query→메쉬 proposal→추가 실제 query→CPU 리턴.
- World 유지/조건별 재생성, 각 경로 예열10초+정상30초×3반복. 순서는 Z/N/C→N/C/Z→C/Z/N. 10Hz 요청 계획, DropNewest depth1. 왕복 owner/센서 pose는 별도 기능 실행에서도 검사했다.
- 유휴 relaxed-v2: 10개 표본 평균CPU≤30%·GPU≤10%. 각 run에 모든 표본·평균·최대값 보존. strict-v1 결과와 합치지 않는다. 시작 조건 통과가 측정 중 시스템 부하 고정을 보장하지는 않는다.
- 사용자 지시로 Noise 결합 시험은 생략했다. 진행 중이던 방안1 CPU Noise run은 사용자 중단으로 보존·제외했고, 1번 상세 profiling도 미뤘다. 1번 Noise OFF 전체 실행·자원 해제 후2번을 실행했다. RViz/computer-use는 사용하지 않았다.
- Ryzen7 8845HS/32GB, RTX4070 Laptop GPU, NVIDIA596.36, UE5.8, pinned RGL0.21.0/CUDA12.8/OptiX7.2, ROS2Jazzy/domain42/FastRTPS. 최종 Game 빌드 성공, 공통 회귀6/6.

## 전체 완료 latency와 요청 손실

요청→모든 센서 native 발행 완료의 10센서 batch latency다. stage 시간을 합산한 값이나 외부 subscriber 수신 latency가 아니다. 아래 평균·median·p95는 각 조건의 완료 batch 3반복을 합친 기술 통계이고, 반복별 원자료와 추론은 JSON에 별도로 보존한다.

|방안|World|경로|평균 ms|median ms|p95 ms|실제 요청 Hz|완료 batch/s|busy-drop %|미발급/900|
|---|---|---|---:|---:|---:|---:|---:|---:|---:|
|1|keep|U-Z|48.38|48.76|59.94|9.99|9.99|0.00|1|
|1|keep|U-N|46.93|45.27|58.58|10.00|10.00|0.00|0|
|1|keep|U-C|520.38|521.20|588.61|1.89|1.78|5.88|730|
|1|recreate|U-Z|46.88|47.17|55.48|10.00|10.00|0.00|0|
|1|recreate|U-N|51.67|52.16|57.30|10.00|10.00|0.00|0|
|1|recreate|U-C|517.29|515.40|583.29|1.94|1.78|8.57|725|
|2|keep|U-Z|46.15|44.77|55.57|10.00|10.00|0.00|0|
|2|keep|U-N|46.62|45.14|58.71|10.00|10.00|0.00|0|
|2|keep|U-C|320.30|316.55|353.93|3.10|3.06|1.79|621|
|2|recreate|U-Z|47.94|47.95|56.53|10.00|10.00|0.00|0|
|2|recreate|U-N|49.50|49.22|58.18|10.00|10.00|0.00|0|
|2|recreate|U-C|340.20|335.97|388.15|2.92|2.87|1.52|637|

미발급은 GT가 예정된 시간에 유효 capture 요청 자체를 발급하지 못한 경우이고, busy-drop은 실제 발급된 유효 요청을 처리 중이라 거부한 경우다. 둘을 합쳐 같은 분모의 drop 비율로 만들지 않는다. 측정된 실제 부하가 달라졌으므로 이를 동등한 실제 10Hz 부하의 순수 오버헤드 비교나 처리량 통과로 해석하지 않는다. 실행된 capture의 처리 실패는 모든 정식 구간에서0건이다.

|방안|World|median CPU/Native 기하평균 [95% CI]|p95 CPU/Native 기하평균 [95% CI]|지연·drop 목표|
|---|---|---|---|---|
|1|keep|11.402 [8.596, 15.123]|9.839 [9.334, 10.372]|미달|
|1|recreate|9.984 [7.737, 12.883]|10.159 [9.049, 11.405]|미달|
|2|keep|6.981 [6.163, 7.908]|5.741 [4.547, 7.250]|미달|
|2|recreate|6.816 [6.269, 7.411]|6.674 [6.291, 7.082]|미달|

추론 단위는3개 대응 반복이며 paired log-ratio의95% t구간(df2)이다. 개별 ray나 센서 중복 timing을 독립 반복으로 늘리지 않았다. 1·2번은 사용자 지정 직렬 세션이므로 두 방안의 관측 차이를 시간에 걸친 환경 변동까지 제거한 정확한 인과적 speedup으로 주장하지 않는다.

## 구간별 비용과 query량

정식 실행의 coarse 평균이다. timing 구간은 일부 중첩되고 계측되지 않은 처리도 있으므로 전체 latency를 재구성하기 위해 합산하지 않는다. query 수는 raytrace query batch 수이며 실제 CUDA launch 수나 ROS 발행 graph 수가 아니다.

|방안|World|GT 준비 ms|후보 생성 ms|query/readback 묶음 ms|선택 ms|발행 ms|명시 제출 ray/capture|query batch|
|---|---|---:|---:|---:|---:|---:|---:|---:|
|1|keep|4.22|156.77|226.59|60.34|48.93|709920.0|1|
|1|recreate|3.68|150.53|228.45|60.20|51.58|709920.0|1|
|2|keep|3.90|239.60|19.82|6.50|36.62|40774.5|2|
|2|recreate|3.91|252.21|22.09|7.19|39.60|40780.3|2|

U-Z/U-N은 원 ray12,240개/query1이다. 공통 비영 발산의 CPU1은 모든 센서에58개씩 생성하므로709,920개다. 이전 이종9개 활성+1개Off 기능 실행의640,152개 및 부분 stage 합계와 같은 조건이 아니다.

## 2번 상세 profiling

별도 상세 run의 전체 평균은380.43ms, 후보 생성285.16ms다. 이 실행의 시작 유휴 평균CPU는28.54%였다. 정식 coarse 실행320–340ms와 다르며, 상세 clocks와 환경 차이가 있으므로 이 값을 정식 반복에 합치거나 차이 전부를 계측 overhead로 단정하지 않는다.

|후보 생성 내부|평균 ms|
|---|---:|
|입력·snapshot 확인|0.728|
|query bounds|1.282|
|BVH 탐색|5.963|
|triangle index 정렬|13.475|
|삼각형 clipping|238.424|
|대표점 생성|1.870|

clipping은 후보 생성 계측의 83.61%다. capture당 평균 BVH node 361024개, 후보 삼각형 503209개, clipping 검사 503209개에서 proposal 28514개가 나왔다. clipping 검사의 약 94.33%는 proposal로 이어지지 않았다.

query 묶음 24.23ms 안에는 입력 구성 0.95, graph 준비 1.45, submit 0.24, 완료 대기 9.17, field 복사 0.90, metadata 매핑 11.53ms가 기록됐다. graph 파괴 1.22ms는 별도다. 완료 대기는 GPU kernel 실행 시간만을 뜻하지 않는다. first native lock 획득 대기 0.84ms와 Worker dispatch 대기 0.05ms는 이번 worker 지연의 큰 항목이 아니다.

소스상 mesh BVH는 mesh/LOD 단위로 이미 캐시한다. hot path에서 매 ray마다 BVH를 새로 만드는 구조가 아니다. 반면 전체 beam의 느슨한 AABB로 삼각형 후보를 모은 후, 각 삼각형에서 좌표 변환·최대18개 평면 clipping·동적 배열 생성 및 동일한16방향 삼각함수를 반복한다. 현재 CPU 발산 실행 전체가 공유 native mutex 안에 있고 Scene GT 갱신도 같은 mutex를 사용하므로, Worker 첫 잠금 대기가 짧아도 GT의 요청 발급은 막힐 수 있다. 정확한 GT lock stall 시간 자체는 별도로 계측하지 않았다.

## 기하·리턴·원본 ROS

Native-reference 계약10/10, Mesh-guided 계약6/6, 공통 Scene/Sensor 회귀6/6. 각 geometry 실행은7fixture×9정책과 stale generation/empty request 경계를 포함했다. 1번은 native-compatible return 수·역할·entity·거리1mm·XYZ성분2mm·intensity0.01 기준을 통과했다. 2번 계약 통과는 실제 hit/triangle provenance·정책 일관성과 명시된 한계의 재현이며, Native 동등성이나 물리 정확도 향상 통과가 아니다.

2번은 이종/공통 profile을 각각4→10센서로 실행하고3경로 원본 ROS 수신·field·왕복 이동 검사를 모두 통과했다. 실시간 시각 자료는 새로 만들지 않았다.

|기하 fixture|Native FIRST hit|CPU2 FIRST hit|CPU2 총 sample|보조 proposal|Native LAST m|CPU2 LAST m|
|---|---:|---:|---:|---:|---:|---:|
|plane_2tri|1|1|3|2|10.000009|10.000002|
|center_miss|1|0|1|0|10.000004|—|
|plane_128tri|1|1|7|6|10.000009|10.000005|
|reverse_scaled_rotated|1|1|15|14|10.004775|10.003482|
|two_entities|1|1|2|1|12.000011|10.000002|
|empty_scene|0|0|1|0|—|—|
|grazing|1|1|3|2|10.088039|10.049596|

같은 평면에서도2tri→128tri로 proposal이2→6개로 달라져 삼각분할 의존성이 있다. 중심 miss의 가는 표적은 Native가 찾고 CPU2는 놓쳤다. 두 entity 조건에서 CPU2는 중심 hit entity만 탐색해 Native LAST의12m 표면 대신10m 표면을 반환했다. 회전·비균일 scale·grazing 조건의 생성 후보는 실제 평면 교차/메타데이터 검사를 통과했지만 이것만으로 beam 전체 coverage를 보장하지 않는다.

|기능 조건|Native 기준|Native hit key|CPU2 hit key|Native에만 있는 key|CPU2에만 있는 key|공통 hit 거리 차이 median m|p95 m|max m|
|---|---|---:|---:|---:|---:|---:|---:|---:|
|4센서 hetero|개별 native|190709|190481|228|0|0.008970|0.340061|48.506277|
|4센서 uniform|개별 native|190688|190481|207|0|0.020330|0.278231|59.258915|
|10센서 hetero|개별 native|475842|475339|503|0|0.015402|0.378265|92.253133|
|10센서 uniform|개별 native|475789|475339|450|0|0.020800|0.274729|92.253133|

frame/sensor/원 ray/return slot의 명시적 key로 대응했다. 공통 profile에서는 개별 native와 통합 native가 같은 hit·거리 결과였고 두 기준 대비 진단을 모두JSON에 남겼다. 이종 profile의 공통 통합 native는 동등 기준선으로 쓰지 않는다.

거리 차이는 두 candidate 집합/표면 선택의 차이이며 Native를 물리 정답으로 둔 오차가 아니다. XYZ는 Native 중심축 투영과 CPU2 실제 교차점이라는 출력 의미 차이도 있다. 가장 큰 공통-profile 거리 차이는 frame17/sensor5/ray449에서 Native6.31408978m 대CPU2 98.5672226m였다. 작은 key 누락 비율만으로 경계 정확도 문제를 축소해서 해석하면 안 된다. 기존 분석기의 mesh `parityApplicable=false`와0개 대응/0오차 placeholder를 정확도 통과로 읽지 않는다.

## 확인된 개선 우선순위와 남은 작업

1. **검색·clipping 비용 축소.** 전체 cone 보존을 유지한 BVH node의 더 조밀한 frustum/cone culling, 평면 계수·삼각함수 재사용, clipping scratch/버퍼 재사용, 불필요한 좌표 변환·정렬 비용을 우선 검토한다. 현재 측정으로 clipping 우선순위가 뒷받침되지만 개별 개선의 효과는 미측정이다. 단순 near-range 제한으로 LAST/가림 후보를 누락시키지 않는다.
2. **중심 miss·다른 entity 후보 경로.** bounded fallback seed 또는 scene/entity broad phase를 검토한다. 중심 hit 메쉬만으로 숨겨진 표면을 합성하지 않으며 실제 추가 교차로 검증한다. 후보 cap·추가 query 수와 검출 차이를 함께 측정한다.
3. **삼각분할에 덜 의존하는 예산 배분.** 현재 clipping polygon의 vertex 평균 대표점과 triangle index 순서의 영향을 분석하고 footprint coverage·중복 제거·면적/각도 기반 배분을 비교한다. 실제 beam 에너지·수신 waveform 또는 Strongest의 최종 물리 모델 검증은 별도다.
4. **CPU 병렬화·잠금 범위.** immutable mesh/pose/sample 결과를 원 ray 순서로 병합하는 병렬 계산을 검토하되, Scene 세대·transform 수명과 probe/추가 query 사이 일관성을 먼저 설계한다. 현재 native mutex를 단순 해제하는 변경으로 대체하지 않는다. query input/metadata 매핑과 발행 비용도 남아 있어 후보 생성만 개선해50–60ms 달성을 보장할 수 없다.

Noise 결합 정식 성능, 독립 CPU adapter와 통합 CPU의 완전 대응, 모든 동적 scene/teardown 수명 조합, 새 그룹별 live 시각 자료, 실제 CUDA launch/전용VRAM/외부 수신 latency, 실센서 비교는 이번 완료 범위 밖이다. 전체 모듈을 완료 처리하거나 Sim-to-Real 검증 완료라고 표현하지 않는다. 성능·coverage 미달과 미실행 항목이 있어 구현 커밋도 하지 않았다.

## 근거와 재현

- 동일 Editor module SHA256 `f5215269f4fb32e19f2101280648081f5a4042d3282f495d39190168b0edfc51`.
- native DLL SHA256 `2c2fb41e68381740747b5bb6aa37f6a8575998d881941cc0551c1679a9f69312`; 출처commit `d615cd52fcf34bbe14a300375296d55fc9455c1e`.
- map SHA256 `586d02ab03006632b5d31467cc1f0cd052008f4dafcb19404351d4e4ca276ea9`.
- [전체 통계·원시 evidence hash](../../Artifacts/DivergenceRuntime/dvg-retest12-zero-results-20261101-01/summary.json), [mesh 진단](../../Artifacts/DivergenceRuntime/dvg-retest12-zero-results-20261101-01/mesh-diagnostics/mesh-native-diagnostics.json), [큰 거리 차이 key](../../Artifacts/DivergenceRuntime/dvg-retest12-zero-results-20261101-01/mesh-diagnostics/worst-range-pair.json).
- raw: `Artifacts/DivergenceRuntime/dvg{1|2}-retest-perf-zero-{keep|recreate}-20261101-02/`의manifest·source-snapshot·captures·requests·boundaries·cold·transitions·receipt·resources·automation.
- 상세: `dvg2-retest-profile-zero-keep-20261101-01`; geometry: `dvg1-retest-contract-20261101-04`, `dvg2-retest-contract-20261101-01`; 기능: `dvg2-retest-{hetero|uniform}{4|10}-20261101-01`; 최종 회귀: `dvg-retest12-final-regression-20261101-01`.
- 실행: `Scripts/Run-RGLDivergenceRetest.ps1 -RunId <새ID> -Variant 2 -WorldMode keep -CoarseOnly -IdlePolicy relaxed-v2` (recreate는WorldMode 교체). 상세는`-ProfileRun`,4센서는`-Gate`. Noise 옵션은 이번 범위에서 생략한다. run ID 재사용·raw 덮어쓰기 금지.
- 분석 도구와 직렬 실행 wrapper·조건 변경·중단/실패 이력: `Artifacts/DivergenceRuntime/retest-12-20261101-01/`. `-01`의 첫 정식 keep 실패는 Windows ACK 파일 충돌로 중단됐고 새`-02`에서 전체 반복을 다시 수집했다. checker만 bounded retry로 보완했으며 알고리즘·C++·수치 tolerance는 바꾸지 않았다.
- [단계 기록](../PhysicalModels/divergence/stage-records/DVG-RETEST-12.md). 원본 raw는 보존하고, 이번 결과는 별도 run ID/새 파일에 저장했다.
