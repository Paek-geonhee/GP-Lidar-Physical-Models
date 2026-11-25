# DVG-MESH-LAST-01 EllipticalCone LAST 단일 순회

모듈 `divergence`, `main / C:/Users/user/Desktop/GP`, 기준 `4cea7f2`, 2026-11-15.

## 핵심 개념과 설계

`-RGLDvgLastSelection`으로 EllipticalCone `all`의 비 Native 호환 단일 LAST에서 거리·강도 전체 정렬을 한 번의 최대 거리 탐색으로 바꿨다. sample index 오름차순의 기존 검증을 거친 뒤 최대 거리가 같은 유효 hit를 만나면 선택을 갱신한다. 이에 따라 정렬 기준선과 동일하게 가장 큰 sample index를 사용한다. 모든 hit의 점수 유효성, 중복·중심 검사와 실제 hit 좌표·distance·intensity·슬롯을 보존한다. [연구 계획](../01_divergence_research-plan.md), [계산 계약](../02_divergence_core-concepts.md), [공통 구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)

## 트러블슈팅

CPU Noise 적용 시 고정 자세에서도 capture sequence별로 payload가 달라진다. 각 실행에서 ROS 2 stamp를 같은 실행의 Scene timestamp와 맞춰 capture sequence를 복원했다. 양쪽의 동일 sequence·센서에서 layout과 원본 payload를 비교해 수신 타이밍 및 시작 메시지 누락과 출력 값 차이를 구분했다.

## 자동화 테스트 결과

`RGL.Divergence.Main.LastSelectionContract`를 정렬·단일 순회 양쪽에서 통과했다. 같은 바이너리의 4센서 시험에서 CPU Noise ON의 공통 capture sequence 38개, ROS 2 원본 클라우드 152개와 마지막 capture의 선택 리턴 4,636점을 확인했다. 정렬과 순회를 각각 세 차례 측정했다. 전체 지연과 회계는 실행 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConeLast_2026-11-15/README.md`)에 기록했다.

Editor·Game 빌드와 RGL 기능 회귀 27개를 통과했다. [회귀·Game 빌드 판정](../../../../Artifacts/DivergenceRuntime/cone-last-20261115-01/regression/verification.json)

## 커밋 확정 근거

재현용 설정은 공통 최적화 마스크 238, 원뿔 마스크 7과 단일 LAST 스위치다. 구현은 명시적 실행 옵션으로 제공한다. 단계 검증은 고정 자세의 출력 일치와 이동 10센서의 관측 성능 범위를 다룬다.
