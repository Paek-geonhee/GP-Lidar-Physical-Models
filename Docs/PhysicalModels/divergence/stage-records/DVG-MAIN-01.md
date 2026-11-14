# DVG-MAIN-01 공통 후보 실행 adapter

- 모듈: divergence
- 상태: [구현]. 세 방안의 FIRST 기능·원본 수신·전체 RViz live 검증 완료. 전체 물리 정확도·성능 완료 판정 없음.
- 작업: main / C:/Users/user/Desktop/GP
- 기준 HEAD: 5799fec392aa68b2347856de97f895a2a2f57ef5
- 기록일: 2026-11-01

## 핵심 개념과 설계

[연구 계획](../01_divergence_research-plan.md), [핵심 개념](../02_divergence_core-concepts.md), [S0 계약](../DVG-S0-interface-v1.md)을 소비하는 main 소유 공통 실행 경로다. 세 임시 worktree의 소유 모듈을 main으로 복사했으며 feature worktree가 공통 코드를 수정하지 않았다. 기존 main의 미커밋 Noise 구현을 보존한다.

- CPU Divergence를 독립 플래그로 선택한다. native trace의 발산은 0, 리턴은 FIRST로 중립화하고 각 실제 교차 후보를 원 ray별로 선택한다. Noise·Intensity의 선택은 별도다.
- 각 sample에 StableSensorId/관리 SensorId/capture/local ray/sample/round를 보존한다. dense readback도 RAY_IDX로 복원하며 누락·중복·범위 오류는 capture 실패다. native-reference의 활성 그룹은 center 포함 58 슬롯 전체가 필요하다.
- 수평/수직 각도는 전각 degree다. 공통 adapter의 현재 지원 범위는 양축 모두 0 또는 모두 양수이며 179도 미만이다. 이는 물리적인 허용 최대치라는 뜻이 아니다. sample cap은 원 ray당 4096, capture당 최대 2,000,000 explicit samples로 실패 경계를 둔다.
- GT에서 pose/config/LOD0 topology를 값으로 캡처한다. worker는 UObject를 읽지 않는다. 전체 query round 동안 process-global native mutex와 Scene 세대를 유지한다. topology 생성 실패로 native entity를 누락시키지 않는다. 그 entity를 맞힌 mesh-guided capture는 명시적으로 실패한다.
- mesh 방식은 **center-hit entity의 전체 cone에 겹치는 삼각형**을 BVH로 찾고, 겹친 polygon의 centroid를 target으로 만든다. anchor의 인접 연결 삼각형만 찾는 구현은 아니다. target mesh/세대/triangle/좌표와 실제 hit entity/XYZ를 구분해 raw에 남긴다. center miss의 주변 표적을 놓치며 index 순서·tessellation·cap에 편향될 수 있다. cap 채움은 실제 truncation 증거가 아니다.
- spacing은 참조 거리 평면의 cell 대각선 기준이다. 모든 인접 sample 간 실제 표면 간격의 상한을 보장하지 않는다. unresolved는 최종 batch 상태로 집계한다. 결과 기반 추가 query는 독립 실험 방식이며 query 수를 기록한다.
- 일반 선택은 실제 후보를 거리/세기로 안정 정렬하고 중복 sample을 발행하지 않는다. 둘째 후보가 없으면 둘째 리턴을 합성하지 않는다. **명시적 native-reference 비교 설정**인 `bDivergenceNativeCenterAxisOutput=true`에서는 source의 strict reducer/중복 slot과 중심축 XYZ 투영을 함께 보존한다. raw 실제 교차점은 투영하지 않는다.
- Strongest는 현재 query가 반환한 native intensity만 비교한다. Intensity 모델이나 S4의 물리 선택 규칙 확정을 의미하지 않는다.
- native angular-ray는 center query의 실제 noisy pose를 재사용해 확대하며 보조 ray에 다시 적용하지 않는다. CPU angular-ray는 기존 snapshot 전처리를 소비한다. 선택 후 native/CPU hitpoint·distance를 각 경로에서 한 번 적용한다. native 후처리 adapter는 센서 원점 상대 좌표를 사용한다.
- 후처리 원점은 native angular-ray 적용 후 `CenterPoses`의 실제 제출 원점을 사용한다. world-space native 각도 노이즈가 원점을 회전시키는 기존 통합 경로의 동작은 진단 기준선으로 보존하며, 이를 센서-local CPU Noise와 동등하다고 해석하지 않는다.
- ROS 기존 field는 유지한다. 진단용 world 출력은 실제 world 좌표와 map frame을 사용한다. sample/slot/target 메타데이터는 내부·raw에만 저장한다.

native 원리는 고정 commit `d615cd52fcf34bbe14a300375296d55fc9455c1e`의 `MultiReturn.hpp`, `optixPrograms.cu`, `nodeKernels.cu`, `NodesCore.hpp`를 대조했다. 19개×3개 링과 center=58개다. divergence=0에서도 native 내부의 58 슬롯 초기화/축약이 남으므로 CPU 명시 ray 확대가 GPU 비용을 없앤다고 가정하지 않는다.

## 트러블슈팅

- 첫 4센서 live 실행 `dvg1-moving4-live-20261101-01`은 PIE/ROS 12 topic 및 세 경로의 실제 RViz 8프레임·GIF/MP4 갱신 검사를 통과했다. 하지만 FIRST/Noise=0의 190,709쌍 비교에서 sensor0의 동일 왕복 pose 두 지점(frame13/27, ray346)에 intensity 불일치가 있었다. 최대 거리 오차 0.0002365m, XYZ 성분 0.000229m, intensity 차이 19.24473574다. 사전 intensity 허용치 0.01을 넘었으므로 전체 기능 비교 통과나 10센서 게이트로 승격하지 않는다. Off intensity는 exact 일치다. `functional-analysis.json`과 `intensity-investigation.json`을 보존했다.
- source는 float 각도·행렬 곱을 쓰는데 최초 CPU pattern은 double 각도와 제출 전 방향 정규화를 썼다. 면 경계에서 미소 방향 차이가 다른 face/normal을 고를 수 있어, native-reference를 float 각도 단계와 fused world-direction 계산으로 맞추고 제출 Z 방향의 추가 정규화를 제거했다. CPU/GPU 삼각함수·FMA가 bitwise 일치한다고 주장하지 않으며 같은 사전 허용치로 재검증한다.
- 수정 후 `dvg1-float-parity4-20261101-01`: 계약/통합 automation 5/5와 원본 ROS 12 topic 통과. FIRST/Noise=0 190,709쌍의 hit/key 대응이 exact이고 최대 거리 오차 0.0000229m, XYZ 성분 0.0001374m, intensity 0.0000496으로 **기존 사전 허용치**를 모두 통과했다. 실제 명령 궤적의 41 step 왕복과 경로 간 owner/sensor pose 일치도 통과했다. `functional-analysis.json`이 근거다. 이 결과는 비트 일치나 모든 표면/return/성능 검증이 아니다. 변경된 코드의 Editor/Game 재빌드도 `editor-float-parity.log` / `game-float-parity.log`에서 passed다.
- 캡처 API가 JPEG payload를 반환하는 경우를 확인했다. 첫 개별 route의 원본 확장자 불일치와 실패한 초기 인코딩은 그대로 보존하고 `encoded-v1`에 올바른 PNG/GIF/MP4를 별도 생성했다. 이후 캡처는 payload 형식에 맞는 확장자를 기록한다. 세 route의 RViz 전역 경고는 별도 TF tree 부재이며 원본 point의 frame은 map, 직접 map 좌표로 표시했다. 점군을 변환·relay하지 않았다.
- `dvg1-noise10-live-20261101-01`의 Unreal 보고서는 `state=Success, errors=0, succeededWithWarnings=1`인데 초기 runner가 `succeeded`만 확인해 false로 분류했다. 32개 warning은 모두 engine의 `https://www.google.com/generate_204` 연결 검사 timeout이다. 원래 runner-result는 보존하고 별도 review 기록으로 원본 Automation 상태와 warning 범위를 확인한다. runner는 이후 `succeededWithWarnings`도 원래 Unreal 성공 분류에 포함하되 warning 수를 별도 기록한다. 이는 수치 허용치나 assertion 실패를 무시하는 변경이 아니다.
- zero angle의 설정이 enabled일 때 사용하지 않는 supplemental cap까지 budget에 곱해 큰 zero 기준선을 잘못 거부하는 경계를 수정했다. zero/off는 원 ray당 1, native 고정 링은 cap이 더 커도 58, 나머지는 1+cap으로 상한을 계산한다. 36,000개 zero ray와 큰 native cap, 가변 cap·off 혼합의 순수 `RGL.Divergence.Main.SampleBudget` 계약 시험을 추가했다. 앞선 실행의 57 cap/Off profile에서는 상한 숫자가 바뀌지 않는다. 수정은 2번 GPU 세션 종료 후 순차 빌드하고 후속 공통 계약에서 검증한다.
- 후보와 선택된 내부 결과에 실행 당시 method 및 `zero`/`sensor-cpu` 경로 값을 직접 보존하고 snapshot과 다르면 capture를 실패시킨다. 이후 설정 변경으로 과거 후보의 경로를 추측하지 않는다. `samples.csv`에도 method/divergence_path를 추가한다. 이전 실행의 원본 CSV는 변경하지 않으며 각 실행의 source snapshot·manifest로 구분한다. 이 메타데이터 보강은 geometry/선택 수식이나 기존 ROS field를 바꾸지 않는다.
- native 후처리 bridge는 진입 당시 원점과 일치하고 distance=0인 입력을 보존하고 active index만 native에 제출·재매핑한다. 보정으로 새로 생긴 0/음수는 제거·clamp하지 않는다. native의 `point.normalized()*distanceError` 경계를 확인하고 실제 API의 deterministic mean으로 mixed zero/positive, corrected zero/negative를 검증하는 `NativePostZero`를 추가했다. native angular-hitpoint(비영) 뒤에 CPU Distance를 적용하는 순서가 아직 연결되지 않은 조합은 명시적으로 실패시킨다. 양쪽 CPU 또는 Distance native를 사용하는 대안을 제공하며 잘못된 순서로 조용히 처리하지 않는다. 이번 시각 profile의 HP는 off이고 minimum range는 0.01m라 앞선 profile 출력은 이 경계 변경의 영향을 받지 않는다.

- 정적 검토 3건의 주요 지적을 반영했다: topology 실패로 인한 Scene 누락 방지, proposal provenance, native/일반 리턴 정책 분리, native 58-slot completeness, fresh capture sequence 및 raw no-overwrite, 최종 spacing 진단 집계.
- 첫 Editor 빌드는 sandbox의 ProgramData UBA session 생성 거부가 반복되어 중단했다. 소스 컴파일 판정이 아니다. 프로젝트 설정을 바꾸지 않고 `-NoUBA`로 재시도한다.
- native dense query는 graph 구성·완료 대기·readback을 합쳐 계측한다. `TraceReadbackMs`를 순수 GPU kernel 시간으로 해석하지 않는다.
- `query_count`는 raytrace query batch 수이며 전체 CUDA kernel/graph 호출 수가 아니다. native angular-ray pose 획득은 현재 center query를 추가하고 native post-noise는 센서별 graph를 사용한다. publisher graph도 별도다. 이들의 batching·native Noise 호출 비용과 전체 latency는 후속 측정/최적화 대상으로 남아 있다.

## 자동화 테스트 결과

- Editor/Game 빌드: passed. `Artifacts/DivergenceRuntime/build-main-20261101-01/editor-final.log` / `game-build.log`. Editor 최종 재빌드 11.26초, Game 119.92초. 최초 namespace 충돌 수정 후 재빌드했으며 빌드를 물리 검증으로 해석하지 않는다.
- 1번 native-reference 계약: passed 3/3 (`dvg1-native-contract-20261101-01`, Pattern/Recovery/Reducer).
- main sidecar와 기존 공통 회귀: passed 4/4 (`dvg1-main-regression-20261101-01`, SidecarContract/StaticMeshRegistration/FiveSensorExecutionModes/ReturnModeCandidateSelection). 두 실행의 `automation/index.json`과 `runner-result.json`을 근거로 한다. native-reference 3개는 순수 계산 계약이며 GPU 물리 검증이 아니다.
- 4센서 실제 PIE 3경로, 원본 ROS checker, live RViz: 아래 실행별 범위에서 passed; 전체 물리 모듈 판정은 별도다.
- 현행 native-reference + native angular/distance Noise 결합: `dvg1-noise4-live-20261101-01` / `dvg1-noise10-live-20261101-01`에서 4→10 센서 실제 PIE의 3경로 FIRST 기능·원본 ROS(12→30 topic)·실제 RViz 세 route 각 8프레임, PNG/GIF/MP4 갱신·디코딩 QA, 41 step 왕복 pose 이력 통과. 10센서의 engine HTTP warning 분류는 `runner-review.json`에서 검토했다. native Noise 표본의 경로 간 수치 일치를 주장하지 않는다. Native angular-hitpoint의 비영 파라미터 및 CPU Noise와의 복합 조합은 이번 실행에서 검증하지 않았다.
- 10센서 확대: 세 방안과 3번의 두 모드 모두 아래 범위에서 passed. 별도 정확도 fixture, 예열/반복/World 전환 및 렌더링 성능: not_run.
- GPU/test session은 1→2→3 순서로 실행했고 매 선행 세션의 프로세스 종료 후 다음 세션을 시작했다.
- 1번 **현재 main FIRST 기능/live 세션**의 모든 실행·프로세스 종료 후 2번 계약 검증으로 순서를 이동했다. 이 세션 순서 완료와 기존 S1–S6의 전체 물리 정확도·성능 완료는 다르다. 후자 미실행을 성공으로 바꾸지 않는다.
- 2번 mesh-guided: `dvg2-contract-20261101-01` 1/1, `dvg2-noise4-live-20261101-01` / `dvg2-noise10-live-20261101-01`의 4→10 센서 3경로 FIRST 기능/12→30 topic/세 route 각 8프레임과 미디어 QA/왕복 pose 기록 통과. raw target mesh/generation/triangle/조준 위치와 실제 query 결과를 보존했다. sample coverage·thin target·tessellation bias 및 수치 정확도 향상은 이 기능 시험의 판정 범위가 아니다.
- 3번 spacing 공통 계약: `dvg3-contract-main-20261101-01` 3/3. 단일 query 생성 모드는 `dvg3-onepass-noise4-live-20261101-01` / `dvg3-onepass-noise10-live-20261101-01`, 결과 기반 추가 query 모드는 `dvg3-result-noise4-live-20261101-01` / `dvg3-result-noise10-live-20261101-01`에서 각각 4→10센서의 같은 기능·12→30 topic·세 route 각 8프레임·PNG/GIF/MP4 QA·41 step pose 검사를 통과했다. cap/unresolved는 raw에 유지하며 정밀도 목표를 달성했다고 해석하지 않는다.
- `dvg-main-final-regression-20261101-01`: main 계약 3개(NativePostZero/SampleBudget/SidecarContract), Scene 등록, Sensor 모드/return 회귀 합계 6/6. 마지막 결과 기반 10센서 실행도 그 바이너리에서 수행했다. 이 빌드 근거는 `editor-post-zero-final.log` / `game-post-zero-final.log`다.

### 최종 원점 보정의 별도 검증

`dvg3-result-noise10-live-20261101-01`의 첫 CPU frame을 실제 sample key로 대응한 진단에서, 기존 후처리가 각도 노이즈 전 원점을 쓰고 있음을 확인했다. 11,600쌍의 distance 변위 방향 잔차는 최대 0.000762497m였고 319쌍이 50µm를 넘었다. 실패 raw와 `post-origin-audit-before.json`을 보존했다. CPU 및 native 후처리 양쪽의 공통 원점 참조를 실제 `CenterPoses`로 수정했다. 이는 Noise 모델의 수식·설정이나 native DLL 변경이 아니다.

후속 진단은 `Scripts/Audit-RGLDivergencePostOrigin.py`의 `P_out = P_hit + (d_out-d_hit)·normalize(P_hit-O_actual)`을 검사한다. 대상은 FIRST/실제 sample 출력/native Distance/Angular-hitpoint off의 첫 CPU frame이다. 실행 전에 고정한 잔차 상한 50µm는 약 100m FP32 좌표·거리 왕복의 진단 경계이며, 기존 native parity 허용치나 물리 정확도 기준을 변경하지 않는다. 원본 StableSensorId/capture/ray/sample을 exact 대응하며 최근접점·배열 순서로 짝짓지 않는다. 수정 후 검증은 UI 없이 별도 실행하고 앞선 live raw는 수정하지 않는다.

수정 후 `editor-actual-origin.log` / `game-actual-origin.log` 빌드 passed. `dvg-main-origin-regression-20261101-01`은 동일 6/6 회귀를 다시 통과했다. `dvg3-result-origin4-cli-20261101-01`은 RViz/UI 없이 4센서·41 step·3경로 실제 PIE automation 1/1, 원본 ROS 12 topic, pose 기능 검사를 통과했다. 첫 CPU frame 4,640쌍의 원점 진단은 누락 0, 최대 잔차 **0.0000182527m(18.253µm)**, 상한 초과 0이었다. native Distance 경로의 진단이며 CPU 후처리 Noise 조합 전체의 검증이 아니다. 마지막 원점 변경 후 live 캡처를 반복하지 않았으므로 앞선 시각 결과는 해당 실행의 source snapshot에만 귀속한다.

8개 4→10센서 live 실행의 보고서·원본 수신·pose·세 route media QA를 다시 읽어 확인한 집계는 `Artifacts/DivergenceRuntime/main-functional-matrix-20261101-01.json`이다. 집계는 새 물리 시험이 아니며 원본 실패나 warning 기록을 바꾸지 않았다.

실행 도구는 `Scripts/Run-RGLDivergence.ps1`다. run ID별 새 경로와 source/native/map/module SHA-256, 자동화 보고서, 원본 ROS 수신 기록, 실제 owner pose, 선택 point, miss 포함 sample raw를 남긴다. 4센서 기능·원본 수신·live 시각화·자원 해제 게이트 없이 10센서를 실행하지 않는다.

실제로 사용한 명령은 다음과 같다. 기록 재현 시에는 새 run ID를 사용하고 serial gate의 순서와 현재 phase를 먼저 확인한다.

```powershell
./Scripts/Run-RGLDivergence.ps1 -RunId dvg1-noise4-live-20261101-01 -Mode moving -Variant 1 -SensorCount 4 -Frames 41 -NativeNoise -LiveGate
./Scripts/Run-RGLDivergence.ps1 -RunId dvg2-noise4-live-20261101-01 -Mode moving -Variant 2 -SensorCount 4 -Frames 41 -NativeNoise -LiveGate
./Scripts/Run-RGLDivergence.ps1 -RunId dvg3-onepass-noise4-live-20261101-01 -Mode moving -Variant 3 -SensorCount 4 -Frames 41 -NativeNoise -LiveGate
./Scripts/Run-RGLDivergence.ps1 -RunId dvg3-result-origin4-cli-20261101-01 -Mode moving -Variant 3 -ResultGuided -SensorCount 4 -Frames 41 -NativeNoise
python Scripts/Analyze-RGLDivergence.py --raw Artifacts/DivergenceRuntime/dvg3-result-origin4-cli-20261101-01
python Scripts/Audit-RGLDivergencePostOrigin.py --raw Artifacts/DivergenceRuntime/dvg3-result-origin4-cli-20261101-01
```

위 첫 세 명령의 `-LiveGate`는 RViz 실제 UI 검증 때만 쓴다. 마지막 수정 후 검증에는 이를 사용하지 않았다. 10센서는 같은 method/Noise의 4센서 live 게이트 통과 뒤 `-SensorCount 10`으로 실행했다. audit은 method 1/2/3의 지정 native Noise fixture 전용이다. 일상 실행에 computer-use는 필요하지 않다.

현재 이동 fixture는 0.1초의 **명령 궤적 step**을 매 capture 완료 후 수행한다. 실제 wall-clock 500cm/s 주행이나 자동 10Hz DropNewest 성능 시험을 뜻하지 않는다. 별도 성능 fixture·고정 허용오차·반복 비교가 필요하다.

시각 결과는 각 route의 전체 점군 live 캡처다. 그룹별 단독 표시 PNG, 정량 경계·가는 표적 정확도/coverage·tessellation 편향, Strongest/dual 실제 GPU 검증, 모든 모드 전환/World 종료 수명 조합, 독립 CPU Divergence 경로 및 고정 warm-up/3반복 성능 판정은 남아 있다. Game 빌드 통과는 packaged 실행 검증이 아니다. 실센서 비교나 Sim-to-Real 검증 완료 근거가 없다.

## 커밋 확정 근거

미확정. 관련 test가 모두 통과하기 전 구현 commit을 만들지 않는다. 이 기록의 작성이나 빌드만으로 stage를 [검증]/[측정]으로 올리지 않는다.
