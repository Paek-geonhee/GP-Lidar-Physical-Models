# Noise 통합 구현 계획과 진척 안내 [계획]

- 기준일: 2026-10-18 (Asia/Seoul)
- 담당 모듈: Noise
- worktree 계약: C:/Users/user/Desktop/GP-noise, feature/noise-preprocessing, GP-PARALLEL-1
- 적용 문서: main 소유 공통 문서와 Noise 01·02·03을 함께 읽고 작성
- 기준 링크: [Noise 01](01_noise_research-plan.md), [Noise 02](02_noise_core-concepts.md), [Noise 03](03_noise_literature-summary.md), [main 현황](../../../../GP/Docs/PROJECT_STATUS.md), [main 로드맵](../../../../GP/Docs/PROJECT_ROADMAP.md), [main 구현 계약](../../../../GP/Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md), [main 실험 프로토콜](../../../../GP/Docs/EXPERIMENT_PROTOCOL.md), [GP-PARALLEL-1](../../../../GP/Docs/PARALLEL_DEVELOPMENT_CONVENTION.md), [도구 사용법](tools/README.md)
- 판정 주의: 이 문서는 계획이다. 문서·도구 검사는 물리 Noise 구현, 통계 검증, 성능 측정 또는 Sim-to-Real 검증이 아니다.

## 1. 문제와 범위

여러 LiDAR 센서의 ray를 하나의 비동기 RGL graph로 처리하면 Scene과 GPU 교차 계산을 공유할 수 있다. 공통 native Noise node에는 통합 ray마다 서로 다른 Noise 설정을 넣을 수 없으므로 센서별 특성이 사라질 수 있다. Noise를 raytrace 전 angular-ray 처리와 compact 후 angular-hitpoint·distance 처리로 분리하고, 기존 native 경로를 비교 기준선으로 남기는 것이 목표다.

Noise는 하나의 물리 특성 모듈이고 다음 세 하위 모델은 적용 단계가 다르다.

- Angular-ray: 센서-local ray 방향의 azimuth/elevation에 Gaussian 오차를 넣고, 바뀐 방향으로 실제 raytrace를 다시 한다.
- Angular-hitpoint: hit compact 뒤, publish 전 센서 원점을 기준으로 hit 방향을 바꾼다. ray를 재추적하지 않으므로 결과가 표면 밖에 있을 수 있다.
- Distance: hit의 거리 편향과 거리 의존 표준편차를 적용하고 XYZ와 distance를 함께 갱신한다.

Noise 문서·참조 계산·Noise 전용 테스트만 이 worktree의 소유 범위다. 공통 key·FeaturePath·field adapter·통합 subsystem·publisher는 main 소유다. Divergence 후보 생성/return 선택과 Intensity 계산은 각각 해당 모듈 소유이며 Noise가 대신 구현하지 않는다.

현재 확인된 사실:

- [구현] 독립·통합 RGL graph와 native angular-ray/distance 처리, 좌표 변환, 통합 결과의 RGL_FIELD_RAY_IDX_U32 수집 경로가 있다.
- [구현] FRGLPhysicalRay, FRGLPhysicalHit, FRGLNoisePreprocessSettings와 FRGLNoisePreprocessor 선언이 있다.
- [보류] CPU Noise 계산 .cpp, Noise 전용 테스트 경로, 통합 graph adapter는 확인되지 않았다. 참조 API 선언은 계산 구현이나 실행 검증을 뜻하지 않는다.
- [보류] 센서별 Noise 통합, 분포·경계 통계, 독립/통합 A/B, 성능 측정 및 실센서 보정은 완료되지 않았다.

소스 근거: [FRGLPhysicalFeatureTypes.h](../../../Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h), [RGLNoisePreprocessor.h](../../../Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLNoisePreprocessor.h), [RGLUnifiedLidarSubsystem.cpp](../../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp). 현재 상태 판정은 위의 main 현황 링크를 기준으로 한다. Noise worktree의 일부 공통 문서는 main의 수정본과 해시가 달랐으므로 공통 계약은 main 소유본을 기준으로 대조하며 이 문서에서 그 파일을 수정하지 않는다.

## 2. 핵심 개념과 담당 경계

### 2.1 전체 처리 순서

~~~mermaid
flowchart LR
    A["Game Thread snapshot<br/>[구현]"] --> B["Noise angular-ray<br/>[계획 · Noise 소유]"]
    B --> C["Divergence ray/sample 및 raytrace<br/>[계획 · 각 소유 모듈]"]
    C --> D["compact / candidate 선택<br/>[일부 구현, 후보 계약 보류]"]
    D --> E["Noise angular-hitpoint + distance<br/>[계획 · Noise 소유]"]
    E --> F["Intensity 평가<br/>[계획 · Intensity 소유]"]
    F --> G["sensor-local 복원 / publish<br/>[기반 구현, 공통 adapter 보류]"]
    H["공통 key · FeaturePath · RGL field adapter<br/>main 단일 소유 [보류]"] -.계약 handoff.-> B
    H -.메타데이터 재매핑.-> D
    H -.publisher field.-> G
~~~

범례: [구현]은 현재 소스에서 확인한 기반 동작, [계획]은 목표 순서, [보류]는 구현 전 공통 계약 또는 증거가 필요한 경계다. raytrace를 Noise CPU 단계가 대체하지 않는다. common-native와 sensor-cpu Noise는 한 출력에서 상호 배타적이다.

### 2.2 데이터, 스레드, 좌표와 handoff

~~~mermaid
flowchart TB
    GT["Game Thread<br/>UObject 설정·pose 조회<br/>capture sequence 발급 주체 미확정"]
    SNAP["값 snapshot<br/>StableSensorId + CaptureSequence<br/>RayKey와 immutable metadata"]
    NPRE["Noise angular-ray<br/>sensor-local 단위 방향"]
    DIV["Divergence 보조 sample 생성<br/>후보 데이터 계약은 handoff"]
    CONV["FRGLCoordinateConverter<br/>UE cm / 왼손 → RGL m / 오른손<br/>센서 원점 유지, Y 부호 반전"]
    RGL["공통 noise-free RGL raytrace<br/>GPU 교차 계산"]
    COMPACT["compact 결과 + RGL_FIELD_RAY_IDX_U32<br/>배열 위치를 identity로 사용 금지"]
    META["main adapter<br/>capture sidecar로 센서/ray/sample/return 복원"]
    NPOST["Noise hitpoint → distance<br/>센서 원점 기준, XYZ와 distance 동기화"]
    PUB["main 소유 fields / publisher"]
    WORKER["Worker<br/>복사된 값·배열만 처리<br/>UObject 직접 접근 금지"]
    GT --> SNAP --> WORKER --> NPRE --> DIV --> CONV --> RGL --> COMPACT
    COMPACT --> META --> NPOST --> PUB
    META -.ReturnOccurrence와 후보 중복/동률 규칙 미결정.-> MAIN["main + Divergence handoff"]
    NPOST -.단위·field adapter 승인.-> MAIN
~~~

입력 위치 FVector는 센서-local UE basis의 값이며 길이 단위는 변환 경계에서 cm 규칙으로 명시한다. MinimumRangeMeters, MaximumRangeMeters, DistanceMeters는 m이고 방향 벡터는 단위가 없는 값이다. UE→RGL 변환은 FRGLCoordinateConverter만 사용한다. 거리 Noise 후 P′=O+d′u를 만족시키고 distance도 d′로 맞춘다. 센서 위치를 월드 원점으로 치환하지 않는다.

Game Thread에서 UObject 설정과 pose를 읽어 불변 snapshot을 만든 뒤 Worker에 값·배열을 전달한다. Worker는 UObject를 찾지 않는다. capture가 진행 중일 때 새 요청을 버리는 현재 DropNewest, depth 1 동작을 유지한다. process-global Scene과 graph의 실행·갱신·해제 순서는 main 통합 경계가 소유하며, graph 실행 중 graph를 수정·파괴하지 않는다.

### 2.3 공통 식별과 기준 경로

- CaptureKey = (StableSensorId, CaptureSequence)
- RayKey = (CaptureKey, LocalRayIndex, DivergenceSampleIndex)
- ReturnKey = (RayKey, ReturnOccurrence)
- FeaturePath ∈ {zero, common-native, sensor-cpu}

원 ray sample index는 0, 보조 sample은 고유 index다. compact 후에는 RGL_FIELD_RAY_IDX_U32와 capture별 immutable metadata를 함께 사용한다. dual return에서는 같은 ray index가 반복될 수 있으므로 배열 순번만으로 후보를 식별하지 않는다. StableSensorId 발급 주체와 보존기간, CaptureSequence 공급자, ReturnOccurrence의 후보 생성·정렬 의미는 main handoff에서 결정한다. Noise 하위 모델 난수 key는 stable sensor ID, capture sequence, local ray index, divergence sample index, model tag를 포함한다. multi-return 후보 간 난수 상관은 아직 결정하지 않는다.

한 출력에는 zero identity, common-native, sensor-cpu 중 하나의 FeaturePath만 적용한다. native noise와 CPU Noise의 중복 적용은 금지한다. strongest/final return 정책과 Intensity 의존성은 아직 공통 계약으로 고정되지 않았다.

## 3. 입출력·좌표·단위 계약

| 하위 모델 | 적용 시점 | 입력 | 출력 불변식 | 허용 오차 |
|---|---|---|---|---|
| Angular-ray | raytrace 전 | sensor-local origin, unit direction, ray ID; mean/stddev degree, 내부 radian | 방향만 바뀌고 실제 Scene raytrace가 새 교차점을 계산. miss를 hit로 만들지 않음 | 방향 norm, angular mean/stddev tolerance는 N-01에서 고정 |
| Angular-hitpoint | raytrace + compact + candidate 처리 후, 변환/publish 전 | valid hit의 O, P, 방향, 거리 m, ray/return metadata | P=O+d·u′로 XYZ·direction·distance 동기화. miss와 모든 ID 보존 | 위치·거리·분포 tolerance는 N-01에서 고정 |
| Distance | angular-hitpoint 다음 | valid hit, 거리 d m, bias m, base sigma m, rise m/m | sigma(d)=base+rise·d 후보식을 검토; d′ 적용 후 P′=O+d′u 및 distance=norm(P′−O)=d′ | 편향·분포·clamp tolerance는 N-01에서 고정 |

각도 Gaussian은 degree 파라미터를 내부 radian으로 바꾸며, 평균/표준편차, azimuth/elevation 축 순서, zero 설정 의미와 비정상 입력 처리는 Noise 01·02의 결정과 main 공통 계약을 대조해 N-01에서 동결한다. 거리의 음수 clamp 및 d=0 처리는 테스트 임계값을 고정하기 전에 결정한다. tolerance를 결과에 맞춰 사후 조정하지 않는다.

compact의 raw yield field, hit origin 복원, return 후보와 ROS PointCloud/PointCloud2의 최종 fields·frame·topic 분리는 main adapter가 결정한다. raw yield field가 hit metadata를 모두 제공하지 않으면 sidecar 계약을 main이 추가한다.

## 4. 구현 단계와 완료 게이트

설계 상태 축은 [계획], [구현], [검증], [측정], [보류]다. 시험 실행 축은 별도로 not_run, passed, failed, blocked를 사용한다. 계획서·진척도 도구·HTML 검사는 physical model 증거가 아니다.

~~~mermaid
flowchart TD
    S0["N-00 기준선 [구현]"] --> S1["N-01 계약 [보류]"]
    S1 --> S2["N-02 순수 계산 [계획]"]
    S2 --> S3["N-03 main handoff [보류]"]
    S3 --> S4["N-04 공통 adapter [보류]"]
    S4 --> S5["N-05 기능 회귀 [계획]"]
    S5 --> S6["N-06 통계/A-B/성능/10센서 [보류]"]
    S1 -. main 결정 필요 .-> M1["단위·key·tolerance"]
    S3 -. interface 승인 .-> M2["main adapter owner"]
    T["별도 시험 축: not_run → passed 또는 failed<br/>선행조건 미충족 시 blocked"]
~~~

그림 범례: 상자 안의 [구현]/[계획]/[보류]는 설계·진척 상태다. 시험의 not_run/passed/failed/blocked는 실제 실행 결과 상태여서 설계 상태를 자동 변경하지 않는다. not_run은 실패가 아니다. blocked는 선행 handoff나 실행 환경이 없어 실행할 수 없음을 뜻한다. 각 N 단계의 시험은 ID별 run ID와 raw path를 갖기 전에는 passed가 될 수 없다.

### N-00 — 기존 실행 기준선 조사 [구현]

- Owner: Noise가 소스와 설정을 기록하고, 공통 결과 해석은 main.
- 선행조건: 없음.
- 입출력/산출물: 독립·통합 native graph 순서, 설정 기본값, 현재 publish fields, pending/lifecycle 확인표. 산출물은 이 문서의 기준선 절.
- 허용 경로: 소스 읽기; Noise 문서만 수정 가능. 공통 코드 수정 금지.
- 검사 ID: N-SRC-01, 기존 source inspection. 명령은 조사 명령이며 자동화 test가 아니다: rg -n "AngularNoise|DistanceNoise|RGL_FIELD_RAY_IDX_U32|CaptureSequence" Plugins/RGLUnreal/Source/RGLUnreal
- 환경: UE 5.8 Win64 / RGL 0.21.0 source tree 확인. GPU 실행 불필요.
- 판정: 소스와 문서 사실이 일치하면 baseline 조사 완료; 구현·테스트 통과로 승격하지 않는다.
- 근거/실행 ID/raw: 현재 source path 위에 인용. 이 문서 작성 ID와 raw experiment path는 없음.

### N-01 — Noise 계약 확정 [보류]

- Owner: main이 CaptureKey/RayKey/ReturnKey, FeaturePath, 공통 units/adapter 결정; Noise는 세 하위 모델 계산 제안과 test invariant 제공.
- 선행조건: main-owned 최신 AGENTS, convention, implementation plan, protocol 검토와 Noise 01·02 대조.
- 입출력: hit/ray 필드, sensor-local cm/m 경계, seed 직렬화, enabled/zero 의미, invalid/NaN/inf, d=0/clamp, metadata mapping, 각 tolerance 후보.
- 산출물/허용경로: main은 공통 문서/타입/adapter를 소유. Noise는 01/02와 이 문서의 module 계약만 수정.
- 제안 검사 ID: N-CON-01, contract review; N-CON-02, serializer/key deterministic vector review. 자동화는 미구현.
- 제안 실행: git diff --check와 key/table review. 구현 test command 아님.
- 환경: 소스/문서 리뷰만, UE/GPU 불필요.
- 성공: main이 tuple, unit boundary, hit origin, seed/correlation 및 tolerance freeze를 승인하고 Noise 01/02와 protocol link가 정합.
- 실패/보류: ReturnOccurrence 또는 cm/m가 애매하거나 main 공통 field 미승인일 때 보류 유지.
- tolerance: N-01 통과 시 표본 수, 통계량별 절대/상대 허용치와 경계 표적 기준을 N-05/N-06 실행 전에 고정.
- 근거/실행 ID/raw: 승인 기록과 commit ID를 추가해야 함. 현재 미확인.

### N-02 — 순수 CPU Noise 계산과 단위 시험 [계획]

- Owner: Noise.
- 선행조건: N-01.
- 입출력/산출물: Noise-owned RGLNoisePreprocessor.cpp 및 RGLNoise 전용 tests. Ray/hit snapshot 값만 입력으로 받으며 UObject/native graph 접근 없음.
- 허용 경로: Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLNoisePreprocessor.cpp, Private/Tests/RGLNoise, Noise 문서. public shared types 변경은 main handoff 후.
- 제안 test IDs/내용: N-UT-01 disabled/zero identity; N-UT-02 고정 key 재실행 일치와 각 key 축 변경; N-UT-03 angular mean/stddev 표본 통계; N-UT-04 hitpoint XYZ/distance/ray metadata sync 및 miss identity; N-UT-05 거리 편향·거리 의존 sigma·finite/nonnegative 결과.
- test 상태: 모두 미구현, not_run.
- 제안 명령: <UE58>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe GP.uproject -NullRHI -unattended -ExecCmds="Automation RunTests RGL.Noise; Quit" -TestExit="Automation Test Queue Empty". 경로는 머신 환경에 맞춰야 하며 현재 실행한 명령이 아님.
- 환경: Win64, UE 5.8 Editor automation, RGL/CUDA/ROS DLL 로드 조건은 환경 문서 확인. GPU 정확도/성능 판정 없음.
- 성공: 계약 표의 불변식·N-01 tolerance 모두 통과; 하나라도 실패 또는 비정상 값 전파 시 수정 후 재실행.
- 완료 근거: test result, commit, 실행 ID, 환경 manifest, 설정 hash와 raw test output 저장; 현재 없음.

### N-03 — main interface handoff [보류]

- Owner: Noise가 adapter 입력/출력 요구안을 전달, main이 공통 interface 승인; Divergence는 candidate metadata를 협의.
- 선행조건: N-01 계약 승인 및 N-02 순수 계산 review.
- 입력/출력: capture snapshot → Noise ray/hit batches → adapter field map; RGL ray index와 sidecar 원래 센서/샘플/return occurrence의 양방향 map.
- 산출물/허용경로: Noise module 문서의 proposal 또는 Noise 전용 API. 공통 FRGL types, subsystem, PointCloud fields는 main 소유.
- 제안 검사: N-HO-01, type/API and field mapping review; N-HO-02, multi-return duplicate ray index vectors. 미구현, not_run.
- 실행/환경: 문서/API review와 synthetic metadata vectors; GPU 필요 없음.
- 성공: main과 Divergence가 StableSensorId, CaptureSequence, ReturnOccurrence와 compact/raw field semantics를 명시 승인.
- 보류: strongest/final return 의미, candidate tie/duplicate order, 여러 후보 Noise correlation, raw yield와 publisher field 전달이 결정되지 않음.
- 근거/실행 ID/raw: main handoff issue/decision link 및 vector output이 있어야 함; 현재 없음.

### N-04 — 공통 adapter와 독립/통합 연결 [보류]

- Owner: main 단일 소유. Noise는 main이 제공한 interface로 계산 helper만 유지.
- 선행조건: N-03 handoff 승인, N-02 tests 통과, shared RGL Scene lifecycle 설계.
- 입출력: Game Thread snapshot, FeaturePath, per-sensor settings, compact result와 immutable sidecar; 출력 point fields.
- 산출물/허용경로: subsystem, common types, raw RGL fields, publisher는 main 경로. Noise는 shared adapter를 직접 수정하지 않음.
- 제안 검사 ID: N-AD-01 native/CPU mutual exclusion; N-AD-02 compact remap + repeated ray index; N-AD-03 DropNewest depth 1; N-AD-04 pending task, graph update/release, sensor unregister, World shutdown and process-global Scene serialization.
- 제안 실행: <UE58>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe GP.uproject -NullRHI -unattended -ExecCmds="Automation RunTests RGL.Noise.Adapter; Quit" -TestExit="Automation Test Queue Empty". 미구현 제안.
- 환경: UE 5.8 Win64; 필요한 RGL/CUDA/ROS native dependency 확인. publisher 수신은 separate subscriber check.
- 성공: zero/native/CPU 경로가 상호 배타적, 원 센서·ray·return mapping 0 error, Scene lifecycle regression pass.
- 실패: duplicate Noise, metadata 손실, graph in-flight mutation, DropNewest 계약 변경 또는 순서 경쟁이면 adapter 미완료.
- tolerance: metadata exact; float tolerance는 N-01 freeze; 실험 threshold는 protocol/main 승인.
- 근거/run/raw: 실제 main commit와 Unreal automation log, run ID; 현재 없음.

### N-05 — 기능·분포·경계 회귀 [계획]

- Owner: Noise test owner; test baseline and adapter integration main.
- 선행조건: N-02 및 N-04 통과, N-01 tolerance 동결.
- 제안 test IDs: N-FN-01 평면 표적 angular-ray; N-FN-02 angular-hitpoint 표면 이탈과 거리 동기; N-FN-03 근/원거리 distance sigma; N-FN-04 thin target/edge miss-hit 경계; N-FN-05 10개 센서 값 차이·seed 독립성; N-FN-06 hit/miss/invalid input.
- 상태: tests 미구현, not_run.
- 제안 실행: Scripts\Run-RGLSceneTests.cmd는 현재 RGL.* 전체 및 FPS 시험을 포함하므로 범위를 먼저 확인한다. Noise 전용 실행은 N-02에 제안한 Editor automation filter가 실제 등록된 뒤 사용한다. 이 명령은 아직 제안이다.
- 환경: UE5.8 Win64; 10 sensor map의 저장 가능한 기존 asset 사용 여부를 사전 확인한다. 신규 장면 생성 스크립트는 asset 저장 여부 확인 없이 실행 금지.
- 성공/실패: N-01에서 freeze한 통계·경계 tolerance 안이면 통과; 표본 수 부족·선택 편향·miss 변경·동기화 오차면 실패.
- tolerance 시점: 시험 구현 전에 확정하고 첫 결과 뒤 바꾸지 않는다.
- 근거/run/raw: sensor pose/scene/config hash, seed/key vector, per-ray output와 summary를 고유 run ID 아래 저장. 현재 run ID/raw path 없음.

### N-06 — 독립/통합 A/B, 성능, 10센서 데모 [보류]

- Owner: main이 비교 환경·공통 integration과 publisher를 고정; Noise가 model result와 noise statistics 제공.
- 선행조건: N-05 기능 통과, N-04 통합 adapter, main protocol handoff 완료.
- 비교: protocol의 I-Z, I-N, U-Z, U-C와 I-N 대 U-C 외에 구조 효과와 model 효과를 분리하려면 I-C가 필요하다. I-C/U-C 및 관련 조합 시험 조건·판정은 main이 protocol에 추가/승인해야 한다. 각 하위 모델 단독 및 승인된 조합도 기록한다.
- 성능: 같은 GPU에서 조건을 순차 실행한다. 비동기 submit 시간만 GPU 완료 시간이라 부르지 말고 GPU completion/wait와 CPU 처리, publisher를 구분한다. DropNewest dropped/completed scan과 latency를 함께 기록한다.
- 환경: 동일 Scene/pose/ray/range/return/publish setting; UE5.8, RGL0.21.0, CUDA12.8, OptiX7.2, GPU/driver, ROS2 Jazzy/rmw_fastrtps_cpp/domain42 식별. 예열 10초, 측정 30–60초, 조건별 최소 3회는 protocol과 실제 머신 조건 재확인.
- 제안 실행: Scripts\Run-RGLFpsBenchmark.cmd 또는 Scripts\Run-RGLSceneTests.cmd는 실제 내부 범위를 확인하고 동일 조건으로 serial run할 때만 사용한다. 미실행 시험용 제안이며 지금 실행하지 않았다.
- 성공: N-01의 Noise tolerance/통계 기준 충족, sensor별 차이 재현, run 전부 raw 보존, 완료 point/frame/topic 분리와 p50/p95/p99 등 protocol 기준 충족. 통과 범위만 [검증]/[측정]으로 기록.
- 실패/보류: 센서별 차이 미구분, 정확도 tolerance 초과, dropped scan 누락, GPU 시간 미동기화, raw/config/환경 누락이면 판정 보류.
- 근거/run/raw: 실행 ID별 새 폴더를 만들고 config hash, commit/worktree, environment manifest, raw ray/hit/stat/timing, subscriber 기록을 보존한다. 기존 raw를 덮어쓰지 않는다. 현재 없음.

## 5. 자동화 테스트와 판정 요약

| 설계 단계 | 제안 시험 | 현재 시험 상태 | 증거 요구 |
|---|---|---|---|
| N-02 순수 계산 | N-UT-01…05 | not_run, 미구현 | 자동화 결과 및 deterministic vectors |
| N-03 handoff | N-HO-01…02 | not_run, 미구현 | main/Divergence 계약 승인 |
| N-04 연결 | N-AD-01…04 | not_run, 미구현 | Editor automation, lifecycle, mapping |
| N-05 기능/분포 | N-FN-01…06 | not_run, 미구현 | scene별 raw ray/hit, 허용오차 판정 |
| N-06 A/B/성능 | N-AB-01 및 N-PF-01 | not_run, 미구현 | 고유 run ID, 동일 조건, raw timing/stat |

실패는 구현 실패, blocked는 선행 계약/환경 때문에 실행 불가, not_run은 아직 실행하지 않음을 뜻한다. 결과를 만들지 않은 상태를 failed로 표시하지 않는다. documentation 또는 tool scope 증거는 계획·프로그램의 존재만 뒷받침하며 physical_model/integration/measurement scope를 대신하지 않는다.

## 6. 진척도와 main handoff

progress.json의 worktree와 branch는 작성 당시 source provenance다. 실행 중인 checkout의 실제 Git branch와 .codex/parallel-worktree.json role/module은 tools/progress_visualizer.py가 별도로 확인·표시한다. 따라서 병합된 main은 Noise provenance를 현재 main branch라고 오인하지 않고 이 자료를 검증·렌더링할 수 있으며, Noise 외 다른 feature role은 거부한다. evidence 경로와 --output containment는 __file__에서 찾은 실행 중 checkout root에 한정한다. JSON 오류, 기록 누락, 누락 evidence는 미확인으로 보여준다. 완료율로 물리 상태를 자동 승격하지 않는다. 기본 명령은 tools/README.md에 있다.

### main에 남긴 결정 요청

1. StableSensorId와 CaptureSequence의 발급자·수명·재사용 방지 및 worker snapshot 전달.
2. 공통 CaptureKey/RayKey/ReturnKey, ReturnOccurrence의 capture-local 의미와 Divergence 후보 중복/동률 결정.
3. multi-return 후보 간 Noise sample 상관 규칙 및 Noise가 후보들을 변경하는 순서.
4. strongest/final return과 Intensity 평가 순서·입력 우선순위.
5. FRGLPhysicalHit FVector의 실제 센서-local UE cm 경계, 거리 m 필드와 변환 횟수; sensor origin 보존 및 hitpoint/distance XYZ unit test 기준.
6. main 단일 owner의 CPU/native FeaturePath adapter, raw RGL yield field, compact sidecar 및 publisher field/frame/topic 전달 계약.
7. I-C, U-C와 zero/native/CPU 조합을 추가한 비교 matrix, 같은 GPU serial run의 완료 동기화와 tolerance·측정 판정의 protocol 변경.
8. process-global RGL Scene 실행/갱신/해제 순서, pending task와 DropNewest depth 1 lifecycle 회귀 기준.

문서 내 Mermaid 그림·링크·Python 도구가 정상이어도 위 handoff나 물리 시험이 완료된 것은 아니다. 실센서 calibration 이전에는 Sim-to-Real 검증 완료라고 표현하지 않는다.
