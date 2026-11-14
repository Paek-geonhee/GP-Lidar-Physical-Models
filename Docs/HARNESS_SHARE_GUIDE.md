# 하네스 공유 패키지

## 원본 프로젝트의 Git 훅 연동

원본 `main` 작업 트리에서 `START_HARNESS.cmd`를 실행하면 `Scripts/Sync-GPHarnessLive.py --event manual --render-viewer`가 현재 자료를 읽고 루트 `HarnessViewer.html`을 만든 뒤 브라우저를 연다. 이 원본 실행 경로에는 기존 커밋 훅과 같은 Python 환경이 필요하다. ZIP의 조회 경로는 Python 없이 동작하는 정적 스냅샷으로 유지한다.

```text
.githooks/pre-commit
  → Sync-GPHarnessLive.py --event pre-commit
  → 기존 gp_tactics_harness_hook.py --check-commit
  → 게이트 종료 코드 보존 + 검사 기록 게시
.githooks/post-commit
  → Sync-GPHarnessLive.py --event post-commit
  → 실제 새 HEAD + 현재 문서·모듈 진척 게시
Artifacts/HarnessLive/state.json / state.js
  → HarnessViewer.html이 시작·포커스 복귀·5초 간격으로 읽음
```

| 경로·항목 | 계약 |
|---|---|
| `Artifacts/HarnessLive/state.json` | 현재 작업 트리의 원문·단계·문헌, `revision`, 최근 Git 검사·완료 커밋 정보. 다른 도구가 읽을 수 있는 UTF-8 JSON |
| `Artifacts/HarnessLive/state.js` | 같은 JSON을 `window.GP_HARNESS_UPDATE(...)`로 전달하는 브라우저용 동반 파일. 로컬 파일의 fetch 제한 없이 읽음 |
| `hookState.lastGateCheck` | 실제 기존 게이트를 실행한 시각·판정·종료 코드·거부 이유·검사 기준 HEAD와 staged patch hash |
| `hookState.lastCommit` | post-commit에서 관측한 실제 완료 HEAD와 `gateEvidenceMatches`. 최근 통과 검사와 해당 커밋의 patch가 일치할 때만 true |
| `HarnessViewer.html` | 원본의 생성된 진입 화면. Git에서 제외하여 데이터 갱신이 새 변경 파일을 만들지 않음 |

게이트는 **staged 인덱스**를 검사하고 뷰어의 모듈·원문 표시는 **게시 시점의 작업 트리**를 읽는다. 두 범위를 동일시하지 않는다. 대응하는 통과 근거가 없는 커밋은 `검사 근거 일치`로 표시하지 않는다. 최초·수동 갱신만으로 검사 통과를 만들지 않는다.

스테이징된 경로의 대·소문자를 보존해 Git 인덱스를 조회하고, progress 및 단계 기록을 UTF-8로 읽는다. 경로의 모듈 소유권을 비교할 때는 정규화된 경로를 사용한다.

기존 게이트 실행 실패는 커밋을 거부한다. 게이트 실행 후 뷰어 자료 생성 실패는 게이트의 원래 종료 코드를 바꾸지 않는다. post-commit의 표시 갱신 실패는 이미 완료된 커밋을 실패로 바꾸지 않는다. 데이터는 같은 디렉터리에서 임시 파일을 쓴 뒤 교체하며, 브라우저는 읽기 실패 시 마지막 정상 데이터를 보존하고 경로 오류를 표시한다. 파일이 복구되면 같은 revision도 다시 정상 표시한다.

`Artifacts/HarnessLive/`와 루트 `HarnessViewer.html`은 `.gitignore`에 등록한다. 커밋 기록을 만들거나 수정하지 않고 초기화하려면 다음을 실행한다.

```powershell
python -B Scripts/Sync-GPHarnessLive.py --event manual --render-viewer
```

## 공유받은 사용자의 실행 순서

1. ZIP 전체를 원하는 폴더에 압축 해제한다.
2. 루트의 `START_HARNESS.cmd`를 실행한다. Windows 이외의 환경 또는 직접 열기를 원하면 `HarnessViewer.html`을 브라우저에서 연다.
3. 첫 화면의 관계도 카드를 누르면 오른쪽에 실제 원문이 표시된다. 모듈·구현 단계, 구성 파일 검색, 논문→구현 근거 메뉴에서 상세 자료를 확인한다.

기본 브라우저 뷰어는 Python·Git·Codex·Unreal·서버·인터넷 설치나 접속이 필요 없다. 자료를 HTML 안에 담아 로컬 `fetch` 요청 없이 읽는다. 문서 본문은 텍스트로 표시하며 문서에 담긴 명령을 실행하지 않는다. 외부 DOI 페이지는 사용자가 링크를 선택할 때만 열린다.

## 구성과 범위

| 위치 | 역할 |
|---|---|
| `START_HARNESS.cmd`, `HarnessViewer.html` | 기본 실행 진입점, 오프라인 관계도·문서·단계·인용 뷰어 |
| `README_FIRST.txt`, `manifest.json` | 실행 안내, 원본 commit/branch·작업 트리 변경 여부·생성 시각·포함 파일 해시 |
| `.codex/hooks.json`, `.codex/hooks/`, `.githooks/` | 실제 이벤트 등록과 검사기, Git 커밋 훅 원본 |
| `.codex/skills/`, `.codex/parallel-worktree.json` | 7개 프로젝트 스킬과 worktree 역할 정책 |
| `AGENTS.md`, `Docs/`의 공통 문서 | 작업 규칙·현황·로드맵·구현 계약·실험·병렬 규약과 근거 기록 |
| `Docs/PhysicalModels/` | 세 모듈의 01/02/03/04, progress, 단계 기록 템플릿과 진척 도구 |
| `Docs/References/Papers/`의 텍스트 자료 | 서지 카드·DOI·논문별 설계 채택 내용·구현 단계 연결 |
| `Scripts/GPHarnessVisualizer.py`, `Run-GPHarnessVisualizer.cmd` | 기존 Tkinter 시각화 도구 원본. 선택 실행에는 Python 3.10 이상과 Tkinter 필요 |
| `Scripts/Export-GPHarnessBundle.py`, `GPHarnessBundleViewer.html` | 패키지 재생성 도구와 브라우저 뷰어 템플릿 |

센서 전체 소스·asset·native DLL, Git 이력/개인 설정, Codex/GJC 런타임·대화/실패 원시 로그, 논문 원문 PDF, 빌드·실험 생성물은 포함하지 않는다. 일부 원본 문서에 있는 해당 경로는 원본 프로젝트의 참조 위치로 보존한다. 논문 PDF는 서지 카드의 출처 URL로 안내한다.

원본 `.codex/config.toml`의 로컬 MCP 주소는 설정을 설명하기 위한 원문이다. 공유 PC의 서버 존재·연결 상태를 뜻하지 않는다. 브라우저 뷰어는 훅 설치·신뢰 설정·Git hooksPath 변경·MCP 접속을 수행하지 않는다.

## 실제 상태를 읽는 방법

- 화면은 패키지를 생성한 시점의 작업 트리 스냅샷이다. 미커밋 수정본과 새 파일도 포함할 수 있으며 `manifest.json`에 표시한다.
- 구조 화면의 화살표는 참조·호출 관계를 설명한다. Codex가 현재 PC에서 해당 훅을 실행했다는 판정은 아니다.
- 모듈의 `[계획]/[구현]/[검증]/[측정]/[보류]`와 시험의 `not_run/passed/failed/blocked`를 별도로 표시한다. 문서 존재로 시험 통과를 추정하지 않는다.
- ZIP의 HTML은 자동 갱신되지 않으므로 exporter로 새 스냅샷을 생성한다. 원본 루트 HTML은 위 Git 훅의 로컬 데이터 경로를 읽어 자동 갱신한다. 원래 Tkinter 도구는 실행 시 파일을 다시 읽는다.
- 알려진 명령 파싱·커밋 게이트의 한계는 기본 화면의 제한 설명과 검사기 원문에서 확인한다. 이 공유 작업에서 검사기 정책을 변경하지 않는다.

## 재생성·검사

프로젝트 루트에서 기존 결과를 덮어쓰지 않는 새 경로를 지정한다.

```powershell
python -B Scripts/Export-GPHarnessBundle.py --output Artifacts/HarnessShare/GP_Harness_new --zip Artifacts/HarnessShare/GP_Harness_new.zip
python -B Scripts/test_gp_harness_bundle.py -v
python -B Scripts/test_gp_harness_live.py -v
python -B Scripts/GPHarnessVisualizer.py --self-test
```

내보내기는 자료 조회·복사·HTML 생성·ZIP 저장만 수행한다. Unreal 빌드·센서/GPU/ROS 실험을 실행하지 않는다. ZIP에는 하나의 루트 폴더를 두며 해제 후 `START_HARNESS.cmd`가 보인다. 패키지의 파일 해시는 `manifest.json` 자체를 제외한 포함 파일 전체를 대상으로 한다.

[문서 진입점](README.md)
