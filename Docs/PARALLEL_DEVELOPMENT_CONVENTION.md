# GP 병렬 개발 공통 규약

- 규약 ID: `GP-PARALLEL-1`
- 상태: `[구현]` 규약 파일과 하네스 반영을 완료했으나, 이후의 실제 기능 구현·빌드·통계·성능 결과를 뜻하지 않는다.
- 기준일: 2026-10-18
- 적용 범위: `main`, `feature/noise-preprocessing`, `feature/divergence-preprocessing`, `feature/intensity-preprocessing` 및 이 프로젝트에서 파생되는 후속 worktree

## 1. 이 규약이 해결하는 문제

세 모듈 계획서는 공통 pipeline, 좌표·thread·metadata, zero/native/CPU 기준선과 완료 조건을 각각 기술하지만, 다음 병렬 개발 계약은 별도 기준으로 고정한다.

- 공통 계약의 단일 소유자와 버전이 없으면 세 worktree가 서로 다른 stage·field·ID를 채택할 수 있다.
- feature branch가 다른 모듈이나 공통 문서를 조용히 수정하면 merge 시 설계가 바뀐 상태로 섞인다.
- 계획서와 실행 결과의 경계, worktree 간 전달물, 충돌 해결 순서가 없으면 빌드·문서 작성이 완료 판정으로 오인된다.

이 문서는 위 세 문제를 다루는 병렬 개발 규약이다. 물리식·센서별 파라미터의 근거를 대신하지 않으며, 각 모듈의 `01/02/03` 문서가 해당 모듈의 설계 근거다.

## 2. 기준 문서와 변경 우선순위

계약 충돌이 있으면 다음 순서로 판단한다.

1. 실제 소스·설정·검증 결과: 현재 동작과 완료 판정의 근거
2. 이 문서: branch 역할, 공통 pipeline, cross-module handoff, 변경·통합 절차
3. `AGENTS.md`: 프로젝트 전체 구현·보호·문서 규칙
4. `Docs/PROJECT_STATUS.md`: 구현·검증·측정·보류 상태
5. `Docs/PROJECT_ROADMAP.md`: 목표·순서·완료 조건
6. `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`: 데이터·좌표·thread·Scene 수명 계약
7. `Docs/EXPERIMENT_PROTOCOL.md`: 비교 조건·측정·판정·원시 기록 계약
8. 각 모듈의 `01/02/03` 및 `04_*_integrated-implementation-plan.md`

문서와 소스가 다르면 소스를 사실로 승격하지 않는다. 차이를 `[보류]` 또는 drift로 기록하고 공통 계약 변경은 `main`에서 먼저 확정한다.

## 3. 공통 pipeline과 결과 provenance

처리 순서는 다음으로 고정한다.

```text
Noise angular-ray
→ Divergence sample/ray 생성 및 raytrace
→ hit compact 및 실제 후보 grouping/return 선택
→ Noise angular-hitpoint 및 distance
→ Intensity
→ sensor-local 변환 및 PointCloud/ROS 2 publish
```

모든 emitted ray와 결과 hit/return은 다음 식별자를 보존한다.

```text
CaptureKey = (StableSensorId, CaptureSequence)
RayKey = (CaptureKey, LocalRayIndex, DivergenceSampleIndex)
ReturnKey = (RayKey, ReturnOccurrence)
```

- [계획: 2026-10-24 반복 seed 결정, 구현 전] CPU Noise는 ExperimentSeed를 capture 값으로 전달하고 NoiseKey=Hash(ExperimentSeed, RayKey, ModelTag), DistanceKey=Hash(ExperimentSeed, ReturnKey, distance)를 사용한다. 공통 식별자 정의는 그대로 유지한다. 반복별 다른 고정 seed와 동일 seed 재생을 구분하고 GUID/실운영 sequence를 바꾸지 않는다. raw seed 대응·native 제어 범위·미실행 검증은 [실험 프로토콜 §7.5](EXPERIMENT_PROTOCOL.md#75-반복별-고정-cpu-seed와-별도-재현성-검사-계획-설계-결정-확정-미실행)를 따른다.
- `DivergenceSampleIndex=0`은 center ray다.
- [계획: 2026-10-24 사용자 결정, 구현 전] `ReturnOccurrence`는 capture에 고정한 리턴 정책의 출력 슬롯(0부터 시작)이다. FIRST+LAST는 FIRST=0/LAST=1이며 ReturnMode·ReturnType을 함께 기록한다. native RETURN_TYPE_U8와 CPU 선택 역할을 같은 정책 슬롯에 연결하고 compact 배열 순번·거리순으로 번호를 부여하지 않는다. 누락 슬롯을 재번호하지 않으며 같은 후보의 다른 역할도 별도 슬롯을 유지한다. 정책 표·모호성·필드 전달·검증은 [Noise 구현 계획 §3.4](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#34-returnoccurrence의-정책-출력-슬롯--a-방식-계획-설계-결정-확정-구현-전)와 공통 구현 계약 §1.2를 따른다. 이 결정은 후보 동률/중복 선택·공통 필드 구현 완료를 뜻하지 않는다.
- compact 이후에는 `RGL_FIELD_RAY_IDX_U32`와 capture별 immutable sidecar로 `RayKey`를 복원한다.
- [계획] 각 결과의 `FeaturePath`는 **특성별**로 `zero`, `common-native`, `sensor-cpu` 중 하나를 기록하도록 확장한다. 동일 특성의 native와 CPU 효과는 중복 적용하지 않으며, 서로 다른 특성의 API/전처리기 병용은 허용한다. 실제 공통 자료형·adapter 확장은 main 소유 구현 과제다.
- miss는 hit/return로 승격하지 않으며, 필요하면 동일 `RayKey`의 miss 통계로만 남긴다.
- [계획: 설계 결정 확정, 구현 전] 센서 관리자는 `UWorldSubsystem`으로 두고 센서 초기화 전에 준비한다. 해당 World의 정상 센서에 단조 증가 ID를 발급하고 약한 참조로 등록하여 World 안에서 전역 관리하며 World 종료 시 정리한다. 동일 등록 센서의 재요청에는 기존 ID를 반환하고 해제된 ID는 해당 World 수명 동안 재사용하지 않는다. World별 registry·ID 발급 상태를 분리하고 process-global RGL Scene 직렬화는 별도로 보장한다. 공통 registry와 기존 subsystem 연결은 main 소유다. 상세 유효성·개별 해제/종료 정리·고정 GUID의 생성/저장 callback·복제/동적 생성 정책은 [구현 계획 §1.4](SENSOR_MODEL_IMPLEMENTATION_PLAN.md#14-센서-관리자와-id-발급-계획-설계-결정-확정-구현-전)의 후속 결정으로 구분한다.
- [계획: 설계 결정 확정, 구현 전] 반복 실험에는 센서 설정에 저장한 고정 실험 키 `StableSensorId`를 사용하도록 결정했다. 관리자는 자동 발급하는 관리용 `SensorId`와 실험 키를 연결하고, seed에는 실험 키를 전달한다. 위 CaptureKey/RayKey/ReturnKey는 실험 식별 계약이며 runtime 결과 귀속에는 소속 World·관리 ID도 유지한다. 실행별 기록에 두 ID의 대응을 남긴다. 키는 최초 구성 때 자동 생성·저장하는 GUID(FGuid, 128비트)로 결정했다. 같은 저장 센서는 실행·World/PIE 재생성·반복·API/CPU 전환에도 GUID를 유지한다. 생성/저장 callback·복제/동적 생성/충돌 정책·전체 GUID의 seed 직렬화는 후속 결정이고, 공통 필드·adapter 확장은 main 소유 구현 과제다.

### 3.1 특성별 경로 선택과 단계적 비교 [계획]

**[추가·수정 — 단위 계약]** CPU Noise 내부의 위치·원점·거리 계산은 m로 통일한다(A 방식). UE/공용 snapshot 위치·원점 cm와 거리 m의 외부 계약은 유지하고 계산 진입·반환에서 변환한다. 좌표축·sensor origin·native converter의 스케일/Y 부호 중복 방지는 [구현 계획 §2.1](SENSOR_MODEL_IMPLEMENTATION_PLAN.md#21-cpu-noise-내부-길이-단위--a-방식-계획-설계-결정-확정-구현-전)을 따르며 main 공통 adapter와 Noise 순수 계산이 함께 검증한다.

`CaptureSequence`는 센서별 유효 요청마다 부여하고 busy-drop도 번호를 소비하며, 보관·발급과 측정 이력은 센서 관리자 World Subsystem이 맡는 **B 구조로 확정**했다. 개별 센서와 통합 연산 subsystem은 공통 요청 기록을 사용하고, 전체 센서 등록과 통합 참여 목록을 분리한다. 같은 World 전환과 매번 World 재생성·예열을 모두 측정한다. **[추가·수정] 관리자·registry 분리·snapshot/result 확장·busy 전 요청 기록·담당 전환·공유 Scene 수명**의 정확한 경계는 [구현 계획 §1.6](SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따르며 main 단일 소유다. 같은 World의 동일 등록 센서는 반복/예열/경로 전환에도 번호를 유지하고 새 World에서 새 번호 체계를 시작하는 A 방식을 우선 채택했다. 초기 숫자·오버플로·센서 제거/재등록 연결 등은 후속 결정이고 구현·검증 완료를 의미하지 않는다. 측정 구간은 [실험 프로토콜 §2.4](EXPERIMENT_PROTOCOL.md#24-world-유지재생성과-예열전환-비교-계획)를 따른다.

특정 특성을 전처리기로 구현하는 동안 다른 특성은 RGL API를 그대로 활용한다. 각 전처리기에 독립 선택 플래그를 두고, 물리 특성 자체의 활성값과 경로 선택을 분리한다. 제안 플래그·capture snapshot·native 중립화·지원 불가 조합은 [구현 계획 §5.1](SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), API/전처리기 성능 비교는 [실험 프로토콜 §2.3](EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 기준으로 한다. 플래그 `false`는 해당 특성이 활성일 때 API 적용을 뜻하며 특성 비활성이 아니다. native 기준선과 각 단일 전처리기 조건의 비교를 먼저 수행하고, 여러 전처리기 조합·독립/통합 비교는 별도 기록한다.

## 4. worktree 역할과 파일 소유권

| worktree | branch | 소유 범위 | 금지 범위 |
|---|---|---|---|
| 원본 | `main` | 공통 계약·하네스·훅·통합 adapter·cross-module interface·통합 회귀 | 모듈 feature의 미승인 내부 구현을 대신 작성하지 않음 |
| Noise | `feature/noise-preprocessing` | `Docs/PhysicalModels/noise/**`, Noise 전용 public/private/test 코드와 해당 계획·검증 기록 | Divergence/Intensity 코드·문서, 공통 계약의 직접 변경 |
| Divergence | `feature/divergence-preprocessing` | `Docs/PhysicalModels/divergence/**`, Divergence 전용 public/private/test 코드와 해당 계획·검증 기록 | Noise/Intensity 코드·문서, 공통 계약의 직접 변경 |
| Intensity | `feature/intensity-preprocessing` | `Docs/PhysicalModels/intensity/**`, Intensity 전용 public/private/test 코드와 해당 계획·검증 기록 | Noise/Divergence 코드·문서, 공통 계약의 직접 변경 |

공통 파일은 `AGENTS.md`, `Docs/PROJECT_*`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`, 이 문서, `.codex/hooks.json`, `.codex/hooks/gp_tactics_harness_hook.py`, `.codex/skills/**`다.

Git 훅 `.githooks/**`, 루트 실행기 `START_HARNESS.cmd`, `Scripts/Sync-GPHarnessLive.py`와 공유/시각화 도구·테스트도 main 소유 공통 하네스다. `Artifacts/HarnessLive/` 및 루트 `HarnessViewer.html`은 각 checkout의 Git 제외 생성물이며 공유 센서 계약이나 시험 완료 근거를 대신하지 않는다. 기록·조회 계약은 [하네스 공유 안내](HARNESS_SHARE_GUIDE.md)를 따른다.

- 공통 파일의 변경은 `main`에서 먼저 수행하고, 같은 변경을 세 feature worktree에 반영한다.
- feature worktree는 공통 파일을 임의로 고쳐 기준을 분기하지 않는다. 필요한 변경은 `main`에 계약 변경으로 제안하고 반영된 뒤 worktree를 동기화한다.
- 다른 모듈의 문서·코드가 필요하면 직접 수정하지 말고 `04` 계획의 의존성/hand-off 항목에 기록한다.
- `Content`, 생성물 디렉터리, native RGL binary·고정 checkout은 이 병렬 작업의 수정 범위가 아니다.

## 5. 모듈 간 hand-off와 실행 순서

1. **공통 계약 고정:** CaptureKey/RayKey/ReturnKey, stage, 단위·좌표, GT/Worker ownership, FeaturePath를 `main`에서 확인한다.
2. **Noise reference:** deterministic angular-ray/hitpoint/distance 순수 계산과 identity·seed 계약을 완료한다.
3. **Divergence reference:** center+supplemental sample, sidecar, 실제 Scene 후보, compact remap과 return 후보 계약을 완료한다. Noise adapter가 사용할 emitted-ray interface를 제공한다.
4. **Noise integrated adapter:** Noise 전처리기 선택 시 native Noise만 비활성화한 common raytrace와 sensor CPU Noise를 연결하고, Divergence·Intensity는 API 경로를 유지한다. 다른 전처리기를 명시 선택한 조합만 별도 적용하며 Divergence의 sidecar/후보 계약을 변경하지 않는다.
5. **Intensity reference/adapter:** 후보 선택 후 hit/return 단위로 평가하고 `FeaturePath` 및 native/material provenance를 보존한다. Strongest 선택에 intensity가 필요하면 선택 시점을 먼저 합의한다.
6. **main 통합:** 세 모듈을 고정 순서로 연결하고 독립/native/통합 CPU 비교를 실행한다.

계약을 소비하는 쪽이 생산하는 쪽보다 먼저 임의 구현되지 않게 한다. hand-off는 최소한 입력·출력 field, 단위, ownership, 수명, 실패·miss, key와 테스트 ID를 `04` 문서에 기록해야 한다.

## 6. 변경·동기화 규칙

- 한 변경은 하나의 목적만 가진다. 공통 계약 변경, 모듈 구현, 실험 기록을 무관하게 섞지 않는다.
- 공통 계약을 바꾸면 `AGENTS.md`, 이 문서, 영향을 받는 `01/02/04`, 관련 테스트/실행 문서와 링크를 같은 변경에서 갱신한다.
- 공통 파일 동기화 후 각 worktree에서 `git diff --check`, 문서 링크 존재 확인, 훅 입력 매트릭스를 실행한다.
- feature branch의 module code가 공통 interface를 요구하면 `04`에 `[계획]` interface proposal과 선행 main 변경을 기록한다. 직접 호환 alias나 임시 fallback을 추가하지 않는다.
- 충돌은 feature branch 안에서 다른 모듈 파일을 덮어써 해결하지 않는다. 공통 계약 충돌은 `main`을 기준으로 다시 반영하고, 모듈 계약 충돌은 해당 모듈 owner가 판정한다.
- merge 전에는 branch의 원래 변경과 공통 동기화 변경을 분리해 review 가능하게 한다. 작업 중인 사용자의 변경·커밋·원시 기록은 되돌리거나 덮어쓰지 않는다.

## 7. 완료·검증 게이트

각 모듈은 다음을 모두 만족하기 전 `[구현]`을 `[검증]` 또는 `[측정]`으로 승격하지 않는다.

- 순수 계산과 disabled/zero identity 테스트
- metadata compact/dual-return 재매핑 및 cross-sensor 오귀속 0건
- native와 CPU의 상호 배타적 경로 확인
- 목표 특성만 전처리기로 전환할 때 나머지 특성의 API 유지, 특성별 선택 플래그·실제 경로 기록 및 API/전처리기 성능 비교
- Game Thread snapshot / Worker owned copy / Scene lifetime 회귀
- 독립·통합 A/B의 동일 장면·pose·ray·return·publish 조건
- 실행 ID, commit/worktree 식별자, 설정 hash, 환경 manifest, raw path 보존
- 관련 Editor/Game target과 `RGL.*` 회귀 범위를 실제 실행한 기록
- 신규/재검증 시 §10과 실험 프로토콜 §3.5의 3케이스×4센서 선행 유효성 및 10센서 실제 씬 시각화 기록. 기존 stage를 소급 승격하지 않으며 시각 gate와 통계/성능 gate를 구분

문서 존재·Python 구문·훅 JSON 파싱은 문서/하네스 검증이지 물리 모델 정확도나 성능 측정의 증거가 아니다.

## 8. 현재 교차 검증 결과와 남은 한계

세 계획서는 공통 pipeline과 zero/native/CPU, 소유권·재매핑·원시 기록을 대부분 공유하지만, 기존에는 branch 역할·공통 계약 버전·ReturnOccurrence·변경 우선순위·hand-off·동기화/merge 게이트가 명시되지 않았다. 이 문서와 하네스 policy가 그 공백을 보강한다.

이 반영 자체는 세 모듈의 구현·빌드·기능 검증·통계 측정이 아니다. 실제 sensor calibration 및 실센서 비교 전 Sim-to-Real 검증 완료로 표현하지 않는다.

## 9. Worktree 생성·병합·회수 생명주기

worktree는 상시 개발 공간이 아니라 충돌 없는 동시 작업을 위한 임시 실행 단위다. 다음 조건을 모두 만족할 때만 `main`에서 생성한다.

1. 서로 다른 기능 구현 또는 자료 조사 작업을 동시에 진행해야 한다.
2. 각 작업의 소유 파일·금지 파일·입력과 산출물이 분리되어 서로의 변경을 덮어쓰지 않는다.
3. 공통 계약·통합 adapter·공통 테스트를 먼저 `main`에서 확정했거나, 작업이 공통 파일을 수정하지 않고 필요한 hand-off를 계획서에 기록한다.
4. 담당자, branch, worktree 경로, 완료 조건과 병합 순서를 작업 기록에 남긴다.

단순한 순차 수정, main 소유 파일만의 작업, 문서 오탈자 수정, 이미 완료된 작업의 보관을 위해 worktree를 만들지 않는다. 작업이 충돌할 가능성이 있거나 공통 계약을 변경해야 하면 worktree를 병렬로 늘리는 대신 `main`에서 계약을 먼저 갱신한다.

### 9.1 생성 게이트

- `main`에서 전용 branch와 worktree를 함께 만들고 `.codex/parallel-worktree.json`에 `role`, `branch`, `module`, `ownedPaths`, `sharedPaths`, `forbiddenPaths`를 기록한다.
- 생성 직후 worktree root, branch, policy, 기준 commit과 작업 범위를 확인한다. 다른 worktree의 경로를 직접 수정하지 않는다.
- 하네스 SessionStart와 PreToolUse 검사가 현재 checkout의 branch·role·소유 경로를 확인할 수 있어야 한다.

### 9.2 완료·병합 게이트

- 담당 worktree에서 소유 범위의 구현·자료 조사·계획서와 관련 테스트를 완료하고 `git diff --check`, 문서 링크, 모듈 도구 검사를 실행한다.
- 물리 모델 작업은 문서·도구 검사를 구현·기능·통계·성능 검증으로 승격하지 않는다. 실제 실행 ID·원시 데이터·환경 정보가 없으면 해당 상태를 `[계획]`, `[보류]` 또는 `not_run/blocked`로 유지한다.
- 구현 source/test를 커밋할 때는 같은 staged 변경에 해당 모듈 `progress.json` 갱신을 포함한다. 단계의 `status`는 `[검증]` 또는 `[측정]`이어야 하고 그 단계의 모든 관련 test 상태가 `passed`여야 한다. `not_run`, `blocked`, `failed`, test 없음 또는 검증 전 `[구현]` 상태는 커밋 게이트에서 거부한다.
- 구현 커밋에는 `Docs/PhysicalModels/<module>/stage-records/<STAGE-ID>.md`를 함께 staged한다. 문서에는 핵심 개념과 설계의 인용, 트러블슈팅, 자동화 테스트 결과, 커밋 확정 근거를 기록하고 `progress.json` stage의 `documentation` 메타데이터로 연결한다. 필수 섹션이 비어 있거나 연결이 없으면 커밋을 거부한다. 템플릿은 `Docs/PhysicalModels/STAGE_IMPLEMENTATION_RECORD_TEMPLATE.md`다.
- 커밋 순서는 `stage 구현 → stage 관련 검증 실행 → progress.json에 상태·근거·test 결과 기록 → git add → commit`으로 고정한다. Codex PreToolUse와 버전 관리되는 `.githooks/pre-commit`이 staged 파일과 progress JSON을 함께 검사한다.
- `main`에서 feature branch를 검토하고 충돌·소유 경계·공통 계약·관련 테스트를 확인한 뒤 즉시 병합한다. 병합 전후의 commit, 파일 범위와 검증 결과를 통합 보고서에 남긴다.
- 병합 후 `main`에서 필요한 통합 검증을 수행한다. 미완료 검증이 남아 있으면 병합 자체는 기록하되 기능 완료로 표현하지 않는다.

### 9.3 회수 게이트

- 병합과 검증이 끝나고 worktree에 보존해야 할 미커밋 사용자 변경이 없을 때만 `git worktree remove`로 회수한다. 회수 전 `git status --short --branch`를 확인한다.
- 병합된 feature branch는 별도 보존 사유가 없으면 `git branch -d`로 함께 제거한다. 강제 삭제는 사용자의 명시적 지시 없이는 수행하지 않는다.
- 회수 후 `git worktree list`, `git branch --list`, `git worktree prune`으로 stale worktree·branch·관리 메타데이터가 남지 않았는지 확인한다.
- 회수된 worktree의 policy 파일이나 생성물을 다른 경로에 복사해 잔존시키지 않는다. 필요한 provenance는 main의 병합 보고서·commit·실행 기록에 남긴다.

현재 기준으로는 세 모듈 병합과 검증이 끝나 `main` worktree만 유지한다. 이후 병렬 작업은 위 생성 게이트를 다시 통과한 경우에만 새 worktree를 만들고, 완료 즉시 같은 생명주기를 반복한다.

## 10. 물리 특성 시각화 검증 규약

**[계획: 2026-10-27 사용자 결정, 신규 실행별 검증 필요]** Noise·Divergence·Intensity 시각화는 **무렌더링 실제 PIE의 3개 케이스×4센서 검증 → 유효성 확인 → 실제 테스트 씬의 같은 3개 케이스×10센서 검증/시각 자료 확보** 순서를 따른다. 명칭은 **개별 RGL·통합 RGL·통합 전처리**로 통일하고 통합 RGL은 ray 병합 뒤 기존 공통 native API를 적용하는 경로다.

1. 4센서는 서로 다른 비영 설정 A/B/C와 목표 특성 비활성 Off로 구성한다. 10센서는 같은 profile을 3/3/3/1로 확대한다. 모듈별 값·단위는 사전 manifest에 기록하고 다른 특성은 API로 유지한다.
2. UE는 -NullRHI로 렌더링 없이 실제 PIE/RGL 교차 계산을 수행한다. ROS 2 checker 구독 준비 → PIE 원본 발행 → 모든 기대 topic의 수신/field·frame·timestamp 검사 → RViz2 직접 구독 → live 캡처 순서를 지킨다. replay/relay 재발행·원본 field/XYZ 수정은 금지하며 -RenderOffscreen 자료를 무렌더링 결과로 세지 않는다.
3. 4센서의 실행 경로·수신·센서 귀속·모듈별 정확도·시각 유효성을 기록한 뒤 10센서 실제 씬을 실행한다. 기존 공통 native의 특성 손실은 진단으로 보존하고 물리 동등성 통과로 바꾸지 않는다. 빈 화면·누락 topic·미확인 frame 갱신은 완료 근거가 아니다.
4. 단계별 manifest·raw·수신 검사·RViz 설정·live 원본 frame·전체/그룹 PNG·세 케이스 GIF/MP4·게이트 결과를 run ID 및 stage 기록으로 연결한다. 배치·카메라는 비교 가능한 표시를 위해 설정하되 케이스 간 물리 입력이나 원본 좌표를 바꾸지 않는다.
5. 시각 gate와 통계/성능 gate는 구분한다. 인코딩 fps는 실제 센서/UE 성능이 아니며 -NullRHI에서 렌더링 FPS를 보고하지 않는다. 과거 stage/offscreen 결과를 소급 승격하지 않는다. main은 공통 실행/검증/미디어 하네스를, 각 모듈 담당자는 profile과 모듈별 유효성 근거를 맡는다.

상세 비교·4→10 게이트·산출물·갱신/재생 검사·현재 스크립트 미지원 범위는 [실험 프로토콜 §3.5](EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)를 따른다. 참고 채팅은 **Noise 구현(Angular Ray)**다. 이번 문서 추가는 새 실행/시각 검증 완료를 뜻하지 않는다.
