# DVG-BEAM-SKIP-CENTER 선행 중심 교차 생략

- 모듈 `divergence`
- 작업 branch `main`
- 기준 commit `4cea7f2` 위 작업 트리
- 기록일 2026-11-24

## 핵심 개념과 설계

전체 빔 CPU 가시성 탐색은 CPU 각도 노이즈 후 확정된 입력과 장면 세대에서 실행한다. FIRST/LAST 가시 조준점이 원래 축에 있으면 중심 자세와 sample 0을 사용하며, 축 밖에서는 확인 sample 1을 사용한다. 발산 OFF·영각·예산 0은 original pose로 같은 RGL 배치에 넣는다. CPU 가시 후보가 전혀 없으면 확인 교차를 건너뛴다. Native 각도 노이즈에 대해서는 기존 첫 교차에서 실제 자세를 얻는다. 실제 교차 XYZ, ray index, 후처리와 발행 경계를 보존한다. [연구·개념](../01_divergence_research-plan.md) · [샘플·데이터 계약](../02_divergence_core-concepts.md) · 상세 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_SKIP_CENTER_2026-11-24.md`)

## 트러블슈팅

첫 빌드는 기존 기본 설정이 가리킨 Visual Studio 2022를 찾지 못했다. 프로젝트의 검증 기록과 같은 Visual Studio 2026의 MSVC 14.44로 실행했다. 첫 고정 장면에서는 중심축이 두 삼각형의 공통 모서리를 지날 때 조준점이 0.0624 mm 이동했다. 기존 조준기는 모서리 오차를 피하기 위해 조각 안쪽 해를 우선하므로, 이 경우 정확한 축 방향이 첫 가시 표면을 맞히는지 확인한 뒤 원래 pose와 중심 키를 사용하도록 수정했다. [초기 빌드 로그](../../../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/build-editor.log) · [초기 고정 점군](../../../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/fixed-on-a1/raw/points.csv)

초기 회귀에서 발행 수명 fixture가 설정한 공통 LAST·거리 노이즈 기본값이 같은 Editor 프로세스의 5센서 모드 시험까지 남았다. 최종 회귀는 발행 수명과 모드 전환을 서로 다른 프로세스에서 실행했다. [초기 회귀 로그](../../../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/regression-a1/unreal.log) · [격리 실행 스크립트](../../../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/Geometry.ps1)

## 자동화 테스트 결과

Win64 Development Editor와 Game 빌드가 통과했다. 빌드 도구는 UE 5.8과 MSVC 14.44.35229, Windows SDK 10.0.22621.0을 사용했다. [Editor 빌드](../../../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/GPEditor-a3.log) · [Game 빌드](../../../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/GP-a3.log)

NullRHI PIE 네 기하 실행의 고정·변형 정답과 기존 공통 장면 출력, Native 각도 fallback을 확인했다. 발행 수명을 포함한 RGL 33건과 별도 모드 전환 1건, Python 제출 원장 검사 6건이 통과했다. 실행별 결과 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_SKIP_CENTER_2026-11-24.md`) · [원장 검사 로그](../../../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/graph-audit-tests.log)

StreetCanyon 고정 4센서 헤드리스 후속 비교에서 원본 ROS 2 4토픽을 수신했다. 공통 반환점의 XYZ와 거리가 모두 1 mm 이내인 비율은 FIRST 99.78%, LAST 99.19%였다. 최대 XYZ 차이는 4.60 m와 49.42 m였으며 LAST에는 기존에만 반환된 303점이 있었다. 헤드리스 대조와 수신 범위 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_SKIP_CENTER_2026-11-24.md`)

후속 NullRHI FIRST/LAST 네 실행에서 CPU 조준과 RGL 확인을 분리했다. LAST 중심 거리 미달·무리턴 1,108건은 모두 조준 후보가 있었고, 실제 확인 교차의 엔티티 불일치·무교차·앞면 탈락으로 분류됐다. 동일한 기하에서도 샘플 키가 바뀌면 후처리 값이 달라지는 것을 확인했다. 원인 대조 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_SKIP_CENTER_2026-11-24.md`)

## 커밋 확정 근거

사용자 요청에 따라 10센서 성능은 보류했다. StreetCanyon 출력 동등성 미달을 기록하고 기존 기본 경로를 유지했다. 비교 범위 및 근거 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_SKIP_CENTER_2026-11-24.md`)
