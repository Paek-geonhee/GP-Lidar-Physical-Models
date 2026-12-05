# DVG-RELEASE 단일 EC 교차

## 핵심 개념과 설계

발산 빔의 가시 삼각형을 CPU에서 선택한다. 우회 광선 및 확인 광선을 한 배열에 담아 RGL에서 실제 첫 교차를 읽는다.

## 트러블슈팅

가림으로 후보가 사라진 배치와 원래 자세가 필요한 광선을 구분했다. 이동된 메시의 pose와 불변 BVH 세대가 일치해야 한다.

## 자동화 테스트 결과

Win64 Development Editor·Game 빌드 통과. 실제 헤드리스 PIE를 포함한 RGL Automation 9건 통과. 4센서의 원본 PointCloud2 비어 있지 않은 수신 수는 [3, 3, 3, 3]이며 좌표·거리·intensity·ray_idx와 map 프레임을 확인했다. 확인 그래프의 성공 제출 16건을 기록했다. 4센서 회귀는 FIRST/LAST와 이동 가림, 원본 방향 혼합, 후보 없는 배치의 0회 및 나머지 배치의 단일 교차를 검사한다.

실행 ID `release-ec-20261205-01`. 이 작업 트리의 `Saved/Automation/release-ec-20261205-01/tests/index.json`, `editor.log`, `beam/`, `ros.json`에서 확인할 수 있다.

## 커밋 확정 근거

기능 회귀와 두 대상의 빌드 결과로 릴리스 유지 범위를 확정했다. 기존 단계와 과거 결과는 progress.json의 researchStages와 각 단계의 원문에 보존한다.
