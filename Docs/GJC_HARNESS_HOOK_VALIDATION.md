# GJC 하네스 및 훅 검증 기록

> 2026-10-17 후속 갱신: 사용자가 `C:/Users/user/Desktop/GP Tactics.md`를 하네스 기준 문서로 제공했다. 원문과 SHA-256은 `Docs/PROJECT_TACTICS_SOURCE.md`에 보존했다. 아래의 원문 부재·복구 보류 설명은 제공 이전 검사 시점의 기록이다. GJC 최초 입력 프롬프트는 여전히 미확인이며, 원문 확보가 훅 검증 완료를 의미하지 않는다.

- 검증일: 2026-10-17 (KST)
- 대상: GJC가 준비한 GP 전술 하네스와 Codex 프로젝트 훅
- 상태: `[검증]` 훅 스크립트의 입력·출력과 Windows 등록 명령에 대한 로컬 검증을 완료했다. Codex 앱에서의 사용자 신뢰 승인 및 실제 이벤트 연결은 별도 확인 대상이다.

## 확인한 자료

| 경로 | 용도 | 확인 결과 |
| --- | --- | --- |
| `.codex/hooks.json` | SessionStart / PreToolUse 등록 | JSON 파싱 성공. 두 훅에 Windows 실행 명령이 설정돼 있다. |
| `.codex/hooks/gp_tactics_harness_hook.py` | 프로젝트 전술 문맥 제공 및 보호 경로 차단 | Python 구문 검사와 입력 사례 검증 통과. |
| `.codex/config.toml` | 프로젝트 루트 표식 및 Unreal MCP 설정 | TOML 파싱 성공. |
| `AGENTS.md` | 프로젝트 작업 지침 | 루트에 존재한다. |

`.gjc`에는 세션 및 런타임 상태 자료가 있으나, 이 기록은 해당 런타임 상태를 제품 동작의 근거로 삼지 않는다. 검증 대상은 현재 프로젝트에 있는 훅 설정과 스크립트다.

## 워크트리별 문서 재확인 및 검증 계획 재설정

2026-10-17에 `git worktree list`, 각 워크트리의 HEAD 트리, 최근 문서 커밋을 다시 확인했다. 앞선 확인은 `main` 체크아웃 하나만 대상으로 했기 때문에 모듈 전용 문서가 있는 세 feature worktree를 놓쳤다.

| 워크트리 | 브랜치 / HEAD | 확정 커밋 문서 | 공통 기준 문서 |
| --- | --- | --- | --- |
| `C:\Users\user\Desktop\GP` | `main` / `2d94c4e` | `README`, `PROJECT_STATUS`, `PROJECT_ROADMAP`, `SENSOR_MODEL_IMPLEMENTATION_PLAN`, `EXPERIMENT_PROTOCOL`, `PROJECT_TACTICS_SOURCE` | 모두 존재하고 HEAD에서 추적된다. |
| `C:\Users\user\Desktop\GP-noise` | `feature/noise-preprocessing` / `8404d22` | `PhysicalModels/noise/01_noise_research-plan.md`, `02_noise_core-concepts.md`, `03_noise_literature-summary.md`; 문서 커밋 `d5a18fe`, `483d067` | `main`의 공통 문서 커밋 `2d94c4e`는 아직 이 HEAD에 포함되지 않았다. |
| `C:\Users\user\Desktop\GP-divergence` | `feature/divergence-preprocessing` / `5a030b3` | `PhysicalModels/divergence/01_divergence_research-plan.md`, `02_divergence_core-concepts.md`, `03_divergence_literature-summary.md`; 문서 커밋 `323b14c`, `ce913c6` | `main`의 공통 문서 커밋 `2d94c4e`는 아직 이 HEAD에 포함되지 않았다. |
| `C:\Users\user\Desktop\GP-intensity` | `feature/intensity-preprocessing` / `21cbf38` | `PhysicalModels/intensity/01_intensity_research-plan.md`, `02_intensity_core-concepts.md`, `03_intensity_literature-summary.md`; 문서 커밋 `8f0da8c`, `e523e9e` | `main`의 공통 문서 커밋 `2d94c4e`는 아직 이 HEAD에 포함되지 않았다. |

세 feature worktree는 각자의 모듈 문서가 커밋돼 있고 작업 트리가 깨끗하다. 공통 문서 세트는 최신 `main`에서 확정됐지만 feature branch들의 merge base는 이전 `9ee904a`다. 따라서 해당 worktree에서 후속 구현을 시작할 때는 공통 계약 문서를 그 작업 브랜치에 반영한 뒤 기준으로 삼아야 한다.

`Docs/PROJECT_TACTICS_SOURCE.md`는 이제 존재하고 `main`에서 추적되지만, 내용은 원문 복구가 보류됐다는 상태 문서다. 따라서 GJC 기획 원문 자체가 복구된 것은 아니다. 현재 대조 가능한 1차 프로젝트 규칙은 `AGENTS.md`이며, 훅 검증은 그 규칙과 실제 스크립트를 기준으로 진행한다.

현재 SessionStart 문맥은 `AGENTS.md`와 현황·로드맵·구현 설계·실험 프로토콜 경로를 안내하지만, 문서 진입점 `Docs/README.md` 및 원문 상태 파일 `Docs/PROJECT_TACTICS_SOURCE.md`는 안내 목록에 포함하지 않는다. 전자는 핵심 기준 문서를 따라가는 데 필수는 아니지만, 후자는 기획 원문이 실제로 보류 상태임을 파악하는 데 도움이 되므로 다음 훅 갱신 시 포함 여부를 검토 대상으로 둔다.

검증 순서를 다음처럼 재설정한다.

1. **문서 위치·커밋 확인 — 완료:** main의 공통 기준 문서 및 각 모듈 feature branch의 3종 문서를 확인했다.
2. **전술 원문 대조 — 부분 완료/보류:** `AGENTS.md`와 훅이 제공하는 컨텍스트·보호 범위를 대조할 수 있다. `PROJECT_TACTICS_SOURCE.md`가 원문 보류 상태이므로 원문 전체와의 완전성 판정은 보류한다.
3. **Codex 이벤트 연결 — 미확인:** 현재 훅 정의에 대한 사용자 검토·신뢰 승인 이후 실제 SessionStart와 PreToolUse 이벤트에서 실행되는지 확인한다. 로컬 JSON 입력 테스트를 앱 이벤트 검증으로 간주하지 않는다.
4. **feature worktree 구현 검증 — 선행 조건:** 해당 모듈 브랜치에 최신 main 공통 문서 커밋을 반영한 뒤 그 브랜치의 모듈 문서 01·02·03을 함께 기준으로 검증 계획을 확정한다.
5. **센서 기능·성능 판정 — 별도 단계:** 모듈 계약 및 `EXPERIMENT_PROTOCOL.md`를 적용해 기능 검증과 측정을 실행하고, 실행 ID·원시 데이터가 있을 때만 완료 상태를 갱신한다.

## 검증 내용 및 결과

아래 항목은 Python 실행 파일을 직접 호출해 현재 파일의 설정·스크립트를 검사했다. Codex 앱이 이벤트를 전달하는 전체 생명주기까지 자동화한 테스트는 아니다.

| 검사 | 결과 |
| --- | --- |
| `.codex/hooks.json` JSON, `.codex/config.toml` TOML 파싱 | 통과 |
| 훅 Python 소스 컴파일 검사 | 통과 |
| SessionStart 이벤트에서 `additionalContext` 출력 | 통과 |
| 보호 경로를 대상으로 한 `Remove-Item` 차단 응답 | 통과 |
| 보호 대상이 아닌 일반 소스 편집 명령 허용 | 통과 |
| `apply_patch` 입력의 `Saved/test.txt` 보호 차단 | 통과 |
| 잘못된 JSON 입력의 fail-open 동작 | 통과 — 종료 코드 0, 출력 없음 |
| 보호 경로 매트릭스 | 통과 — `Binaries`, `Content`, `DerivedDataCache`, `Intermediate`, `Output`, `Saved`, `tmp`, `.vs`, `.codex/config.toml`, native RGL 경로 10개 |
| 파괴 명령 패턴 | 통과 — 보호 경로를 대상으로 한 `Remove-Item`, `git clean`, `git reset --hard` |
| 등록된 Windows 명령으로 SessionStart / PreToolUse 실행 | 통과 — 현재 프로젝트 루트에서 실제 설정 문자열 실행 |

## 수정 사항

기존 Windows 실행 명령은 `py -3`를 사용했으나, 검증 환경에서 `py -3`가 설치된 Python을 찾지 못했다. Windows `python` 명령은 실행 가능한 설치본으로 연결되는 것을 확인해 `.codex/hooks.json`의 두 `commandWindows`를 `python -c`로 바꾸고 같은 등록 명령으로 재검증했다. Unix 계열 `python3` 명령은 유지했다.

## 한계 및 확인 필요 항목

- `[확인 필요]` Codex는 프로젝트 훅을 신뢰하도록 검토하기 전에는 실행하지 않을 수 있다. 설정 변경 후 Codex 앱에서 훅 정의를 확인하고 신뢰 승인을 완료해야 실제 세션 이벤트에 연결된다. 공식 문서: [Hooks — review and trust hooks](https://learn.chatgpt.com/docs/hooks).
- `[확인 필요]` 이 검증은 입력 JSON을 스크립트에 직접 전달한 로컬 검사다. Codex 앱에서 실제 SessionStart/PreToolUse 이벤트가 발생해 훅이 실행되는지 확인하지 않았다.
- `[한계]` 보호 검사는 명령 문자열 및 patch 경로의 정규식 기반 검사다. `$target`처럼 변수로 지정된 경로, 별칭·간접 실행, 심볼릭 링크의 최종 목적지까지 해석하지 않는다. 따라서 시스템 수준 보안 경계가 아니라 실수 방지용 훅으로 취급해야 한다. 예를 들어 `Remove-Item -Recurse $target`은 문자열만으로 보호 대상을 특정할 수 없어 탐지되지 않았다.
- `[보류]` `PROJECT_TACTICS_SOURCE.md`는 원문이 아니라 원문 부재와 판정 제한을 기록한다. 원문 충실성은 확인할 수 없다.
- Unreal Editor/Game 빌드, RGL 기능 회귀, 실제 센서 데이터 및 성능 검증은 이 훅 작업 범위에 포함하지 않았다.

Codex 훅 형식과 프로젝트별 설정 위치는 [공식 Hooks 문서](https://learn.chatgpt.com/docs/hooks) 및 [구성 참조의 `commandWindows`](https://learn.chatgpt.com/docs/config-file/config-reference)를 참고했다. 문서는 `.codex/hooks.json`을 프로젝트 훅 설정 위치로 안내하고, Windows 전용 실행 명령 재정의를 지원한다.

## 2026-10-18 병렬 개발 규약 보강

세 계획서(`C:\Users\user\Desktop\감쇠 구현 계획.md`, `노이즈 구현 계획.md`, `발산 구현 계획.md`)를 교차 확인한 결과, 공통 pipeline과 기준선은 대체로 일치했지만 branch 역할, 공통 계약 버전, `ReturnOccurrence`, 모듈 간 hand-off, 공통 파일 동기화와 merge 게이트가 명시되지 않은 공백이 확인됐다.

다음 항목을 원본 `main`과 세 worktree에 반영했다.

| 항목 | 반영 내용 |
| --- | --- |
| 공통 규약 | `Docs/PARALLEL_DEVELOPMENT_CONVENTION.md`, 규약 ID `GP-PARALLEL-1` 추가 |
| 역할 정책 | 각 worktree의 `.codex/parallel-worktree.json`에 `main/noise/divergence/intensity` 역할·소유·금지 경로 기록 |
| 하네스 | SessionStart가 규약 문서와 현재 branch/role을 문맥으로 제공 |
| PreToolUse | feature worktree의 공통 파일·타 모듈·worktree 외부 경로 변경을 차단하도록 확장 |
| 등록 | 네 worktree의 Windows hook command를 실행 가능한 `python`으로 통일하고 status message에 병렬 역할 검사를 표시 |
| 계획서 | 세 `04_*_integrated-implementation-plan.md`에 공통 계약 링크와 hand-off 변경 절차 추가 |

새 공통 식별 계약은 `CaptureKey=(StableSensorId,CaptureSequence)`, `RayKey=(CaptureKey,LocalRayIndex,DivergenceSampleIndex)`, `ReturnKey=(RayKey,ReturnOccurrence)`다. 따라서 dual/multi-return에서 동일 ray index가 반복되어도 배열 위치를 정체성으로 사용하지 않는다. 이 문서의 보강은 기능 구현·빌드·통계·성능 검증 완료를 뜻하지 않는다.

## 2026-10-18 하네스 불필요 차단 보강

최신 세 모듈 채팅의 실패 분석에서 실제 파일 대상과 명령 본문을 구분하지 못해
문서·HTML·코드 안의 `Content`, `content=`, `output schema` 문자열이 보호 경로로
오인되는 문제가 확인됐다. 다음처럼 훅의 판정 경계를 수정했다.

- [구현] Bash 명령은 전체 문자열의 보호 단어를 검색하지 않고, PowerShell 파일 경로
  옵션, redirection 목적지, Python literal write(`open`, `Path.write_*`)의 실제
  변경 대상을 추출한 뒤에만 정책을 적용한다.
- [구현] feature worktree의 상대·절대 경로를 worktree root 기준 canonical relative
  path로 정규화해 동일한 파일의 표현 차이로 차단하지 않는다.
- [구현] `apply_patch`·`Edit`·`Write`는 patch/path 필드만 검사하고 파일 본문은
  경로 판정에 사용하지 않는다.
- [구현] 거부 응답에 `ruleId`, `targetPath`, `normalizedRelativePath`, `role`,
  `eventCwd`, `resolvedRoot`, `decisionStage`를 추가해 원인을 재현 가능하게 했다.
- [구현] 개선된 훅을 `GP`, `GP-noise`, `GP-divergence`, `GP-intensity`에 동일하게
  반영했다. 이 동기화는 훅 파일 1개에만 적용했으며 모듈 자료·정책 파일은 변경하지
  않았다.

### 회귀 검증

`python -m unittest Scripts.test_gp_tactics_harness_hook -v`에서 8개 테스트가
통과했다. 검증 범위는 본문 문자열 허용, redirection 목적지, PowerShell target,
Python literal write, 보호·타 모듈 경로 차단, 상대·절대 경로 동등성, 구조화된 deny
응답과 Git destructive path guard이다. 네 worktree 훅 SHA-256은 다음으로 일치한다.

`e65d5ef5fd1e0cd228869013d92f261cdfc743c8d1d91c4fa3808a7ec32fcea7`

추가로 네 경로의 Python 구문 컴파일과 실제 `PreToolUse` 입력 매트릭스를 실행했다.
문서 본문에 보호 단어가 포함된 Python 명령과 모듈 소유 절대 경로는 허용되고,
`Set-Content -Path Content/asset.txt`는 구조화된 거부로 차단됐다.

### 경계와 미해결 사항

이 개선은 실수 방지용 훅이며 임의 shell alias, 변수로 전달된 경로, 간접 실행,
심볼릭 링크 최종 목적지를 완전하게 해석하는 보안 샌드박스가 아니다. Noise의
실제 파일시스템 권한/세션 writable root 문제는 훅의 본문 오탐과 별개이므로 이
변경으로 해결됐다고 표현하지 않는다. 모듈 구현·빌드·GPU/ROS 실행·Sim-to-Real
검증도 수행하지 않았다.
