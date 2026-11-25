# N-AR-PREFETCH-DISPATCH-01 캡처 제출 후 Angular-ray 전용 스레드

모듈 `noise`, 작업공간 `main`, 2026-11-15. 기준 `4cea7f2`의 작업 트리에서 검증했다.

## 핵심 개념과 설계

`-RGLAngularNoisePrefetch=2`는 현재 캡처를 RGL Worker에 제출한 뒤, 다음 sequence의 CPU Angular-ray 계산을 World별 단일 전용 스레드에 제출한다. 전용 스레드는 복사된 센서 로컬 패턴과 노이즈 설정, seed·GUID·예상 sequence로 센서 로컬 광선과 주입 각도를 준비한다. 메인 스레드는 다음 실제 요청을 수락할 때 일치하는 준비 값을 가져와 현재 센서 자세로 월드 ray를 구성한다. Scene 스냅샷 역시 현재 요청의 Game Thread에서 가져온다. 첫 요청, 캐시 미완료, 키·설정 변경에서는 즉시 기존 계산으로 이어진다. `0`은 OFF, `1`은 현재 캡처 발행 시 공용 풀에 제출하는 기존 모드다. [연구 계획](../01_noise_research-plan.md), [계산 계약](../02_noise_core-concepts.md), [스레드·수명 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)

## 트러블슈팅

첫 Editor 빌드는 새 테스트의 PIE 정리 명령을 automation API에 잘못 넘겨 실패했다. 두 선계산 모드가 같은 PIE 설정·종료 헬퍼를 공유하도록 수정해 다시 빌드했다. [최초 빌드 로그](../../../../Artifacts/NoiseRuntime/angular-prefetch-dispatch-20261115-01/editor-build.log), [재빌드 로그](../../../../Artifacts/NoiseRuntime/angular-prefetch-dispatch-20261115-01/editor-build-retry.log)

## 자동화 테스트 결과

Editor 회귀 27개를 통과했다. 전용 모드의 PIE 검증에서는 Native 공통 잠금을 잡아 캡처 Worker의 진입을 막은 상태에서 다음 로컬 광선 준비가 완료되는지 확인했다. 연속 캡처에서 생산 스레드가 같고 Game Thread와 다른지 확인했으며, 이동한 센서의 현재 자세로 얻은 ray가 같은 sequence를 동기로 계산한 값과 바이트 단위로 일치했다. 테스트는 busy-drop의 sequence 소비, seed·설정·패턴 변경과 모드 전환을 포함한다. [Automation 판정](../../../../Artifacts/NoiseRuntime/angular-prefetch-dispatch-20261115-01/regression/tests.json)

Editor·Win64 Game을 빌드하고, `FrustumMask 110` 결합 PIE에서 4·10센서 원본 ROS 2와 캡처 회계를 확인했다. 10센서는 World 재생성 1회의 기능 진단이다. 정상 구간의 완료 배치 177개에서 선계산 177개 모두 현재 발행이 시작되기 전에 완료됐다. 다음 요청에 적중한 것은 53개 배치였고, 미스 124개 배치는 모두 직전 완료 시퀀스와 번호 차가 2였다. 명목 300회 중 123회가 busy-drop이었고, 마지막 예열 캡처의 번호 공백도 정상 구간에 걸쳤다. [Game 빌드](../../../../Artifacts/NoiseRuntime/angular-prefetch-dispatch-20261115-01/game-build.log), [4·10센서 선계산 감사](../../../../Artifacts/NoiseRuntime/angular-prefetch-dispatch-20261115-01/prefetch-audit.json), [10센서 원본 수신과 요청 회계](../../../../Artifacts/DivergenceRuntime/angular-dispatch-261115-ten-a1/analysis.json)

## 커밋 확정 근거

실행 옵션을 통해 다음 로컬 Angular-ray 계산을 현재 요청 경로에서 분리했다. 캐시 적중 시 메인 스레드는 일치 확인과 월드 자세 결합을 수행한다. 후속 EllipticalCone all LAST 0·2 교차 측정 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConeAngularPrefetch_2026-11-15/README.md`)에서 메인 스레드 Angular-ray 준비 비용 감소를 확인했다. 전체 p95는 첫 비교에서 감소했고 두 번째와 세 번째 비교에서 증가했다.
