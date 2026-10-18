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

- `DivergenceSampleIndex=0`은 center ray다.
- `ReturnOccurrence`는 같은 `RGL_FIELD_RAY_IDX_U32`가 여러 번 나오는 dual/multi-return을 구분하기 위한 capture-local 발생 번호다. 배열 위치만으로 정체성을 만들지 않는다.
- compact 이후에는 `RGL_FIELD_RAY_IDX_U32`와 capture별 immutable sidecar로 `RayKey`를 복원한다.
- 각 결과에는 `FeaturePath`를 `zero`, `common-native`, `sensor-cpu` 중 하나로 기록한다. 한 출력에 native와 CPU 특성을 중복 적용하지 않는다.
- miss는 hit/return로 승격하지 않으며, 필요하면 동일 `RayKey`의 miss 통계로만 남긴다.

## 4. worktree 역할과 파일 소유권

| worktree | branch | 소유 범위 | 금지 범위 |
|---|---|---|---|
| 원본 | `main` | 공통 계약·하네스·훅·통합 adapter·cross-module interface·통합 회귀 | 모듈 feature의 미승인 내부 구현을 대신 작성하지 않음 |
| Noise | `feature/noise-preprocessing` | `Docs/PhysicalModels/noise/**`, Noise 전용 public/private/test 코드와 해당 계획·검증 기록 | Divergence/Intensity 코드·문서, 공통 계약의 직접 변경 |
| Divergence | `feature/divergence-preprocessing` | `Docs/PhysicalModels/divergence/**`, Divergence 전용 public/private/test 코드와 해당 계획·검증 기록 | Noise/Intensity 코드·문서, 공통 계약의 직접 변경 |
| Intensity | `feature/intensity-preprocessing` | `Docs/PhysicalModels/intensity/**`, Intensity 전용 public/private/test 코드와 해당 계획·검증 기록 | Noise/Divergence 코드·문서, 공통 계약의 직접 변경 |

공통 파일은 `AGENTS.md`, `Docs/PROJECT_*`, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/EXPERIMENT_PROTOCOL.md`, 이 문서, `.codex/hooks.json`, `.codex/hooks/gp_tactics_harness_hook.py`, `.codex/skills/**`다.

- 공통 파일의 변경은 `main`에서 먼저 수행하고, 같은 변경을 세 feature worktree에 반영한다.
- feature worktree는 공통 파일을 임의로 고쳐 기준을 분기하지 않는다. 필요한 변경은 `main`에 계약 변경으로 제안하고 반영된 뒤 worktree를 동기화한다.
- 다른 모듈의 문서·코드가 필요하면 직접 수정하지 말고 `04` 계획의 의존성/hand-off 항목에 기록한다.
- `Content`, 생성물 디렉터리, native RGL binary·고정 checkout은 이 병렬 작업의 수정 범위가 아니다.

## 5. 모듈 간 hand-off와 실행 순서

1. **공통 계약 고정:** CaptureKey/RayKey/ReturnKey, stage, 단위·좌표, GT/Worker ownership, FeaturePath를 `main`에서 확인한다.
2. **Noise reference:** deterministic angular-ray/hitpoint/distance 순수 계산과 identity·seed 계약을 완료한다.
3. **Divergence reference:** center+supplemental sample, sidecar, 실제 Scene 후보, compact remap과 return 후보 계약을 완료한다. Noise adapter가 사용할 emitted-ray interface를 제공한다.
4. **Noise integrated adapter:** noise-free common raytrace와 sensor CPU Noise를 연결한다. Divergence의 sidecar/후보 계약을 변경하지 않는다.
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
- Game Thread snapshot / Worker owned copy / Scene lifetime 회귀
- 독립·통합 A/B의 동일 장면·pose·ray·return·publish 조건
- 실행 ID, commit/worktree 식별자, 설정 hash, 환경 manifest, raw path 보존
- 관련 Editor/Game target과 `RGL.*` 회귀 범위를 실제 실행한 기록

문서 존재·Python 구문·훅 JSON 파싱은 문서/하네스 검증이지 물리 모델 정확도나 성능 측정의 증거가 아니다.

## 8. 현재 교차 검증 결과와 남은 한계

세 계획서는 공통 pipeline과 zero/native/CPU, 소유권·재매핑·원시 기록을 대부분 공유하지만, 기존에는 branch 역할·공통 계약 버전·ReturnOccurrence·변경 우선순위·hand-off·동기화/merge 게이트가 명시되지 않았다. 이 문서와 하네스 policy가 그 공백을 보강한다.

이 반영 자체는 세 모듈의 구현·빌드·기능 검증·통계 측정이 아니다. 실제 sensor calibration 및 실센서 비교 전 Sim-to-Real 검증 완료로 표현하지 않는다.
