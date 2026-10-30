# N-AR-01 구현 기록

- 모듈: Noise / Angular-ray 프로토타입
- 단계: N-AR-01, [검증] (전체 Noise/운영 adapter 완료 아님)
- 작업 branch/worktree: main / C:/Users/user/Desktop/GP
- 기준 commit: 62ba44cc5a39efca3f8029a0bf37dfac56c6006a + 실행 manifest sourceHashes의 미커밋 소스
- 기록일: 2026-10-25 (Asia/Seoul)
- 실행 ID: `angular-ray-20261025-final-01`
- 원시 결과: [실행 폴더](../../../../Artifacts/NoisePrototype/angular-ray-20261025-final-01/)
- 후속 시각 자료: [실제 PIE/RViz2 GIF 기록](N-AR-01-visual.md). 아래 최초 실행의 “RViz2 UI 미실행”은 그 실행에만 해당하며 후속 실행에서 실제 UI를 캡처했다.
- 통합 시각 자료: [4센서 극단적 설정·단일 raytrace·PIE/RViz GIF 기록](N-AR-01-unified-visual.md). 이종profile 진단과 통합CPU 보존·원시각도·I-C/U-C 대응을 보충하며 운영 adapter/성능 완료는 포함하지 않는다.
- 비영 pose·실제 씬: [10센서 위치·자세·StreetCanyon 검증](N-AR-01-posed-scenes.md). 수치 snapshot 경계와 실패 보존, 개별/통합CPU·native분포·원점·실제시각화를 보충한다.

## 핵심 개념과 설계

목적은 사용자가 요청한 **raytrace 이전 광선 각 노이즈 프로토타입**이다. 세 모델 전체 N-02를 임의로 완료 처리하지 않고 독립적인 작은 단계 N-AR-01로 순수 계산·실제 GPU 교차·PIE/외부 ROS 수신 범위를 기록한다. 기존 N-01/N-02~N-06의 전체 계약·운영 연결·성능 완료 조건은 그대로 남긴다. 단일 순차 작업이므로 GP-PARALLEL-1에 따라 main에서 작업했으며 worktree/다른 모듈은 변경하지 않았다.

설계 근거:

- [Noise 01](../01_noise_research-plan.md), [Noise 02](../02_noise_core-concepts.md)와 [통합 계획 §3.6](../04_noise_integrated-implementation-plan.md#36-각도-노이즈의-rgl-축-회전-재현--a-방식-계획-설계-결정-확정-구현-전).
- [공통 구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md) §2.1·4.1, [실험 프로토콜](../../../EXPERIMENT_PROTOCOL.md) §2.5·7.2~7.5·7.7.
- bundled `rgl/api/core.h`, 로컬 RGL `src/gpu/gaussianNoiseKernels.cu`, `src/math/Mat3x4f.hpp` 정적 대조(2026-10-25). 현재 DLL의 실행 회귀는 별도로 수행했으며 로컬 checkout와 binary가 동일 소스로 빌드되었다고 가정하지 않는다. DLL SHA-256은 manifest에 보존했다.

적용 stage는 sensor-local rigid pose → Angular-ray → sensor body/world transform → native raytrace → compact 순서다. API는 `FRGLNoisePreprocessor::ApplyAngularRay(FTransform&, Settings, Key, OutSample)`다. 전체 pose의 rotation과 translation(cm)을 회전하므로 방향만 재구축해서 roll을 잃지 않는다. `Q=Quat(X,-v)*Quat(Y,h)=C^-1 Rx(v) Ry(h) C`, C=diag(1,-1,1)다. 내부 offset은 m로 회전 후 cm로 반환한다. 센서 body pose는 변경하지 않는다. disabled/all-zero는 정확히 bypass한다. 활성 invalid key·negative/nonfinite sigma·nonfinite pose·nonrigid scale은 false와 입력 무변경으로 거부한다. 설정 기본값·INI·Content·native binary는 바꾸지 않았다.

키는 명시적 `uint64 ExperimentSeed + FGuid 전체128bit + uint64 CaptureSequence + int32 LocalRayIndex + sample=0 + angular-ray ModelTag + AxisTag(H/V)`다. v1 little-endian 정수 직렬화→FNV-1a64→축별 SplitMix64→open uniform→Box–Muller를 사용한다. worker는 값 복사만 처리한다. 관리용 SensorId/actor 이름/배열 offset/thread schedule을 난수에 넣지 않는다. prototype의 GUID/sequence는 fixture 상수이며 자동 생성·저장/World 발급 구현을 뜻하지 않는다. golden vector(Win64 UE5.8)와 모든 GUID word·64비트 상위 bit 변경/Worker 동일 입력 재생을 검사한다.

검증 조건:

| 조건 | 실제 경로와 판정 |
|---|---|
| 순수 identity/축/키/invalid | quaternion 전체 축·offset reference, 길이 보존, zero exact identity, 비영 mean/sigma=0, clamp 없음, 거부 시 무변경 |
| CPU 분포 | 센서 10×H/V×고정 seed 104729/130363/155921, 평가 단위당 N=10,000. mean=.015*(sensor-4)°, sigmaH=.05+.01*sensor°, sigmaV=.08+.02*sensor°. 원래 ray별 주입각 수집 |
| native 분포 | 같은 mean/sigma, 다른 축은 zero로 고정한 식별 가능 단축 native graph. H input +X, V input +Z, compact 전 ray pose 전체 회수; miss를 제외하지 않음. 3 fresh graph 반복, native seed 제어 없음 |
| deterministic native/CPU | H-only, V-only, H→V; 비영 local 회전, 원점/이동·회전된 센서 body 3개. XYZ norm·distance 오차 각각 <=.001m |
| I-Z/U-Z, I-C/U-C fixture | 10 sensor×64ray, sensor 순서 역순, 센서당 miss 5개·hit59개, 총 hit590개. RAY_IDX+capture sidecar로 귀속하며 count/ID exact와 XYZ·distance <=1mm |
| 경계 | 무노이즈 ray hit에서 결정론적 사전 회전 후 실제 miss로 바뀜. hitpoint 후처리로 대체하지 않음 |
| native 중복 방지 | CPU graph에는 native angular node를 만들지 않음. Divergence=0/0, FIRST, default intensity100/alpha.1은 native API 유지. Angular-hitpoint·Distance는 단독 모델 검증을 위해 zero effect |
| ROS 외부 수신 | `/rgl/noise_prototype/sensor_00..09/points`, frame map, 각3개 이상, count59, field/byte/finite/시간 비감소, `(topic sensor,ray_idx)`를 GPU raw와 대응해 XYZ norm·distance <=1mm |

Native 확률 표본과 CPU의 bitwise 일치는 요구하지 않는다. Native와 CPU 각각 설정 mean/sigma 기준을 평가한다. I-C/U-C는 **테스트가 구성한 RGL graph**의 대응이며 운영 `URGLUnifiedLidarSubsystem` adapter 완료를 의미하지 않는다.

## 트러블슈팅

1. UBA가 샌드박스에서 `C:/ProgramData/Epic/UnrealBuildAccelerator`에 쓰지 못해 빌드가 진행되지 않았다. 중단 후 `-NoUBA -UBARootDir=C:/Users/user/Desktop/GP/Intermediate/NoisePrototypeUBA`를 사용했다. UE5.8은 NoUBA에도 executor를 생성하므로 RootDir 지정이 필요했다. 사용자 전역 설정은 변경하지 않았다.
2. UE `TNumericLimits`에는 Infinity/QuietNaN 멤버가 없어 첫 실제 compile에서 실패했다. invalid-input fixture에 표준 `std::numeric_limits`를 사용해 수정했다.
3. ROS 기본 로그 경로 쓰기 제한을 실행별 `ROS_LOG_DIR`로 해결했다. Unreal GPU/PIE 실제 실행은 샌드박스 밖 권한으로 수행했다. 프로젝트 `Enter-ROS2Environment-Inner.cmd`가 Jazzy/Pixi/CUDA/domain/RMW 환경의 단일 원본이다.
4. PowerShell5가 native stderr의 비치명 Connext 경고를 오류로 처리했다. 실행기는 `Start-Process -Wait` 및 분리된 stdout/stderr를 사용하고 실제 Automation JSON·subscriber receipt·프로세스 종료 코드를 판정한다. 사용하는 DDS는 Fast DDS다.
5. 처음 PIE에서 yield 뒤 format이 요구하는 intensity field가 전달되지 않아 실패했다. yield에 native intensity를 포함했다. 최종 외부 검증에는 distance/ray_idx도 출력해 topic 간 오귀속을 배열 순서 없이 검사했다.

실패한 시도 raw는 `Artifacts/NoisePrototype/angular-ray-20261025-validation-01..04`와 빌드 기록 폴더에 보존했다. validation-04는 물리 테스트/ROS가 통과했지만 실행기의 null exit code 처리 때문에 wrapper exit1이었으며 최종 실행의 exit0으로 재검증했다. 실패 기록을 성공 기록으로 덮어쓰지 않았다.

## 자동화 테스트 결과

환경: Windows11 Win64, UE5.8, MSVC14.44.35229, CUDA12.8, OptiX7.2(프로젝트 고정 계약), RGL0.21.0, RTX4070 Laptop GPU / driver596.36, ROS2 Jazzy/Fast DDS/domain42. `NullRHI`에서 CUDA 교차를 수행했다. Automation report의 AMD780M 표시는 렌더 adapter 정보이며 CUDA GPU 식별은 manifest의 nvidia-smi를 사용한다.

재현 명령(프로젝트 root, 원시 폴더는 항상 새 RunId):

```powershell
& 'C:/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/Build.bat' GPEditor Win64 Development -Project='C:/Users/user/Desktop/GP/GP.uproject' -WaitMutex -NoHotReloadFromIDE -NoUBA -UBARootDir=C:/Users/user/Desktop/GP/Intermediate/NoisePrototypeUBA
& 'C:/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/Build.bat' GP Win64 Development -Project='C:/Users/user/Desktop/GP/GP.uproject' -WaitMutex -NoHotReloadFromIDE -NoUBA -UBARootDir=C:/Users/user/Desktop/GP/Intermediate/NoisePrototypeUBA
powershell -NoProfile -ExecutionPolicy Bypass -File Scripts/Run-RGLAngularRayPrototype.ps1 -RunId angular-ray-20261025-final-01 -Filter RGL.
python -B Docs/PhysicalModels/noise/tools/analyze_angular_ray_prototype.py Artifacts/NoisePrototype/angular-ray-20261025-final-01
```

동일 RunId를 재사용하면 실행기가 거부한다. 위 최종 ID는 이미 실행했으므로 재실행 시 새 ID를 사용한다. 분포 원시/분석 파일도 overwrite하지 않는다. 기본 filter는 RGL.Noise.AngularRay이고 `-Filter RGL.`은 기존 FPS를 포함한 전체8개다. UE는 `UnrealEditor-Cmd -NullRHI -unattended -NoSound`, transient 빈 map의 실제 PIE로 실행한다. RViz2 UI를 실행하지 않았으며 외부 subscriber의 정량 수신 기록으로 연결을 확인했다.

| 검사 | 결과 | 실제 근거 |
|---|---|---|
| Editor Development | passed | `Artifacts/NoisePrototype/20261025-angular-ray-01/editor-build-final.log` |
| Game Development | passed | 같은 폴더 `game-build-final.log` |
| RGL.Noise.AngularRay.Contract | passed | 최종 `automation/index.json`, worker/golden/identity/축/invalid |
| RGL.Noise.AngularRay.Distribution | passed | `injected-angles.csv`, `distribution-summary.csv`, 60 cells·600,000 scalar angles |
| RGL.Noise.AngularRay.HeadlessPIE | passed | native60 cells·600,000 scalar angles, deterministic9cases, 경계·개별/batch·15초 publication |
| 전체 RGL.* | passed | 8 succeeded, 0 failed, 0 notRun; runner/process exit0 |
| 외부 PointCloud2 | passed | `ros2/receipt.json`, 10 topics·각3개 이상, 59points/topic/message, metadata/XYZ/distance 대응 |
| 원시 CSV 재집계 | passed | `analysis.json`; Welford로 다시 계산한 값과 Unreal summary 일치 |

최대 평균 오차는 설정 sigma 단위로 CPU **0.02690686**, native **0.02319330**(기준 <=.05); 최대 표준편차 상대오차는 CPU **2.707001%**, native **2.006916%**(기준 <=5%)다. CPU raw 300,000개 ray에 축2개가 있으며 자손/리턴/재생을 N에 중복 포함하지 않는다. Native는 축별 별도 graph로 600,000각을 수집했다. 통계 수집에는 timing warmup을 적용하지 않았으며 정적 replay publication도 latency/performance 창으로 쓰지 않았다. FPS 회귀 수치를 Noise API/CPU latency +10% 또는 렌더링 FPS 결과로 보고하지 않는다.

문서/도구 검사는 별도다. Noise progress JSON 검사·도구15개·중앙 model3개·문서 링크·`git diff --check`를 통과했다. 기존 Noise viewer 시험이 Markdown fragment를 파일명으로 취급하고 stage를7개로 고정하던 부분을 실제 링크 의미와 추가 N-AR-01을 반영하도록 수정했다. 최종 `verification.json`에 검사 출력·분석 도구 hash와 실행 manifest의 sourceHashes가 현재 source와 모두 일치함을 보존했다. 이 검사는 위 Unreal/GPU/ROS 실행을 대신하지 않는다.

## 커밋 확정 근거

이 작업에서는 커밋하지 않았다. 단계 범위의 source/test·기록·progress 연결을 준비했으며 실제 빌드/물리/통합/ROS 검사 통과만 N-AR-01에 반영한다. 문서·하네스 검사를 물리 검증 대신 사용하지 않았다. 커밋할 경우 해당 stage 기록·progress 및 실제 변경만 함께 stage해야 한다. 작업 시작부터 존재한 사용자 변경과 미추적 자료를 일괄 stage하지 않는다.

남은 한계: Angular-hitpoint·Distance, 운영 B 관리자/전체 registry·영속 GUID·요청 sequence/busy-drop, snapshot/FeaturePath 선택 플래그·worker 통합, 기존 U-native 원점 진단/수정, dual-return과 Divergence 활성 후보 계약, 비영 local offset의 native 거리 원점, API/CPU latency/drop·10초 예열/30~60초·두 World 운용의3반복 성능 실험이다. Native source commit/DLL 빌드 일치와 실센서 calibration/Sim-to-Real도 검증하지 않았다. 이 단계는 위 항목이나 N-01~N-06을 완료로 승격하지 않는다.
