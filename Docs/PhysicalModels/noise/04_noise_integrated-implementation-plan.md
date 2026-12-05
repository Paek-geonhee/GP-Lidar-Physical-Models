# Noise 통합 구현 계획과 진척 안내 [계획]

[검증] N-NATIVE-POST-BATCH-01은 CPU 발산 뒤 native 후처리의 통합 제출을 담당한다. 프로필별 native/CPU 혼합 출력, 오류·종료, 실제 10센서 제출 및 지연을 확인했다. [단계 기록](stage-records/N-NATIVE-POST-BATCH-01.md)

## 2026-10-31 최종 완료 조건 보강: native 기능과의 호환성 [계획]

사용자 요구에 따라 Noise CPU 레이어의 완료에는 native RGL 발산·return·신호 처리와의 결합 검증을 포함한다. 공통 계약은 [main 구현 계획](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md), 알고리즘 경계는 [01](01_noise_research-plan.md)·[02](02_noise_core-concepts.md), 실행 행렬·판정은 [공통 실험 규약](../../EXPERIMENT_PROTOCOL.md)의 2026-10-31 절을 따른다. 세 문서의 기존 단일 특성 API/CPU 비교 의무를 유지한다.

N-01/N-03에서 물리 trace 입력과 측정 출력, ReturnKey·native 내부 sample의 노출 한계를 구분하고, N-04에서 독립/통합 adapter·필요 field readback·native 효과 중립화·원본 신호 보존을 연결한다. N-05는 실제 native 발산과 단일/복수 return의 귀속·선택·intensity 불변을, N-06은 같은 기능 설정을 고정한 정확도·성능·drop·원본 수신·공통 4→10센서 시각 gate를 확인한다. 제안 시험이며 새 등록/실행 ID는 없다.

FIRST 전용 연결이나 synthetic sample/slot 검증만으로 이 조건을 완료하지 않는다. 현재 미지원 조합은 명시적 거부를 유지하고 해당 항목을 보류한다. 기존 N-AR/N-HPD/N-OPT의 범위와 상태, 미완료 legacy stage는 그대로 유지한다. Noise가 Divergence 후보 생성이나 별도 Intensity 모델을 대신 구현하는 요구가 아니며, 다른 두 모듈의 CPU 구현을 native 호환성의 필수 선행 조건으로 만들지 않는다.

**[공통 시각화 규약 — 2026-10-27, 신규 실행별 적용]** 무렌더링 실제 PIE에서 개별 RGL·통합 RGL·통합 전처리 3케이스×4센서의 유효성을 먼저 확인하고, 같은 profile을 10센서 실제 씬으로 확대해 시각 자료를 확보한다. live ROS 2 수신 확인 후 RViz2를 직접 구독하며 replay하지 않는다. [공통 규약 §10](../../PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [실험 프로토콜 §3.5](../../EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)의 실행/산출물·게이트를 따르며 기존 stage/test 상태는 이 문서 추가로 변경하지 않는다.

- 기준일: 2026-10-18 (Asia/Seoul)
- 담당 모듈: Noise
- worktree 계약: C:/Users/user/Desktop/GP-noise, feature/noise-preprocessing, GP-PARALLEL-1
- 적용 문서: main 소유 공통 문서와 Noise 01·02·03을 함께 읽고 작성
- 기준 링크: [Noise 01](01_noise_research-plan.md), [Noise 02](02_noise_core-concepts.md), [Noise 03](03_noise_literature-summary.md), [main 현황](../../../../GP/Docs/PROJECT_STATUS.md), [main 로드맵](../../../../GP/Docs/PROJECT_ROADMAP.md), [main 구현 계약](../../../../GP/Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md), [main 실험 프로토콜](../../../../GP/Docs/EXPERIMENT_PROTOCOL.md), [GP-PARALLEL-1](../../../../GP/Docs/PARALLEL_DEVELOPMENT_CONVENTION.md), [도구 사용법](tools/README.md)
- 판정 주의: 이 문서는 계획이다. 문서·도구 검사는 물리 Noise 구현, 통계 검증, 성능 측정 또는 Sim-to-Real 검증이 아니다.

## 2026-10-25 구현 반영: N-AR-01 Angular-ray 프로토타입 [검증]

### N-AR-05 — 3/3/3/1 그룹 시각화 [검증]

StreetCanyon의 기존 비영 pose10센서에 A=.1°×3/B=3°×3/C=10°×3/Off×1을 적용한다. Editor-only 하네스 profile 선택과 그룹 표시를 추가하며 운영 기본값·Noise 수식은 유지한다. 분포·no-noise·I-C/U-C 대응을 검증한 새 실행의 실제 PIE/RViz GIF 및 MP4를 남긴다. [단계 기록](stage-records/N-AR-05.md).

후속 사용자 요청의 최종`separated-lines`는 그룹3개를 각각한직선에놓고, 기존반복건물을보는focused H/V±.1° 진단pattern과그룹별동일40m카메라를사용한다. `streetcanyon-grouped-lines-20261025-01`120cells/2,643,840각 및 I-C/U-C660,960hit XYZ/distance0m·Off54회 동일·외부30stream/12groups·전체9회귀와GIF7/MP4 7을 검증했다. PCD높이std 그룹평균 .04256/.92789/2.63068m으로 퍼짐 차이를 관측했다. 운영기본값·기존360° 성능값은 변경하지 않는다.

### N-AR-06 — 기존 360° whole-layout 검증 [구현]

앞선 focused FOV 결과와 구별해 기존72×17(1224 rays/sensor), range0.01–100m를 유지한 StreetCanyon 10센서3/3/3/1 배치와 whole-scene PIE camera를 추가했다. angle distribution, same-ray zero-hit displacement, Off identity, CPU individual/unified correspondence, PIE GIF/MP4는 검증했다. ROS source/group receive도 확인했으나 RViz window screenshot API activation error로 RViz visual material은 만들지 못했다. stage는 완료/commit 게이트로 승격하지 않으며 이 미완료 조건은 [단계 기록](stage-records/N-AR-06.md)에 둔다.

### N-AR-04 — 사용자 정의 세 케이스 종합 비교 [측정]

①개별 비동기+센서별 native Noise, ②기존 통합 비동기+ray 병합 뒤 공통 native Noise API, ③통합 비동기+센서별 CPU Angular-ray를 비교한다. 주기10센서 전체 완료 latency·실제 offscreen World frame FPS·완료/drop·분포/원점 정확도를 함께 수집한다. ②의 특성 상실도 결과에 포함하며 유효 U-native gate로 승격하지 않는다. 기존 NullRHI 자료와 새 rendered 조건을 혼합하지 않는다. [N-AR-04 기록](stage-records/N-AR-04.md)을 따른다.

세 케이스×두 World 조건×3반복의 새 D3D12 측정과 정확도180cells 수집을 완료했다. ③대① 전체주기 평균 latency-12.97%·평균 World FPS+15.79%인 반면 busy-drop0.28%→0.61%다. ①·③ profile60/60, ②6/60이며 원점·거리도 불일치했다. PPT16장과 원시/통계 경로는 단계 기록을 따른다. 세 케이스 종합 비교만 [측정]이며 동일모델 통합 효과나 전체Noise gate로 확대하지 않는다.

### N-AR-02 — 운영 Angular-ray adapter·World capture 관리자 [검증]

사용자 후속 요청으로 실제 `URGLidarSensorComponent`와 `URGLUnifiedLidarSubsystem`에 Angular-ray만 연결했다. World 관리자에 관리 ID/GUID/sequence·요청/완료/실패/drop 이력을 두고 개별/통합의 CPU 입력은 canonical float world snapshot 경계를 공유한다. 동일 World Stop/Start·전환은 등록을 유지하고 종료 때 해제한다. process-global native 실행/Scene 갱신/파괴는 같은 잠금으로 직렬화하며 drain은 잠금 밖에서 수행한다. 기본값은 native 유지, CPU Angular-ray 선택은 별도 플래그다. 비영 native Distance와 CPU Angular-ray 조합은 원점 adapter가 없으므로 명시적으로 거부한다. `runtime-accuracy-regression-20261025-07`의 전체9회귀·180cells/1,982,880각·동일키324,523hit XYZ/distance0m·외부10topic을 통과했다. 정확한 범위·실패 이력·명령은 [단계 기록](stage-records/N-AR-02.md)을 따른다.

### N-AR-03 — StreetCanyon 운영 비교·PDF/PPT 보고 [측정]

같은 실행 구조의 I-N/I-C, 원점이 검증된 U-N/U-C, 같은 키의 I-C/U-C와 zero 대응을 분리한다. 기존 U-native는 먼저 원점을 진단하고 동등하지 않으면 blocked로 기록한다. 지원하는 성능 셀은 동일 World 전환과 매 조건 PIE World 재생성에서10초 예열·30초 측정·3반복, 동일10Hz 요청·발행 조건으로 측정한다. 처리/submit/완료대기/latency/요청·수락·완료·실패·drop을 분리하고 +10% latency/추가busy-drop 없음 기준을 실제 판정한다. 목표 미달도 결과로 보존하며 N-06 전체 완료로 승격하지 않는다. 실행 후 PDF 보고서와 PPT 초안으로 이전 증거와 새 운영 결과를 구분한다.

최종 GPU 모니터링 clean run의 I-N/I-C6반복은 모두 gate passed,72,000정상요청 drop/실패/미완료0, GPU 시작0%/측정max2%/clock1,605MHz다. PDF15쪽/PPT16장과 전체페이지 QA를 완료했다. U-native 원점/축 gate는 blocked이며 전체 N-06을 완료로 바꾸지 않는다. 실행 ID·이전 부하 제보에 따른 제외·실패 이력·정확한 명령은 [N-AR-03 기록](stage-records/N-AR-03.md)을 따른다.

[검증: 비영 pose·실제 씬 보충] `posed-10-20261025-03`, 사용자 지정 `streetcanyon-10-20261025-02`, 보조 `openfield-10-20261025-02`의10센서 시험을 [기록](stage-records/N-AR-01-posed-scenes.md)에 연결한다. canonical world snapshot의 I-Z/U-Z와 I-C/U-C, native/CPU120cells, 실제 Scene·외부30streams·PIE/RViz GIF를 검증했다. 초기 수치 경계 실패는 보존했다. N-AR-01의 부분 범위이며 N-01~N-06 전체 완료·운영 adapter·성능으로 승격하지 않는다.

사용자의 Angular-ray 전처리 프로토타입 요청에 따라 N-02/N-04/N-05의 **부분 구현**을 독립 단계 `N-AR-01`로 추적한다. Angular-ray에 필요한 pose·v1 key·invalid 정책을 01·02와 공통 구현 계약 §4.1에 구체화했다. 전체 Noise 계약 N-01이나 세 모델 순수 계산 N-02, 운영 통합 N-04~N-06은 완료 처리하지 않는다. 기존 stage 의존성과 필수 검사도 제거하지 않는다.

- 목적/비범위: sensor-local 전체 pose의 RGL Y→X Gaussian 전처리. 운영 B 관리자·GUID 저장·busy sequence·후처리·Content/native 교체는 제외한다.
- stage/입출력: 월드 pose·발산·raytrace 전, rigid FTransform의 translation cm/UE basis·rotation과 값 key/settings → 같은 pose·주입각 H/V radian. 내부 origin offset m, disabled/all-zero exact bypass. 자세 나머지 축을 버리는 방향 재구축은 하지 않는다.
- 식별자: 전체 GUID·uint64 seed/sequence·원래 ray/sample0·angular-ray tag·H/V tag. FNV-1a64 little-endian 직렬화 v1·SplitMix64·Box–Muller와 거부 정책은 [02](02_noise_core-concepts.md#2026-10-25-angular-ray-프로토타입-구체화)에 고정했다.
- 기준선/검사: zero/native/CPU, native 결정론적 origin·축·순서, CPU/native 각각10센서×2축×3반복×N10,000, I-Z/U-Z 및 I-C/U-C fixture 대응·compact sidecar·경계hit→miss, 외부10topic 수신·원래 ray field 대응, Editor/Game 빌드·전체 RGL.*8개를 통과했다. 기존5%·1mm 기준을 사용한다.
- 근거/실행 ID: `angular-ray-20261025-final-01`, [단계 기록](stage-records/N-AR-01.md), [원시 분석](../../../Artifacts/NoisePrototype/angular-ray-20261025-final-01/analysis.json), `progress.json` N-AR-01. 실제 명령·source/DLL hash·환경·실패 시도도 기록했다.
- 남은 한계: 테스트가 만든 개별/batch RGL graph 연결이며 운영 컴포넌트/통합 subsystem CPU adapter는 없다. Native 확률 표본은 bitwise 대응하지 않으며 기존 U-native 원점을 정리한 기준선도 아니다. latency/drop·두 World 조건의 성능은 미측정이다.

아래의 “계산 .cpp·시험 부재”와 “실행 없음” 설명은 계획 작성 당시 기록이다. 현재 Angular-ray에 대해서는 이 절과 단계 기록이 우선한다. Angular-hitpoint·Distance 및 운영 연결 계획의 미완료 상태는 유지한다.

[검증: 통합 시각화 보충] `unified-extreme-20261025-02`: 동위치4센서 sigmaH/V=0/.01/1/5°를 개별 native, 통합 공통native(.1°), 통합 CPU 한 그래프로 비교했다. 적용각 양축 복원·72cells 통계·동일 입력 I-C/U-C·외부12topic·실제 PIE/RViz GIF8개를 [N-AR-01 보충 기록](stage-records/N-AR-01-unified-visual.md)에 연결한다. 공통native는 이종 profile 미보존 진단이며 운영 adapter·기존 비영 원점 정리·N-06 성능 완료를 의미하지 않는다.

## 공통 경로 선택·비교 계약 [계획] — 2026-10-24

Noise 전처리기를 개발·검증할 때 Divergence/return·Intensity는 기존 RGL API로 적용한다. 제안 선택 플래그 `bUseNoisePreprocessor`는 특성 자체가 활성일 때 `false=RGL API`, `true=CPU 전처리기`를 뜻하며, 물리 특성의 활성/비활성과 분리한다. 전처리기는 문서의 전·후처리 전체를 포함하며 적용 stage를 바꾸지 않는다. 현재 설정·실행 구현이 있다는 뜻은 아니다.

API 기준선과 이 플래그만 전환한 조건의 정확도·성능 비교를 필수로 수행하고, 다른 특성의 API 설정은 고정한다. 동일 특성의 native/CPU 효과만 상호 배타적이며 서로 다른 특성의 병용은 허용한다. `FeaturePath`는 특성별로 기록하도록 확장할 계획이다. 복수 전처리기 조합과 동일 CPU 모델의 독립/통합 비교는 별도 조건으로 둔다.

플래그·snapshot·중립화·지원 불가 조합은 [공통 구현 계획 §5.1–5.2](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), 비교 행렬·측정·판정은 [실험 프로토콜 §2.3](../../EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다. 이 계약을 기존 계약/handoff·통합·A/B 단계에 반영하며, 미지원 조합은 사유와 함께 보류하고 다른 특성을 임의로 끄거나 CPU로 대체하지 않는다. 감쇠 확장은 기존 보류 범위를 유지한다.

**[추가·수정 — 공통 B 구조]** 센서별 CaptureSequence·측정 이력은 World 센서 관리자가 보관·발급하고, 개별 센서와 통합 연산 subsystem은 공통 요청 정보를 사용한다. 전체 센서 등록과 통합 참여 목록을 분리하며 busy 판정 전 번호 발급, snapshot/result의 관리 ID·실험 키·sequence 전달, 안전한 담당 전환·공유 Scene 수명 검증을 추가한다. 기존 연산·ray 재분배·publisher는 유지한다. 정확한 변경 표와 순서는 [공통 구현 계획 §1.6](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따르며 main 소유 구현 과제다. 이 설계 확정으로 현재 stage/test 상태를 승격하지 않는다.

## 1. 문제와 범위

여러 LiDAR 센서의 ray를 하나의 비동기 RGL graph로 처리하면 Scene과 GPU 교차 계산을 공유할 수 있다. 공통 native Noise node에는 통합 ray마다 서로 다른 Noise 설정을 넣을 수 없으므로 센서별 특성이 사라질 수 있다. Noise를 raytrace 전 angular-ray 처리와 compact 후 angular-hitpoint·distance 처리로 분리하고, 기존 native 경로를 비교 기준선으로 남기는 것이 목표다.

Noise는 하나의 물리 특성 모듈이고 다음 세 하위 모델은 적용 단계가 다르다.

- Angular-ray: 센서-local ray pose에 RGL Y→X Gaussian 축 회전을 적용하고, 바뀐 방향으로 실제 raytrace를 다시 한다.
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
    GT["Game Thread<br/>센서 초기화 시 관리자에 ID 요청<br/>capture sequence는 관리자에서 발급"]
    SNAP["값 snapshot<br/>StableSensorId + CaptureSequence<br/>RayKey와 immutable metadata"]
    NPRE["Noise angular-ray<br/>내부 m 계산, 외부 위치 cm 유지"]
    DIV["Divergence 보조 sample 생성<br/>후보 데이터 계약은 handoff"]
    CONV["FRGLCoordinateConverter<br/>UE cm / 왼손 → RGL m / 오른손<br/>센서 원점 유지, Y 부호 반전"]
    RGL["공통 noise-free RGL raytrace<br/>GPU 교차 계산"]
    COMPACT["compact 결과 + RGL_FIELD_RAY_IDX_U32<br/>배열 위치를 identity로 사용 금지"]
    META["main adapter<br/>capture sidecar로 센서/ray/sample/return 복원"]
    NPOST["Noise hitpoint → distance<br/>내부 위치·원점·거리 m<br/>외부 위치 cm·거리 m 동기화"]
    PUB["main 소유 fields / publisher"]
    WORKER["Worker<br/>복사된 값·배열만 처리<br/>UObject 직접 접근 금지"]
    GT --> SNAP --> WORKER --> NPRE --> DIV --> CONV --> RGL --> COMPACT
    COMPACT --> META --> NPOST --> PUB
    META -.ReturnOccurrence와 후보 중복/동률 규칙 미결정.-> MAIN["main + Divergence handoff"]
    NPOST -.단위·field adapter 승인.-> MAIN
~~~

입력 위치 FVector는 센서-local UE basis의 외부 cm 값이다. **CPU Noise 내부는 위치·원점·거리를 모두 m로 통일한다(A 방식).** 계산 진입에서 위치·원점에 `*0.01`, 외부 snapshot 반환에서 변경된 위치에 `*100`을 적용한다. MinimumRangeMeters, MaximumRangeMeters, DistanceMeters는 m이고 방향 벡터는 단위가 없다. 내부 m 값은 `P′=O+d′u`이며 **보정 후 d′는 음수도 보존한다(§3.2).** 외부 snapshot은 `abs(DistanceMeters)=norm(PositionSensorLocal-OriginSensorLocal)*0.01`을 만족한다. UE→RGL은 FRGLCoordinateConverter의 기존 cm→m·Y 부호 계약을 재사용하고 이미 m인 내부 값을 cm 입력에 직접 전달하지 않는다. 센서 원점을 월드 원점으로 치환하지 않으며 zero identity의 불필요한 왕복을 생략한다. [공통 구현 계획 §2.1](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#21-cpu-noise-내부-길이-단위--a-방식-계획-설계-결정-확정-구현-전)의 경계·회귀를 따른다.

Game Thread에서 UObject 설정과 pose를 읽어 불변 snapshot을 만든 뒤 Worker에 값·배열을 전달한다. Worker는 UObject를 찾지 않는다. capture가 진행 중일 때 새 요청을 버리는 현재 DropNewest, depth 1 동작을 유지한다. process-global Scene과 graph의 실행·갱신·해제 순서는 main 통합 경계가 소유하며, graph 실행 중 graph를 수정·파괴하지 않는다.

### 2.3 공통 식별과 기준 경로

- CaptureKey = (StableSensorId, CaptureSequence)
- RayKey = (CaptureKey, LocalRayIndex, DivergenceSampleIndex)
- ReturnKey = (RayKey, ReturnOccurrence)
- FeaturePath[각 물리 특성] ∈ {zero, common-native, sensor-cpu} [계획]

원 ray sample index는 0, 보조 sample은 고유 index다. compact 후에는 RGL_FIELD_RAY_IDX_U32와 capture별 immutable metadata를 함께 사용한다. dual return에서는 같은 ray index가 반복될 수 있으므로 배열 순번만으로 후보를 식별하지 않는다. 센서 ID 발급자는 사전 생성한 센서 관리자 `UWorldSubsystem`으로 확정했으며, 해당 World의 정상 센서가 초기화 시 요청하면 단조 증가 ID와 약한 참조를 등록하여 World 안에서 전역 관리하고 World 종료 시 정리한다(2026-10-24 사용자 결정, 구현 전). 동일 등록 센서의 재요청은 기존 ID를 반환하며 해제된 ID는 해당 World 수명 동안 재사용하지 않는다. 반복 실험은 센서 설정에 고정 실험 키 `StableSensorId`를 저장하고 관리자가 관리용 `SensorId`와 연결하는 A 방식으로 결정했다. 난수 키에는 반복별 고정 ExperimentSeed, 고정 실험 키, capture sequence, local ray index, divergence sample index, model tag를 사용하며, **Distance와 Angular-hitpoint에는 ReturnOccurrence를 추가하고 각도 H/V draw도 분리한다(§3.1·3.6).** GUID 최초 구성 자동 생성·저장은 §3.5로 결정했다. 생성/저장 callback·복제/동적 생성/충돌 정책, 개별 해제/종료 정리, CaptureSequence 초기 숫자·오버플로·센서 제거/재등록 연결, ReturnOccurrence의 정책 출력 슬롯 의미는 §3.4로 결정했으며 후보 동률/중복·직렬화·raw 필드 연결은 남은 과제다. 거리 표본의 return 간 독립성은 §3.1, 각도 축 회전과 Angular-hitpoint의 return별 표본은 §3.6을 따른다. 시간축 상관 모델까지 확정한 것으로 확대 해석하지 않는다.

한 출력의 각 특성에는 zero identity, common-native, sensor-cpu 중 하나의 FeaturePath를 기록한다. native Noise와 CPU Noise는 중복 적용하지 않으며, Noise 단독 전처리기 비교에서는 Divergence·Intensity의 API 적용을 유지한다. strongest/final return 정책과 Intensity 의존성은 아직 공통 계약으로 고정되지 않았다.

## 3. 입출력·좌표·단위 계약

| 하위 모델 | 적용 시점 | 입력 | 출력 불변식 | 허용 오차 |
|---|---|---|---|---|
| Angular-ray | raytrace 전·월드 변환 전 | sensor-local ray pose/원점·방향·ID; mean/stddev degree, 내부 radian | RGL Y→X와 동등한 pose 회전. hit/miss는 변경 ray의 교차 판정에 따름 | §3.6의 축·순서·pose 대응, 회전각 통계 |
| Angular-hitpoint | raytrace + compact + candidate 처리 후, 변환/publish 전 | valid hit의 O, P, 방향, 거리 m, ray/return metadata | P=O+d·u′로 XYZ·direction·distance 동기화. miss와 모든 ID 보존 | 위치·거리·분포 tolerance는 N-01에서 고정 |
| Distance | angular-hitpoint 다음 | valid selected return, 거리 d m, bias m, base sigma m, rise m/m, ReturnKey | sigma(d)=base+rise·d, return별 독립 Gaussian; 현재 hitpoint 방향을 보정축으로 XYZ·signed distance 갱신, 음수도 그대로 저장(§3.1–3.2) | 편향·분포 tolerance는 N-01에서 고정; clamp 없음 |

각도 Gaussian은 degree 파라미터를 내부 radian으로 바꾸며 RGL Y→X 축 회전·UE basis 대응·zero 의미는 §3.6으로 확정했다. 비정상 입력 처리·구체적 seed 직렬화는 Noise 01·02와 main 공통 계약을 대조해 N-01에서 고정한다. 보정 후 음수 거리는 §3.2에 따라 그대로 저장하며 d=0 입력은 §3.3의 API 우선 판정·잔여 예외 bypass를 따른다. tolerance를 결과에 맞춰 사후 조정하지 않는다.

compact의 raw yield field, hit origin 복원, return 후보와 ROS PointCloud/PointCloud2의 최종 fields·frame·topic 분리는 main adapter가 결정한다. raw yield field가 hit metadata를 모두 제공하지 않으면 sidecar 계약을 main이 추가한다.

### 3.1 거리 노이즈의 return별 독립 표본 — A 방식 [계획: 설계 결정 확정, 구현 전]

2026-10-24 공식 문서·로컬 native 소스 검토에 따른 권장안을 사용자의 계획서 기록 요청으로 반영한다. **같은 원래 광선에서 여러 return이 발생해도 거리 Gaussian 표본은 return마다 독립적으로 생성한다.** 센서별 `mean/base/rise`는 공유하지만 하나의 표준정규 표본을 모든 return에 재사용하지 않는다. 공유 표본 방식(B)은 return 간 상관을 추가하는 별도 모델이므로 현재 기본 경로에 넣지 않는다.

적용 흐름은 `angular-ray → Divergence sample 생성·RGL raytrace → compact·candidate/return 선택·재매핑 → angular-hitpoint → return별 distance → Intensity → 좌표 변환·publish`다. 선택된 유효 return만 처리하며 후보 생성·선택을 Noise가 대신하지 않는다. Worker는 Game Thread에서 고정한 센서 설정과 capture별 값/배열만 사용한다.

내부 m 단위에서 return k의 계산은 다음과 같다. `P_k`는 angular-hitpoint 처리 후 점, `O`는 해당 센서 원점이며 아래는 유효한 d>0·비음수 sigma 입력을 대상으로 한다. 보정 결과 d_raw_k의 부호는 제한하지 않는다.

```text
d_k = norm(P_k - O)
u_k = (P_k - O) / d_k
sigma_k = sigma_base + sigma_rise * d_k
z_k = Gaussian(Hash(ExperimentSeed, StableSensorId, CaptureSequence, LocalRayIndex,
                    DivergenceSampleIndex, ReturnOccurrence, "distance"))
d_raw_k = d_k + mean + sigma_k * z_k
// d_raw_k<0도 그대로 저장; d=0 입력은 §3.3의 bypass, invalid 입력은 별도 확정
P_out_k = O + d_raw_k * u_k
DistanceMeters = d_raw_k
// 외부 snapshot 저장 시 P_out_cm = 100 * P_out_k
```

**[수정] Distance는 angular-hitpoint가 만든 현재 방향을 보정축으로 유지한다.** 원래 발사 방향으로 XYZ를 재계산해 앞선 각도 오차를 지우지 않는다. d_raw<0이면 같은 축에서 센서 원점을 지나 반대편에 점이 놓이는 RGL 동작도 보존한다. 외부 위치 cm/거리 m, zero/disabled의 exact identity 및 metadata 보존은 기존 계약을 따른다. 기존 후보 `max(0, ...)`는 채택하지 않는다.

**[추가] return 난수 식별:** `ReturnKey=(RayKey, ReturnOccurrence)`를 distance seed에 반영한다. angular-ray는 return 생성 전이므로 ReturnOccurrence를 사용하지 않는다. compact 배열 순번·통합 batch offset·실행 thread를 seed로 쓰지 않는다. ReturnOccurrence는 compact 순서 변경에도 같은 실제 return을 가리켜야 하며, 정책 출력 슬롯 부여는 §3.4로 결정했다. 후보 동률/중복 규칙·필드 연결·직렬화는 main + Divergence handoff에서 확정한다. 이 규칙이 없으면 독립/통합 재현성 완료를 선언하지 않는다.

**근거와 확인 범위(접근일 2026-10-24):**

| 근거 | 확인 내용과 한계 |
|---|---|
| [RobotecAI Gaussian noise, develop](https://github.com/RobotecAI/RobotecGPULidar/blob/develop/docs/GaussianNoise.md), Distance noise 및 두 angular 절 | 거리 의존 선형 sigma·단위와 각 모델의 적용 의미를 설명한다. multi-return 난수 상관 규칙은 문서에 명시되지 않는다. |
| 로컬 `C:/Users/user/Dev/RobotecGPULidar/src/graph/GaussianNoiseDistanceNode.cpp`, `enqueueExecImpl` | `pointCount`별 계산과 난수 상태 배열을 준비한다. |
| 같은 checkout의 `src/gpu/gaussianNoiseKernels.cu`, `kAddGaussianNoiseDistance`; `src/gpu/helpersKernels.cu`, `kSetupRandomNumberGenerator` | point별 `curand_normal(&randomStates[tid])`, `base+distance*rise`, `curand_init(seed, tid, 0, ...)`를 확인했다. ray index별 공유 표본 처리는 확인되지 않는다. |

이는 공식 문서 열람과 로컬 소스 정적 분석이며 실행 ID/raw 실험 데이터는 없다. 로컬 checkout commit과 사용 DLL의 일치는 미확인이다. 프로젝트 README가 제시한 native 출처 commit `d615cd52fcf34bbe14a300375296d55fc9455c1e` 및 버전 0.21.0을 위 로컬 열람본의 검증된 식별자로 대체 표기하지 않는다. RGL의 point-index RNG와 CPU의 안정된 ReturnKey RNG는 표본별 bitwise 일치를 요구하지 않고 평균·표준편차·분위수 및 return 간 오차 상관을 비교한다.

**단계와 완료 조건 [계획]:** N-01에서 seed 직렬화·ReturnOccurrence·남은 입력 경계 정책·통계 허용치를 고정하고 protocol §7.4의 평가 단위/반복별 최소 10,000개를 적용한다. N-02의 N-UT-02/05에서 고정 ReturnKey 재실행, return별 별도 stream, 거리별 sigma와 angular-hitpoint 보정축 보존 및 §3.2의 음수 결과 보존을 검사한다. N-03/N-04의 N-HO-02/N-AD-02에서 repeated ray index·compact 재정렬의 귀속과 key 보존을 검사한다. N-05의 N-FN-03에서 sigma>0의 유효 입력에 대해 음수 출력도 포함한 표준화 잔차 `(d_out-d_in-mean)/sigma(d_in)`의 return 간 Pearson 상관계수의 절댓값이 protocol §7.6의 0.05 이하인지 검사한다. 음수 발생 건수·비율·최솟값도 별도 기록하며 통계에서 임의로 제거하지 않는다. N-06은 native/CPU의 통계 대응과 같은 입력·키를 사용한 독립/통합 CPU 재현성을 구분한다. 현재 모두 미구현·미실행이며 N-01 전체는 [보류]다.

### 3.2 음수 보정 거리의 native 방식 보존 [계획: 설계 결정 확정, 구현 전]

2026-10-24 사용자 결정: **RGL API의 계산 방식을 따라 보정 거리 d_out=d_in+오차를 음수여도 그대로 저장한다.** clamp, return 무효화/제거, 재추출, abs 변환, 원래 거리로 복구를 추가하지 않는다. 음수라는 이유만으로 IS_HIT·point count·ReturnKey를 바꾸거나 다른 후보를 재선택하지 않는다. 이는 유한한 정상 입력에서 생성된 음수 출력의 정책이며 d=0 입력·NaN/inf·invalid 설정까지 허용한다는 뜻은 아니다.

내부 m 단위에서 `u`는 angular-hitpoint 이후, Distance 보정 직전의 단위 방향이다. `P_out=O+d_out*u`와 `DistanceMeters=d_out`을 함께 저장하며, d_out<0일 때 출력점은 원점 반대편에 놓인다. 외부 snapshot의 위치는 cm로 반환하되 거리 필드의 부호는 유지한다. 불변식은 `dot(P_out-O,u)=d_out`, `norm(P_out-O)=abs(d_out)`이며 외부 cm 위치에는 `*0.01`을 적용한다. **거리 필드를 norm으로 다시 계산하면 음수 부호가 사라지므로 금지한다.** Distance 이후 adapter·저장·publish 경계에서도 부호를 암묵적으로 제거하거나 음수만 필터링하지 않는다. Intensity의 signed 거리 입력 해석은 main handoff에서 별도 명시하며 이 결정을 이유로 Noise 출력값을 변형하지 않는다.

근거(접근일 2026-10-24): [공식 develop 커널](https://github.com/RobotecAI/RobotecGPULidar/blob/develop/src/gpu/gaussianNoiseKernels.cu#L49-L66)의 `kAddGaussianNoiseDistance`는 원점 기준 점에 radial 오차를 더하고 `outDistances=inDistances+distanceError`를 저장한다. 로컬 동일 함수와 `src/api/apiCore.cpp`의 `rgl_node_gaussian_noise_distance`도 정적으로 확인했다. API는 base/rise의 비음수 설정을 검사하지만 보정 거리의 음수를 제한하지 않는다. `GaussianNoiseDistanceNode::enqueueExecImpl`은 point 수를 유지하고 `getFieldData`는 XYZ/distance 이외의 필드를 입력에서 전달한다. 현재 프로젝트의 compact는 거리 노이즈 전이므로 이후 음수 결과 제거를 뜻하지 않는다. 로컬 commit/DLL 일치 및 경계 사례의 실제 실행 검증은 미확인이며 실행 ID/raw 기록은 없다.

필수 회귀 [계획]: 오차를 주입할 수 있는 순수 계산에서 `d_in=0.02 m, 오차=-0.03 m`이면 `d_out=-0.01 m`와 원점 반대편 0.01 m의 점을 기대한다. 원점을 정확히 통과하는 d_out=0, 양수 출력, nonzero sensor origin·회전, cm/m 경계도 검사한다. N-UT-04/05·N-AD-02·N-FN-03/06에 signed 거리·XYZ 관계와 point count/metadata 보존을 반영한다. 음수 결과 자체는 실패가 아니며, 예기치 않은 clamp/drop/abs·비유한 값 누출·관계식 불일치가 실패다. 실제 N-01/전체 모듈 완료 상태는 승격하지 않는다.

### 3.3 유효성 판정의 RGL API 유지와 0거리 입력 계산 생략 [계획: 설계 결정 확정, 구현 전]

2026-10-24 사용자 결정: **물리 특성의 CPU 분리와 병용 가능한 유효성 처리는 RGL API를 그대로 사용하고, API로 해소되지 않는 0거리 hit는 계산하지 않는다.** 확인한 소스 경계에서는 아래 API를 Noise·Divergence·Intensity의 native/CPU 선택과 별개로 유지할 수 있다. 이는 정적 설계 판단이며 혼합 경로의 실제 연결·GPU 회귀·성능 통과를 뜻하지 않는다.

| 처리 | 유지할 native API와 판단 |
|---|---|
| ray별 측정 범위 | `rgl_node_rays_set_range`: 공통 범위 1개 또는 ray별 범위를 받는다. CPU에서 생성한 Divergence sample에도 원래 센서 range를 sidecar/입력 배열로 전달한다. |
| 범위 내 교차·hit 상태 | `rgl_node_raytrace`와 `RGL_FIELD_IS_HIT_I32`: Noise와 Intensity의 계산 경로를 바꿔도 native 교차와 범위 판정을 재구현하지 않는다. |
| non-hit 표시값 | `rgl_node_raytrace_configure_non_hits`: 필요 시 near/far non-hit의 거리 표시값을 설정한다. 기본값 infinity를 유지하며 이 결정을 이유로 0으로 바꾸지 않는다. 표시값이 0이어도 IS_HIT=false는 후처리 대상이 아니다. |
| non-hit 제거 | `rgl_node_points_compact_by_field(..., RGL_FIELD_IS_HIT_I32)`: 기존 compact를 유지한다. ray/sample/return은 배열 위치 대신 RAY_IDX와 immutable sidecar로 복원한다. |

**0의 의미를 분리한다.** (1) IS_HIT=false인 non-hit의 표시값 0은 API 판정/compact로 제외한다. (2) CPU hit 후처리 진입 전에 IS_HIT=true이고 센서 원점과 점이 일치하며 입력 거리도 0인 잔여 예외는 계산을 생략한다. (3) 정상 양수 입력에 Noise를 적용해 결과가 0 또는 음수가 된 경우는 §3.2대로 보존한다. (4) capture 전체 hit count가 0인 경우는 빈 결과의 정상 완료이며 요청 sequence와 완료 이력을 유지한다.

기본 최소거리 0.1 m에서는 원점 교차가 near non-hit로 제외되는 경로를 우선 사용한다. 최소거리를 0으로 바꾸거나 합성 입력으로 유효한 0거리 hit를 전달하는 예외까지 API가 안전하게 정규화해 준다고 가정하지 않는다. 로컬 native Distance 커널은 `normalize(P-O)`에 해당하는 연산을 사용하고 `Vector::normalized()`는 `*this/length()`이며 0 길이 분기가 없어, 유효한 0거리 입력의 별도 계산 대체 수단으로 채택하지 않는다. CPU Noise가 활성일 때 native Noise를 다시 호출해 이 예외를 우회하지 않는다.

**[추가·수정 — 기본 bypass]** CPU hit 후처리 진입 시 위 (2)를 식별하고 angular-hitpoint·distance 계산을 수행하지 않는다. ray 방향 fallback이나 새 점 생성 없이 입력 XYZ·거리·hit 상태·기존 intensity 및 metadata를 그대로 보존하고, 생략 사유와 건수를 기록한다. 이 입력에 적용할 CPU Intensity도 같은 진입 판정으로 생략하도록 main 공통 handoff에 명시하며 Intensity 내부 알고리즘은 이 문서에서 변경하지 않는다. 이미 수행한 angular-ray/Divergence ray 생성·교차를 되돌리거나 capture 전체를 취소하지 않는다. **진입 시 0거리였는지를 고정하며 Distance 이후 출력값이 0이라는 이유로 새 bypass/drop을 하지 않는다.** signed 거리의 Intensity 입력 해석은 기존 후속 계약으로 남긴다.

정확한 0 입력을 대상으로 하며 임의 epsilon·최소거리 상향·새 range clipping은 추가하지 않는다. 거리 필드와 XYZ/원점이 서로 맞지 않는 값, NaN/inf는 별도 invalid 입력으로 남기고 0거리로 뭉개지 않는다. 공통 자료형·adapter의 진입 상태/생략 사유 전달과 API 병용 연결은 main 소유 구현 과제다.

근거(접근일 2026-10-24): bundled `rgl/api/core.h`의 range·non_hits·compact 선언, 로컬 `src/graph/SetRangeRaysNode.cpp`의 range 수/값 검증, `src/gpu/optixPrograms.cu`의 최소거리 판정과 `saveSampleAsNonHit`, `src/graph/CompactByFieldPointsNode.cpp`, `src/gpu/gaussianNoiseKernels.cu`·`src/math/Vector.hpp`의 정규화 경로. 로컬 commit/DLL 일치는 미확인이고 실행 ID/raw 데이터는 없다.

필수 검증 [계획]: N-UT-04/05·N-FN-06은 non-hit 표시값 0의 제외, 유효한 0거리 입력의 exact bypass, 정상 입력의 Noise 결과 0/음수 보존을 구분한다. N-HO-01/N-AD-01/02는 native range/compact의 혼합 경로 병용·sample별 range/metadata·진입 상태 전달과 native/CPU Noise 중복 0건을 확인한다. N-AD-03은 hit count 0인 capture의 정상 완료/sequence 보존을 확인한다. 기본/0 최소거리 조건, 모듈별 API/CPU 선택 조합과 정확도·시간은 protocol 비교에 기록한다. 모두 미구현·미실행이며 전체 N-01은 [보류]다.

### 3.4 ReturnOccurrence의 정책 출력 슬롯 — A 방식 [계획: 설계 결정 확정, 구현 전]

2026-10-24 사용자 결정: **ReturnOccurrence는 capture에 고정한 리턴 정책의 출력 슬롯 번호로 부여한다.** 같은 광선의 결과를 거리순으로 재정렬하거나 compact 배열 순번을 세어 번호를 만들지 않는다. 정책별 역할 순서를 capture snapshot에 고정하고 ReturnMode·ReturnType·ReturnOccurrence를 함께 기록한다. 아래는 정책 안에서 0부터 시작하는 슬롯이며 ReturnType 자체의 native enum 숫자를 슬롯으로 쓰지 않는다.

| 정책 | 슬롯 0 | 슬롯 1 |
|---|---|---|
| single return | 해당 단일 정책의 역할(FIRST/LAST/STRONGEST 등) | 없음 |
| FIRST + LAST | FIRST | LAST |
| FIRST + STRONGEST | FIRST | STRONGEST |
| LAST + STRONGEST | LAST | STRONGEST |
| STRONGEST + SECOND_STRONGEST | STRONGEST | SECOND_STRONGEST |
| FIRST + SECOND | FIRST | SECOND |

이는 현재 bundled 헤더의 `rgl_return_mode_t` 정의와 대응하는 설계다. 예를 들어 single LAST의 슬롯은 0, FIRST+LAST 안의 LAST 슬롯은 1이므로 정책 정보도 함께 보존한다. 미래에 같은 ReturnType을 여러 번 요구하는 정책은 type만으로 슬롯을 복원할 수 없으므로 별도 명시적 식별 계약 없이는 지원 완료로 표시하지 않는다.

**native 연결 [계획]:** compact 결과의 `RGL_FIELD_RAY_IDX_U32`와 capture sidecar로 원래 ray/sample 맥락을 복원하고, `RGL_FIELD_RETURN_TYPE_U8`와 해당 capture의 정책 역할 표로 슬롯을 결정한다. 현재 runtime의 필드 수집·sidecar·publisher 자료형이 모두 이를 보유한다고 가정하지 않는다. 이 필드 수집과 adapter 연결은 main 구현 과제다. return type 누락/UNKNOWN·정책 불일치·같은 RayKey/슬롯의 복수 결과는 모호성으로 기록하고 배열 순번이나 거리로 임의 대체하지 않는다. 구체 오류 전달·동률/중복 후보 선택은 후속 계약이다.

**CPU 연결 [계획]:** Divergence 후보 선택 단계가 정책 역할과 슬롯을 결과에 부여해 Noise로 전달한다. Noise는 선택된 슬롯을 바꾸거나 후보를 다시 선택하지 않는다. 후보 sample 식별자는 기존 RayKey 계약과 별도로 보존하며 이 결정으로 native 발산 내부 sample의 복원 문제가 해결됐다고 주장하지 않는다. 공통 전달은 main, 후보 선택은 Divergence 소유이며 다른 모듈의 내부 설계를 여기서 변경하지 않는다.

반환 흐름은 `capture 정책 역할 표 고정 → 교차·후보 선택 → return type/슬롯 부여 → compact 후 동일 슬롯 복원 → ReturnKey 기반 독립 Distance → metadata 유지·기록`이다. slot은 Noise 전에 확정한다. compact에서 한 슬롯이 제외돼도 다른 슬롯을 당겨 재번호하지 않는다. FIRST/LAST가 같은 후보·XYZ를 가리켜도 역할별 두 출력이 존재하면 각 슬롯을 유지하고 Distance 표본은 독립으로 생성한다. 이는 같은 역할 내부의 후보 동률/중복 선택을 새로 정의하는 결정이 아니다. 보정 결과의 거리 부호·값·출력 배열 정렬로 슬롯을 재계산하지 않는다.

기존 `ReturnKey=(RayKey, ReturnOccurrence)`와 distance seed tuple을 유지한다. 같은 정책·입력·키를 사용하는 독립/통합 CPU 결과는 ReturnKey별로 대응하며, 정책이 다른 실험을 슬롯 숫자만으로 같은 역할이라고 해석하지 않는다. 스냅샷의 정책과 실제 출력 역할도 함께 대조한다.

근거(접근일 2026-10-24): bundled `rgl/api/core.h`의 `RGL_FIELD_RETURN_TYPE_U8`, `rgl_return_type_t`, `rgl_return_mode_t`와 `rgl_node_raytrace_configure_return_mode` 설명. 로컬 `src/gpu/nodeKernels.cu`의 returnIdx/returnType별 후보 선택·`saveReturnAsHit`가 역할 정보를 저장함을 정적으로 확인했다. 이는 로컬 commit/DLL 일치나 실제 readback 검증 결과가 아니며 실행 ID/raw 데이터는 없다.

필수 검증 [계획]: N-CON-02는 정책 역할→슬롯 표·seed 직렬화 vector, N-HO-02/N-AD-02는 동일 ray index의 다른 역할, compact 재정렬·누락 슬롯·동일 후보의 다른 역할·UNKNOWN/type 불일치를 검사한다. N-UT-02/05는 ReturnKey별 재현성과 슬롯별 독립 표본을 검사한다. N-06은 정책·역할·슬롯·원래 ray/sample과 실제 수집 field를 원시 기록에 연결한다. 후보 동률·오류 처리·전달 필드 구현과 수치 허용치가 남아 있으므로 N-01/N-03은 [보류]이며 시험은 미구현·미실행 상태다.

### 3.5 StableSensorId의 자동 생성 GUID — A 방식 [계획: 설계 결정 확정, 구현 전]

2026-10-24 사용자 결정: **고정 실험 키는 최초 구성 때 자동 생성하여 센서별 설정에 저장하는 GUID로 한다.** Unreal 표현은 `FGuid`(128비트)로 설계한다. World 관리자가 발급하는 실행용 정수 SensorId와 구분하고 관리자에서 두 값을 연결한다. 상세 공통 계약은 [구현 계획 §1.4.1](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#141-stablesensorid의-자동-생성-guid--a-방식-계획-설계-결정-확정-구현-전)을 따른다.

| 경계 | 적용할 계획 |
|---|---|
| 최초 구성·저장 | 센서별 GUID를 생성해 저장하고 재로딩에도 유지한다. 정확한 editor hook·기존 센서 마이그레이션은 구현 시 확정한다. |
| 실행·World 재생성·PIE·반복·API/CPU 전환 | 같은 저장 센서의 GUID를 유지한다. 실행마다 재생성하지 않는다. |
| GT→Worker | 관리 ID와 전체 GUID·capture 값을 복사한다. worker에서 센서 UObject를 조회하지 않는다. |
| 난수 | 전체 128비트를 seed tuple의 StableSensorId로 사용한다. 직렬화 byte 순서·hash와 seed 축약은 N-01에서 vector와 함께 동결한다. |
| 기록 | 전체 GUID·관리 ID·센서 표시 이름·World/실행 맥락을 함께 남긴다. GUID를 native 정수 sensor ID로 직접 치환하지 않는다. |

**남은 결정:** 편집 중 별도 센서 복제의 GUID 유지/재발급, 동적 생성 센서의 키 전달·영속화, 누락/중복/invalid 오류 처리, 생성·저장 callback·migration, 공통 필드 구현과 seed 직렬화. GUID 채택만으로 충돌 방지·재현성 검증을 완료로 표시하지 않는다. 다른 물리 모듈 내부 설계는 변경하지 않고 공통 식별 계약으로 main에서 전달한다.

N-CON-02/N-UT-02는 전체 GUID key vector·재현성을, N-HO-01/N-AD-02는 GUID의 snapshot/result 전달과 관리 ID 대응을 검사한다. 저장/재로딩·World/PIE·등록 순서 변경의 키 유지, invalid/중복 키 탐지와 로그는 공통 adapter의 관련 검증에 포함한다. N-06은 같은 실험 센서의 GUID가 비교 조건 사이에 유지되는지 확인한다. 현재 source/asset 변경·물리 시험·측정은 없으며 N-01은 [보류], 모든 관련 시험은 미구현·미실행이다.

### 3.6 각도 노이즈의 RGL 축 회전 재현 — A 방식 [계획: 설계 결정 확정, 구현 전]

**[추가·수정 — 2026-10-25 사용자 결정]** Angular-ray와 Angular-hitpoint 모두 RGL의 선택 축 회전을 재현한다. 기존 azimuth/elevation 직접 가산·elevation clamp는 채택 경로에서 제거한다. 목적은 연산 통합 전후에 같은 물리 연산을 보존하는 것이며, 구면 각도 가산을 별도 모델로 비교하는 일은 현재 필수 범위가 아니다.

**근거와 기준선:** 로컬 `C:/Users/user/Dev/RobotecGPULidar/src/gpu/gaussianNoiseKernels.cu`의 `kAddGaussianNoiseAngularRay`·`kAddGaussianNoiseAngularHitpoint`는 Gaussian 각도 하나로 `Mat3x4f::rotationRad(axis, error)`를 적용한다. angular-ray는 원점 좌표계로 옮긴 ray pose 전체를 회전하고, angular-hitpoint는 원점 기준 점을 회전하며 distance field가 있으면 길이를 갱신한다. 해당 graph node의 원점 변환과 `src/math/Mat3x4f.hpp`의 부호·곱 순서도 참조한다. 접근일은 2026-10-25이며 로컬 commit/현재 DLL 일치·GPU 실행은 미확인이다. 공식 [Gaussian noise 문서](https://github.com/RobotecAI/RobotecGPULidar/blob/develop/docs/GaussianNoise.md)는 stage와 선택 축의 의미를 보완한다.

현재 프로젝트의 두 실행 graph는 horizontal 노드를 `RGL_AXIS_Y`, vertical 노드를 `RGL_AXIS_X`로 만들고 H→V를 연결한다. 다만 적용 frame은 다르다. 독립 `Private/RGLidarSensorComponent.cpp`는 local ray→H→V→월드 ray transform이고, 통합 `Private/RGLUnifiedLidarSubsystem.cpp`의 `PrepareUnifiedWork`는 `SensorPose*MakeLocalRay`를 배열에 넣은 뒤 H→V→raytrace를 수행한다. 따라서 **RGL basis에서 Y축 회전 후 X축 회전**, 열벡터 표기로 `R=R_X(e_v) R_Y(e_h)`를 CPU에도 적용한다. H/V는 현재 설정·노드 이름이며 UE yaw/pitch 또는 관측 azimuth/elevation과 자동으로 같다고 해석하지 않는다. **[소스 차이·보류]** 따라서 현재 통합 native가 센서-local 원점을 보존하는 기준선이라고 가정하지 않는다. 로컬 native `src/graph/Interfaces.hpp`는 source ray의 누적 변환을 identity로 시작하고 angular-ray node는 그 누적 변환의 역행렬로 회전 중심을 정한다. 이미 world pose가 배열에 포함된 통합 입력에서는 월드 원점 회전/발사 위치 이동이 생길 수 있다는 정적 추론이다. distance node의 원점도 함께 검토해야 한다. 현재 DLL과의 일치·실행 재현은 미확인이다. 기존 U-native를 진단 기록으로 보존하되, 센서-local CPU 경로와 물리적으로 동등한 A/B 기준선으로 채택하기 전에 비영 센서 위치·자세의 단축 회전/거리 시험과 기준선 frame 설계를 선행 검토한다. 원점이 일치하는 기준선을 먼저 검증·정리하는 방향은 protocol §2.5로 확정했다. 구체적 수정 구현·실행 검증·성능 측정은 미완료다. 현재 native graph에는 angular-hitpoint 연결이 없으므로 그 API 비교용 H→V 연결은 향후 adapter 과제다. 이미 구현된 기준선이라고 표시하지 않는다.

**연산·좌표·단위:** `e_h=radians(mean)+radians(std_h)*z_h`, `e_v=radians(mean)+radians(std_v)*z_v`이며 두 표본은 별개다. `R_X/R_Y`는 위 native 함수의 축·부호 정의를 따른다. CPU는 UE sensor-local basis에서 계산하므로 `C=diag(1,-1,1)`, `Q=C^{-1} R C`로 회전을 옮긴다. cm/m 변환은 공통 구현 계획 §2.1의 입출력 경계에서만 수행하고 C에는 길이 스케일을 넣지 않는다. UE 회전 함수에 RGL 축 이름·각도를 그대로 넣는 것으로 대체하지 않는다.

- Angular-ray: sensor-local ray pose에 Q를 왼쪽에서 적용한 뒤 센서 월드 pose를 적용한다. 방향뿐 아니라 ray-local 발사 원점 offset과 자세축도 같은 연산의 대상이다. 현재 1차 ray 패턴의 offset은 0이므로 0이 유지된다. 센서 body pose 자체를 회전하거나 월드 원점을 회전 중심으로 쓰지 않는다. 현재 방향/원점 snapshot만으로 pose를 재구성하는 adapter는 native pose 동등성을 검증해야 한다. 비영 ray-local 발사 offset의 거리 원점 계약은 별도 지원 전까지 보류하며, 비영 월드 센서 위치 시험과 구분한다.
- Angular-hitpoint: 유효 양수 거리 입력에서 `P'=O+Q(P-O)`, `u'=normalize(P'-O)`, `d'=norm(P'-O)`로 위치·방향·거리를 동기화한다. 센서 원점 O는 같은 sensor-local frame이다. raytrace는 재실행하지 않으며 표면 이탈을 허용한다. 다음 Distance 단계는 이 결과 방향을 유지하고 signed 거리 계약(§3.2)을 적용한다. 입력 0거리 예외는 §3.3 그대로다.
- 비활성 또는 해당 모델의 평균·두 표준편차가 모두 0이면 변환/재정규화를 생략해 exact identity를 보존한다. 회전 결과에 구면 elevation clamp를 추가하지 않는다. native/CPU 같은 효과의 중복 적용을 금지한다.

**난수·식별:** Angular-ray는 Divergence 생성 전 원래 ray의 sample=0 키와 model tag를 사용하며 자손 sample/return은 이미 교란한 발사 ray를 물려받는다. H/V는 독립 draw ordinal 또는 axis tag로 구분하고 같은 seed를 축마다 초기화해 같은 z를 재사용하지 않는다. Angular-hitpoint는 native의 point별 난수 방향을 따라 선택된 ReturnKey별 H/V 표본을 따로 생성한다. 모델 tag도 angular-ray/Distance와 분리한다. 구체적 직렬화·hash·axis tag 값은 N-01 vector 검토에서 고정하며 새 상관 허용치를 임의로 추가하지 않는다.

**검증·완료 조건:** N-CON-01/02에 축·원점·키를, N-UT-03/04와 N-FN-01/02에 단축 주입각·비영 mean·H→V 순서·반사 좌표 변환·비영 월드 위치/자세·길이 보존·표면 의미·zero identity를 연결한다. 같은 주입각의 native 수식 reference와 CPU를 대응시켜 순서/부호 오류를 검출한다. 통계는 적용 회전각 e_h/e_v를 각각 수집해 프로토콜 §7.2–7.5의 기존 기준으로 평가한다. 관측 Δazimuth/Δelevation을 설정 sigma와 바로 비교하지 않으며 native 잔차를 복원하지 못하면 검증을 보류한다. bitwise native RNG 일치는 요구하지 않는다. 측정 좌표 covariance는 별도 분석이고 회전각 입력 분포와 같다고 가정하지 않는다.

실행 ID·raw 데이터·완료 시험은 없다. 문서 결정만으로 stage를 승격하지 않으며 공통 pose/원점 adapter, angular-hitpoint native 연결, seed 직렬화와 실제 단위·기능·통계 시험이 남아 있다.

**[추가·수정 — 2026-10-25 검증 순서 확정, 미실행]** API 기준선의 센서 원점·축·거리 의미를 먼저 확인·정리하고 기존 U-native 결과는 진단용으로 보존한다. Noise 전처리기는 개별(I-C)과 통합(U-C)에서 각각 검증하며, 같은 입력·ExperimentSeed·논리적 키의 I-C/U-C 대응 검증도 필수다. API/CPU 비교는 I-N/I-C와 검증된 U-N/U-C로 나누고, I-N/U-C는 종합 비교로만 사용한다. 원점 문제가 해결되지 않은 기준선은 blocked로 남기며 pure/가능한 CPU 검증까지 중단하지 않는다. 비교 행렬·게이트·기존 수치 기준은 [실험 프로토콜 §2.5](../../EXPERIMENT_PROTOCOL.md#25-기준선-원점-검증과-개별통합-교차-검증-계획-설계-결정-확정-미실행)를 따른다. 현재 물리 시험·측정 완료를 뜻하지 않는다.

## 4. 구현 단계와 완료 게이트

설계 상태 축은 [계획], [구현], [검증], [측정], [보류]다. 시험 실행 축은 별도로 not_run, passed, failed, blocked를 사용한다. 계획서·진척도 도구·HTML 검사는 physical model 증거가 아니다.

### N-AR-01 — Angular-ray 순수 계산·헤드리스 PIE 프로토타입 [검증]

- Owner: main의 Noise 계산/프로토타입 경계, 순차 작업. 선행조건: N-00 소스 조사 및 이 단계가 구체화한 Angular-ray 부분 계약(01·02·§3.6).
- 산출물/허용 경로: Noise public API/private 계산·`Private/Tests/RGLNoise`, Editor 전용 PIE dependency, 전용 Scripts 실행기/외부 subscriber, Noise 기록·progress와 main 상태/구현 계약. 다른 모듈은 수정하지 않는다.
- 완료 조건/검사 ID: N-AR-EDITOR, N-AR-GAME, N-AR-CONTRACT, N-AR-DISTRIBUTION, N-AR-PIE, N-AR-ROS, N-AR-REGRESSION, N-AR-RAW. 모두 실제 passed이며 원시 경로와 명령은 progress/단계 기록에 연결한다.
- 성공 범위: 전체 rigid pose 회전·zero/키/거부 정책, 고정 seed CPU 분포와 단축native 분포, 실제 개별/batch GPU 교차·재매핑·외부 수신의 프로토타입 gate. N-01~N-06 전체 완료나 성능 판정으로 확대하지 않는다.

~~~mermaid
flowchart TD
    S0["N-00 기준선 [구현]"] --> S1["N-01 계약 [보류]"]
    S0 --> SAR["N-AR-01 Angular-ray prototype [검증]"]
    SAR -. 부분 계산만 구현, 운영 연결 별도 .-> S2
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

- **[추가·수정 — 2026-10-24 반복 seed 운용 확정, 미실행]** ExperimentSeed를 CPU Noise 키·capture snapshot/worker·raw 기록으로 전달한다. 반복별 다른 고정 seed 목록으로 분포를 평가하고 동일 seed·입력·키 재생은 별도 검사한다. CaptureKey/RayKey/ReturnKey와 GUID/sequence 수명은 유지하며 native seed 일치 제어를 가정하지 않는다. [실험 프로토콜 §7.5](../../EXPERIMENT_PROTOCOL.md#75-반복별-고정-cpu-seed와-별도-재현성-검사-계획-설계-결정-확정-미실행)를 N-CON-02/N-UT-02·N-HO-01/N-AD-02·N-FN-05·N-AB-01에 연결한다. seed 타입·직렬화/hash·runtime 필드 연결은 남은 구현 계약이며 현재 미실행이다.

- **[추가·수정 — 2026-10-24 표준편차 허용치 확정, 미측정]** Noise 하위 모델·센서·각도 축·거리 조건별 설정 sigma 대비 관측 표준편차 상대오차는 5% 이하로 한다. 가변 sigma의 정규화·sigma=0/mean 처리·stage별 잔차와 N-1 표본 표준편차는 [실험 프로토콜 §7.2](../../EXPERIMENT_PROTOCOL.md#72-noise-표준편차-상대오차-5-계획-판정-기준-확정-미측정)를 따른다. 평균 편향 허용치는 protocol §7.3의 설정 sigma 5%로 확정했다. 표본 수는 protocol §7.4로 확정했다. Distance return 간 상관 허용치는 protocol §7.6으로 확정했다. 경로 대응 좌표는 protocol §7.7의 1 mm로 확정했다. 다른 수치/상관·남은 field/seed 계약은 미확정이며 전체 N-01 상태는 유지한다.

- Owner: main이 CaptureKey/RayKey/ReturnKey, FeaturePath, 공통 units/adapter 결정; Noise는 세 하위 모델 계산 제안과 test invariant 제공.
- 선행조건: main-owned 최신 AGENTS, convention, implementation plan, protocol 검토와 Noise 01·02 대조.
- 확정한 세부 결정: 센서 초기화 전에 World별 관리자 `UWorldSubsystem`을 준비하고 센서가 자신의 World 관리자에게 ID를 요청한다. 관리자는 정상 센서에 단조 증가 ID를 발급하고 약한 참조로 등록하여 World 안에서 전역 관리하며 World 종료 시 정리한다. 동일 등록 센서의 재요청은 기존 ID를 반환하며 해제된 ID는 World 수명 동안 재사용하지 않는다. [공통 구현 계획 §1.4](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#14-센서-관리자와-id-발급-계획-설계-결정-확정-구현-전) 참조. 전체 N-01은 나머지 계약 확정 전까지 [보류]다.
- 반복 실험 센서 식별의 확정한 세부 결정: 센서 설정에 고정 실험 키 `StableSensorId`를 저장하고 관리자가 관리용 `SensorId`와 연결한다. 난수에는 실험 키를 사용하며 snapshot·원시 기록에 두 식별자를 유지한다. 키는 §3.5의 자동 생성·저장 GUID로 결정했다. 생성/저장 callback·복제/동적 생성 정책과 전달 필드 구현은 남은 과제다.
- 요청·반복 방식의 확정한 세부 결정: 센서별 유효 capture 요청마다 sequence를 증가시키고 busy-drop도 번호를 소비하며 로그로 남긴다. 연속 전환 중 번호를 되감지 않는다. 동일 World의 실행 중 API/CPU 전환과 매 조건 World 재생성·예열을 모두 시험한다. [공통 구현 계획 §1.5](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#15-capturesequence와-반복-실행-경계-계획-설계-결정-확정-구현-전), [실험 프로토콜 §2.4](../../EXPERIMENT_PROTOCOL.md#24-world-유지재생성과-예열전환-비교-계획) 참조. 발급 담당은 센서 관리자(B 구조)이며 같은 World의 동일 등록 센서는 반복/예열/경로 전환에도 번호를 유지하고 새 World에서 새 번호 체계를 시작하는 A 방식을 우선 채택했다. 초기 숫자·오버플로·센서 제거/재등록 연결은 미확정이다.
- **[추가·수정] 거리 표본은 return별 독립(§3.1), 음수 보정 결과는 native처럼 그대로 저장(§3.2)하도록 결정했다.** Distance seed에 ReturnOccurrence를 포함하고 angular-hitpoint 이후 방향을 보정축으로 사용한다. ReturnOccurrence의 정책 출력 슬롯은 §3.4로 결정했다. 후보 동률/중복·필드 연결·직렬화·남은 입력 경계 정책·수치 허용치의 확정과 구현은 남은 과제다.
- **[추가·수정] 유효성 처리는 RGL range/IS_HIT/compact API를 유지하고 잔여 0거리 입력의 CPU hit 후처리는 exact bypass한다(§3.3).** native Noise 재적용·방향 fallback은 하지 않는다. 공통 adapter 연결·범위/진입 상태 전달과 실제 회귀는 남은 구현 과제다.
- 입출력: hit/ray 필드, sensor-local cm/m 경계, seed 직렬화, enabled/zero 의미, invalid/NaN/inf, d=0 입력 bypass, signed 거리·XYZ 관계, metadata mapping, 각 tolerance 후보.
- 산출물/허용경로: main은 공통 문서/타입/adapter를 소유. Noise는 01/02와 이 문서의 module 계약만 수정.
- 제안 검사 ID: N-CON-01, contract review; N-CON-02, serializer/key deterministic vector review. 자동화는 미구현.
- 제안 실행: git diff --check와 key/table review. 구현 test command 아님.
- 환경: 소스/문서 리뷰만, UE/GPU 불필요.
- 성공: main이 tuple, unit boundary, hit origin, seed/correlation 및 tolerance freeze를 승인하고 Noise 01/02와 protocol link가 정합.
- 실패/보류: 정책 역할/슬롯의 필드 연결·직렬화 또는 cm/m가 애매하거나 main 공통 field 미승인일 때 보류 유지.
- tolerance: N-01 통과 시 표본 수, 통계량별 절대/상대 허용치와 경계 표적 기준을 N-05/N-06 실행 전에 고정.
- 근거/실행 ID/raw: 승인 기록과 commit ID를 추가해야 함. 현재 미확인.

- **[추가·수정 — 2026-10-24 평균 편향 기준 확정, 미측정]** sigma>0인 시험은 설정 mean과 관측 평균의 차이를 설정 sigma의 5% 이하로 판정한다. 가변 sigma는 abs(mean((epsilon_i-mean_i)/sigma_i))<=0.05를 사용한다. sigma=0은 결정론적 결과·수치 절대 허용치로 별도 검사한다. [실험 프로토콜 §7.3](../../EXPERIMENT_PROTOCOL.md#73-noise-평균-편향-오차는-설정-표준편차의-5-계획-판정-기준-확정-미측정)을 N-UT-03/05·N-FN-01/02/03/05·N-AB-01에 연결한다. 표본 수는 protocol §7.4로 확정했고 상관/좌표·나머지 field/seed 계약은 남아 있어 stage 상태는 유지한다.

### N-02 — 순수 CPU Noise 계산과 단위 시험 [구현: 부분 검증]

- Owner: Noise.
- 선행조건: N-01.
- 입출력/산출물: Noise-owned RGLNoisePreprocessor.cpp 및 RGLNoise 전용 tests. Ray/hit snapshot 값만 입력으로 받으며 UObject/native graph 접근 없음.
- 허용 경로: Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLNoisePreprocessor.cpp, Private/Tests/RGLNoise, Noise 문서. public shared types 변경은 main handoff 후.
- 제안 test IDs/내용: N-UT-01 disabled/zero identity; N-UT-02 고정 key 재실행 일치와 각 key 축 변경; N-UT-03 angular mean/stddev 표본 통계; N-UT-04 hitpoint XYZ/signed distance/ray metadata sync 및 miss identity; N-UT-05 거리 편향·거리 의존 sigma·유한한 음수/0/양수 결과 보존.
- test 상태: **부분 구현/검증**. N-HPD-PROTOTYPE가 zero/miss/key replay와 hitpoint/distance 선택 계약을 검사했지만 N-UT-01…05 전체 요구, 10,000개 분포 표본·3회 반복·축/key 변경행렬은 완료하지 않았다. 항목별 run과 한계는 [프로토타입 기록](stage-records/N-HPD-PROTOTYPE.md)을 따른다.
- 실행 근거: `UnrealEditor-Cmd.exe GP.uproject -NullRHI -unattended -ExecCmds="Automation RunTests RGL.Noise.HitpointDistance" -TestExit="Automation Test Queue Empty"`는 prototype의 2개 계약 테스트에 사용했다. `RGL.Noise.HitpointDistance.VisualPIE`도 offscreen RGL fixture에서 별도로 실행했다. 이 결과를 전체 N-02 통과로 해석하지 않는다.
- 환경: Win64, UE 5.8 Editor automation, RGL/CUDA/ROS DLL 로드 조건은 환경 문서 확인. GPU 정확도/성능 판정 없음.
- 성공: 계약 표의 불변식·N-01 tolerance 모두 통과; 하나라도 실패 또는 비정상 값 전파 시 수정 후 재실행.
- 완료 근거: test result, commit, 실행 ID, 환경 manifest, 설정 hash와 raw test output 저장; 현재 없음.

**[구현·부분 검증 — 2026-10-27 N-HPD-PROTOTYPE]** Angular-hitpoint/Distance 순수 계산 helper와 contract tests가 추가됐다. `RGL.Noise.HitpointDistance.HitpointContract`, `...DistanceContract` 두 테스트는 exact zero/disabled identity, miss/invalid 입력 불변, hit metadata 보존, 원점 기준 회전, 위치·방향·거리 동기화, 거리 의존 sigma, signed 음수 결과와 고정 key 재생을 통과했다. 별도 `RGL.Noise.HitpointDistance.VisualPIE`는 transient PIE에서 실제 RGL plane hit 363개를 취득해 네 CPU 경로를 생성했고 render-target 이미지·CSV를 기록했다. ROS 2 Jazzy의 독립 PointCloud2 checker는 zero/hitpoint/distance/combined 각 토픽에서 5개 메시지의 frame, point count, fields, ray-index set, CSV XYZ/distance 대응을 통과했다. **미완료:** 분포 기준(표본 수·반복), 10센서, native/CPU 경로 A/B, 운영 adapter, RViz 화면 캡처. RViz2 실행/OpenGL 시작 로그와 PIE 이미지가 있지만 실제 RViz viewport의 가시 결과 캡처는 하지 못했으므로 RViz 시각 검증은 보류다. 해당 run은 scope 제한 프로토타입이며 N-02 전체 완료로 승격하지 않는다. 근거: [N-HPD-PROTOTYPE](stage-records/N-HPD-PROTOTYPE.md), `Artifacts/NoiseVisuals/manual-run/`.

### N-03 — main interface handoff [보류]

- Owner: Noise가 adapter 입력/출력 요구안을 전달, main이 공통 interface 승인; Divergence는 candidate metadata를 협의.
- 선행조건: N-01 계약 승인 및 N-02 순수 계산 review.
- 입력/출력: capture snapshot → Noise ray/hit batches → adapter field map; RGL ray index와 sidecar 원래 센서/샘플/return occurrence의 양방향 map.
- 산출물/허용경로: Noise module 문서의 proposal 또는 Noise 전용 API. 공통 FRGL types, subsystem, PointCloud fields는 main 소유.
- 제안 검사: N-HO-01, type/API and field mapping review; N-HO-02, multi-return duplicate ray index vectors. 미구현, not_run.
- 실행/환경: 문서/API review와 synthetic metadata vectors; GPU 필요 없음.
- 성공: main과 Divergence가 StableSensorId, CaptureSequence, ReturnOccurrence와 compact/raw field semantics를 명시 승인.
- 보류: strongest/final return 의미, candidate tie/duplicate order와 정책 출력 슬롯의 raw field 연결·직렬화, 다른 Noise 하위 모델의 return 간 상관, raw yield와 publisher field 전달이 결정되지 않음. Distance의 return별 독립 표본 결정 자체는 보류 항목에서 제외한다.
- 근거/실행 ID/raw: main handoff issue/decision link 및 vector output이 있어야 함; 현재 없음.

### N-04 — 공통 adapter와 독립/통합 연결 [보류]

- **[추가·수정 — 2026-10-24 경로 대응 오차 확정, 미측정]** N-AD-02·관련 N-FN-02/N-AB-01의 zero-noise/같은 CPU snapshot·seed·키 대응 비교는 XYZ 유클리드 차이·signed 거리 차이 각각 1 mm 이하, 논리적 센서/ray/sample/return 슬롯·hit 집합·point count exact를 적용한다. raw 전역 RAY_IDX/World 관리 ID 숫자는 sidecar로 원래 귀속을 복원해 대조한다. [실험 프로토콜 §7.7](../../EXPERIMENT_PROTOCOL.md#77-독립통합-경로의-xyz거리-차이-1-mm-이하-계획-판정-기준-확정-미측정)을 따르며 native/CPU의 다른 난수 실현·표면 이탈량·pure identity 검사를 이 1 mm로 대체하지 않는다. 실제 field/좌표 연결·시험은 미구현·미실행이다.

- **[추가·수정 — B 구조]** 신규 관리자의 전체 센서 등록·ID/키/sequence·이력과 기존 통합 참여 목록을 분리한다. 개별 `RunScan`·통합 `Tick`에서 busy 전에 관리자 요청 정보를 발급받고 snapshot/result로 전달한다. 센서별 완료/실패/zero-hit/drop을 관리자에 통지하고, 담당 전환 중 등록·번호를 보존하며 공유 Scene/World 수명 회귀를 추가한다. 변경 위치·순서는 공통 구현 계획 §1.6의 강조 표를 기준으로 한다. 기존 N-AD-02(귀속), N-AD-03(drop), N-AD-04(수명/전환)에 연결할 제안이며 현재 미구현·미실행이다.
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

- **[추가·수정 — 2026-10-24 Distance return 간 Pearson 기준 확정, 미측정]** N-UT-05/N-FN-03의 관련 paired 조건은 abs(r)<=0.05를 사용한다. N-HO-02/N-AD-02는 같은 원래 광선의 정책 슬롯 쌍과 서로 다른 source sample도 정확히 대응시킨다. [실험 프로토콜 §7.6](../../EXPERIMENT_PROTOCOL.md#76-distance-return-간-pearson-상관계수-절댓값-005-이하-계획-판정-기준-확정-미측정)의 조건/반복별 유효 고유 짝 최소 10,000개·sigma/분산 0·single-return·짝 부족·raw pair/제외 사유 기록을 따른다. 구조적 키/stream 분리와 다른 분포 검사를 함께 수행하며 실제 시험은 미구현·미실행이다.

- **[추가·수정 — 2026-10-24 유효 표본 수 확정, 미측정]** 각 sigma>0 분포 평가 단위/반복은 최소 10,000개이며 조건당 최소 3회 반복한다. N-UT-03/05·N-FN-01/02/03/05·N-AB-01의 분포 조건에 [실험 프로토콜 §7.4](../../EXPERIMENT_PROTOCOL.md#74-noise-분포-시험의-유효-표본-최소-10000개-계획-판정-기준-확정-미측정)를 적용한다. 재생/공유 오차의 중복 집계 금지, 부족 시 보류, 추가 통계 run과 성능 창의 분리, 수집 키 범위·사유·raw 기록을 확인한다. sigma=0 결정론적 검사는 별도다.

- **[추가·수정 — 표준편차 판정]** N-UT-03/05와 N-FN-01/02/03/05의 관련 잔차는 protocol §7.2의 설정 sigma 대비 5% 기준을 적용한다. 각 센서·하위 모델·축·거리 조건을 분리하고 Distance의 가변 sigma는 개별 입력 거리로 정규화한다. sigma=0은 mean=0 identity/mean 비영 결정론적 편향을 구분한다. signed 0/음수 출력은 유지하며 non-hit/입력 0거리 bypass는 사전 정의한 입력 판정으로 구분한다. 평균 편향 허용치는 protocol §7.3의 설정 sigma 5%로 확정했다. 표본 수는 protocol §7.4의 평가 단위/반복별 최소 10,000개로 확정했다. Distance return 간 상관은 protocol §7.6의 abs(r)<=0.05로 확정했다. 경로 대응 좌표는 protocol §7.7의 1 mm로 확정했다. 다른 수치/상관 기준과 native 잔차 복원은 별도 확정/구현 과제다.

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

- **[추가·수정 — 2026-10-25 추가 busy-drop 없음 확정, 미측정]** 같은 I/U 실행 구조·요청 계획·작업 조건에서 CPU의 센서별 busy-drop 비율<=API 비율을 latency median/p95 변화율 각각<=+10%와 함께 판정한다. [실험 프로토콜 §7.8](../../EXPERIMENT_PROTOCOL.md#78-cpu-경로의-센서별-추가-busy-drop-없음-계획-판정-기준-확정-미측정)의 유효 요청·수락·완료·실패·drop·미완료 분리, 구간 종료 drain·batch/센서 count 단위·빈 hit 정상 완료·실제 요청률/완료률을 N-AD-03/N-AB-01/N-PF-01에 연결한다. absolute drop 0의 제품 보장이 아니라 API 대비 추가 busy-drop 없음의 연구 목표다. 실제 수집/연결·시험은 미구현·미실행이다.

- **[추가·수정 — 2026-10-24 성능 목표 확정, 미측정]** 같은 I/U 실행 구조에서 다른 특성을 API로 유지한 Noise API/CPU 대응 비교는 capture latency의 median·p95 signed 변화율이 각각 +10% 이하여야 한다. 음수는 개선으로 기록하며 abs/0 절삭을 하지 않는다. 정확도 통과·동일 조건·완료/drop 확인이 전제다. 측정 경계·반복/World별 기록·다른 비교와의 구분은 [실험 프로토콜 §7.1](../../EXPERIMENT_PROTOCOL.md#71-api-대비-cpu-처리시간-변화율-10-계획-판정-기준-확정-미측정)을 따른다. N-AB-01/N-PF-01에 연결하며 busy-drop은 protocol §7.8의 센서별 API 대비 증가 없음으로 확정했다. 나머지 모델/수치 허용치는 별도 고정한다.

- 추가 비교 계약 [계획]: 동일 World에서 API/CPU를 전환하는 조건과 매번 World 재생성·예열하는 조건을 모두 실행한다. 전환 직후 지연/drop·drain/graph 재구성·World 정리/생성·예열·이후 정상 성능을 분리하고, 각 경로/World 조건을 최소 3회 측정한다. 연속 전환의 capture 요청 번호·drop 기록과 구간별 run/World 맥락을 보존한다. 실행 순서·구간·입력 대응은 실험 프로토콜 §2.4에 따라 사전 고정한다.

- Owner: main이 비교 환경·공통 integration과 publisher를 고정; Noise가 model result와 noise statistics 제공.
- 선행조건: N-05 기능 통과, N-04 통합 adapter, main protocol handoff 완료.
- 비교: protocol §2.5의 I-Z/U-Z, I-N/I-C, 원점 검증된 U-N/U-C, 같은 CPU 입력·seed·키의 I-C/U-C를 필수로 검증한다. 개별·통합의 각 경로 시험을 서로 대체하지 않으며 I-N/U-C는 종합 비교로만 사용한다. 기존 U-native 진단 기록과 정리된 기준선을 구분하고 동등 기준선이 없으면 해당 API 비교는 blocked로 남긴다. 공통 protocol §2.3–2.4의 특성별 API/CPU·World 유지/재생성 조건을 적용하며, 각 하위 모델 단독 및 지원되는 조합을 기록한다. 성능의 signed +10% 기준은 protocol §7.1로 확정했다. busy-drop은 protocol §7.8의 센서별 API 대비 증가 없음으로 확정했다. 나머지 모델/수치 기준·구체 실행 순서와 초기화 절차는 실행 전에 main에서 고정한다.
- 성능: 같은 GPU에서 조건을 순차 실행한다. 비동기 submit 시간만 GPU 완료 시간이라 부르지 말고 GPU completion/wait와 CPU 처리, publisher를 구분한다. DropNewest dropped/completed scan과 latency를 함께 기록한다.
- 환경: 동일 Scene/pose/ray/range/return/publish setting; UE5.8, RGL0.21.0, CUDA12.8, OptiX7.2, GPU/driver, ROS2 Jazzy/rmw_fastrtps_cpp/domain42 식별. 예열 10초, 측정 30–60초, 조건별 최소 3회는 protocol과 실제 머신 조건 재확인.
- 제안 실행: Scripts\Run-RGLFpsBenchmark.cmd 또는 Scripts\Run-RGLSceneTests.cmd는 실제 내부 범위를 확인하고 동일 조건으로 serial run할 때만 사용한다. 미실행 시험용 제안이며 지금 실행하지 않았다.
- 성공: N-01의 Noise tolerance/통계 기준 충족, sensor별 차이 재현, run 전부 raw 보존, 완료 point/frame/topic 분리와 p50/p95/p99 등 protocol 기준 충족. 통과 범위만 [검증]/[측정]으로 기록.
- 실패/보류: 센서별 차이 미구분, 정확도 tolerance 초과, dropped scan 누락, GPU 시간 미동기화, raw/config/환경 누락이면 판정 보류.
- 근거/run/raw: 실행 ID별 새 폴더를 만들고 config hash, commit/worktree, environment manifest, raw ray/hit/stat/timing, subscriber 기록을 보존한다. 기존 raw를 덮어쓰지 않는다. 현재 없음.

## 5. 자동화 테스트와 판정 요약

| 설계 단계 | 제안 시험 | 현재 시험 상태 | 증거 요구 |
|---|---|---|---|
| N-02 순수 계산 | N-UT-01…05 | 01/03/04/05 passed (계산 범위), 02 blocked (GUID 운영 수명) | N-HPD-CALC, raw/manifest 및 deterministic vectors |
| N-03 handoff | N-HO-01…02 | not_run, 미구현 | main/Divergence 계약 승인 |
| N-04 연결 | N-AD-01…04 | not_run, 미구현 | Editor automation, lifecycle, mapping |
| N-05 기능/분포 | N-FN-01…06 | not_run, 미구현 | scene별 raw ray/hit, 허용오차 판정 |
| N-06 A/B/성능 | N-AB-01 및 N-PF-01 | not_run, 미구현 | 고유 run ID, 동일 조건, raw timing/stat |

실패는 구현 실패, blocked는 선행 계약/환경 때문에 실행 불가, not_run은 아직 실행하지 않음을 뜻한다. 결과를 만들지 않은 상태를 failed로 표시하지 않는다. documentation 또는 tool scope 증거는 계획·프로그램의 존재만 뒷받침하며 physical_model/integration/measurement scope를 대신하지 않는다.

## 6. 진척도와 main handoff

progress.json의 worktree와 branch는 작성 당시 source provenance다. 실행 중인 checkout의 실제 Git branch와 .codex/parallel-worktree.json role/module은 tools/progress_visualizer.py가 별도로 확인·표시한다. 따라서 병합된 main은 Noise provenance를 현재 main branch라고 오인하지 않고 이 자료를 검증·렌더링할 수 있으며, Noise 외 다른 feature role은 거부한다. evidence 경로와 --output containment는 __file__에서 찾은 실행 중 checkout root에 한정한다. JSON 오류, 기록 누락, 누락 evidence는 미확인으로 보여준다. 완료율로 물리 상태를 자동 승격하지 않는다. 기본 명령은 tools/README.md에 있다.

### main 구현 단계에서 구체화할 기술 항목

**[추가·수정 — 2026-10-25 구현 단계 결정 원칙]** 남은 native 기준선 연결·난수 생성/키 직렬화·snapshot/재매핑·공유 Scene 수명은 실제 구현에서 필요한 단계에 소스와 테스트 근거로 구체화한다. 지금 사용자 선택을 추가로 요구하는 항목으로 두지 않는다. 이미 확정한 물리 연산·단위·식별자·zero/native/CPU 분리·검증 순서·판정 기준은 유지한다. 연구 범위·물리 동작·비교 조건/판정 기준을 바꿔야 할 때는 변경 근거와 영향을 제시하고 다시 협의한다. 구현 결정을 나중에 한다는 것은 필수 검증이나 완료 게이트를 면제한다는 뜻이 아니다.

다음 항목은 담당 stage 착수 후 해당 코드를 구현·연결하기 전에 필요한 범위로 정한다. 전체 항목을 별도 사용자 질의로 먼저 확정하는 일은 순수 계산 구현의 선행 조건으로 삼지 않는다.

1. **API 기준선·원점 adapter:** 현재 DLL에서 비영 센서 위치/자세의 회전·거리 원점을 검증하고, 기존 U-native 진단 기록과 비교 가능한 기준선을 구분한다. Angular-hitpoint의 비교용 API 연결도 해당 stage에서 설계한다. 동등한 기준선이 없으면 대응 A/B는 blocked로 남긴다.
2. **Gaussian·난수 키:** 생성기, GUID/ExperimentSeed·capture/ray/sample/return/axis 키의 직렬화·hash·draw 구분을 deterministic vector와 함께 정한다. Angular mean은 §3.6대로 현재 native 공통 mean을 H/V 두 축에 적용하며, 이 부분을 미결정으로 다시 열지 않는다. native/CPU bitwise RNG 일치는 전제하지 않는다.
3. **공통 자료·재매핑:** 관리자 ID/GUID·CaptureSequence의 snapshot/Worker/result 연결, ReturnType·정책 슬롯·ray/sample sidecar, compact 이후 복원, XYZ/distance·publisher field/frame/topic 전달을 구현 시 확정한다. 좌표·단위·signed 거리와 실험 프로토콜 §7.7 대응 오차 기준은 이미 확정한 계약을 따른다. 후보 동률/중복 등 다른 모듈과 접하는 세부 사항은 main handoff에서 조율한다.
4. **비동기·공유 Scene 수명:** process-global native 실행/갱신/해제의 순서, pending drain, 담당 전환, 센서 제거·World 종료를 해당 adapter 구현 전에 설계하고 회귀로 검증한다. 기존 DropNewest depth 1과 요청 번호/완료/drop 기록 계약을 유지한다.

고정 연구 rig에 필수가 아닌 GUID 복제 UI·동적 생성 영속화·migration 등의 제품 확장 정책과 추가 상관 모델은 필요성이 생길 때 범위를 판단한다. Noise를 구현하면서 Divergence/return·Intensity를 API로 유지하는 원칙과 기존 처리 순서는 유지하며, 다른 모듈의 내부 설계를 이 목록만으로 변경하지 않는다.

**결정 기록:** 구현 시 선택한 방식·근거 소스/버전·대안/영향·관련 시험 결과를 해당 stage 기록과 progress.json에 연결하고 01/02/공통 계약의 필요한 부분을 함께 갱신한다. 문서만으로 stage나 시험 상태를 승격하지 않으며 기존 코드 커밋의 검증 게이트를 따른다.

문서 내 Mermaid 그림·링크·Python 도구가 정상이어도 위 handoff나 물리 시험이 완료된 것은 아니다. 실센서 calibration 이전에는 Sim-to-Real 검증 완료라고 표현하지 않는다.

## 논문 근거와 구현 단계 연결

기록일: 2026-10-18. 기존 `01/02/03`에 적힌 source-to-decision을 아래 단계에 연결했다. **논문 내용, 프로젝트의 해석, 구현 계약을 구분한다.** 원문이 없는 항목은 제목·서지 또는 초록의 확인 범위 안에서만 인용한다. 이는 단계·수식·완료 기준을 새로 승인하는 변경이 아니다.

[전체 추적표](../../References/Papers/implementation-citation-map.md) · [기계 판독 목록](../../References/Papers/implementation-citation-map.json)

| 논문·확인 범위 | 기존 계획에서 채택한 내용 | 관련 단계 | 관련 기존 시험 ID |
|---|---|---|---|
| [N-P01 · Derek D. Lichti (2007)](../../References/Papers/noise/2007_Lichti_AM-CW_Error_Modelling.md) / 기존 제목·서지 범위; 본문 미확인 | 각도·거리 측정 상태를 분리하고 calibration에 의한 계통 성분과 무작위 Noise를 구분한다. 논문의 장비 계수·정확도 수치를 프로젝트 기본값으로 복사하지 않는다. | N-01, N-02, N-06 | N-CON-01, N-UT-03, N-UT-05, N-AB-01 |
| [N-P02 · Miloud Mezian (2016)](../../References/Papers/noise/2016_Mezian_Uncertainty_Propagation.md) / 원문 PDF의 관련 절·식 확인 | 프로젝트 측정 상태 q=(az,el,d)에서 Σp≈JΣqJᵀ를 검토 기준으로 두고, 입력축 독립이 XYZ 독립을 뜻하지 않음을 기록한다. calibration 잔차와 Noise 표본 통계를 구분한다. | N-01, N-05, N-06 | N-CON-01, N-FN-01, N-FN-03, N-AB-01 |

각 논문 카드에는 원문 위치(확보본의 PDF 쪽·절·식), 기존 `01/02`의 반영 절, 설계 해석, 직접 가져오지 않은 알고리즘·수치, 남은 공백을 기록했다. 시험 ID는 `progress.json`에 이미 있는 식별자를 사용하며 실제 Automation 등록·실행 여부와 구분한다. 논문이 해당 시험을 정의하거나 통과를 보장한다는 의미가 아니다.

**근거 경계:** angular-ray/hitpoint 적용 stage와 `base+rise*d`는 RGL 문서·고정 API의 근거이며 두 학술 논문에서 가져온 식이 아니다. seed·좌표·XYZ/distance 동기화·native/CPU 배타성은 프로젝트 계약이다. Mezian의 covariance 분석은 `02`의 검토 제안으로, 이 `04`에 별도 필수 산출물·시험이 확정되어 있지 않다. 실제 calibration은 1차 필수 선행 작업으로 추가하지 않는다.


## 2026-10-30 순수 Hitpoint/Distance 계산 보충 [구현·검증 범위 한정]

N-HPD-CALC는 기존 helper의 입력 거리 0을 false 대신 exact bypass로 수정했다. 비활성/all-zero, miss, 입력 0의 생략 순서를 보존한다. 출력 signed 0/음수는 유지한다. sensor-local 외부 위치·원점 cm → 내부 m → 외부 cm이며 현재 positive 입력의 계산 range는 위치 offset 길이다. native XYZ와 distance가 불일치하는 운영 입력의 정책은 공통 adapter에서 별도 확인한다.

hit key v1은 version(uint32), ExperimentSeed(uint64), GUID A/B/C/D(uint32 각각), CaptureSequence(uint64), local ray/sample/return(uint32 각각), model/axis(uint32 각각)를 little-endian FNV-1a64로 hash하고 SplitMix64/52bit open-uniform Box-Muller를 사용한다. H/V·모델·슬롯을 구분하며 전체 GUID와 sequence/seed 상위 비트를 포함한다. 독립 기준 vector, 단축/190도 mean-only 회전, value-only worker 재생, invalid 불변 및 0/음수/양수 signed 기하를 검증했다. 전체 GUID 저장/등록·실제 return slot/compact 연결은 미검증이다.

실행 `hpd-calculation-20261030-01`: 4개 합성 센서 × .02/50 m × 3개 고정 seed × 고유 ray 10,000개. H/V와 Distance 두 슬롯의 96개 평가 단위가 각각 N=10,000으로 평균·std·pair 기준을 통과했다. 실제 return 생성/선택, native API A/B, 운영 adapter, 10센서 실제 씬, 시각·성능·Sim-to-Real 판정은 포함하지 않는다. [단계 기록](stage-records/N-HPD-CALC.md)과 [raw/manifest](../../../Artifacts/NoisePrototype/hpd-calculation-20261030-01/)를 따른다. N-01 전체 승인 및 N-02의 runtime GUID/등록순서 항목은 남아 있다.

N-UT-01/03/04/05의 계산 범위는 passed로 기록하며 N-UT-02는 pure key/worker 검사 통과와 GUID 저장·등록순서 runtime 미검증을 구분해 blocked다. N-01 선행 공통 계약이 완료되기 전에는 N-02 전체를 [검증]으로 바꾸지 않는다. 이전 절의 미구현/미실행 표현은 해당 작성 당시 상태이며 이 dated 보충과 progress.json을 우선한다.

## 2026-10-30 통합 async hit 후처리 연결 [구현, 범위 한정]

N-HPD-RUNTIME은 공통 계약의 GT sensor snapshot과 compact RAY_IDX sidecar로 Angular-hitpoint→Distance를 실제 통합 worker에 연결한다. 별도 센서별 hitpoint mean/H/V sigma를 사용하며 Distance CPU 선택은 native Distance를 zero로 만들어 중복 적용을 막는다. 기본 두 route는 false다. CPU 계산 동안 native lock을 풀고 publish 전에 capture 시각을 복원하며 pending graph 변경은 drain한다. FIRST sample/slot=0만 지원하며 다른 return 정책은 거부한다. 01/02의 순수 key·단위·signed 거리·zero 의미는 유지한다.

구현·검증·측정 기록은 [N-HPD-RUNTIME](stage-records/N-HPD-RUNTIME.md), 공통 데이터 계약은 [구현 계획](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)의 2026-10-30 절, 4조건 고정 비교는 [실험 규약](../../EXPERIMENT_PROTOCOL.md)의 2026-10-30 절을 따른다. 실제 4/10센서 기능 시험과 CPU 후처리 증분 측정은 full Noise·독립 경로·native A/B·RViz 시각 완료를 뜻하지 않는다.

## 2026-10-30 API 재현성 및 AR 결합 보충 [검증 범위 한정]

정상 양수·XYZ/distance 일관 입력의 pinned API 동작은 direct geometry/분포와 실제 sensor-transform graph로 비교했다. sigma0의 실제 Scene native/CPU max XYZ .505661mm, distance .495911mm로1mm 기준 통과했다. 무작위분포216개 단위의 기존 mean/std/N/반복 기준을 통과했으며 RNG 표본별 bitwise 동일성은 보장하지 않는다.

native Distance는 입력 distance field, CPU는 기하 거리를 사용한다. 정상 field에서는 float 차이지만, zero/음수/불일치 입력과 zero identity 정책은 완전한 API 복제가 아니다. zero 입력 native XYZ 비유한/CPU exact bypass 등 경계 차이를 실제 DLL로 기록했다. 기존 CPU 계약을 바꾸지 않았다.

AR sigma .1/3/10deg와 post4조건의 실제4/10센서 통합 출력은 같은 key·canonical rays의 독립 trace+CPU reference 약287만점에서 XYZ/distance와 ray pose 차이0이었다. AR의 표면/hit 변화와 zero 대비 측정점 변위를 수치 재현 오류와 구분한다. 상세 수치·한계는 [N-API-RAY-ACCURACY](stage-records/N-API-RAY-ACCURACY.md)다. 이는 운영 independent CPU 후처리 완료/dual return/실센서 검증을 뜻하지 않는다.

8조건 성능 하네스는 준비했으나 GPU95–98%로 유휴 전제에서 중단됐다. 사용자가 GPU 작업 종료 후 알려주기로 했으며 실제 성능값은 없다. [N-AR-HPD-MATRIX](stage-records/N-AR-HPD-MATRIX.md)의 blocked gate와 원시 시도를 보존한다. 이전4조건이나Angular-ray 단독 측정값을 이번 결합 성능으로 합산하지 않는다.

## 2026-10-30 모든 Noise CPU 활성 결합 성능 [측정: FIRST/10센서 범위]

실제 unified async에서 AR OFF/ON×post OFF/HP/D/both8조건을 두 World 방식으로 각각10초예열+30초×3회 측정했다. 정상144000요청이 모두 완료됐고 실패/drop0, 직접 원본 ROS48phase와 source/key/World 감사를 통과했다. 세 Noise 모두 CPU인 ray1_both의 지연 median 반복평균은 World 유지45.867ms/재생성48.717ms, worker 후처리는3.420/3.574ms다. OFF 대비 paired median 변화는 평균+8.013%/+17.053%, 반복 범위+5.140~10.047%/+3.517~26.017%다. GT ray 비용과 worker 후처리·발행·지연을 분리했으며 native API 대비 +10% gate나 실센서 정확도 완료로 해석하지 않는다. [전체 조건·원시 근거·한계](stage-records/N-AR-HPD-MATRIX.md). 기존 pending 단계는 그대로 유지한다.

## N-NATIVE-FIRST — native 발산·신호와 full Noise 결합 [구현: FIRST 범위]

Native 발산0.5°/FIRST/intensity100/alpha0.1을 유지하고 N10(개별 native), C10(같은10graph CPU Noise 참조), U1(운영 통합 CPU)을 비교한다. 4→10센서·zero/mean-only/stochastic의 기능·Native 의도성·관련 회귀9개, 405cells/405만표본 및 원본ROS60phase를 검증했다. U1 독립 참조 최대XYZ0.030711mm/distance0, Native/CPU mean-only 최대XYZ0.794156mm/distance0.799179mm다. 18조건 성능·raw 감사 및 whole live 시각 QA를 수행했으나, World유지 동일10graph +10% 상한·drop gate와 그룹별분리PNG 산출물은 미충족이다. FIRST_LAST의 CPU 거부를 확인했으므로 stage는 `[구현]`, 최종 전정책 호환성은 미완료다. [단계 기록](stage-records/N-NATIVE-FIRST.md), 공통 규약의 FIRST 사전 고정 조건과 `progress.json`을 함께 따른다. 이 stage는 기존 N-02 등의 미완료 계약을 대체하지 않는다.

## 2026-10-30 CPU 최적화 순차 구현 [계획]

공통키 byte 순서/난수 stream을 유지한다. A=기존, B=공통 prefix 캐싱, C=B+중복 기하 제거. native graph/profile/반환 정책/발행은 동일하다. 불변 snapshot을 전달하고 Worker의 UObject 접근은 추가하지 않는다. 세부 stage는 N-OPT-HASH와 N-OPT-GEOMETRY이며 실험 프로토콜의 CPU Noise 최적화 절을 따른다. scalar reference와 miss/zero/invalid/signed 거리 계약은 유지한다. 실제 측정 전 완료·개선율을 주장하지 않는다.

## 2026-10-30 공통 hash 캐싱·중복 기하 제거 [측정: FIRST/10센서]

N-OPT-HASH 뒤 N-OPT-GEOMETRY를 구현했다. capture별 불변36byte prefix를 저장해 v1 suffix/RNG 순서를 유지하며, HP direction의 중복 정규화와 Worker 초기 방향 계산을 제거했다. scalar 각360000케이스와 실제4674328점에서 난수/XYZ/signed distance bit 동일, C direction 오차 최대4.44e-16, 원본ROS192phase/기존회귀7개 및 Editor/Game 빌드를 통과했다. 같은 바이너리의 A/B/C를 새로 측정했다. 순수 계산4.9366→3.4573→3.1795ms로 합산35.60% 감소(95%구간32.32–38.72%). 실제 postprocess는 keep3.5402→2.9444→2.6039ms, recreate3.9810→2.9909→2.6428ms로 감소했다. 정상54000요청 completed54000/drop0, source58파일/World/key 감사 passed. 전체지연은 keep50.5167→54.1833→53.0500ms, recreate56.5833→53.0167→53.3000ms이며 감소율 구간이0을 포함해 개선을 입증하지 못했다. 수치는 반복별 median 평균이며 paired 감소율은 별도log-ratio로 계산했다. [hash](stage-records/N-OPT-HASH.md), [geometry](stage-records/N-OPT-GEOMETRY.md). native API/고밀도/전체 Noise/Sim-to-Real 완료는 아니다.


## N-AR-PREFETCH-01 — 발행과 다음 Angular-ray 준비 중첩 [계획·구현 중]

사용자 요청(2026-11-08)에 따라 현재 capture 발행 시작 시 다음 sequence용 sensor-local noisy pose를 값 전용 Worker에서 준비한다. 이 추측은 관리자의 Request/Accept/Drop/Finish를 호출하거나 번호를 예약하지 않는다. 다음 실제 요청은 기존 DropNewest depth1 판정 뒤 GUID·World·관리ID·sequence·seed·Angular 설정·패턴·최적화 수준이 모두 일치하는 완료 캐시만 소비하고 현재 Body transform으로 월드 pose를 만든다. 준비 미완료·키 불일치는 대기 없이 원래 Build로 fallback한다. 요청 횟수와 sequence 공백은 유지한다. 모드·센서 수명 변경 및 World 종료는 capture drain 후 native lock 밖에서 준비 task를 정리한다. 캐시는 기본 OFF, SetAngularNoisePrefetch 또는 RGLAngularNoisePrefetch=0/1로 선택한다. 기존 계산·난수 키·native 경로는 유지한다.

기능 검증은 scalar bit exact(최적화3종·zero/off·변경pose), 키/설정/패턴/World 불일치, busy-drop 번호 소모 및 관리자 요청 수, 실제 async PIE와 teardown을 먼저 수행한다. 이후 동일 바이너리에서 기존 FrustumMask110·Noise ON·FIRST·보조예산57을 고정하고 cache OFF/ON의4센서 원본ROS 게이트 후10센서 World 재생성 각3회(예열10초·측정30초), ON종료 후OFF 순으로 비교한다. relaxed-v2 유휴(10초 평균CPU≤30%,GPU≤10%)를 통과해야 성능 측정을 시작하며 중간GPU부하 차이는 성능 판정에서 구분한다. 준비/lookup/hit/miss와 실제 발행·준비 task 중첩, request→ready·p95·최대·100ms 이상·busy-drop·미발급을 기록한다. 원시는 고유 run ID에 보존한다.


## 2026-11-08 Angular-ray 선계산 캐시 [구현·검증·측정]

`N-AR-PREFETCH-DISPATCH-01`은 `RGLAngularNoisePrefetch=2`에서 별도 스레드가 캡처 제출 직후 다음 로컬 Angular-ray를 준비한다. 실제 PIE에서 Native 잠금을 잡은 capture와 독립적으로 준비 작업이 완료되는지, 움직인 센서의 보정 광선 및 요청·드롭 회계를 확인한다.

[N-AR-PREFETCH-01](stage-records/N-AR-PREFETCH-01.md)의 FRGLAngularRayPrefetchCache를 main 공통 통합 경로에 연결했다. DropNewest depth1·관리자 Request/sequence 발급·busy-drop 공백은 그대로이며, 발행 중 예상 다음 sequence의 local noisy pose를 값 전용 Worker로 준비한다. 현재 요청의 World/관리ID/GUID/seed/sequence/Angular 설정/원 패턴/최적화 수준이 모두 맞고 준비가 끝난 경우 한 번 소비해 현재 Body pose를 적용한다. 불일치·미완료는 future를 기다리지 않고 원래 Build로 돌아간다. Native Angular·replay 경로는 캐시를 사용하지 않는다. 기본OFF이며 -RGLAngularNoisePrefetch=1 또는 SetAngularNoisePrefetch(true)로 선택한다.

Editor/Game 및 관련 기능26/26·4센서 원본ROS 게이트·10센서 원본수신/회계가 통과했다. 동일 코드로 Noise ON 새World 각3회 A/B를 두 세트 수집했다. 두 번째 세트의 GT Angular 준비 평균은1.670→0.765ms, 전체GT준비6.104→5.225ms, 적중률80.29%였으며751개 정상완료batch 모두에서 평균1.593ms의 실제 발행 중첩을 관측했다. 첫 세트 적중률은98.99%다. busy-drop으로 예상 번호가 소모되면 적중률이 낮아지지만 다른 번호의 값을 재사용하지 않는다. 전체 지연도 ON에서 낮게 관측됐으나 두 세트 모두 OFF의 시스템GPU사용률이 높아 순수한 전체지연 개선 폭은 확정하지 않는다. 기본OFF·전체Noise/발산 완료 미승격을 유지한다. 조건·반복별 수치·한계 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/ANGULAR_NOISE_PREFETCH_2026-11-08.md`).


### 2026-11-08 Angular cache 교차 실행 재측정 [계획]

사용자 요청에 따라 같은 Noise ON·FrustumMask110·10센서×1224ray·FIRST·보조57·전각0.5° 조건에서 ON→OFF / OFF→ON / ON→OFF로 총6조건을 직렬 실행한다. 각 조건마다 Editor 재시작과 새World·10초예열·30초계측을 적용하고 반복별 seed104729/130363/155921을 쌍 안에서 동일하게 사용한다. 단일 반복 index를 하네스의 명시적 옵션으로 전달하되 센서계산코드·DropNewest·capture키는 바꾸지 않는다. 기존 cache ON/OFF4센서원본 게이트를 새 측정 바이너리로 다시 통과한 뒤 진행한다. 매 조건 시작10초 평균CPU≤30%·GPU≤10%를 요구하며 유휴 미달은 계측하지 않는다. 계측중 시스템GPU·clock·전력·Windows프로세스별GPU엔진을 원본기록하고 자원불균형을 숨기지 않는다. 전체 latency·p95·최대·≥100ms batch·busy-drop·미발급·완료율과GT준비/캐시적중/발행중첩을 반복별로 비교한다. 원시자료는 새실행ID별 보존하고 기존 세트와 합치지 않는다.


2026-11-08 교차실행 사용자 조건 변경: "일단 GPU 이슈는 무시하고 진행해줘"에 따라 현6조건은 GPU부하를 기록하되 유휴 미달을 실행차단 사유로 삼지 않는 진단 실행을 허용한다. 실패한 유휴검사는 그대로 보존하고 성공으로 변경하지 않는다. 실제로 유휴에 통과한 조건과 부하진단 조건을 manifest로 구분하며 GPU통제환경의 효과 판정으로 승격하지 않는다. 변경 근거는 Artifacts/NoiseRuntime/angular-prefetch-cross-20261108-01/gpu-policy-amendment.json이다.


## 2026-11-08 Angular cache 교차 재측정 [측정]

[N-AR-PREFETCH-CROSS-01](stage-records/N-AR-PREFETCH-CROSS-01.md)에서ON→OFF/OFF→ON/ON→OFF의3쌍을새Editor·World·같은반복seed·10초예열/30초계측으로실행했다. 전체평균은OFF86.25/ON86.29ms, p95 95.21/97.70ms, 최대110.93/141.53ms, ≥100ms11/33batch, busy-drop25/40batch였다. 전체평균과busy-drop 개선을확인하지못했다. GT준비약0.98ms감소는Worker약1.10ms증가로상쇄됐고paired평균차이95%구간은[-0.770,+0.875]ms다. GPU이슈를무시하라는사용자진단허용을기록했지만실제6시작은모두유휴통과였고runtime NVIDIA평균5.21–6.90%, clock1605MHz였다. 기본OFF유지,전체모듈미승격이다. 전체표·순서·원시자료 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/ANGULAR_NOISE_PREFETCH_CROSS_2026-11-08.md`).


### 2026-11-08 Unreal Insights 스레드 계측 [계획]

사용자 요청으로 CPU/task/frame/bookmark/contextswitch trace와 RGL 준비·Worker·mesh chunk·선계산·query·발행 구간을 계측한다. Noise ON·FrustumMask110·10센서·같은seed104729의cacheOFF/ON을각1회새Editor/World·10초예열/30초진단으로직렬수집한다. 이미허용된GPU부하진단을유지하고원본ROS와회계도검사한다. .utrace와Unreal Insights의threads/timers/events CSV를보존한다. trace구간의관측스레드·최대중첩과OS실제동시실행·GPU커널스레드를구분하고,trace오버헤드가있는결과를기존성능A/B에합치지않는다. DLL내부가UE trace를발행하지않거나contextswitch권한이없으면그범위는미확인으로남긴다.


### Unreal Insights 수집 결과 [측정]

N-AR-INSIGHTS-01에서 실제 PIE의 cache OFF/ON을 각각 새 World·10초예열/30초진단으로 수집했다. Game Thread는1개, capture 동시작업은1개였고 메쉬 chunk scope의 중첩 스레드는 최대13/12개였다. 준비·capture·메쉬·선계산에 참여한 누적 합집합은14/13개다. 풀을 공유하므로 역할별 수를 더하지 않는다. ON의 Angular 선계산291회는 모두 발행 scope와 겹쳤다. ContextSwitch는 Windows 권한 부족으로 비활성화되어 실제 OS on-CPU 동시 실행과 native DLL 내부 스레드는 미확인이다. Editor/Game 빌드·회귀26개·원본 ROS·capture당192 chunk 계수 검사는 통과했다. 추적1회 진단을 정식 성능 A/B에 합치지 않고 기본cacheOFF를 유지한다. 결과와 raw ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/RGL_THREAD_INSIGHTS_2026-11-08.md`).

## 릴리스 유지 단계

`release`의 센서별 CPU Noise 단계는 [NOISE-RELEASE](stage-records/NOISE-RELEASE.md)에서 관리한다. 위 단계는 연구 시점의 계획 및 이력이다.
