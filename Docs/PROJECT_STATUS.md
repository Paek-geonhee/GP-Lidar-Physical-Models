# 프로젝트 현황

[검증] 센서별 CPU 발산 운영 경로를 공통 capture, Scene snapshot 및 통합 발행에 연결했다. 독립 Editor/Game 빌드, 실제 RGL·ROS 2와 상호 운용을 검증했다. [운영 단계](Reports/DivergenceRuntime_2026-11-14/README.md)

2026-11-14 [측정] StreetCanyon 10센서의 Legacy·FrustumMask·EllipticalCone을 World 유지·재생성에서 각 3회 비교했다. 원본 ROS 2 수신·capture 회계·World 식별과 기하 fixture를 확인했다. Legacy 대비 검사 삼각형과 전체 평균이 줄었고, Native 대비 성능과 중심 miss의 coverage 목표는 남았다. [측정·판정](Reports/DivergenceConePrerequisite_2026-11-14/UNIFIED_AB.md)

- 문서 상태: 현재 소스와 기존 검증 기록을 대조한 현황 문서
- 기준일: 2026-10-30 (Distance 3경로 live PIE/ROS 2/RViz2 확인 추가; 나머지는 항목별 기록일 유지)
- 판정 원칙: 구현과 검증을 구분하며, 기존 초안의 계획·미측정 수치를 검증 결과로 승격하지 않는다.
- Git 상태: 공통 기준 문서와 세 물리 모듈 문서는 이 worktree의 문서 동기화 커밋에 포함되어 추적된다.

## 1. 요약

현재 프로젝트에는 RGL Scene 등록, 단일 센서 실행, 다중 센서 통합 실행, ROS 2 PointCloud2 발행 기반이 있다. CPU Angular-ray 프로토타입(N-AR-01)에 이어 실제 센서 컴포넌트·통합 subsystem의 Angular-ray adapter와 World capture 관리자를 연결하고 기능·정확도를 검증했다(N-AR-02). 전체 Noise·Divergence·Intensity의 센서별 특성 보존과 전체 성능 목표는 완료되지 않았다.

실센서 데이터와 비교한 Sim-to-Real 검증 완료로 표현할 근거는 없다.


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
- [검증] 성능과 분리한 `hpd-runtime-live-20261030-02`에서 4/10센서 네 조건의 실제 RViz 원본16PNG와 비교 PNG/GIF/MP4, frame/decode QA를 확보했다. [시각 자료](../Artifacts/NoiseRuntime/hpd-runtime-live-20261030-02/rviz-10-comparison.png). 기존 native 3경로 시각 누락을 소급 해소한 것은 아니다.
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
- [검증 범위] Angular-hitpoint는 기존 transient PIE prototype의 zero 대비 CPU 전처리 비교 이미지만 별도로 제공한다. 이는 native API/개별·통합 3경로 비교가 아니다. [Distance 3경로 보조 GIF](../Artifacts/NoiseVisuals/hpd-threecase-20261030-04/distance-three-case-pie-comparison.gif)와 [Angular-hitpoint CPU-vs-zero 보조 이미지](../Artifacts/NoiseVisuals/hpd-threecase-20261030-04/angular-hitpoint-cpu-vs-zero.png)를 구분해 보존했다.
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
- [보류] 통합 경로에서 센서별 Noise·Divergence·Return·Intensity 파라미터를 보존하는 것은 구현·검증되지 않았다. 현재 `PrepareUnifiedWork`는 센서별 pose/range/ray pattern을 사용하지만, 물리 특성 설정은 subsystem 전역 값을 사용한다.
- [보류] 2026-10-24 정적 분석에서 등록부·`NextSensorId`는 통합 subsystem 내부에 있고 독립 경로를 포괄하는 별도 센서 관리자는 확인되지 않았다. 실제 개별/통합 snapshot·result에는 capture sequence·고정 실험 키가 연결되지 않았고, 통합 busy-drop은 batch 단위 카운터다. B 구조의 설계 확정은 [공통 구현 계획 §1.6](SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)에 기록했으며 실행 구현·검증 완료 근거는 없다.

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp`, `RGLUnifiedLidarSubsystem.h`.

**2026-10-25 추가 소스 대조:** [구현] 독립 graph는 angular noise 뒤 `RayTransformNode`로 월드 pose를 적용한다. 통합 `PrepareUnifiedWork`는 `SensorPose*MakeLocalRay`로 만든 world-space 배열을 `RaysNode`에 넣은 뒤 angular noise를 적용한다. 두 graph의 H(Y)→V(X) 순서는 같지만 입력 frame은 다르다. [보류] 로컬 RGL source의 누적 변환/원점 처리에 비추어 통합에서 센서 원점 보존이 달라질 가능성이 있다. 현재 DLL과 열람 source의 일치·비영 위치/자세 실행 검증은 없으며, 두 경로의 물리 동등성이나 원점 문제의 수정 완료를 주장하지 않는다. [Noise 구현 계획 §3.6](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#36-각도-노이즈의-rgl-축-회전-재현--a-방식-계획-설계-결정-확정-구현-전)에 확인 범위와 남은 검토를 기록했다.

### 2.4 물리 특성 참조 모듈

- [구현] `FRGLNoisePreprocessor::ApplyAngularRay`는 전체 sensor-local rigid pose와 명시적 GUID/seed/capture/ray key를 입력받는 CPU 계산으로 구현했다. Angular-hitpoint·Distance helper도 이후 N-HPD-CALC에서 계산을 구현했고, 통합 worker는 N-HPD-RUNTIME에서 연결했다. 독립 CPU 후처리/전체 Noise 완료는 별도다.
- [구현] Divergence 보조 ray/sample 메타데이터 계약을 `FRGLDivergencePreprocessor`와 `FRGLPhysicalRay`에 정의했다.
- [구현] Intensity 입력·출력 계약을 `FRGLIntensityPreprocessor`와 `FRGLPhysicalHit`에 정의했다.
- [보류] 위 CPU 참조 전처리기는 현재 RGL 실행 graph에 연결되지 않았다. native RGL 경로와 CPU 경로를 같은 출력에 중복 적용하지 않았는지는 실행 검증이 없다.
- [보류] 2026-10-24 공통 계획에 추가한 특성별 전처리기 선택 플래그·특성별 경로 기록·다른 특성의 API 유지 및 API/전처리기 전환 비교는 실행 구현·검증·측정 근거가 없다. 관련 정의는 [구현 계획 §5](SENSOR_MODEL_IMPLEMENTATION_PLAN.md#5-실행-모드와-기준선)와 [실험 프로토콜 §2.3](EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)에 있다.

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

- [미검증] 운영 Noise 전체의 zero/native/CPU 기준선·평면·경계 통계. Angular-ray 프로토타입의 검증 범위는 §2.5로 제한한다.
- [미검증] Angular-ray, angular-hitpoint, distance 후처리의 좌표·거리 동기화
- [미검증] 센서별 Divergence 보조 ray 생성, 후보 수집, return 선택과 ray index 재매핑
- [미검증] 센서별 Intensity 차이와 PointCloud/ROS 2 field 일치
- [미검증] 독립 실행과 통합 실행의 정확도 A/B
- [미측정] 10개 센서 데모, warm-up·반복 조건을 고정한 성능 비교, GPU 완료 시간과 동기화 대기 분리
- [미검증] 외부 ROS 2 subscriber 기준 frame, timestamp, topic별 point count 분리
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
