# EllipticalCone 통합 A/B 일시 중단 기록

2026-11-14 16:56 KST. 사용자 지시에 따라 통합 A/B를 중단했다. 이 실행의 Editor, ROS 2 checker 및 자원 모니터가 모두 종료됐음을 확인했다. 원시 파일은 실행 ID별로 보존했다.

## 완료한 작업

- EllipticalCone 공통 마스크 0↔14의 World 재생성 교차 3쌍 및 출력 일치를 확인했다. 전체 평균 184.85→81.93 ms, p95 208.00→91.99 ms, 최대 226.52→105.58 ms다. 결과는 `f3e5d5d`에 기록했고 로컬 progress의 `DVG.MeshOpt.ConeRepeats`를 `passed`로 갱신했다. [선행 시험 결과](README.md)
- Git 훅에서 실제 인덱스 경로와 UTF-8을 사용하도록 수정했다. 미통과 시험의 차단을 포함해 회귀 22개를 통과했다. 수정 커밋은 `3d2e337`이며 기존 스테이징 56개는 보존했다.
- `DVG.MeshCone.UnifiedAB`는 World 유지의 세 경로에서 4센서 원본 수신을 확인했다. 이동 10센서 Legacy와 FrustumMask는 각각 zero/native/CPU × 3회 원본 수신 및 요청·배치 회계를 통과했다. 표의 평균과 p95 평균은 반복별 값을 평균한 것이다. [부분 집계](unified-ab-partial-2.json)

| World 유지 | CPU 평균 (ms) | CPU p95 평균 (ms) | CPU 최대 (ms) | CPU 완료 Hz | Native 평균 (ms) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Legacy | 352.57 | 385.54 | 415.22 | 2.79 | 46.45 |
| FrustumMask | 200.32 | 213.11 | 224.99 | 4.80 | 48.86 |

## 재개 위치

1. World 유지 EllipticalCone의 10센서 실행을 새 ID부터 재개한다. `keep-cone-try1`은 시작 CPU 33.88%로 유휴 기준을 넘겼다. `keep-cone-try2`는 시작 유휴 통과 후 `keep_r0_route0`에서 중단됐다. 두 실행은 미완료이며 앞선 Legacy 및 FrustumMask 실행을 재사용한다.
2. World 재생성은 EllipticalCone → FrustumMask → Legacy 순서로 실행한다. 실행 스크립트는 `Artifacts/DivergenceRuntime/cone-prerequisite-cross-20261114-01/unified-ab.ps1`이다. [사전 등록 조건](unified-ab-conditions.json)
3. 통합 A/B 완료 후 Git 게이트를 검사한다. 메쉬 계산과 순수 기하 시험의 독립 Editor/Game 빌드는 스냅샷과 실행 스크립트만 준비했다. 운영 런타임은 미커밋 `RGLCaptureRuntime`과 Scene·통합 코드에 의존한다. 미구현 S1의 참조 시험과 실제 메쉬 시험을 포괄 경로로 잘못 연결한 문제는 로컬 계획·progress에서 경로를 좁혔다. 센서 소스 및 이 경로 수정의 커밋은 보류했다.
