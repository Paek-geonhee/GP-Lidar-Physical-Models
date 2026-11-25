# N-NATIVE-POST-BATCH-01 · CPU 발산 뒤 native 결과 노이즈의 배치 제출

## 핵심 개념과 설계

각도·거리의 native 설정은 센서 스냅샷에서 가져온다. 유효 리턴을 실제 광선 원점 상대 좌표로 바꿔 같은 프로필끼리 모은다. 여러 프로필을 연결한 하나의 그래프에서 실행하며 고유 리턴 슬롯으로 결과를 복원한다. CPU와 native가 각도·거리를 나눠 맡아도 각도 이후에 거리를 적용한다. 구현과 측정 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_POST_NOISE_BATCH_2026-11-22.md`)

## 트러블슈팅

첫 실행에서 기존 CPU 전용 타이밍 단언이 실제 native 작업을 실패 처리했다. 또한 실패 로그를 재출력하는 Unreal 자동화 컨트롤러가 이전 제출을 한 번 더 표시했다. 활성 경로에 맞춰 단언을 적용하고 실제 RGL 호출 위치의 이벤트만 센 뒤 새 실행 ID로 검증했다. [첫 실행](../../../../Artifacts/DivergenceRuntime/native-post-20261122-four-off-a1-r1/runner-result.json)

## 자동화 테스트 결과

- Win64 Development Editor·Game 빌드 및 RGL 회귀 3/3 통과. signed 거리, Off·빈 입력, 무효 입력·native 실패 후 복구, 발행 오류와 종료를 확인했다. [자동화 목록](../../../../Artifacts/DivergenceRuntime/native-post-batch-20261122-01/contracts-a2/automation/index.json)
- 고정 4센서 후처리 조합 3종에서 원본 PointCloud2의 리턴 키·XYZ·거리·intensity 대조 통과. 고정 4센서와 별도 10센서 시각 검사에서 RViz2가 직접 구독한 토픽의 갱신도 확인했다. [4센서 원본](../../../../Artifacts/DivergenceRuntime/native-post-20261122-four-payload-off-a2-r1/native-post-payload.json) · [10센서 화면 QA](../../../../Artifacts/DivergenceRuntime/native-post-batch-20261122-01/visual-10-beam-a1/visual/beam-reference-10/media-qa.json)
- StreetCanyon 새 World 3회에서 완료 배치마다 후처리 1회와 단일 중심·보조·발행 제출을 확인했다. 측정 구간 894배치 p95 96.01ms, 최대 179.43ms, 원본 토픽 8,940/8,940 수신. [실행별 집계](../../../../Artifacts/DivergenceRuntime/native-post-batch-20261122-01/summary.json)

## 커밋 확정 근거

센서별 설정과 후처리 순서, 외부 출력, 오류 처리, 통합 제출을 각각 검증했다. 이번 기록은 LAST 혼합 경로의 기능과 측정에 해당한다. native 난수의 통계적 동등성 및 같은 설정에서 구 구현 대비 지연 차이는 미측정이다.
