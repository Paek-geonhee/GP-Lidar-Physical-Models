# GP LiDAR 연구 문서

발산 구현의 인계 문서는 [빔 발산 구현 회고와 11월 22일 체크포인트](Reports/BEAM_DIVERGENCE_CHECKPOINT_2026-11-22.md)다. Frustum Mask와 레거시 EC의 첫 비교부터 VisibleSurface 롤백, 전체 빔 가시 표면의 정답 검증, 10센서 발행 워커 분리까지 각 시도의 채택·탈락 근거를 날짜순으로 정리했다.

이 디렉터리는 RGL 기반 다중 LiDAR의 구현 현황, 설계 계약, 실험 판정 기준과 근거 자료를 관리한다.

## 연구 기록과 대표 시각 자료

[Git 보존본 및 복원 방법](MATERIAL_ARCHIVE.md)에서 이전 연구 기록과 로컬 대표 시각 자료의 위치를 확인할 수 있다.

## 문서 읽기 순서

11월 21일의 레거시 EC 판정과 새 표면 탐색 기술 선정 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_VOLUME_SURFACE_SELECTION_2026-11-21.md`), VisibleSurface 종결과 기준선 복원 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_CLOSEOUT_2026-11-21.md`), 헤드리스 PIE·RViz2 시각화 기록 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_REVALIDATION_2026-11-21.md`)도 보존한다.

1. [PROJECT_STATUS.md](PROJECT_STATUS.md) — 현재 소스에서 확인한 구현·검증·미검증 범위
2. [PROJECT_ROADMAP.md](PROJECT_ROADMAP.md) — 단계별 목표와 완료 조건
3. [SENSOR_MODEL_IMPLEMENTATION_PLAN.md](SENSOR_MODEL_IMPLEMENTATION_PLAN.md) — 센서 특성 모델의 데이터·좌표·스레드 계약
4. [EXPERIMENT_PROTOCOL.md](EXPERIMENT_PROTOCOL.md) — 비교 조건, 측정 방법과 판정 기준
5. [PROJECT_TACTICS_SOURCE.md](PROJECT_TACTICS_SOURCE.md) — 확보한 기획 원문과 근거 추적 상태
6. [PARALLEL_DEVELOPMENT_CONVENTION.md](PARALLEL_DEVELOPMENT_CONVENTION.md) — 세 physical-model worktree의 역할·hand-off·동기화 규약

물리 특성의 공통 시각화는 [공통 규약 §10](PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [실험 프로토콜 §3.5](EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)의 **무렌더링 PIE·3케이스×4센서 선행 검증 → 10센서 실제 씬 검증** 순서를 따른다.

## 모듈별 통합 계획과 진척 보기

각 계획서는 처리 흐름·데이터 경계·단계 의존성 도식과 단계별 시험·완료 조건을 담는다. 진척 보기는 문서에 기록된 상태를 표시하며, 물리 모델 검증·측정 완료를 뜻하지 않는다. 진척 자료의 worktree·branch는 작성 당시 출처로 보존한다.

| 모듈 | 계획서 | 진척 보기 | 실행 프로그램 |
|---|---|---|---|
| Noise | [통합 계획](PhysicalModels/noise/04_noise_integrated-implementation-plan.md) | [HTML/SVG](PhysicalModels/noise/tools/noise-progress.html) | [Python](PhysicalModels/noise/tools/progress_visualizer.py) |
| Divergence | [방향 요약](PhysicalModels/divergence/00_divergence_direction-summary.md) · 구현·최적화 정리 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_OPTIMIZATION_SUMMARY_2026-11-08.md`) · [통합 계획](PhysicalModels/divergence/04_divergence_integrated-implementation-plan.md) | [HTML/SVG](PhysicalModels/divergence/divergence-progress.html) | [Python](PhysicalModels/divergence/tools/divergence_progress.py) |
| Intensity | [통합 계획](PhysicalModels/intensity/04_intensity_integrated-implementation-plan.md) | [HTML/SVG](PhysicalModels/intensity/tools/intensity-progress.html) | [Python](PhysicalModels/intensity/tools/intensity_progress.py) |

[2026-10-18 커밋·병합 및 검증 기록](Reports/WORKTREE_INTEGRATION_2026-10-18.md)

## 모듈별 참조 논문 보관

자료 조사에서 인용한 논문은 [논문 보관함](References/Papers/README.md)에 모은다. [Noise](References/Papers/noise/README.md), [Divergence](References/Papers/divergence/README.md), [Intensity](References/Papers/intensity/README.md)별로 원문 PDF와 서지 카드를 구분해 저장하며, [catalog.json](References/Papers/catalog.json)에 DOI·출처·확보 상태·저장 경로·파일 해시를 기록한다. 공개 원문을 확보하지 못한 논문도 서지 카드로 남기며 PDF 확보 완료로 표시하지 않는다. 기술서·API 문서는 [별도 출처 목록](References/Papers/supporting-sources.md)에 둔다.

## 통합 하네스·계획 프로토타입

다른 사용자에게 공유할 때는 [하네스 공유 패키지 안내](HARNESS_SHARE_GUIDE.md)를 따른다. ZIP 전체를 해제한 뒤 `START_HARNESS.cmd` 하나로 설치 없는 오프라인 브라우저 뷰어를 열며, 기존 Python 시각화 도구와 실제 훅·스킬·기준 자료도 포함한다.

원본 프로젝트 루트의 `START_HARNESS.cmd`는 Git 훅 연동 모드다. `pre-commit` 검사 기록과 `post-commit`의 실제 새 HEAD·진척을 `Artifacts/HarnessLive/state.json` 및 `state.js`에 게시하며, 뷰어는 이 경로를 5초마다 읽어 화면을 갱신한다. 원본 실행은 Python 환경을 사용하고 ZIP의 설치 없는 스냅샷 실행과 구분한다.

병합된 main의 훅, worktree 역할, 기준 문서와 세 물리 모듈의 `01/02/03/04` 계획·`progress.json`을 한 화면에서 확인하려면 다음 프로그램을 사용한다.

```bat
Scripts\Run-GPHarnessVisualizer.cmd
```

또는 GUI 없이 파일 관계·계획 문서·worktree 목록을 검사한다.

```bat
python -B Scripts\GPHarnessVisualizer.py --self-test
```

`관계 그래프`는 프로젝트→하네스→훅→worktree/물리 모듈 계획의 연결을, `물리 모듈 계획`은 각 모듈의 `progress.json` 단계 의존성·상태·근거 수·시험 결과를 카드와 연결선으로 표시하고 01/02/03/04 문서와 출처 worktree를 함께 보여준다. 단계 도형을 클릭하면 핵심 주제, 입력·출력, 선행 조건, 산출물, 완료 기준, 자동화 테스트, 근거, blocker와 다음 작업을 확인할 수 있으며 `모듈 요약`으로 돌아갈 수 있다. `구성 요소`는 원문과 파일 경로를 표시한다. 표시 진척은 기록된 단계·시험 상태의 요약이며 물리 모델 구현·기능 검증·성능 측정 완료를 자동으로 의미하지 않는다.

구현 커밋은 `.codex/hooks/gp_tactics_harness_hook.py`와 `.githooks/pre-commit`의 단계 게이트를 통과해야 한다. 구현 경로와 해당 `progress.json`이 함께 staged되어야 하며, 대응 stage가 `[검증]` 또는 `[측정]`이고 관련 test가 모두 `passed`여야 한다.

또한 `Docs/PhysicalModels/<module>/stage-records/<STAGE-ID>.md` 구현 기록을 함께 staged해야 한다. 기록에는 핵심 개념·설계 인용, 트러블슈팅, 자동화 테스트 결과, 커밋 확정 근거를 포함하며, 형식은 [`stage record template`](PhysicalModels/STAGE_IMPLEMENTATION_RECORD_TEMPLATE.md)을 따른다.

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
