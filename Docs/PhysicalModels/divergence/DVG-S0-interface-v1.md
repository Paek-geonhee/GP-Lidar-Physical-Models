# DVG-S0 Divergence 인터페이스 계약 v1

- 상태: [구현] — 문서 계약 작성 완료; C++·adapter 구현과 기능 검증은 미실시
- 소유자: `main` (공통 key, sidecar consumer, adapter, publisher 경계)
- 적용 범위: Divergence CPU reference 및 후속 후보 ray 통합
- 확정 입력: 사용자 결정, 2026-10-25
- 상위 계약: `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`, `Docs/PARALLEL_DEVELOPMENT_CONVENTION.md`, `Docs/EXPERIMENT_PROTOCOL.md`
- 구현 계획: [`04_divergence_integrated-implementation-plan.md`](04_divergence_integrated-implementation-plan.md)

## 1. 키와 샘플 식별

capture는 `CaptureKey = (StableSensorId, CaptureSequence)`, ray/sample은 `RayKey = (CaptureKey, LocalRayIndex, DivergenceSampleIndex)`, 선택된 결과는 `ReturnKey = (RayKey, ReturnOccurrence)`로 식별한다. `StableSensorId`는 설정에 저장되는 센서 GUID이며, World 관리자가 발급하는 runtime `SensorId`와 구분한다. `DivergenceSampleIndex=0`은 중심 ray이고 보조 ray는 1부터 시작한다. 센서 배열 순서, capture 배열 위치, compact된 hit 배열 위치는 식별자로 사용하지 않는다.

보조 ray 수 `N`은 중심 ray에 추가하는 ray의 수를 뜻한다. 따라서 한 원래 ray에 대해 emitted sample 수는 `1 + N`이다. 결정론적 생성은 고정 입력, capture key, local ray, sample index 및 고정 seed 조건에서 같은 방향과 sidecar를 재생해야 한다. 실제 배치 알고리즘, boundary 포함 규칙, 기본 `N`은 DVG-S1에서 결정하고 그 전에 테스트 fixture에 고정한다.

CPU reference의 수평·수직 divergence 설정은 degree 단위 **전각**이다. 내부 footprint 계산은 `alpha_h = H/2`, `alpha_v = V/2`를 사용한다. 이 계약은 native RGL 설정과의 수치적 동등성을 보장하지 않으며 native 설정을 변경하지 않는다. native 기준선과 대응 관계는 실험 전에 별도로 확인·기록한다.

## 2. 입력·출력과 sidecar 수명

각 emitted ray는 원래 센서·capture·local ray·sample 식별자와 적용 경로를 capture별 불변 sidecar에 연결한다. RGL 제출 순서에 맞춘 emitted-ray index를 sidecar 조회에 사용하고, readback에서는 `RGL_FIELD_RAY_IDX_U32`로 해당 index를 찾아 원래 `RayKey`를 복원한다. compact 결과 배열의 위치는 provenance가 아니다. 같은 RGL ray index가 여러 output occurrence에서 나타날 수 있으므로 각 실제 출력은 정책에 따른 `ReturnOccurrence`와 `ReturnType`을 보존한다.

sidecar는 해당 capture의 ray 제출부터 readback·재매핑·후보 grouping이 끝날 때까지 유효해야 한다. 비동기 작업의 consumer가 끝나기 전에 재사용하거나 변경하지 않는다. 이는 소유권·수명 계약이며 현재 코드로 구현·검증된 동작을 뜻하지 않는다.

필수 결과 provenance는 capture key, runtime sensor ID와 StableSensorId의 연결, local ray/sample index, 정책 출력 슬롯과 return type, 특성별 `FeaturePath`다. 이 값은 내부 결과와 실행 ID에 연결한 실험 raw에 보존한다. 기존 ROS 2 `PointCloud2` 필드 계약은 유지하며 Divergence 추적 필드를 추가하지 않는다. 기존 publisher의 frame, timestamp, point count, topic 분리 검증은 계속 적용한다.

## 3. 후보와 오류 의미

후보는 emitted ray의 실제 Scene intersection 결과만 포함한다. ray miss는 miss로 남고 return으로 승격하지 않는다. 요청된 식별 정보를 복원할 수 없거나 `RGL_FIELD_RAY_IDX_U32`가 sidecar 범위 밖을 가리키는 등 provenance가 불완전하면 해당 capture 전체를 처리 실패로 종료하고 오류를 기록한다. 그 capture를 정상 완료 또는 정상적인 빈 결과로 발행하지 않는다. 부분적으로 복원된 결과를 정상 capture처럼 내보내지 않으며 배열 순서로 mapping을 추측하지 않는다.

normal miss와 완료된 zero-hit capture는 처리 실패와 별도 상태로 남긴다. 후보 수가 부족하면 존재하는 후보만 선택하고 없는 First/Second/Last/dual return을 합성하지 않는다.

## 4. Strongest 인터페이스 경계

후보 selection 경계는 비교값, 값의 출처, 그 값의 유효 여부를 후보별로 전달할 수 있어야 한다. 이 계약은 값을 제공하는 interface까지만 고정한다. authoritative intensity/reflectivity field, material/entity 우선순위, 수치 변환·동률 규칙과 최종 Strongest 선택 시점은 Intensity owner 및 main과 협의해 DVG-S4에서 확정한다. 이 합의 전에는 Strongest 기능을 검증 완료로 표시하지 않는다.

## 5. 오류·상태·검증

`DVG.Contract.Handoff`는 이 문서와 공통 키·필드 계약의 수동 review 항목이다. 성공 기준은 key·단위·owner·sidecar 수명·실패 의미·publisher 범위·Strongest 경계가 일치하는 것이다. 이 문서 작성은 자동화 test 등록이나 실행을 의미하지 않는다. DVG-S1부터 제안된 기능 test ID는 등록 및 실행 결과가 생길 때까지 `not_run`으로 유지한다.

고정 숫자 허용오차는 이 계약에서 임의로 정하지 않는다. DVG-S1의 sample 방향 오차, 후속 Scene 후보 기하 오차와 성능·drop gate는 해당 fixture 또는 실행 조건을 만들기 전에 `Docs/EXPERIMENT_PROTOCOL.md`에 기록한다. 실센서 비교 전 Sim-to-Real 검증 완료를 주장하지 않는다.
