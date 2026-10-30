# <STAGE-ID> 구현 기록

- 모듈: `<noise|divergence|intensity>`
- 단계: `<STAGE-ID>`
- 작업 branch/worktree: `<branch> / <worktree>`
- 기준 commit: `<commit>`
- 기록일: `<YYYY-MM-DD>`

## 핵심 개념과 설계

- 이 단계에서 구현한 핵심 개념의 출처를 문서·논문·API 경로와 함께 기록한다.
- `01_*`, `02_*`, 공통 계약 및 적용한 설계 결정을 연결한다.

## 트러블슈팅

- 재현 조건, 관찰한 증상, 원인, 수정 방법과 남은 한계를 기록한다.
- 문제가 없었다면 확인한 경계 조건과 문제 없음의 근거를 기록한다.

## 자동화 테스트 결과

- 실제 실행 명령, 테스트 ID, 실행 환경, 결과(`passed`/`failed`), 실행 ID와 원시 결과 경로를 기록한다.
- 문서·도구 검사와 Unreal/GPU/ROS 기능 검증을 구분한다.

## 커밋 확정 근거

- 해당 stage의 구현 범위가 완료되었다고 판단한 근거를 기록한다.
- `progress.json`의 stage 상태·documentation 연결·test 상태와 이 기록의 일치를 확인한다.
- 미완료 항목과 다음 stage로 넘긴 이유를 기록한다.
