# Divergence 물리 모듈 연구·초기 계획

## 개발 우선순위 전환 — 2026-11-03 [계획·사용자 결정]

1번 고정 링 CPU 모방안은 현재 구현·측정 결과를 비교 기준선으로 보존하고 추가 개선을 중단한다. 아래 고정 링 최적화 기록은 과거 실행의 근거이며 후속 개발 지시가 아니다. 프로젝트의 주력은 2번 메쉬 기반 적응형 표적 생성으로 전환한다. 알고리즘 차별성이 선택 이유이며, 물리 정확도나 성능 우위가 입증되었다는 뜻은 아니다.

2번은 BVH 후보 기각·삼각형 clipping 비용 축소와 후보 coverage 개선을 우선 검토한다. 중심 miss·다른 entity 누락·삼각분할 의존성을 함께 추적하며, 병렬화만으로 후보 품질 문제가 해결된다고 보지 않는다. 각 개선 단위에서 같은 조건의 기존 2번 및 Native 기준선과 후보 품질·전체 지연·처리량·drop을 비교한다. 기존 실험 프로토콜과 완료 기준은 유지한다.

유의미한 진척을 만들지 못하거나 후보 누락을 보완하는 비용이 성능 이득을 상쇄하는 경우, 병목·시도·측정 근거를 정리하고 다른 알고리즘을 재검토한다. 이는 즉시 다른 후보를 구현하거나 3번을 재개하는 지시가 아니다. 새 실험의 범위·예산과 전환 판정은 실행 전에 구체화한다. 이번 변경은 우선순위 문서화이며 코드 수정·추가 측정·검증 완료를 포함하지 않는다.

2026-11-06 후속 조사에서는 빔과 겹치는 삼각형을 찾는 검색, 빔 안의 실제 표면점 계산, 리턴 모드에 따른 조준 순위를 분리했다. 타원 원뿔–삼각형 교차와 BVH 평면 마스킹을 각각 기존 대표점과 검색 비용의 비교 후보로 선정했다. 방산·우주 LADAR 및 로봇 센서 연구는 다중 표면과 가림 검증의 근거로 연결했다. [문헌, 적용 후보와 검증 순서](03_divergence_literature-summary.md).

## 고정 링 CPU 최적화 — 2026-11-01

[측정·한정 검증] 사용자 요청으로 1번의 불필요 SampleLookup을 생략하고 같은 H/V의 raw float 각도 pattern을 capture 안에서 재사용한다. sample/float 연산·리턴·교차/메타데이터는 유지한다. 독립 legacy bit 비교와 Native 계약 후 직전 상세 계측 조건의 각1회 진단을 수행한다. [DVG-NATIVE-OPT-01](stage-records/DVG-NATIVE-OPT-01.md).


기능14/14·4센서 readiness 후 두 World의 유효1회를 측정했다. [전후 수치·검증·남은 한계](../../Reports/DIVERGENCE_NATIVE_OPT_2026-11-01.md).

## CPU/GPU 요청·회수 재계측 — 2026-11-01

[측정·한정 검증] 사용자 정의 GPU 서비스 시간(graph 제출 직전부터 최종 field 회수 완료)을 추가한다. 기존 전각0.15°·Noise OFF·10센서·World 두 조건에서 각1회 반복하며 정식3반복과 합치지 않는다. 후보 생성/선택 알고리즘은 유지한다. 경계·단위·실행·한계는 [DVG-SERVICE-TIMING](stage-records/DVG-SERVICE-TIMING.md)을 따른다.

[새 단일 반복 결과·계측 경계·원시 자료](../../Reports/DIVERGENCE_SERVICE_TIMING_2026-11-01.md). 이전 성능·coverage 미달 및 전체 모듈 미완료는 유지한다.

## 동일 pose 4센서 발산 응답 — 2026-11-01 [구현·부분 검증]

[DVG-COLOCATED-04](stage-records/DVG-COLOCATED-04.md)는 기존 고정 링/메쉬 알고리즘을 바꾸지 않고 동일 pose·121ray·Noise OFF의4센서에 전각0.05/0.15/0.5°/Off를 적용해 FIRST/LAST를 분리한다. 경계판·가는 판의 실제 통합 비동기와 원본 ROS를 검사했다. 후보 계약·판정·남은 live 한계는 해당 기록과 [보고서](../../Reports/DIVERGENCE_COLOCATED_4_2026-11-01.md)를 따른다. 전체 모듈·성능·실센서 검증 완료의 근거가 아니다.

## 병렬 후보 작업공간 배정 [계획·사용자 요청] — 2026-11-01

사용자 요청에 따라 세 후보별 임시 worktree와 연결 채팅을 생성한다. 생성 요청은 작업공간·역할·참조 자료 준비까지이며, 각 후보의 구현 시작·완료 판정은 후속 작업이다. 원본 main은 공통 계약/통합 adapter/stage·progress의 단일 소유자다.

| 담당 채팅 | 요청 branch | 전용 문서 경로 | 전용 source/test suffix |
|---|---|---|---|
| RGL 고정 링 CPU 모방 | codex/dvg-native-reference | Docs/PhysicalModels/divergence/variants/native-reference | RGLDivergence/NativeReference |
| 메쉬 기반 조준점 | codex/dvg-mesh-guided | Docs/PhysicalModels/divergence/variants/mesh-guided | RGLDivergence/MeshGuided |
| 간격 기준 적응형 샘플링 | codex/dvg-spacing-adaptive | Docs/PhysicalModels/divergence/variants/spacing-adaptive | RGLDivergence/SpacingAdaptive |

source/test suffix는 RGLUnreal 모듈의 Public, Private, Private/Tests 아래 각각 적용한다. 기존 공통 Divergence header·01/02/04/progress·Noise·Intensity·통합 subsystem은 개별 후보의 소유 범위가 아니다. 공유 interface/stage 변경은 main에서 먼저 합의하고 후속 동기화한다. 신규 worktree는 기본 branch 기반으로 만들며 main 미커밋 구현의 승계를 가정하지 않는다. 최신 조사·계약 문서는 main 제공본을 각 후보 문서 아래 reference-snapshot으로 복사해 hash/source manifest를 남긴다. 초기화 중 자신의 .codex/parallel-worktree.json은 main이 이 절과 초기 채팅 지시로 승인한 역할로 한 번만 설정한다.

각 담당자는 자신의 작업공간·branch·policy·참조 snapshot을 확인한 뒤 준비 완료를 보고한다. 구현 시 기존 단계별 검증/커밋 규약을 지키고, 완료·검증된 기능을 main에서 검토·통합한 뒤 미커밋 작업과 raw 보존 여부를 확인해 해당 임시 worktree를 회수한다. 구현·측정·stage 완료 상태는 생성만으로 바뀌지 않는다.

생성 확인: 세 checkout은 모두 HEAD 5799fec를 기준으로 한다. native-reference는 `C:/Users/user/.codex/worktrees/98a6/GP`, 연결 채팅 `01a19508-f795-7e31-bef0-99cfcb6cf442`; mesh-guided는 `C:/Users/user/.codex/worktrees/774f/GP`, 채팅 `01a19509-0efb-7b71-a678-f38dcc2f33f4`; spacing-adaptive는 `C:/Users/user/.codex/worktrees/98ba/GP`, 채팅 `01a19509-2a55-73f3-9412-0bab9139050f`다. 각 branch와 role=divergence/ownedPaths 4개를 확인했다. native-reference와 spacing-adaptive의 초기 policy 삭제·교체는 자동 심사에서 거부되어, main이 기존 파일을 보존한 채 상속 main 역할을 제한된 divergence 역할로 갱신하는 방식으로 초기화를 완료했다. hook/검증/승인 설정은 변경하지 않았다.

## 고정 RGL source·플러그인 교차 조사 — 2026-11-01

**상태:** source 정적 조사 완료, CPU 모방은 [계획], 물리 시험·성능 측정·실센서 비교는 미수행. 이전에 공개 source 확보가 안 돼 내부 구현을 유보했던 기록을 이 절의 근거로 보완한다. 대상은 develop 최신값이 아니라 commit `d615cd52fcf34bbe14a300375296d55fc9455c1e`이다. GitHub connector로 해당 commit의 파일 본문을 확보했다. 19×3을 단순 가설로 남겼던 이전 설명은 이제 source 근거로 정정한다.

### source와 프로젝트 포함물의 일치 범위

| 대조 대상 | 확인 결과 | 증거 경계 |
|---|---|---|
| 플러그인 README | RGL 0.21.0, native 출처 commit d615cd52…, CUDA 12.8 / OptiX 7.2를 기록 | 빌드 문서의 출처 선언 |
| 포함 core.h | 로컬 파일에 대한 git hash-object 결과 `28d8a43c1b1bd9018ab5b448386153165372486b`가 remote core.h blob SHA와 일치 | Git blob 기준 API header 일치; raw CRLF byte 비교와 구분 |
| 포함 RobotecGPULidar.dll | ASCII 검색에서 동일한 40자리 commit 문자열 발견. SHA-256 `2c2fb41e68381740747b5bb6aa37f6a8575998d881941cc0551c1679a9f69312` | commit 표식과 파일 식별 확인. 재빌드 byte 동일성 또는 실제 실행/로드된 DLL 검증은 아님 |
| 개별 센서 BuildGraph | 컴포넌트 H/V를 degree→radian 변환해 native raytrace에 전달. 별도 native return-mode 설정 후 compact | 센서별 graph에서는 각자 H/V·return 설정 가능 |
| 통합 PrepareUnifiedWork/ExecuteUnifiedWork | sensor ray들을 합치되 H/V·return은 subsystem 단일 Config에서 가져와 RaytraceNode 하나에 적용 | 센서별 원 ray/pose/range가 있어도 발산·return은 공통. 이번 재구현의 직접 대상 |
| CPU Divergence 선언 | BuildSamples와 SupplementalRayCount는 선언되어 있으나 대응 Private .cpp 및 호출부 없음 | CPU 후보 생성·통합은 구현 완료가 아님 |

조사 대상 파일은 작업 트리의 실제 소스이며 HEAD 단독 상태와 구분한다. 플러그인 로더는 ThirdParty DLL 경로를 우선 시도하고 다른 후보 경로도 허용하므로 후속 실행 manifest에는 실제 로드 경로·해시를 기록한다. 이번에는 빌드·DLL 교체·GPU 실행을 하지 않았다.

### 발산 모델의 확인된 원리

1. **개수:** MultiReturn.hpp는 vertices=19, layers=3, samples=1+19×3을 고정한다. 즉 **원 ray 하나당 중심 1개 + 보조 57개 = 총 58개**다. 세 층은 센서의 vertical channel 세 개가 아니라 한 beam의 각도 패턴 안에 있는 세 ring/layer다.
2. **각도:** setBeamDivergence는 H/V를 2로 나눠 보관한다. 입력 radians는 전각이며 내부 half-angle을 쓴다. API 구현은 H>0 AND V>0 또는 H=V=0만 허용한다. 한 축만 0인 native 설정은 거부된다. 프로젝트 CPU H-only/V-only 지원 계획과 차이가 있다.
3. **배치:** 중심 ray를 먼저 쏜 뒤 바깥층부터 1, 2/3, 1/3 배율의 각도 타원 링 세 개를 생성한다. 각 링은 같은 위상에서 2π/19 간격으로 19점을 가지며, sample matrix는 Rx(vAngle)·Ry(hAngle), 전체 pose는 basePose·sampleMatrix다. 면적 균등 disk 표본이나 Gaussian 에너지 분포 샘플링이 아니다.
4. **교차:** 각 sample은 OptiX closest-hit query로 실제 교차 거리·hit·intensity 등을 얻는다. 불투명 정상 entity 뒤의 모든 교차를 모으는 all-hit query가 아니다. 무시하도록 지정된 entity에 대해서만 별도 재추적 경로가 있다.
5. **return:** GPU reduction이 beam별 58 sample을 훑어 First/Last/Strongest 및 지원 return slot을 선택한다. Last는 서로 다른 sample의 closest-hit 중 최대 거리이며, 한 광선이 관통해 본 최후 표면을 뜻하지 않는다. Strongest는 sample별 native intensity 비교이고 거리나 normal만으로 선택하지 않는다.
6. **출력:** 선택된 sample의 거리를 **원래 중심 ray의 원점·방향**에 적용해 XYZ를 재구성한다. 실제 sample intersection XYZ는 내부 sample 구조에 저장하지 않는다. entity·normal·intensity는 선택 sample에서 가져오지만 출력 XYZ는 표면 위 실제 교차점과 다를 수 있다.

이 모델은 finite beam의 기하 coverage와 discrete return 선택을 근사한다. 검토한 발산·축약 경로에는 Gaussian beam power 적분, 연속 footprint와 모든 표면의 교차, waveform peak 검출, 산란 모델이 없다. native를 물리적 정답으로 고정하지 않는다.

### CPU 전·후처리 단순 모방에 필요한 경계

- 센서별 center pose와 H/V로 같은 57개 추가 pose를 CPU에서 생성해 sidecar와 함께 합친다. common native divergence는 (0,0), native return은 FIRST로 둬 emitted ray 하나당 closest-hit candidate를 회수하고 원 ray별 선택은 CPU에서 수행하는 안이다.
- 기존 프로젝트의 실제 교차 후보 출력 계약과 native의 중심축 XYZ 재구성은 다른 출력 정책이다. raw actual hit를 계속 보존하고, native 호환 비교를 위해 center-axis reconstruction을 별도 제안으로 기록한다. 후자를 운영 기본값으로 채택하는 결정은 이번 조사에 포함하지 않는다.
- 둘 다 실제 hit에서 거리를 얻는다. center-axis 재구성을 hidden return 합성이나 새로운 surface hit 생성으로 표현하지 않는다. normal/entity는 후보 hit의 정보이고 재구성 XYZ가 그 triangle 위라는 보장도 없다.
- sample 배치만 같게 하는 reference와 Second/동률/동일 후보 dual slot까지 그대로 복제하는 reference를 구분한다. native reducer는 엄격 비교와 초기값에 의존하며 일반 거리 정렬/중복 제거로 완전히 대체하면 같은 결과가 보장되지 않는다.
- Strongest는 native intensity를 후보마다 회수하는 인터페이스를 조사한 것이며, Intensity 모듈의 계산/우선순위나 S4 최종 선택 계약을 이번에 확정하지 않는다.
- angular-ray noise는 원 ray에 적용한 뒤 58개로 확장해야 native 순서와 맞는다. 확장 뒤 native angular-ray noise node를 적용하면 sample마다 별도 오차가 생길 수 있다. Noise API 유지 단독 비교를 하려면 main adapter에서 expansion 경계를 별도 설계해야 하며, 다른 특성을 임의로 CPU로 전환하지 않는다.

### 비용에 관한 확인과 실험 과제

native RaytraceNode는 원 ray 수를 launch dimension으로 하는 **한 번의 optixLaunch와 후속 GPU reduction**을 호출한다. 내부 57 보조 trace는 57번의 host graph/GPU launch를 뜻하지 않는다. 따라서 CPU 모방의 목표를 graph 호출 감소, OptiX launch 수, 내부 optixTrace 수, 전체 latency로 나눠 평가해야 한다.

발산 0에서도 mrSampleData는 58×입력 ray 수로 resize되고 raygen은 58 슬롯을 non-hit으로 초기화하며 reduction은 슬롯들을 순회한다. 원래 B개 ray를 CPU에서 58B개로 확장하면 내부 슬롯은 source상 **58×58B=3364B**가 된다. 이는 논리적 슬롯 수이며 실제 VRAM peak·성능 악화율의 측정값은 아니다. CPU 생성 자체가 비용 절감이라는 가설은 성립하지 않으며 이 구조의 영향부터 측정해야 한다. 임의의 RGL fork/kernel 변경은 여전히 범위 밖이다.

첫 후속 비교는 noise/distortion을 끈 center-only·native58·CPU-explicit58에서 sample 방향/거리/최종 XYZ와 실제 후보 귀속을 확인한다. 이후 공통 protocol에 따라 다른 특성 API 유지 조건, 4→10센서, 독립/통합, memory·preprocess·trace/readback·CPU selection·publisher·drop/latency를 분리한다. 실행 ID/raw가 없으므로 통과나 성능 우위를 기록하지 않는다.

### 직접 확인한 source 목록

모든 아래 URL은 위 고정 commit, 접근일 2026-11-01이다. 공개 저장소의 설명과 GP에서 실행 검증한 결과를 구분한다.

| source·범위 | 근거 |
|---|---|
| [MultiReturn.hpp L19-L26](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/gpu/MultiReturn.hpp#L19) | 19 vertices × 3 layers + center, sample XYZ 미보관 |
| [NodesCore.hpp L151-L155](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/graph/NodesCore.hpp#L151) | 전각→반각 변환 |
| [apiCore.cpp L1062-L1075](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/api/apiCore.cpp#L1062) | 양 축 양수 또는 양 축 0의 validation |
| [optixPrograms.cu L46-L86, L245-L270](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/gpu/optixPrograms.cu#L46) | raygen, 58 sample, 링 생성과 회전 순서, closest-hit |
| [optixPrograms.cu L123-L190](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/gpu/optixPrograms.cu#L123) | 실제 교차 거리·normal·입사각과 native intensity 경계 |
| [nodeKernels.cu L103-L155, L341-L428](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/gpu/nodeKernels.cu#L103) | 중심축 XYZ 및 return reduction/동률·초기값 |
| [RaytraceNode.cpp L68-L155](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/graph/RaytraceNode.cpp#L68) | sample buffer, 단일 optixLaunch, 후속 reduction |
| [Mat3x4f.hpp L38-L59](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/math/Mat3x4f.hpp#L38) | native ray-local +Z 및 회전 행렬 대응 |
| [multiReturnTest.cpp L130, L186, L264, L318, L354](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/test/src/graph/multiReturnTest.cpp#L354) | 예제/시각 시험에는 GTEST_SKIP이 존재. source 존재를 자동 통과 근거로 쓰지 않음 |

남은 한계는 실제 native/CPU 방향·거리/XYZ 일치, 부동소수점 tolerance, dual/Second 호환성, H-only 확장 의미, zero/noise API 병용, Scene 수명과 workload 측정이다. 본 조사로 DVG stage 또는 progress.json을 승격하지 않는다.


**[공통 시각화 규약 — 2026-10-27, 신규 실행별 적용]** 무렌더링 실제 PIE에서 개별 RGL·통합 RGL·통합 전처리 3케이스×4센서의 유효성을 먼저 확인하고, 같은 profile을 10센서 실제 씬으로 확대해 시각 자료를 확보한다. live ROS 2 수신 확인 후 RViz2를 직접 구독하며 replay하지 않는다. [공통 규약 §10](../../PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [실험 프로토콜 §3.5](../../EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)의 실행/산출물·게이트를 따르며 기존 stage/test 상태는 이 문서 추가로 변경하지 않는다.

- 상태: **[계획]**
- 문서 성격: 설계·구현·측정 전에 고정하는 연구 입력이다. 구현 완료나 측정 결과를 의미하지 않는다.
- 짝 문서: [`02_divergence_core-concepts.md`](02_divergence_core-concepts.md)

## 공통 경로 선택·비교 계약 [계획] — 2026-10-24

Divergence 전처리기를 개발·검증할 때 Noise·Intensity는 기존 RGL API로 적용한다. 제안 선택 플래그 `bUseDivergencePreprocessor`는 특성 자체가 활성일 때 `false=RGL API`, `true=CPU 전처리기`를 뜻하며, 물리 특성의 활성/비활성과 분리한다. 전처리기는 문서의 전·후처리 전체를 포함하며 적용 stage를 바꾸지 않는다. 현재 설정·실행 구현이 있다는 뜻은 아니다.

API 기준선과 이 플래그만 전환한 조건의 정확도·성능 비교를 필수로 수행하고, 다른 특성의 API 설정은 고정한다. 동일 특성의 native/CPU 효과만 상호 배타적이며 서로 다른 특성의 병용은 허용한다. `FeaturePath`는 특성별로 기록하도록 확장할 계획이다. 복수 전처리기 조합과 동일 CPU 모델의 독립/통합 비교는 별도 조건으로 둔다.

플래그·snapshot·중립화·지원 불가 조합은 [공통 구현 계획 §5.1–5.2](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), 비교 행렬·측정·판정은 [실험 프로토콜 §2.3](../../EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다. 이 계약을 기존 계약/handoff·통합·A/B 단계에 반영하며, 미지원 조합은 사유와 함께 보류하고 다른 특성을 임의로 끄거나 CPU로 대체하지 않는다. 감쇠 확장은 기존 보류 범위를 유지한다.

**[추가·수정 — 공통 B 구조]** 센서별 CaptureSequence·측정 이력은 World 센서 관리자가 보관·발급하고, 개별 센서와 통합 연산 subsystem은 공통 요청 정보를 사용한다. 전체 센서 등록과 통합 참여 목록을 분리하며 busy 판정 전 번호 발급, snapshot/result의 관리 ID·실험 키·sequence 전달, 안전한 담당 전환·공유 Scene 수명 검증을 추가한다. 기존 연산·ray 재분배·publisher는 유지한다. 정확한 변경 표와 순서는 [공통 구현 계획 §1.6](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따르며 main 소유 구현 과제다. 이 설계 확정으로 현재 stage/test 상태를 승격하지 않는다.

## 1. 근거와 증거 목록

### 확인한 저장소 근거(현재 사실)

| 근거 | 확인한 사실 |
|---|---|
| `Docs/PROJECT_ROADMAP.md` | 후기 단계에서 Noise/Divergence 통합 방식을 연구하고, 대표 ray와 supplemental ray를 비교하도록 계획한다. 공통 조건·워밍업 제외·p95/표준편차 기록 원칙이 있다. |
| `Docs/RGL_Multi_Lidar_Initial_Testbed.md` | 하나의 공유 Scene/통합 graph와 센서별 ray index 재분배를 목표로 하며, divergence 후보와 metadata 필드를 제안한다. 이는 계획 문서이며 구현 증거가 아니다. |
| `Docs/RGL_LIDAR_SENSOR_COMPONENT.md` | 개별/통합 경로의 설정 이름과 return-mode 설명이 정리되어 있다. 문서 안에 과거의 “아직 적용하지 않음” 서술도 있어 소스와 충돌하는 부분은 미검증/오래된 기록으로 분리한다. |
| `Config/DefaultRGLUnified.ini` | 통합 기본값은 divergence H/V 각 0.5°, `ReturnMode=FirstLast`, noise 활성화다. |
| `RGLPhysicalFeatureTypes.h` | `SensorId`, `LocalRayIndex`, `CaptureSequence`, `DivergenceSampleIndex`가 ray/hit snapshot에 존재한다. `FRGLDivergencePreprocessSettings`는 각도, supplemental 수, seed를 담는다. 계획상 `StableSensorId`는 World 관리자의 runtime `SensorId`와 구분되는 설정 저장 GUID다. |
| `RGLDivergencePreprocessor.h` | CPU reference API `BuildSamples`가 원 ray와 supplemental 후보를 보존하도록 선언되어 있다. 구현·측정은 이 문서에서 주장하지 않는다. |
| `RGLUnifiedLidarSubsystem.*`, `RGLidarSensorComponent.*` | unified/개별 native raytrace가 `rgl_node_raytrace_configure_beam_divergence`와 `rgl_node_raytrace_configure_return_mode`를 사용하고, 결과에 `RGL_FIELD_RAY_IDX_U32`를 요청한다. compact 이후 재분배 경계를 확인해야 한다. |
| `RGLLidarReturnMode.h` | First/Second/Last/Strongest 및 다섯 dual 조합을 native enum으로 매핑한다. dual은 divergence가 양 축 모두 0이면 시작하지 않는다. |
| `RGLReturnModeTests.cpp` | 1° divergence로 return mode를 바꾸고 거리·return type·dual 개수를 관찰하는 자동화 테스트가 있다. 이 작업에서는 실행하지 않는다. |
| `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h` | native 선언은 divergence를 hit 거리에서의 beam width 계산에 사용하며, radians 입력이고 0이면 multi-return을 끈다. 0보다 큰 값이 multi-return query에 필요하다고 명시한다. |

`Docs/PROJECT_STATUS.md`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`는 이번 worktree에 동기화되어 있다. 상태·계약·측정값은 해당 기준 문서와 실제 소스를 대조하며, 이 계획 문서에 없는 사실을 보완해 쓰지 않는다.

초기 조사에서는 공식 웹 URL fetch에 실패해 고정 로컬 header만 근거로 사용했다. 2026-11-01에는 GitHub connector로 고정 commit의 내부 source를 확보했으며 문서 앞의 source 교차 조사와 직접 확인 URL이 현재 근거를 보완한다.

### 사실과 제안의 구분

- **사실**: 위 표와 현재 헤더/구현에서 직접 확인한 선언·설정·주석.
- **제안**: 아래의 footprint 샘플링, metadata 계약, grouping 경계, A/B 실험과 완료 조건. 구현 전 검토·측정이 필요하다.
- **미측정**: source상 보조 ray 수 57/총 sample 58은 확인했다. 실제 장면의 유효 후보 수, GPU/CPU 비용, 출력 분포와 센서 실측 정합성은 측정하지 않았다.

## 2. 현재 native 구현과 API-independent 목표

현재 native 경로는 RGL Raytrace Node 하나에 divergence 각도와 return mode를 설정한다. 따라서 한 unified node에서 센서마다 다른 divergence/return 정책을 독립적으로 표현할 수 있는지는 아직 보장되지 않는다. compact 결과는 `RGL_FIELD_RAY_IDX_U32`를 통해 원 ray로 복원해야 하며, dual return에서 같은 ray index가 여러 번 나타날 수 있다.

목표는 RGL의 beam-divergence/return API에 센서별 결과를 직접 의존시키지 않고, 공통 raytrace 앞에 센서별 후보 ray를 생성하여 **실제 장면 교차 후보**를 얻는 것이다. 후보 중 선택은 native return selector 또는 명시적인 후처리 경계에서 수행하되, 한 hit을 복제해 숨은 return을 만드는 방식은 채택하지 않는다. native 경로는 비교 기준선으로 남긴다.

## 3. 범위

### 포함

- 센서별 수평·수직 divergence를 이용한 중심 ray + supplemental ray 후보 생성
- 각 후보의 안정적인 SensorId/원 ray/sample metadata 보존
- 후보 ray를 공유 Scene에 제출하고 실제 교차점·거리·entity를 회수
- 원 ray 단위 후보 grouping과 First/Last/Strongest 등 선택 경계 정의
- divergence 0에서 기존 단일 ray와 동일한 identity 보장
- 독립 native, 단순 통합, API-independent 후보 통합의 정확도·성능 A/B 설계

### 제외

- C++ 구현·빌드·자동화 테스트 실행, generated Content/assets·native binary 변경
- RGL fork/CUDA kernel·새 dependency·실제 센서 calibration
- intensity/감쇠의 신규 모델, motion distortion, ROS 2 발행 변경
- 측정되지 않은 정확도·성능 수치의 확정

## 4. 샘플 배치 구현 후보(제안) — 2026-10-31

API-independent 구현 후보는 아래 네 방식으로 한정한다. 모두 중심 ray를 index 0으로 보존하고, supplemental ray를 생성할 때마다 실제 RGL Scene 교차 후보를 구한다. native RGL divergence는 비교 기준선일 뿐 CPU 구현 후보가 아니다.

1. **고정 동심원 링**: footprint 안에 중심과 고정된 여러 링의 sample을 둔다. 구현·비용 해석이 단순한 기준 후보이며, 각·링 수에 따른 공간 coverage와 얇은 표적 miss를 측정한다.
2. **균일 격자/층화 샘플링**: footprint domain을 구역으로 나누어 샘플을 분산한다. 균일 격자는 규칙성·방향 편향을, 층화는 구역별 coverage를 비교한다. 경계 포함 규칙은 S1 fixture 전에 정한다.
3. **저불일치 수열 기반 배치**: 결정론적 저불일치 2D sample sequence를 원형/타원 footprint에 mapping한다. prefix별 coverage, 방향 중복, 고정 key 재현성을 측정한다. 특정 수열이나 sample 수를 현재 확정하지 않는다.
4. **적응형 추가 샘플링**: 초기 sample 후보·hit 분포에서 더 조사할 필요가 있는 footprint 영역을 표시하고, 제한된 추가 sample을 생성한다. 두 번째 query/추가 동기화 비용, 놓친 영역의 탐지 가능성, 최대 ray budget을 함께 평가한다. 이는 나머지 세 방식보다 구현·수명·성능 위험이 높으므로 stretch 후보로 둔다.

이번 후보 집합에는 대표 ray 방향 변형, 빔 에너지/파형/산란 모델, 연속 원뿔-geometry 교차, 별도 GPU sampling kernel을 포함하지 않는다. native API 경로는 별도 비교 기준선으로 유지한다.

비교는 같은 H/V, 장면, 중심 ray, sample budget에서 수행한다. 후보 품질은 큰 평면·얇은 기둥/와이어·모서리/가림·두 깊이 표적에서 hit/miss, entity·거리, footprint coverage로 보고, 비용은 preprocessing·graph·readback·postprocess와 최대 추가 ray 수로 분리한다. 이 목록은 조사·설계 후보이며 구현 또는 성능 우위의 확정이 아니다.

### RGL API 경계와 후보 방식의 대응 [계획]

프로젝트에 고정된 RGL native header의 `rgl_node_raytrace_configure_beam_divergence` 계약은 RaytraceNode에 수평·수직 divergence 각도를 radians로 설정하고, 이 값이 hit 거리에서의 beam width 계산에 쓰이며, 양수 divergence가 multi-return query에 필요하고 0은 multi-return을 끈다고 설명한다. return mode는 별도의 RaytraceNode 설정이다. 이 API 표면은 sample 수, 공간 배치 패턴, 샘플별 식별자·provenance, 초기 query 뒤 추가 샘플 예산을 호출자가 지정하는 항목으로 노출하지 않는다. 이 함수는 RaytraceNode 단위 설정이므로 한 node 안에서 원 ray별 divergence profile을 전달하는 계약도 확인되지 않는다. 여러 node를 쓰거나 별도 graph를 구성하는 대안을 금지한다는 뜻은 아니다. 이는 **API 호출 계약에서 확인되는 제어 범위**이며, RGL 내부 구현이 다른 계산을 하지 않는다는 증거가 아니다. 특히 source로 확인되지 않은 내부 subray 개수나 패턴은 이 문서에서 단정하지 않는다. [고정 RGL API 헤더](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/include/rgl/api/core.h#L901-L911)

| CPU 후보 | RGL API 표면에서 보완할 수 있는 제어 | 남는 한계·대가 |
|---|---|---|
| 고정 동심원 링 | ring 수·반경·방위 수와 샘플별 H/V/profile을 프로젝트가 명시적으로 생성하고, 각 샘플을 실제 ray로 query한다. 호출자가 샘플 위치와 원 ray key를 sidecar로 유지할 수 있다. | 유한한 고정 pattern이므로 ring 사이 작은 표적을 놓칠 수 있다. 샘플 수를 높이면 raytrace와 readback 양이 함께 증가한다. HELIOS++는 full-waveform 경로의 `beamSampleQuality`와 동심원 subray pattern을 공개한다. 이는 구현 참고이지 그 결과가 GP/RGL에서 검증됐다는 뜻은 아니다. |
| 균일 격자/층화 | footprint를 여러 영역으로 나누어 coverage 규칙을 명시한다. grid 해상도나 strata 수를 설정값으로 만들고, 샘플별 identity를 센서·원 ray에 연결한다. | 규칙 격자의 방향 편향, 타원 경계 처리, 적은 sample에서의 누락은 남는다. PBRT의 층화 원리는 domain clumping을 줄이는 일반 sampling 근거이지 LiDAR 교차의 정확도 보장은 아니다. |
| 저불일치 수열 | 결정론적 sequence와 index를 노출해 같은 ray/capture에서 재생하고, prefix를 늘려 점진적으로 coverage를 높이는 실험을 할 수 있다. | 낮은 discrepancy가 discontinuous한 geometry-hit/miss 함수에서 얇은 표적 검출을 보장하지 않는다. unit-square→disk/ellipse 변환과 prefix별 편향을 검증해야 한다. Sobol의 성질은 sample 분포 근거이지 scene-hit 정확도 증명이 아니다. |
| 적응형 추가 샘플링 | 1차 hit/miss·entity·range 경계에서 더 조사할 위치와 추가 예산을 선택하는 정책을 명시할 수 있다. 센서별 상한과 추가 ray provenance도 직접 유지한다. | 2차 이상 query와 결과 의존 scheduling, 동기화·queue latency가 추가된다. 첫 표본이 경계/얇은 표적을 전혀 보지 못하면 refinement trigger도 놓칠 수 있다. RGL API 계약의 누락을 보완하지만, 추가 API 호출·ray budget 비용이 가장 크다. |

이 방식들이 보완하는 핵심은 RGL의 API 밖에 있는 **sample pattern·sample 수·provenance·refinement budget의 명시적 제어**다. Raytrace를 RGL로 수행하는 한 GPU 교차 엔진, Scene 수명·동기화, compact 및 readback 비용은 그대로 남는다. CPU 후보가 native보다 정확하거나 빠르다는 결론은 동일 장면·고정 조건의 측정 전에는 내리지 않는다. 이 조사의 문헌 출처와 접근일은 아래 source-to-decision 표에 기록한다.

### 주변 mesh topology 접근과 공간 검색 리서치 [계획] — 2026-10-31

| 근거 | 조사 사실 | 설계상 의미·한계 |
|---|---|---|
| 현재 `URGLSceneSubsystem::CreateMesh` 및 `RegisterStaticMeshComponent` | RGL 등록 때 `UStaticMesh::GetRenderData()->LODResources[0]`에서 vertex position과 index buffer를 읽고, triangle triplet을 `rgl_mesh_create`로 전달한다. 같은 `UStaticMesh`의 RGL handle은 `MeshCache`에서 reference count로 공유한다. | LOD0 topology를 찾는 입력 경로는 이미 있다. `rgl_mesh_t`는 opaque하므로 CPU query에 쓸 topology는 등록 시 읽은 vertex/index 배열을 별도 immutable cache에 보존해야 한다. 기존 경로 자체가 cached triangle accelerator를 제공한다는 뜻은 아니다. |
| 현재 `URGLSceneSubsystem` entity mapping | `EntityId`를 `UStaticMeshComponent`에 연결하는 lookup이 있다. component transform과 mesh cache key도 entity entry에 보존된다. 현재 Scene rebuild는 `UInstancedStaticMeshComponent`를 명시적으로 건너뛴다. | 결과 `RGL_FIELD_ENTITY_ID_I32`와 snapshot한 entity→mesh/transform metadata를 연결하면 동일 LOD mesh의 로컬 공간에서 triangle을 검색할 수 있다. 초기 범위는 일반 등록 StaticMeshComponent로 제한하고 ISM/HISM·skeletal·dynamic mesh는 지원된다고 가정하지 않는다. |
| 현재 yield field 설정 | 일반 individual/unified 결과 필드에는 XYZ, intensity, distance, ray index가 요청되며 entity ID와 normal은 포함되어 있지 않다. Debug 경로도 normal field를 요청하지 않는다. | surface topology lookup을 위한 EntityId와 선택적인 triangle normal은 새 capture field contract가 필요하다. 현재 point output만으로 인접 triangle을 식별할 수 있다고 쓰지 않는다. |
| 고정 RGL API header `RGL_FIELD_ENTITY_ID_I32`, `RGL_FIELD_NORMAL_VEC3_F32` | entity ID 및 hit triangle의 normal field가 있다. normal 설명은 mesh triangle normal을 가리키며 triangle index field는 확인되지 않는다. | EntityId로 component/mesh를 찾고 hit point의 local-space 위치로 CPU triangle BVH nearest/containment query를 수행하는 방식이 유력하다. 법선은 broad/narrow query 보조값이지 triangle identity를 대체하지 않는다. |
| Epic UE 5.8 `FStaticMeshLODResources` / `FStaticMeshRenderData` | LOD resource는 vertex/index buffers와 area-weighted triangle sampler를 포함한다. 문서는 LOD stream-out 시 CPU-readable data가 지워질 수 있어 `CurrentFirstLODIdx`보다 위의 resident LOD를 참조하라고 경고한다. | topology를 첫 등록 시 복사·가속구조로 만들고 cache lifetime을 관리하는 편이 안정적이다. 현재 RGL adapter는 LOD0을 선택하므로 CPU cache도 같은 LOD0를 기준으로 생성/검증해야 한다. LOD residency, CPU 접근 가능성, mesh rebuild/invalidation을 처리하지 않으면 stale 또는 unavailable data 위험이 있다. |

**가장 현실적인 검색 후보:** RGL/UE mesh 등록 때 LOD0의 local-space triangle topology를 복사해 mesh asset 단위 BVH를 한 번 구축하고, 여러 entity가 이를 공유한다. ray hit 때 `EntityId`와 capture snapshot의 component transform으로 hit point를 mesh-local 좌표로 변환한다. footprint 중심의 보수적 local-space AABB/OBB를 BVH broad phase에 넣고, 소수의 통과 triangle에만 triangle bounds·closest-point·footprint overlap 검사를 적용한다. hit-point 주변 triangle 전체를 매 ray마다 선형 순회하는 O(T) 방법은 정확성 prototype이나 작은 mesh 기준선으로만 둔다. BVH query의 실제 이득은 mesh triangle 수와 ray 수에 따라 측정한다.

Unreal `AreaWeightedSectionSamplers`는 섹션 내 triangle을 면적으로 균일하게 선택하는 기능이지만, 문서상 이를 local footprint에 속하는 이웃 triangle을 찾는 공간 인덱스로 정의하지 않는다. 따라서 단독 topology 검색 대안으로 간주하지 않는다. 사용 여부는 실제 API가 제공하는 호출 표면을 추가 확인해야 한다.

**스레드·수명 경계:** UObject, render LOD resource, component transform 및 EntityId lookup은 Game Thread에서 확인한다. triangle data와 transform/mesh key를 capture snapshot에 값으로 보존한 뒤 Worker에는 immutable POD/BVH 참조만 전달한다. mesh asset 재빌드·LOD 교체·entity 제거 시 cache generation을 무효화하고 pending capture drain 이후 해제한다. Game Thread 참조를 Worker에서 재탐색하지 않는다.

**판정 경계:** topology를 얻을 수 있어도 주변 triangle sample은 조준점 후보일 뿐이다. 후보점 방향으로 실제 raytrace한 hit만 return candidate로 보존한다. mesh의 tessellation density에 따른 편향을 막기 위해 vertex-only/triangle-centroid-only를 물리적 return selector로 쓰지 않고, triangle footprint overlap 및 면적/beam-profile 가중 sample을 비교 후보로 둔다. First/Last/Strongest 최종 선택은 actual candidate grouping 후 별도로 수행한다. 이 단계형 CPU spatial cache는 [계획]이며 구현·성능 검증은 아직 없다.

### 주변 mesh 기반 target proposal과 대안 [계획·조사] — 2026-11-01

여기서 **target proposal**은 supplemental ray의 조준 위치를 정하는 단계이며, return 선택과 별개다. 모든 방식에서 보조 ray는 RGL Scene에 실제로 다시 query하고, 그 교차 결과만 hit candidate가 된다. mesh vertex/centroid/footprint sample 자체를 최종 point로 발행하거나 hit로 간주하지 않는다. 고정 링·격자/층화·저불일치 수열은 target을 배치하는 **pattern layer**이고, 아래의 geometry-informed 방법은 어느 pattern을 어디에 적용할지 정하는 **target strategy layer**다. 둘은 조합할 수 있다.

| target strategy 후보 | 생성 방법·참고 원리 | 장점 | 비용·실패 경계 | 제안 우선순위 |
|---|---|---|---|---|
| **A. 접평면 footprint target** | 중심 hit의 위치와 triangle normal로 접평면을 만들고, 거리·H/V·입사각으로 footprint ellipse를 계산해 그 안의 2D pattern 위치를 조준점으로 사용한다. OPALS는 laser beam과 tangent plane의 교차 footprint가 거리·divergence·incidence angle에 좌우되며 이론적 타원 축과 경계 점을 계산한다고 설명한다. | BVH와 인접 triangle 전체 검색 없이 시작할 수 있는 가장 작은 surface-aware prototype. 기존 ring/grid/Sobol pattern과 직접 조합 가능하다. | 첫 center hit과 유효 normal이 필수다. grazing incidence에서는 ellipse가 불안정/부정확해질 수 있고, 접평면이 다른 entity나 뒤쪽 표면을 설명하지 않는다. center hit을 조건으로 삼아 visible surface에 편향될 수 있다. 각 target의 추가 ray query/readback 비용은 남는다. | **첫 비교 후보**. 단, 단일 평면·작은 incidence fixture에서 먼저 검증. |
| **B. 주변 triangle overlap + BVH target** | EntityId와 center hit에서 entity-local footprint bound를 만들고, mesh-local BVH로 교차/근접 triangle을 추린 뒤 footprint와 겹치는 영역에서 sample을 뽑는다. 면적 비례 또는 층화/barycentric sample을 조준점으로 삼는다. | 실제 표면 topology와 경계를 반영하며, footprint가 여러 triangle을 가로지르는 경우를 평면 근사보다 직접 다룰 수 있다. | topology 복사/cache·BVH 구축과 transform·generation 수명 관리가 필요하다. overlap 정밀검사 비용이 들고, hit된 entity 주변만 찾으면 다른 entity·가려진 표면은 탐색하지 못한다. center-visible entity topology에 편향될 수도 있으며 triangle 면적/분할 편향을 관리해야 한다. | **도전 후보**. A보다 복잡하므로 비용·정확도 이득을 먼저 입증해야 한다. |
| **C. coarse-to-fine 결과 기반 target** | 제한된 첫 pattern 결과를 footprint cell에 되돌려 놓고 hit/miss 전이, entity 변화, 거리/normal 불연속이 있는 cell에만 추가 pattern point를 배치한다. 필요 시 A/B target을 해당 cell 안에서 쓴다. | 표면 topology 조회 없이도 1차 query에서 변화가 관측된 곳에 ray budget을 집중할 수 있다. 정적 pattern에 refinement trigger를 덧붙일 수 있다. | 2차 query와 결과 의존 scheduling 비용이 든다. 초기 샘플이 모두 miss한 얇은 물체/경계는 trigger 자체가 없을 수 있다. 적응형은 사전 coverage를 대체하지 않는다. | **후속 stretch 후보**. baseline의 정확도·비용을 확보한 뒤 검토. |

세 strategy는 mutually exclusive한 네 sample pattern 대안이 아니다. 우선 실험은 같은 초기 ray budget 아래에서 **beam-space pattern-only**, **A 접평면 target**, 이후 가능하면 **B triangle-target**을 비교한다. C는 초기 pattern을 공유하고 두 번째 pass의 추가 이득과 latency를 별도로 측정한다. pattern 간 비교는 기존 4개 후보(링·격자/층화·저불일치·적응형)의 비교표를 유지한다. `N`/기본값·footprint 경계·target 선택 방식은 여기서 확정하지 않는다.

### 구현 목표와 우선 조사 방향 [사용자 결정·계획] — 2026-11-01

목표는 통합 RGL API의 공통 발산 설정에 모든 센서를 묶지 않고, **센서별 발산 후보를 구성하면서 불필요한 GPU ray workload를 억제**하는 것이다. CPU 전처리는 구현 수단 후보이지 그 자체가 성능 개선을 보장하지 않는다. 광선을 더 생성하면 GPU intersection/readback 비용은 오히려 늘 수 있으므로 ray 수·query 수를 함께 제한하고 측정해야 한다.

우선 조사할 두 방향은 다음과 같다.

1. **메쉬 유도 조준점:** 대표 ray의 실제 hit/entity를 이용해 주변 surface topology와 footprint의 겹침 영역에서 target point를 제안하고, 소수의 보조 ray만 추가 query한다. topology/BVH 경로가 필요할 수 있으며, center hit miss·가려진 entity·mesh 생명주기 및 visible-surface 편향을 별도 처리한다.
2. **최대 공간 간격 기반 추가 샘플:** 정의한 footprint plane/표면에서 이웃 sample 간 거리가 허용 간격 `Δ`를 넘는 곳에만 sample을 추가한다. `Δ`, 평가 거리/표면, pattern과 hard ray budget을 설정·실험 변수로 두며 기본값은 정하지 않는다. 두 번째 query 결과의 간격으로 refinement를 결정하면 coarse-to-fine 적응형이고, 거리 또는 사전 정의 domain으로 사전 계산하면 1-pass 배치일 수 있다. 두 경우를 별도 기록한다.

두 방식은 결합 가능하다. 예를 들어 메쉬 overlap이 있는 footprint cell만 대상으로 최대 sample 간격을 만족하도록 target을 추가하되, sensor/capture별 최대 supplemental 수와 최대 query round를 둔다. 어느 방향이 GPU workload를 가장 줄이는지 아직 측정되지 않았다. 비교 기준은 RGL native와 함께 같은 scene·center ray·H/V에서 ray count, query count, actual hit coverage, preprocessing/trace/readback latency를 기록한다.

**Native 비교 사실 경계 갱신:** 2026-11-01 고정 commit source를 확보해 중심 1+보조 19×3=58 sample, 세 각도 ring/layer, return GPU reduction 및 중심축 XYZ 재구성을 확인했다. 기존 19×3 미검증 표기는 해소하며 정확한 source·blob/DLL 식별과 실행 검증의 남은 범위는 문서 앞의 「고정 RGL source·플러그인 교차 조사」를 따른다. layer를 vertical sensor channel로 부르지 않는다.

문헌은 target 생성 아이디어의 참고이지 GP의 정확도/성능 증거가 아니다. OPALS 문서의 접평면 ellipse는 footprint 계산용이고 실제 ray-return 시뮬레이션이 아니다. HELIOS++ 문서는 full-waveform beam을 동심 subray로 이산화하는 구현 예이며 각 subray가 표적을 완전히 맞거나 빗나간다고 두어 partial hit을 처리하지 않는다. 곡률에 따라 ray resolution을 조절하는 adaptive supersampling 논문은 물리광학 산란 문제이므로 LiDAR 성능 수치나 return 타당성의 직접 근거로 전용하지 않는다. [OPALS footprint](https://opals.geo.tuwien.ac.at/html/nightly/preCalcFootprint.html), [HELIOS++ full-waveform](https://heliospp.readthedocs.io/en/alpha-dev/intensity_fwf.html), [adaptive supersampling paper](https://doi.org/10.1109/LAWP.2018.2827042) (모두 2026-11-01 확인).

샘플 방향은 sensor-local UE basis(X forward, Y right, Z up)에서 계산한 뒤 기존 `FRGLCoordinateConverter`로 RGL(m, 오른손)로 변환한다. seed에는 안정 SensorId, capture sequence, local ray, sample index, 모델 tag를 포함한다. Actor runtime name나 등록 순서만 사용하지 않는다.

## 5. metadata·grouping·좌표·스레드 제약

- runtime `SensorId`는 World 관리 식별자이고 `StableSensorId`는 실험 재현용 설정 GUID다. 둘의 연결을 sidecar에 보존하며 compact 이후 배열 순서로 추측하지 않는다.
- `LocalRayIndex`는 원래 sensor ray, `DivergenceSampleIndex=0`은 representative/center, 양수는 supplemental이다. `CaptureSequence`는 capture 불변 키다.
- native 입력에는 별도 sidecar metadata 배열을 유지한다. 출력은 `RGL_FIELD_RAY_IDX_U32`와 capture sidecar로 후보를 원 ray에 연결한다. dual return은 동일 ray key의 여러 후보를 허용한다.
- grouping은 `(SensorId, LocalRayIndex, CaptureSequence)`로 먼저 묶고, 그 안에서 후보 거리·hit·intensity를 return 정책에 맞게 선택한다. 최종 point의 sample index는 provenance로 보존하되 sensor output은 원 ray 단위로 발행한다.
- Game Thread에서 UObject, 설정, pose를 snapshot한다. Worker에는 값·배열만 복사한다. shared process-global Scene의 갱신/실행/해제 순서를 보장하며 실행 중 graph를 수정·파괴하지 않는다.
- UE cm/왼손과 RGL m/오른손의 Y 부호·sensor origin을 `FRGLCoordinateConverter`로 일관되게 처리한다.

## 6. 위험과 완화

| 위험 | 완화/판정 |
|---|---|
| 후보 수 증가로 GPU·readback 비용 급증 | N별 total/preprocess/graph/readback/postprocess를 분리 기록하고 Pareto로 판단 |
| 얇은 표적에서 샘플 누락 | 기둥·모서리·틈 장면에서 footprint 대비 방향/거리와 miss율을 측정 |
| compact가 provenance를 잃음 | ray index field와 sidecar를 함께 검증; 직접 배열 위치 추정 금지 |
| 샘플 중복/비결정성 | 고정 seed와 capture key, zero-divergence identity 테스트 |
| native dual semantics와 후보 grouping 불일치 | 동일 장면의 First/Last/Strongest 기준선과 return type/거리 비교 |
| graph lifecycle race | pending 작업 drain, Scene 수명·world shutdown 테스트를 별도 판정 |

## 7. 단계별 작업 계획(제안)

1. **근거 고정**: 공통 기준 문서와 RGL 고정 헤더 버전을 확인하고 현재 native baseline을 재현한다.
2. **S0 계약 handoff**: [DVG-S0 계약 v1](DVG-S0-interface-v1.md)의 공통 key·sidecar·오류·publisher·Strongest 경계를 사용한다. S0는 문서 계약 산출물이며 adapter 구현이나 기능 검증 완료를 뜻하지 않는다.
3. **reference 후보 생성**: CPU에서 center+supplemental 배열과 zero-divergence identity를 검증한다(이 문서 작성 시 미구현).
4. **실제 교차 연결**: sidecar와 `RGL_FIELD_RAY_IDX_U32`를 사용해 통합 graph 결과를 원 ray 그룹으로 복원한다.
5. **선택 경계**: 그룹 내 실제 후보에 대해 return mode를 적용하고, representative output 규칙을 고정한다.
6. **A/B 측정·판정**: 아래 장면/조건으로 정확도와 성능을 반복 측정하고 결과를 별도 기록한다.

## 8. 시험 장면·A/B 조건·지표

시험 장면은 (a) 큰 평면, (b) 평면 앞 얇은 기둥/와이어, (c) 두 깊이의 평행판, (d) 모서리와 부분 가림, (e) 빈 공간/최대 range를 포함한다. 기존 benchmark map을 재사용하되 자산을 이 문서에서 변경하지 않는다.

- A: 독립 sensor graph + native divergence/return
- B: 단순 unified graph, divergence off 또는 동일 공통값
- C: API-independent center+supplemental unified 후보 + 명시적 grouping
- C 내부 sample pattern은 고정 링, 균일 격자/층화, 저불일치 수열을 우선 같은 ray budget으로 비교한다. 별도 target strategy로 beam-space pattern-only와 접평면 footprint(A)를 먼저 비교하고, topology/BVH(B)는 A의 표면 근사 한계를 재현한 뒤 검토한다. 결과 기반 coarse-to-fine(C)는 추가 query 비용을 분리하는 stretch 조건이다. 서로 다른 pattern과 target strategy를 한 번에 바꿔 원인을 혼합하지 않는다.
- 각 조건에서 동일 pose, ray pattern, scene, capture 수, warm-up 제외, GPU/드라이버/RGL 버전을 고정한다.
- 정확도: hit/miss, 거리·entity 일치율, 후보 수, 원 ray별 return 개수, footprint 내 공간 분산, native 기준과의 차이.
- 성능: total, preprocess, graph execution, synchronization/readback, postprocess milliseconds; 평균·중앙값·p95·표준편차, frame drop/dropped scan, ray 배수와 메모리 사용량.
- 측정값이 없는 현재 문서에는 숫자를 채우지 않는다.

## 9. 완료 기준(후속 검증용)

- C가 실제 scene intersection 후보를 생성하며 단순 hit 복제가 아님을 trace/field로 입증한다.
- 모든 후보가 stable SensorId/original ray/sample/capture metadata로 원 ray에 재연결된다.
- zero divergence에서 center ray 결과와 candidate 경로가 동일하고, dual return에서 동일 ray의 복수 후보가 보존된다.
- First/Last/Strongest 선택 결과와 native 기준선의 차이, 한계, 허용오차가 장면별로 기록된다.
- A/B/C 및 선택한 sample 방식별 정확도·성능 지표, N/ray-budget별 Pareto 결과가 재현 가능한 raw log와 함께 남는다. 적응형은 추가 query 비용·refinement 예산·미검출 한계도 함께 기록한다.
- 구현·테스트가 완료되기 전까지 이 문서와 짝 문서는 계획/설계 입력으로 표시된다.

## [계획] 추가 조사 (2026-10-17)

아래 자료는 2026-10-17(Asia/Seoul)에 실제로 서지 정보와 초록/본문을 확인했다. 문헌의 사실과 이 프로젝트의 제안은 분리하며, 어느 자료도 현재 구현을 검증한 것으로 해석하지 않는다.

### 조사 자료와 source-to-decision 표

| 출처(저자·기관, 정확한 제목, 형식·연도, DOI/안정 URL, 접근일) | 확인한 출처 사실 | 이 계획에서의 설계 결정(제안) |
|---|---|---|
| A. N. Morozov, “Laser beam divergence meter for lidar systems based on integral optics elements”, SPIE Proceedings, 2006, [doi:10.1117/12.723042](https://doi.org/10.1117/12.723042), 2026-10-17 | Crossref 레코드는 lidar용 laser beam divergence를 계측하는 논문과 출판연도를 확인한다. | CPU reference 설정 H/V는 사용자 결정에 따라 전각으로 고정하고 내부 반각 `H/2,V/2`를 사용한다. 이는 프로젝트 설계 결정이며 문헌이 선택을 대신한 것이 아니다. native RGL과의 대응은 별도 검증 대상으로 둔다. |
| D. J. Harding, C. C. Carabajal, “ICESat waveform measurements of within-footprint topographic relief and vegetation vertical structure”, *Geophysical Research Letters*, 2005, [doi:10.1029/2005GL023471](https://doi.org/10.1029/2005GL023471), 2026-10-17 | 수신 waveform이 laser footprint 안의 지형·식생 구조를 포함하며, 고해상도 DEM과 instrument model로 비교할 수 있다고 초록에 명시한다. | footprint 크기는 거리와 각도에서 계산하고, 단일 hit 복사 대신 footprint를 가로지르는 실제 교차 후보를 수집한다. 얇은 표적/가림을 별도 장면으로 남긴다. |
| M. A. Hofton, J. B. Minster, J. B. Blair, “Decomposition of laser altimeter waveforms”, *IEEE Transactions on Geoscience and Remote Sensing*, 2000, [doi:10.1109/36.851780](https://doi.org/10.1109/36.851780), 2026-10-17 | waveform decomposition을 다루는 학술 논문이며, Crossref 레코드의 제목·저자·저널·연도를 확인했다. | 여러 return은 후보 waveform/교차의 관측 문제로 취급한다. 실제 후보가 하나면 Second/Last를 합성하지 않으며, 후보 그룹과 return 정책을 분리한다. |
| Y. Luo, D. Xie, J. Qi 외, “LESS LiDAR: A Full-Waveform and Discrete-Return Multispectral LiDAR Simulator Based on Ray Tracing Algorithm”, *Remote Sensing* 15, 4529, 2023, [doi:10.3390/rs15184529](https://doi.org/10.3390/rs15184529), 2026-10-17 | 초록은 위치·방향별 ray tracing, footprint·multiple scattering·discrete returns를 모델링하고 single-ray와 multi-ray 모드 및 속도/점 수 비교를 보고한다. 수치는 이 문헌의 시뮬레이터 비교에만 해당한다. | center+supplemental은 API-independent 후보 경로로 두고 N별 정확도·비용을 측정한다. 문헌의 수치를 이 프로젝트 성능 목표로 복사하지 않는다. |
| M. Pharr, W. Jakob, G. Humphreys, *Physically Based Rendering: From Theory to Implementation*, 4th ed., Monte Carlo/Improving Efficiency 장, 기술서, 2023, [https://www.pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency](https://www.pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency), 2026-10-17 | 기술서는 stratified sampling이 영역을 겹치지 않는 strata로 나누어 clumping과 분산을 줄이는 원리를 설명한다. | center는 고정하고 supplemental은 원형/타원 domain을 strata 또는 저분산 규칙으로 채운다. 균등한 return 확률을 주장하지 않고, coverage·miss율·분산을 측정해 bias를 판정한다. 저분산 종류와 N은 [보류]다. |
| M. Pharr, W. Jakob, G. Humphreys, *Physically Based Rendering: From Theory to Implementation*, 4th ed., “Sobol’ Samplers”, 기술서, 2023, [https://www.pbr-book.org/4ed/Sampling_and_Reconstruction/Sobol_Samplers](https://www.pbr-book.org/4ed/Sampling_and_Reconstruction/Sobol_Samplers), 2026-10-31 | 2D Sobol sample의 elementary-interval coverage와 sequence/scrambling 구현 원리를 기술한다. 이는 적분·sampling 품질 설명이며 기하학적 hit 검출 보장은 아니다. | 저불일치 수열을 CPU 후보로 시험하고 prefix별 footprint coverage와 scene hit/miss를 따로 측정한다. 수열 종류와 scrambling은 [보류]다. |
| HELIOS++ documentation, “Full waveform and intensity modelling”, 공식 기술 문서, [https://heliospp.readthedocs.io/en/alpha-dev/intensity_fwf.html](https://heliospp.readthedocs.io/en/alpha-dev/intensity_fwf.html), 2026-10-31 | 문서는 beam cone의 유한 divergence를 sampled subrays로 모델링하고 `beamSampleQuality`로 동심원 수·분포를 제어하는 구체 예를 설명한다. subray hit에서 waveform/amplitude를 더하는 경로는 본 프로젝트 범위와 다르다. | 고정 링은 비교 가능한 discrete-ray 후보로 제한해 적용한다. HELIOS의 광학 에너지·waveform 모델이나 기본값을 GP 구현에 복사하지 않는다. |
| RobotecAI, RobotecGPULidar 고정 commit `d615cd52fcf34bbe14a300375296d55fc9455c1e`, `include/rgl/api/core.h:901-911, 932-942`, 공식 header, 로컬 ThirdParty copy 대조, 2026-10-31 | API 주석은 node의 H/V divergence radians, hit range에서 계산하는 beam width, multi-return과의 관계 및 별도 return-mode API를 정의한다. 이 API 서명에는 caller-selected sample pattern/count/provenance/adaptive budget 매개변수가 없다. 온라인 URL fetch는 이번 조사에서 확인되지 않아 로컬 고정 header를 직접 기준으로 삼았다. | “RGL API가 미노출하는 caller-side 제어”만 한계로 기술한다. 내부 subray 수/패턴의 부재, 정밀도 또는 성능 한계를 header만으로 단정하지 않는다. CPU 후보는 실제 ray + sidecar + 명시적 grouping으로 그 제어권을 구현 측에 둔다. |
| Epic Games, Unreal Engine 5.8 API, [`FStaticMeshLODResources`](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FStaticMeshLODResources) 및 [`UStaticMesh::GetRenderData`](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UStaticMesh/GetRenderData), API reference, 접근일 2026-10-31 | LOD resource가 vertex/index buffers를 보유하고 stream-out 시 CPU-readable data가 제거될 수 있다고 설명한다. GetRenderData는 static mesh render data 접근 함수다. LOD resource에는 area-weighted triangle sampler가 공개되어 있다. | 현재 GP Scene 등록의 LOD0 CPU vertex/index read와 일치한다. topology cache는 CPU data residency/lifetime을 보장하고 동일 RGL mesh LOD를 따르도록 설계한다. area sampler는 면적 sample 근거이며 local neighborhood 검색 인덱스라는 의미는 아니다. |
| Epic Games, Unreal Engine 5.8 API, [`FStaticMeshRenderData::GetCurrentFirstLOD`](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FStaticMeshRenderData/GetCurrentFirstLOD), API reference, 접근일 2026-10-31 | MinLOD와 streaming status/`CurrentFirstLODIdx`를 고려해 현재 사용 가능한 first LOD를 반환한다고 설명한다. | LOD0 접근 가능성을 무조건 가정하지 않는다. CPU topology cache 구축 시 RGL이 사용하는 LOD와 일치 여부, resident/CPU-readable 상태와 cache invalidation을 확인한다. |
| RobotecAI, [RGL changelog](https://github.com/RobotecAI/RobotecGPULidar/blob/develop/CHANGELOG.md), v0.17.0 field addition, 공식 저장소, 접근일 2026-10-31 | v0.17.0에 hit triangle normal, entity ID 등 point fields가 추가됐다고 기록한다. 프로젝트 고정 헤더의 enum 설명은 normal을 hit mesh triangle의 normal로 규정한다. | 현재 fixed header API는 normal/entity 결과를 제공하지만 triangle index field는 없다. CPU topology lookup은 entity+hit position으로 수행하거나 API/sidecar에 triangle provenance를 새로 넣는 별도 설계가 필요하다. |

### 문헌에 따른 staged plan 보정

1. **각도·footprint 계약**: CPU reference 설정은 전각 `H,V`로 고정하고 `α_h=H/2`, `α_v=V/2`를 사용한다. 중심선으로부터 거리 `r`에서 타원 반축은 `A(r)=r·tan(α_h)`, `B(r)=r·tan(α_v)`로 계산하는 프로젝트 제안이며 native beam-width와 동일하다고 주장하지 않는다. native 대응 관계는 별도 검증한다.
2. **샘플링 reference**: center는 index 0이고 supplemental 수 `N`은 center 외 ray 수다. seed/key를 고정 입력에서 결정론적 재생이 가능하도록 한다. S1은 고정 동심원 링, 균일 격자/층화, 저불일치 수열의 reference 비용을 먼저 비교하고, 적응형 추가 샘플링은 두 번째 query 비용과 검출 개선을 감당할 근거가 있을 때만 stretch 비교한다. 경계 포함·기본 N은 fixture 등록 전에 결정하며, 각 선택에서 footprint coverage, 얇은 표적 hit/miss, 원 ray별 return 수를 측정한다.
3. **실제 교차·multi-return**: 각 샘플을 독립 Scene ray로 query하고 `(StableSensorId, CaptureSequence, LocalRayIndex)`로 식별해 그룹화한다. 관리용 `SensorId`도 sidecar에 연결한다. 한 hit에서 다른 깊이의 return을 만들지 않는다. waveform 문헌은 이 경계의 동기이지 구현 검증이 아니다.
4. **provenance**: emitted index가 아닌 sidecar와 `RGL_FIELD_RAY_IDX_U32`로 원 ray를 재연결하고 sample index·seed·모델 tag를 저장한다. 허용오차·반복횟수는 `Docs/EXPERIMENT_PROTOCOL.md`에 기록된 조건을 따른다.
5. **판정 지표**: 정확도는 native를 정답으로 단정하지 않고 장면별 hit/miss, entity·거리 일치율, return 개수, footprint 공간 coverage로 보고한다. 성능은 preprocess/graph/readback/postprocess 및 p50/p95/표준편차로 분리하며, 수치 목표는 측정 후에만 기록한다.

공통 기준 문서는 현재 worktree에 동기화되어 있다. 따라서 위 단계는 여전히 [계획]이며 구현·측정 완료를 뜻하지 않는다.
# main 공통 adapter 작업 — 2026-11-01 [구현·검증 진행]

세 후보의 main 공통 실행·정적 검토 수정 범위는 [DVG-MAIN-01](stage-records/DVG-MAIN-01.md)에 기록한다. native 비교용 중복 slot/중심축 투영과 일반 distinct 선택을 구분하고, mesh는 center-hit entity의 전체 cone 탐색 실험안으로 한정한다. 1→2→3 순차로 FIRST의 4→10센서 기능·원본 ROS·전체 RViz live 검증을 수행했다. native-reference의 Noise=0 비교는 원래 허용치를 통과했다. 이는 mesh/spacing의 정확도 향상이나 성능 개선·전체 시각 산출물 완료의 근거가 아니다. 실제 제출 원점 기준 후처리와 경계·실행별 잔여 검증은 같은 stage 기록을 따른다.

2026-11-01 후속 사용자 요청: [DVG-RETEST-12](stage-records/DVG-RETEST-12.md)에 따라 방안1·2만 Native API 발산과 직접 대응하는 성능·잔여 기능/기하 비교를 준비한다. 새 실행은 1번 종료 후2번 순서이며 3번은 제외한다. Noise OFF 재시험은 수행했고, 조건·수치·프로파일과 남은 정확도/성능 한계는 [재시험 보고서](../../Reports/DIVERGENCE_RETEST_12_2026-11-01.md)에 기록한다. 사용자 지시로 Noise 결합은 생략했다.
