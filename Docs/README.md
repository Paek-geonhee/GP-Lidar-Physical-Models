# GP LiDAR 연구 문서

이 디렉터리는 RGL 기반 다중 LiDAR의 구현 현황, 설계 계약, 실험 판정 기준과 근거 자료를 관리한다.

## 문서 읽기 순서

1. [PROJECT_STATUS.md](PROJECT_STATUS.md) — 현재 소스에서 확인한 구현·검증·미검증 범위
2. [PROJECT_ROADMAP.md](PROJECT_ROADMAP.md) — 단계별 목표와 완료 조건
3. [SENSOR_MODEL_IMPLEMENTATION_PLAN.md](SENSOR_MODEL_IMPLEMENTATION_PLAN.md) — 센서 특성 모델의 데이터·좌표·스레드 계약
4. [EXPERIMENT_PROTOCOL.md](EXPERIMENT_PROTOCOL.md) — 비교 조건, 측정 방법과 판정 기준
5. [PROJECT_TACTICS_SOURCE.md](PROJECT_TACTICS_SOURCE.md) — 확보한 기획 원문과 근거 추적 상태
6. [PARALLEL_DEVELOPMENT_CONVENTION.md](PARALLEL_DEVELOPMENT_CONVENTION.md) — 세 physical-model worktree의 역할·hand-off·동기화 규약

## 모듈별 통합 계획과 진척 보기

각 계획서는 처리 흐름·데이터 경계·단계 의존성 도식과 단계별 시험·완료 조건을 담는다. 진척 보기는 문서에 기록된 상태를 표시하며, 물리 모델 검증·측정 완료를 뜻하지 않는다. 진척 자료의 worktree·branch는 작성 당시 출처로 보존한다.

| 모듈 | 계획서 | 진척 보기 | 실행 프로그램 |
|---|---|---|---|
| Noise | [통합 계획](PhysicalModels/noise/04_noise_integrated-implementation-plan.md) | [HTML/SVG](PhysicalModels/noise/tools/noise-progress.html) | [Python](PhysicalModels/noise/tools/progress_visualizer.py) |
| Divergence | [통합 계획](PhysicalModels/divergence/04_divergence_integrated-implementation-plan.md) | [HTML/SVG](PhysicalModels/divergence/divergence-progress.html) | [Python](PhysicalModels/divergence/tools/divergence_progress.py) |
| Intensity | [통합 계획](PhysicalModels/intensity/04_intensity_integrated-implementation-plan.md) | [HTML/SVG](PhysicalModels/intensity/tools/intensity-progress.html) | [Python](PhysicalModels/intensity/tools/intensity_progress.py) |

[2026-10-18 커밋·병합 및 검증 기록](Reports/WORKTREE_INTEGRATION_2026-10-18.md)

## 현황 판정 규칙

- `[계획]`: 구현 또는 측정 전에 정한 내용
- `[구현]`: 소스에 존재하는 구현
- `[검증]`: 실행 결과 또는 기존 실행 기록으로 확인된 내용
- `[측정]`: 고정 조건과 원시 데이터가 보존된 측정 결과
- `[보류]`: 근거 또는 실행이 없어 판정하지 않은 내용

빌드 통과를 통계 검증이나 성능 측정 완료로 기록하지 않는다. 실센서 데이터 비교 전에는 Sim-to-Real 검증 완료로 표현하지 않는다.

## 주요 구현 위치

- `Plugins/RGLUnreal/Source/RGLUnreal/Public` 및 `Private`: Scene, 센서, 통합 실행과 물리 특성 참조 타입
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests`: `RGL.*` Unreal Automation 테스트
- `Config/DefaultRGLUnified.ini`: 통합 실행 기본 설정
- `Scripts`: Unreal·ROS 2 실행과 테스트 명령

## 문서 변경 원칙

설정·C++ default·테스트·실행 문서가 함께 바뀌면 관련 링크, 단위와 실제 명령도 함께 확인한다. 측정 결과는 실행 ID별 원시 데이터를 덮어쓰지 않고 보관한다. 기준 문서가 Git에 반영되기 전까지는 작업 트리 문서를 확정된 연구 근거로 취급하지 않는다.
