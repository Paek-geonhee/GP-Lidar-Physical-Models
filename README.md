# GP LiDAR 릴리스

`release`는 센서별 CPU Noise와 단일 교차 EC(타원뿔 빔과 가시 삼각형의 교차)를 실행하는 Win64 / Unreal Engine 5.8 브랜치다. 비교 구현과 각 회차의 연구 기록은 `main`의 이력을 기준으로 확인한다.

[프로젝트 종료 자료](Docs/Closeout/README.md)에서 최종 보고서, 발표본, 시연 영상, 시험별 측정 자료와 연구 변경 보존본을 확인할 수 있다.

## 캡처와 발행

센서 컴포넌트를 레벨에 배치하고 토픽·좌표계·노이즈·수평 및 수직 발산각·FIRST/LAST를 센서마다 설정한다. 비동기 통합 캡처는 광선 자세에 각도 노이즈를 먼저 적용한다. CPU는 각 빔에 포함되는 삼각형과 가림을 검사해 FIRST는 가까운 가시점, LAST는 먼 가시점을 선택한다. 발산 OFF, 한 축의 영각, 예산 0인 광선은 원래 자세로 같은 배열에 들어간다. 양수 예산은 원본 광선당 확인 광선 한 개를 허용한다.

제출할 광선이 있으면 배치 전체에 RGL Raytrace 한 번을 실행한다. 모든 빔이 빈 공간을 가리켜 확인 방향이 하나도 없으면 제출 수는 0이다. 선택 방향의 실제 첫 교차 XYZ와 거리에 센서별 히트포인트·거리 노이즈를 적용한다. 센서와 원본 광선 번호를 복원한 뒤 센서별 원래 ROS 2 토픽에 발행한다. 발행 그래프는 교차 그래프와 별도로 계수한다.

정적 메시의 기하와 BVH를 재사용한다. 이동 가능한 메시의 변환은 dirty로 모아 캡처 직전에 반영한다. 토폴로지가 바뀌면 인덱스를 재구축한다. 공통 native intensity와 reflectivity 설정은 `Config/DefaultRGLUnified.ini`에서 관리한다.

이전 레벨에 저장한 FIRST와 LAST는 유지한다. 이전 복합 리턴 값 중 LastStrongest는 LAST로, 나머지 지원 종료 값은 FIRST로 읽도록 [설정](Config/DefaultEngine.ini)에 명시했다. 지원 종료 경로를 호출하던 외부 Blueprint는 릴리스의 센서별 설정으로 옮겨야 한다.

## 실행과 검증

프로젝트의 ROS 2 Jazzy, CUDA 12.8 및 RGL 0.21.0 환경에서 `GP.uproject`를 열고 PIE를 실행한다. 편집기 빌드 후 `Scripts\Run-RGLSceneTests.cmd`로 Noise, Scene, 디스플레이 및 4센서 EC 회귀를 실행한다. Unreal Automation 결과는 `Saved/Automation`에 기록한다. 4센서 회귀는 FIRST/LAST, 얇은 표적과 가림, 혼합 OFF, 무리턴, 이동 및 개별화 Noise를 포함한다.

기존 성능표와 영상은 당시 연구 빌드의 측정이다. 이 브랜치의 검증 범위는 [프로젝트 현황](Docs/PROJECT_STATUS.md)에 기록한다.
