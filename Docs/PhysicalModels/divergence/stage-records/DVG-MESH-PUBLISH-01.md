# DVG-MESH-PUBLISH-01 EllipticalCone LAST 발행 직접 대기

모듈 `divergence`, `main / C:/Users/user/Desktop/GP`, 기준 `4cea7f2`, 2026-11-15.

## 핵심 개념과 설계

`-RGLDvgLastPublisherDirectWait`는 EllipticalCone `all` LAST 단일 순회에서 센서별 배치 발행의 결과 크기 조회 대상을 ROS 2 publisher로 지정한다. 고정 RGL의 조회 API는 대상 노드의 CPU 실행과 CUDA 이벤트 완료를 확인한다. publisher 뒤에서 XYZ를 호스트에 미리 가져오던 Yield를 생략하면서 모든 수락 그래프의 완료를 기다리고, 같은 포맷·토픽·QoS·Scene stamp로 발행한다. 리턴 정책 전환으로 벽시계 완료 대상이 달라진 센서는 다음 capture에서 공통 잠금 안에서 그래프를 재구성한다. [연구 계획](../01_divergence_research-plan.md), [계산 계약](../02_divergence_core-concepts.md), [공통 스레드·장면 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)

## 트러블슈팅

36.04 ms 배치의 대기는 센서 06·02 호출에 26.04 ms 집중됐다. 원시 조회 시계는 Native 발행과 후속 Yield 실행을 포함한다. 포인트 수는 같은 실행의 중앙값에 근접했다. 자세한 호출 분포, 로컬 RGL의 완료 경계와 계측 한계는 분석 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePublish_2026-11-15/README.md`)에 기록한다.

## 자동화 테스트 결과

고정 4센서, CPU 노이즈 ON에서 같은 capture sequence 38개의 원본 PointCloud2 152개와 마지막 capture의 선택 리턴 4,636점이 일치했다. 계측 소스는 실제 선택된 그래프 끝이 발행 노드인지 확인한다. [출력 대조](../../../../Artifacts/DivergenceRuntime/cone-publish-20261115-01/gate-result.json)

10센서 World 재생성에서 경로별 3회를 교차했고 6회 모두 원본 수신과 capture 회계를 통과했다. Editor·Game 빌드와 관련 RGL 회귀 27개도 통과했다. 실행 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePublish_2026-11-15/README.md`), [회귀 및 Game 빌드](../../../../Artifacts/DivergenceRuntime/cone-publish-20261115-01/regression/verification.json)

## 커밋 확정 근거

같은 바이너리의 출력 일치와 실제 10센서 교차 측정, Editor/Game 빌드와 회귀를 검증했다. 직접 대기의 전체 p95는 합산에서 낮아졌고 2·3회차에서 높아졌다. 합산 busy-drop은 44→69건이므로 실행 옵션으로 제공한다.
