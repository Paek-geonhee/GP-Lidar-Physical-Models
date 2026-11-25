# DVG-RUNTIME-01 구현 기록

- 모듈: Divergence
- 단계: DVG-RUNTIME-01
- 작업 branch: main
- 기준 commit: `e59e905`
- 기록일: 2026-11-14

## 핵심 개념과 설계

[발산 자료 및 구현 계획](../01_divergence_research-plan.md)과 [발산·리턴 계약](../02_divergence_core-concepts.md)을 단일 통합 실행에 연결했다. Game Thread의 World 센서 관리자가 센서 ID와 capture sequence를 발급한다. busy-drop도 번호를 소비하며, Worker가 받는 요청에는 pose·beam·return 설정과 같은 세대의 Scene·mesh 스냅샷을 넣는다. Scene 갱신, RGL 그래프 작업·발행 및 해제는 공통 잠금으로 직렬화한다.

통합 CPU 발산은 센서별 후보를 실제 RGL 교차로 확인하고 compact 결과의 ray index를 원래 센서·광선 키로 복원한다. NativeReference, MeshGuided, 사전 생성형·결과 기반형 간격 방식을 명시적으로 전환할 수 있다. 발산 전처리를 켜면 동일 ray의 Native 발산을 끈다. 선택된 리턴을 센서별 기존 ROS 2 토픽에 연결하고, 거리·원래 ray index는 field를 지원하는 통합 출력에 함께 전달한다.

개별·통합 Native와 통합 CPU 발산은 Native Noise를 이용한다. 통합 CPU 발산의 후처리에 실제 리턴을 만든 광선의 원점을 전달한다. 공통 계측과 CPU Noise가 섞여 있던 작업 트리에서 이 의존성을 분리했다.

## 트러블슈팅

첫 독립 검증에서 이동 FIRST 190,709쌍의 최대 거리 차이가 1.1654 mm로 기준 1.0 mm를 초과했다. 개별 경로에서 Noise가 0이어도 로컬 pose를 먼저 RGL float로 변환하고 센서 변환을 별도로 적용했다. Noise OFF 또는 각도 평균과 표준편차가 모두 0이면 UE에서 센서·광선 pose를 합성한 뒤 RGL pose로 넘기도록 수정했다. 같은 fixture의 최대 거리 차이는 0.0229 mm였다. C++ 공용 모듈의 UnrealEd 의존은 Editor 대상으로 한정해 Game 대상에서도 링크된다.

## 자동화 테스트 결과

- 독립 소스의 UE 5.8 Win64 Development `GPEditor`, `GP` 빌드 성공.
- `Automation RunTests RGL.Divergence.NativeReference.+RGL.Divergence.MeshGuided.+RGL.Divergence.Main.+RGL.Divergence.SpacingAdaptive.+RGL.Scene.+RGL.Sensor.` 26건 통과. 공통 원 광선·sidecar 계약, 각 발산 계산, Scene 등록, 센서 실행 모드와 리턴을 포함한다.
- `Automation RunTests GP.Experiments.DivergenceReturnQualityCross` 통과. 비대칭 빔과 부분 가림, FIRST/LAST, 후보 예산 1·8·57의 실제 RGL 결과 144행을 남겼다.
- `Run-RGLDivergence.ps1`의 4센서 이동 5회와 `Run-RGLDivergenceRetest.ps1`의 고정 4센서 메쉬 게이트 2회에서 ROS 2 원본 PointCloud2 수신 및 대응 원시 결과를 검증했다. 구체 실행 ID와 옵션, 수치, 사용한 소스·바이너리의 SHA-256은 운영 검증 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceRuntime_2026-11-14/README.md`)에 기록했다.

## 커밋 확정 근거

독립 소스에서 두 빌드, 기능 회귀, 원본 ROS 2 수신이 모두 통과했다. `progress.json`의 DVG-RUNTIME-01을 [검증]으로 기록하고, 기존 후보 단계의 검증 범위를 유지했다. Native 대비 10센서 전체 성능·물리 정확도, RViz2 시각화 게이트, 패키지 실행은 별도의 검증 범위다.
