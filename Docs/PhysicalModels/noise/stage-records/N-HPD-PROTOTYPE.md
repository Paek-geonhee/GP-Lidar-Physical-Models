# N-HPD-PROTOTYPE 구현 기록

- 모듈: `noise`
- 단계: `N-HPD-PROTOTYPE` — Hitpoint Angular·Distance 순수 CPU 계산 및 offscreen PIE/ROS 시각 확인 범위
- 작업 branch/worktree: `main / C:/Users/user/Desktop/GP`
- 기준 commit: 작업 시작 당시 `main` HEAD (원시 실행 manifest의 Git 정보 참조)
- 기록일: `2026-10-27`
- 실행 ID: `manual-run`
- 범위 상태: `[구현]`; N-02 전체 완료가 아니다.

## 핵심 개념과 설계

- 근거는 [`01_noise_research-plan.md`](../01_noise_research-plan.md), [`02_noise_core-concepts.md`](../02_noise_core-concepts.md) §4.2–4.3, [`04_noise_integrated-implementation-plan.md`](../04_noise_integrated-implementation-plan.md) §3.2 및 N-02다.
- `FRGLHitNoiseKey`는 ExperimentSeed, StableSensorId GUID, CaptureSequence, LocalRayIndex, DivergenceSampleIndex, ReturnOccurrence로 구성하며 모델 종류와 축 tag를 독립 난수 stream에 넣는다. `FRGLPhysicalHit` 값만 입력으로 받아 UObject/graph/worker state에는 접근하지 않는다.
- Angular-hitpoint는 raytrace 후, compact된 hit를 센서-local 원점 기준으로 회전한다. UE cm 위치를 내부 m로 바꾸고 RGL-Y→UE 축 변환과 동등한 `Q=C^-1 Rx(v) Ry(h) C` 적용 뒤 Position, Direction, positive DistanceMeters를 함께 갱신한다. 표면 재교차를 만들지 않는다.
- Distance는 hitpoint 처리 뒤의 radial 방향과 geometric range를 기준으로 `sigma=base+rise*d`, `d_out=d+mean+sigma*z`를 적용한다. XYZ와 signed `DistanceMeters`를 동기화하고 음수를 clamp/drop/abs 하지 않는다.
- 독립 offscreen fixture는 transient PIE World에 x=20 m RGL/Unreal plane과 561 rays를 만들고 실제 first-return hit 363개를 받아 zero/hitpoint/distance/combined 네 조건을 캡처했다. 시각용 파라미터는 H mean .05°, H sigma .35°, V sigma .25°, Distance mean .08 m, base sigma .03 m, rise .004 m/m이다. 센서 calibration 값이 아니다.

## 트러블슈팅

- 최초 UnrealEditor-Cmd 실행은 sandbox 제한으로 automation report를 만들지 못했다. 권한 승인된 workspace test 실행으로 같은 명령을 재실행해 RGL/CUDA raytrace 및 PIE가 실행되는 것을 확인했다.
- PIE automation은 PointCloud2 수신 확인까지 유지되도록 설계되어 capture-complete marker에서 종료한다. 별도 subscriber 검증 후 marker를 생성해 PIE를 정상 종료시켰다.
- RViz2는 4개 config로 실행됐고 각 로그에 OpenGL 4.6 초기화가 있다. 다만 작업 중 사용자 인터럽트로 컴퓨터 UI 사용을 멈췄으므로 실제 RViz viewport의 창 캡처/육안 QA는 완료하지 못했다. PIE render-target 이미지 네 장은 별도로 생성해 확인했다.
- 남은 한계: 분포 표본 수·3회 반복, 10센서, production/async adapter, native 대 CPU A/B, 성능, RViz viewport 이미지 검증은 본 프로토타입 범위 밖/보류다.

## 자동화 테스트 결과

환경: UE 5.8.3 Win64, RGL 0.21.0 (`d615cd52fcf34bbe14a300375296d55fc9455c1e`), CUDA 12.8, OptiX 7.2, Windows 11 25H2, RTX 4070 Laptop GPU driver 596.36, ROS 2 Jazzy / `rmw_fastrtps_cpp` / domain 42.

| ID | 명령/검사 | 결과 | 근거 |
|---|---|---|---|
| N-HPD-BUILD | `Build.bat GPEditor Win64 Development -Project=GP.uproject -NoHotReloadFromIDE -NoUBA` | passed | compile output: `Succeeded`, 2026-10-27 |
| N-HPD-UT | `UnrealEditor-Cmd.exe GP.uproject -NullRHI -ExecCmds="Automation RunTests RGL.Noise.HitpointDistance" -TestExit="Automation Test Queue Empty"` | passed: 2/2 | `Artifacts/NoiseVisuals/manual-run/unit-automation/index.json` |
| N-HPD-PIE | `UnrealEditor-Cmd.exe GP.uproject -RenderOffscreen -d3d12 -ExecCmds="Automation RunTests RGL.Noise.HitpointDistance.VisualPIE"` | passed: 1/1 | `Artifacts/NoiseVisuals/manual-run/automation/index.json`; 363 hits; four PIE PNG and four CSV |
| N-HPD-ROS | `Check-RGLHitpointDistanceLive.py --raw Artifacts/NoiseVisuals/manual-run` in prepared Jazzy environment | passed: 4 topics × 5 messages; 0 errors | `live-pcd-check.json`, `subscriber-ready.json`; exact ray-index set and XYZ/distance correspondence tolerance 2e-5 m |
| N-HPD-RVIZ | launch four `rviz2 -d <mode>.rviz` processes | partial: process startup/OpenGL 4.6 logged; UI image not captured | `*-rviz-manual.stderr.log`; RViz viewport visual check is blocked |
| N-HPD-PY | `python -m py_compile Scripts/Check-RGLHitpointDistanceLive.py`; PowerShell Parser.ParseFile runner | passed | syntax checks; no edits to user data |

PIE capture manifest, conditions, code hashes, source CSV/PNG, RGL log and live subscriber receipt are under [`Artifacts/NoiseVisuals/manual-run`](../../../Artifacts/NoiseVisuals/manual-run/). The inspection demonstrates application only; it is not a distribution, performance, full-module, or Sim-to-Real verdict.

## 커밋 확정 근거

- 커밋하지 않았다. Existing worktree changes are extensive, this prototype is partial, and the required N-02 completion gate is not satisfied. The stage remains `[구현]`; `progress.json` records the narrow prototype separately from full N-02.
- This record preserves the passed test evidence and the RViz viewport limitation. Full N-02 requires the planned statistics and remaining tests; later integration also requires main adapter handoff and lifecycle/10-sensor A/B evidence.

## 2026-10-30 Distance 3경로 live visualization 추가 기록

- 실행 ID: `hpd-threecase-20261030-04`
- 범위 상태: `[검증] Distance 시각·수신 토폴로지 한정`; Noise N-02 전체 및 본 프로토타입 stage 완료가 아니다.

### 핵심 개념과 설계

- 공통 규약에 따라 동일한 Distance 하위 모델을 세 실행 경로로 나눴다: 센서별 독립 graph + RGL Distance API, 단일 통합 graph + 공통 RGL Distance API, 단일 noise-free 통합 raytrace + 센서별 CPU Distance 후처리.
- 4개 논리 센서는 같은 위치·ray grid(센서별 561 rays)를 사용해 topology와 sigma 보존만 시각적으로 비교한다. 센서별 σ는 0/.02/.2/.8 m, 공통 native 진단은 모든 센서 σ=.1 m다. 각 경로에서 363 hit가 유지됐다.
- `RGL_FIELD_RAY_IDX_U32`와 고정 sidecar 순열로 batch 결과를 원 센서/local ray에 재매핑했다. ROS topic 이름은 유효한 underscore 구간을 사용한다. publisher graph는 테스트 동안 살아 있도록 두어 DDS endpoint discovery 전에 파괴되지 않게 했다.
- [정정 2026-10-30] 고정 헤더 선언 및 DLL export에 native Angular-hitpoint API가 있다. 해당 하네스에 아직 연결하지 않아 Angular-hitpoint 3경로 비교를 실행하지 않았다. Distance 비교가 Angular-hitpoint API equivalence를 증명하지 않는다.

### 트러블슈팅

- 첫 checker 실행은 ROS topic segment의 hyphen 때문에 구독을 만들지 못했다. mode ID를 underscore로 바꾸고 재빌드했다.
- 두 번째 실행은 프레임마다 publisher graph를 만들고 파괴해 ROS graph에서 publisher count가 0으로 남았다. persistent publisher graph로 수정한 후 12 topic 각각 publisher/subscriber discovery와 수신을 확인했다.
- `ProgramData` UBA 저장 경로가 sandbox에서 거부되어 프로젝트 전용 `Artifacts/NoiseVisuals/.uba-cache`를 지정했다. Editor 빌드가 성공했다.
- RViz 실제 창 3개는 CUA로 열고 시각 점군을 확인했으나, CUA가 화면을 로컬 파일로 export하지 않았다. 따라서 GIF/PNG는 PIE render-target을 합성한 보조 자료이고 RViz 창 캡처로 기록하지 않았다. [RViz 캡처 메타데이터](../../../Artifacts/NoiseVisuals/hpd-threecase-20261030-04/rviz-capture.json).

### 자동화 테스트 결과

| 검사 | 결과 | 근거 |
|---|---|---|
| GPEditor Win64 Development build | passed | 실행 로그 `Result: Succeeded`; `-NoUBA -UBARootDir=Artifacts/NoiseVisuals/.uba-cache` |
| `RGL.Noise.HitpointDistance.ThreeCaseVisual` | passed 1/1 | `automation/index.json`; 54 capture frames 기록 |
| 3경로 offscreen PIE | passed: 각 4 sensors × 561 rays, sensor당 363 hit | `pie-*.png`, `three-case-points.csv`, `ready.txt` |
| direct ROS 2 receipt | passed: 12/12 topics × 5 messages; 모두 363 points | `live-pcd-check.json`; map frame, 필드·finite 값·local ray 고유성 검사 |
| RViz live window inspection | live 수신과 3창 점군 표시를 CUA에서 확인; 로컬 screenshot export 미완료 | `rviz-capture.json`; screenshotExported=false |
| 비교 매체 | 보조 PIE 이미지 triptych PNG/GIF 생성; RViz 캡처는 아님 | `distance-three-case-pie-comparison.png/.gif` |

### 판정과 남은 한계

- 이 실행은 거리 노이즈의 시각·ROS 수신 경로 검증이다. 평균/표준편차 tolerance, 최소 10,000 표본, 3 반복, 10센서 실제 씬, latency/performance, 운영 component/subsystem adapter를 검증하지 않았다.
- RViz의 raw screenshot, GIF frame refresh 검증, frame별 이미지 QA가 없어 `N-HPD-RVIZ-EXPORT`는 blocked다. 기존 N-HPD-RVIZ 및 full N-02 완료 상태를 승격하지 않는다.
- Angular-hitpoint native/API 비교는 현재 하네스에서 미구현이다(API 자체는 존재). 기존 CPU-vs-zero fixture는 해당 제한을 해소하지 않는다.
- 원시 자료와 manifest는 [`Artifacts/NoiseVisuals/hpd-threecase-20261030-04`](../../../Artifacts/NoiseVisuals/hpd-threecase-20261030-04/)에 보존했다. 커밋은 하지 않았다.

정정 근거: `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h:1140` 및 번들 `RobotecGPULidar.dll` PE export table의 `rgl_node_gaussian_noise_angular_hitpoint`. 과거 ready/manifest의 unavailable 문구는 당시 잘못 기록한 메타데이터로 보존하며 API 부재의 근거로 사용하지 않는다. 이는 정적 조사이며 새 native 실행/성능 시험은 아니다.
