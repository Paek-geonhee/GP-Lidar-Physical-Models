# INT-RELEASE 미사용 CPU Intensity 선언 정리

## 핵심 개념과 설계

RGL 교차에서 공통 native intensity를 읽고 원본 센서의 PointCloud2 필드에 전달한다.

## 트러블슈팅

센서에 노출됐지만 사용처가 없던 intensity 값을 제거했다. 기본값 및 reflectivity는 통합 설정에서 적용한다.

## 자동화 테스트 결과

Win64 Development Editor·Game 빌드 통과. 실제 헤드리스 PIE를 포함한 RGL Automation 9건 통과. 4센서의 원본 PointCloud2 비어 있지 않은 수신 수는 [3, 3, 3, 3]이며 좌표·거리·intensity·ray_idx와 map 프레임을 확인했다. 확인 그래프의 성공 제출 16건을 기록했다. 4센서 회귀는 FIRST/LAST와 이동 가림, 원본 방향 혼합, 후보 없는 배치의 0회 및 나머지 배치의 단일 교차를 검사한다.

실행 ID `release-ec-20261205-01`. 이 작업 트리의 `Saved/Automation/release-ec-20261205-01/tests/index.json`, `editor.log`, `beam/`, `ros.json`에서 확인할 수 있다.

## 커밋 확정 근거

기능 회귀와 두 대상의 빌드 결과로 릴리스 유지 범위를 확정했다. 기존 단계와 과거 결과는 progress.json의 researchStages와 각 단계의 원문에 보존한다.
