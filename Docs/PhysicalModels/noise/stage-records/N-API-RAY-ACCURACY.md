# N-API-RAY-ACCURACY — API 재현성과 Angular-ray 결합 정확도

- 날짜: 2026-10-30; main / C:/Users/user/Desktop/GP; 기준 HEAD `06aa9e851ca52fbe47170f008ae4aaacd029aa6f` + source snapshot(미커밋 변경 보존).
- 상태: [검증] 아래 API/정확도 범위. 8조건 결합 성능은 후속 [N-AR-HPD-MATRIX](N-AR-HPD-MATRIX.md)에서 별도 측정했다.

## 핵심 개념과 설계

[01 연구 계획](../01_noise_research-plan.md), [02 개념](../02_noise_core-concepts.md), [04 구현 계획](../04_noise_integrated-implementation-plan.md), [공통 구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md), [실험 규약](../../../EXPERIMENT_PROTOCOL.md)의 2026-10-30 API/결합 분석 절을 따른다.

1. 정상 입력의 수식·좌표·거리 필드 재현, Gaussian 분포 재현, 경계 입력 정책을 분리했다. 실행 판정은 pinned RGL0.21.0 DLL의 실제 호출을 근거로 한다. local native `src/gpu/gaussianNoiseKernels.cu`, `GaussianNoiseAngularHitpointNode.cpp`, `GaussianNoiseDistanceNode.cpp`, `Interfaces.hpp`는 해석 근거다. local checkout HEAD 조회가 권한 제한으로 되지 않아 해당 source와 DLL build commit의 동일성을 새로 단정하지 않는다. DLL/header/hash는 manifest로 고정했다.
2. native Angular-hitpoint는 origin transform으로 옮긴 점에 Y→X 회전을 적용하고 XYZ·거리(norm)를 갱신한다. Distance는 **입력 거리 필드**로 sigma와 출력 distance를 계산하며 원점 기준 정규화 방향에 오차를 더한다. CPU Distance는 **XYZ-원점의 기하 거리**를 기준으로 계산한다. 정상 동기화된 양수 hit에서는 부동소수점 수준 차이지만 필드 불일치/0/음수 입력은 별도 정책이다.
3. direct API point-array fixture: 3 profile×.02/50m×3반복×2 synthetic slots×native/CPU×H/V/Distance, 각 N10000. slot은 실제 dual return 후보 생성이 아닌 point identity fixture다. 각 path/slot/axis/range를 별도 판정한다. CPU seed104729/130363/155921, native seed uncontrolled/fresh graphs. native Philox RNG를 CPU key/SplitMix64/Box-Muller의 표본별 동일 난수로 취급하지 않는다.
4. actual StreetCanyon native 기준선은 local rays→native angular-ray→sensor body transform→raytrace/compact→native hitpoint→distance다. ray mean .5deg, hitpoint mean .25deg, distance mean .02m, sigma0의 8조건을 통합 CPU와 대응했다. 실제 기존 unified native(이미 월드 좌표인 ray 병합 뒤 공통 AR/Distance, HP 미연결)는 별도 실패 진단으로 보존했다.
5. 결합 무작위 정확도는 실제 4→10센서에서 AR OFF/ON×post4조건이다. 같은 capture key의 canonical world rays를 독립 RGL graph로 trace한 뒤 같은 CPU helper를 적용한 reference와 비교한다. 이는 통합 metadata/좌표/키·단계 연결 검증이며 운영 independent CPU adapter 구현 완료나 모든 물리 모델의 독립 구현 증명이 아니다. API 자체 수식은 앞의 실제 native 비교가 별도로 뒷받침한다.
6. AR sigma H/V A=.1deg/B=3deg/C=10deg/Off0, 3/3/3/1. post H/V sigma .05/.15/.35deg, mean .01deg, D mean .005m/base .01/.03/.08m/rise .002m/m. 합성 진단 profile이다. FIRST, 원래360°×34°의1224rays/sensor, .1–100m다. Angular-ray는 표면 교차/가림을 바꾸고, HP/D는 이미 선택된 hit를 이동한다. zero 대비 변위는 의도된 모델 효과이며 재현 오류와 구분한다.

## 트러블슈팅

- 최초 build에서 기존 namespace의 Sigma를 지역 변수로 가려 MSVC C4459가 발생했다. MatrixRaySigma로 바꾸고 Editor 재빌드했다.
- native Scene graph의 entity 진단 field를 뒤쪽 yield에만 요청해 최초 NativeGeometry 실행 -01이 `requires ENTITY_ID_I32`로 실패했다. upstream yield에도 선택적으로 전달하도록 test graph의 CaptureEntity 옵션을 추가했다. 기본은false여서 기존 test field 계약을 유지한다. -02가 통과했고 실패 raw도 보존했다.
- NativeGeometry -02 후 결합 정확도용 원래 ray angle raw 저장만 추가했다. NativeGeometry 알고리즘 prefix와 direct NativeParity CPP의 실제 시험 source hash가 그대로임을 accuracy-source-audit.json에 대조했다.
- 성능 8조건 첫 시도 `noise-ray-matrix-keep-20261030-01`은 10초 GPU 유휴 게이트에서 utilisation95–98%로 막혔다. performance UE를 실행하지 않았다. 다른 프로세스를 종료하지 않았으며 사용자가 GPU 작업 종료 후 알려주기로 했다. 아래 API/정확도에는 시간 성능 판정이 포함되지 않는다.

## 자동화 테스트 결과

Editor 최종 build와 Game build passed. UE5.8.3 Win64 / Ryzen7 8845HS / RTX4070 Laptop / CUDA12.8 / OptiX7.2 / RGL0.21 / ROS2 Jazzy FastDDS domain42다. 상세 source/map/DLL/environment는 각 manifest를 따른다.

| 실행 ID | 명령/범위 | 결과 |
|---|---|---|
| noise-native-parity-20261030-02 | Run-RGLHitpointRuntime.ps1 -Mode regression -Filter RGL.Noise.NativeParity | 3/3 passed, warning0; point API geometry/distribution/policy |
| noise-combined-native-geometry-20261030-02 | -Mode regression -Filter RGL.Noise.RayCombined.NativeGeometry | 1/1 passed, warning0; actual Scene native proper graph/CPU 및 legacy 진단 |
| noise-combined-accuracy-20261030-01 | -Mode functional -Filter RGL.Noise.RayCombined.Accuracy | 1/1 passed, warning0; actual4/10, 32 phase 원본 ROS 수신 passed |
| noise-ray-matrix-regression-20261030-01 | -Mode regression | 기존 실행모드/Noise 6/6 passed, warning0 |

### 1. 정상 API 기하 재현

- direct point API 36조건(3 pose×4 stage 조합×3거리): 최대 XYZ 0.098888mm, 거리 0.020862mm로 기존1mm 기준 통과. 최대 pose 크기는 약374m다.
- actual Scene native proper graph vs unified CPU: 대응점 92,760, hit mismatch0. XYZ median 0.003612mm, p95 0.017481mm, RMSE 0.013378mm, max 0.505661mm. 거리 max 0.495911mm. sigma0에서의 수치/축/원점/단계 재현 검사다.
- 실제 legacy unified 진단: XYZ median 0.580276m, p95 5.017314m, RMSE 3.243864m, max 59.298088m. legacy에만 있는 ray 19개가 관측됐다. 원점/축·공통설정·HP 미연결이 섞인 **구성 차이**이며 API 일반 결함이나 평상시 모든 스캔의 오차로 확대하지 않는다. 최대값은 경계에서 다른 표면을 맞는 outlier를 포함한다.

### 2. 분포 재현

216개 평가 단위 N10000씩, 3반복. native 평균 bias 최대 0.022916sigma / std 상대오차 1.778663%, CPU 0.025746sigma / 1.819225%로 각각 기존 mean.05sigma/std5% 기준을 통과했다. Distance slot-pair abs(r) 최대 0.018963로.05 이하.

native와CPU의 이번 경험분포 사이 std 상대차 최대 2.916457%, 평균 차 최대 0.038874sigma, KS 최대 0.025900다. 다른 난수 실현의 유한 표본 차이이며 이를 고정 알고리즘 편향이나 bitwise 복제 정도로 해석하지 않는다. native 음수 출력 34,966개 / CPU 35,262개를 포함했고 signed 기하 max error 6.32516567123e-06m다.

### 3. 경계 정책 차이 — 정상 parity에서 제외

| 입력 | pinned native 관측 | 현재 CPU 정책 |
|---|---|---|
| XYZ=0, distance=0, D mean=.01m | distance=.01m, XYZ 비유한 | exact bypass: XYZ=0/distance=0 |
| XYZ norm=2m, distance=1m, D mean=.1m | XYZ norm≈2.1m, distance≈1.1m | 기하 기준으로 XYZ norm≈2.1m, distance≈2.1m |
| XYZ norm=.02m, distance=-.02m, D mean=.01m | finite XYZ와 signed 필드 갱신 | 입력 오류 false, 입력 보존 |
| 불일치 XYZ norm=2m/distance=1m, angular mean/std=0 | norm으로 distance2m 재계산 | all-zero exact identity, distance1m 보존 |

즉 정상 양수/일관된 field domain의 모델 재현은 검증됐지만 API의 모든 입력 정책·FP/RNG 내부 상태를 그대로 복사한 구현은 아니다. CPU invalid/zero/signed 정책은 기존 공통 계약을 유지했다.

### 4. Angular-ray 결합 실제 출력

같은 키·원래 ray·canonical 입력을 맞춘 독립 trace+CPU reference와 통합 출력 2,875,372점을 비교해 XYZ/distance max0m, precompact ray pose max0을 확인했다. 원래 ray key 330,480(Off 포함)를 raw에 보존했으며 활성54개 각도 평가 단위는 반복/센서/축마다11016개다. 원래 각도 std 상대오차 최대 2.766780%, 평균 bias 최대 0.024703sigma로 기존 기준을 통과했다. Off는 deterministic zero로 별도 검사했다.

아래는 **무노이즈와 같은 ray가 양쪽에서 hit인 점**의 XYZ 변위다. 3반복·그룹3센서를 집계한 진단 수치이며 물리 모델의 의도된 효과다. AR ON/OFF case는 서로 다른 live capture sequence를 사용하므로 post 조합 간 미세한 차이를 post가 hit를 바꾼 효과로 주장하지 않는다. 같은 key reference 비교로 post의 hit 보존을 별도 확인했다.

| AR | post | group / ray sigma | XYZ median m | XYZ p95 m | XYZ RMSE m | zero hit 손실 % | 다른 entity % (shared) |
|---|---|---|---:|---:|---:|---:|---:|
| 0 | OFF | A / 0.1deg | 0.000000 | 0.000000 | 0.000000 | 0.000000 | 0.000000 |
| 0 | OFF | B / 3deg | 0.000000 | 0.000000 | 0.000000 | 0.000000 | 0.000000 |
| 0 | OFF | C / 10deg | 0.000000 | 0.000000 | 0.000000 | 0.000000 | 0.000000 |
| 0 | HP+D | A / 0.1deg | 0.034678 | 0.135986 | 0.066817 | 0.000000 | 0.000000 |
| 0 | HP+D | B / 3deg | 0.061132 | 0.197350 | 0.100068 | 0.000000 | 0.000000 |
| 0 | HP+D | C / 10deg | 0.127862 | 0.388970 | 0.203861 | 0.000000 | 0.000000 |
| 1 | OFF | A / 0.1deg | 0.025160 | 0.271739 | 0.899546 | 0.020297 | 3.136019 |
| 1 | OFF | B / 3deg | 0.765816 | 8.782237 | 5.108542 | 0.500788 | 26.629329 |
| 1 | OFF | C / 10deg | 2.963187 | 20.476502 | 10.601073 | 1.613863 | 50.530760 |
| 1 | HP+D | A / 0.1deg | 0.049642 | 0.305079 | 0.873522 | 0.017092 | 3.144466 |
| 1 | HP+D | B / 3deg | 0.758658 | 8.742958 | 5.086327 | 0.502919 | 26.697366 |
| 1 | HP+D | C / 10deg | 2.970942 | 21.381303 | 10.770145 | 1.581989 | 50.449624 |

Entity IDs는 Scene subsystem이 실제 native entity에 지정한 ID다. HP/D는 후보를 재교차하지 않으므로 entity/합성 hit 집합을 만들지 않는다. AR가 동일 ray에 대해 다른 표면/가림 결과를 얻는 현상을 수치 오차와 혼동하지 않는다. 큰3°/10° sigma는 합성 진단값이며 실센서 정확도로 일반화하지 않는다.

결합 변위 log 그림에서 실제0은 표시를 위해1e-7m floor에 놓았다. raw와 표의 zero는 정확히0이다.

원시 명령은 각 `run-tests.cmd`에 보존한다. 분석 명령은 `Analyze-RGLNativeNoiseParity.py --raw ...noise-native-parity-20261030-02 --output .../native-analysis`와 `Analyze-RGLRayCombinedAccuracy.py --raw ...noise-combined-accuracy-20261030-01 --output .../combined-analysis-v2`다.

[API 분석 JSON](../../../../Artifacts/NoiseRuntime/noise-api-ray-20261030-01/native-analysis/analysis.json), [분포 그림](../../../../Artifacts/NoiseRuntime/noise-api-ray-20261030-01/native-analysis/native-cpu-distributions.png), [결합 정확도 JSON](../../../../Artifacts/NoiseRuntime/noise-api-ray-20261030-01/combined-analysis-v2/analysis.json), [결합 변위 그림](../../../../Artifacts/NoiseRuntime/noise-api-ray-20261030-01/combined-analysis-v2/combined-accuracy.png), [source 감사](../../../../Artifacts/NoiseRuntime/noise-api-ray-20261030-01/accuracy-source-audit.json).

## 커밋 확정 근거

이 stage는 API 모델/정확도/통합 재매핑 분석에 한정해 검증 완료다. 성능 stage, 운영 independent CPU 후처리, 실제 dual return/sample/return 역할, custom nonzero local ray origin, native API 동등 입력 성능, 전체 Noise/실센서 Sim-to-Real 완료를 의미하지 않는다. 다른 작업 변경과 미완료 단계 상태를 보존하며 구현 커밋 게이트는 별도로 확인한다. native bitwise RNG 일치나 GPU 완료 시간을 자동화 wall time으로 추정하지 않는다.
