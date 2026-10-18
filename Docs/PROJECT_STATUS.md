# 프로젝트 현황

- 문서 상태: 현재 소스와 기존 검증 기록을 대조한 현황 문서
- 기준일: 2026-10-18
- 판정 원칙: 구현과 검증을 구분하며, 기존 초안의 계획·미측정 수치를 검증 결과로 승격하지 않는다.
- Git 상태: 공통 기준 문서와 세 물리 모듈 문서는 이 worktree의 문서 동기화 커밋에 포함되어 추적된다.

## 1. 요약

현재 프로젝트에는 RGL Scene 등록, 단일 센서 실행, 다중 센서 통합 실행, ROS 2 PointCloud2 발행을 위한 기반 구현이 있다. 센서별 Noise·Divergence·Intensity를 보존하는 CPU 물리 특성 경로는 참조 전처리기로 정의되어 있으나, 현재 실행 그래프에 연결되어 있지 않다. 따라서 센서별 특성 보존과 통계·성능 검증은 완료되지 않았다.

실센서 데이터와 비교한 Sim-to-Real 검증 완료로 표현할 근거는 없다.

## 2. 구현 현황

### 2.1 Scene과 좌표

- [구현] `URGLSceneSubsystem`이 RGL Scene과 Unreal Static Mesh Entity를 관리한다.
- [구현] `FRGLCoordinateConverter`가 Unreal cm·왼손 좌표와 RGL m·오른손 좌표 사이를 변환한다.
- [보류] Foliage, ISM, HISM 자동 등록과 병합 전후 hit 동등성은 이 문서에서 검증 완료로 판정하지 않는다.

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLSceneSubsystem.h`, `RGLCoordinateConverter.h` 및 `Docs/INITIAL_STAGE_REPORT_DRAFT.md`.

### 2.2 독립 센서 실행

- [구현] `URGLidarSensorComponent`가 센서별 ray pattern, pose, range, ring ID, return mode와 ROS 2 topic/frame 설정을 가진다.
- [구현] 동기 실행과 ThreadPool 기반 비동기 실행을 지원한다.
- [구현] 비동기 실행 중 pending 작업이 있으면 새 capture를 버리는 DropNewest 정책과 depth 1을 사용한다.
- [구현] 현재 독립 그래프 순서는 ray 생성 → angular noise → raytrace → compact → distance noise → 좌표 변환 → format/publish다.
- [구현] RGL native graph에서 angular noise, distance noise, beam divergence, return mode, default intensity와 reflectivity alpha를 설정한다.

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLidarSensorComponent.cpp`.

### 2.3 통합 센서 실행

- [구현] `URGLUnifiedLidarSubsystem`이 등록 센서의 ray를 하나의 작업 배열과 RGL graph로 결합한다.
- [구현] 통합 경로의 동기·비동기 실행, 단일 topic·센서별 topic publication 모드, pending 작업 정리와 센서 등록 해제를 지원한다.
- [구현] `RGL_FIELD_RAY_IDX_U32`를 yield field로 요청하여 compact 이후 결과 재분배에 사용한다.
- [구현] 통합 경로는 현재 subsystem 전역 설정으로 angular noise, distance noise, beam divergence, return mode와 intensity를 구성한다.
- [보류] 통합 경로에서 센서별 Noise·Divergence·Return·Intensity 파라미터를 보존하는 것은 구현·검증되지 않았다. 현재 `PrepareUnifiedWork`는 센서별 pose/range/ray pattern을 사용하지만, 물리 특성 설정은 subsystem 전역 값을 사용한다.

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp`, `RGLUnifiedLidarSubsystem.h`.

### 2.4 물리 특성 참조 모듈

- [구현] Noise의 angular-ray, angular-hitpoint, distance 하위 모델을 `FRGLNoisePreprocessor`에 정의했다.
- [구현] Divergence 보조 ray/sample 메타데이터 계약을 `FRGLDivergencePreprocessor`와 `FRGLPhysicalRay`에 정의했다.
- [구현] Intensity 입력·출력 계약을 `FRGLIntensityPreprocessor`와 `FRGLPhysicalHit`에 정의했다.
- [보류] 위 CPU 참조 전처리기는 현재 RGL 실행 graph에 연결되지 않았다. native RGL 경로와 CPU 경로를 같은 출력에 중복 적용하지 않았는지는 실행 검증이 없다.

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h`, `RGLNoisePreprocessor.h`, `RGLDivergencePreprocessor.h`, `RGLIntensityPreprocessor.h`.

## 3. 검증 현황

### 3.1 자동화 테스트가 다루는 범위

- [구현] `RGL.Sensor.FiveSensorExecutionModes` 테스트가 return mode 매핑, 기본 ray pattern, 5개 센서의 동기·비동기·통합 등록 및 결과 publication, 비동기 busy-drop, 통합 ray 수와 결과 분배를 검사한다.
- [구현] `RGL.Sensor.FpsBenchmark` 테스트가 센서 수와 실행 모드별 FPS 측정 경로를 제공한다.
- [구현] Scene subsystem, return mode, FPS display 관련 테스트가 별도로 존재한다.

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/`.

이 문서 작성 작업에서는 Unreal Editor 자동화 테스트와 GPU 실행을 재실행하지 않았다. 위 항목은 테스트 코드가 검사하도록 작성된 범위이며, 이번 실행의 통과 결과를 의미하지 않는다.

### 3.2 기존 문서에 기록된 검증

`Docs/INITIAL_STAGE_REPORT_DRAFT.md`에는 다음 결과가 기록되어 있다.

- [검증 기록] RGL ROS 2 extension 빌드·링크 및 Unreal 로드
- [검증 기록] CUDA raytrace에서 ROS 2 PointCloud2 실제 메시지 수신
- [검증 기록] RViz2 subscriber 연결
- [검증 기록] Win64 Development 전체 빌드
- [검증 기록] 일부 Scene 등록 및 PointCloud field/byte 정합성 확인

위 기록은 해당 초안의 실행 기록이며, 이 현황 문서 작성 시점에 재현한 결과가 아니다. 실행 ID와 원시 데이터가 연결된 통계·성능 결과는 확인되지 않았다.

## 4. 미검증 및 남은 범위

- [미검증] Noise zero/native/CPU 기준선의 identity, 분포, 평면·경계 표적 통계
- [미검증] Angular-ray, angular-hitpoint, distance 후처리의 좌표·거리 동기화
- [미검증] 센서별 Divergence 보조 ray 생성, 후보 수집, return 선택과 ray index 재매핑
- [미검증] 센서별 Intensity 차이와 PointCloud/ROS 2 field 일치
- [미검증] 독립 실행과 통합 실행의 정확도 A/B
- [미측정] 10개 센서 데모, warm-up·반복 조건을 고정한 성능 비교, GPU 완료 시간과 동기화 대기 분리
- [미검증] 외부 ROS 2 subscriber 기준 frame, timestamp, topic별 point count 분리
- [보류] 실제 센서 rosbag 또는 실측 데이터와의 calibration
- [보류] Sim-to-Real 검증 완료 판정

## 5. 기준 문서 상태

이번 확인에서 다음 기준 문서를 작업 트리에 생성했다.

- [구현] `Docs/README.md`: 문서 진입점과 판정 규칙
- [계획] `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`: 센서 특성 모델의 데이터·좌표·스레드 계약
- [계획] `Docs/EXPERIMENT_PROTOCOL.md`: 비교 조건·측정·원시 데이터·판정 기준
- [검증] `Docs/PROJECT_TACTICS_SOURCE.md`: 사용자가 기준으로 지정한 GP Tactics.md의 원문·경로·SHA-256 및 후속 설계와의 경계를 기록했다. 이는 문서 근거 확인이며 물리 모델 검증이 아니다.

공통 문서와 세 물리 모듈 문서는 이 worktree의 문서 동기화 커밋으로 함께 보존된다. 원문 작성자·최초 작성일과 GJC 최초 입력 프롬프트는 확인되지 않았다.

2026-10-18 통합 확인:

- [구현] 세 모듈의 `04_*_integrated-implementation-plan.md`, `progress.json`, Python 진척 시각화 도구와 HTML/SVG 보기를 `main`에 병합했다.
- [검증] `main`에서 진행판 자동화 테스트 26개(Noise 15, Divergence 5, Intensity 6), 세 JSON 검사와 HTML 생성을 통과했다. 이는 문서·도구 검증이다.
- [보류] 진척 자료의 예정 검사 45개는 `not_run` 36개, `blocked` 9개다. 센서 물리 모델 구현·기능·통계·성능 완료로 승격하지 않는다.

커밋·병합·검증 근거는 [세 워크트리 통합 기록](Reports/WORKTREE_INTEGRATION_2026-10-18.md)에 기록했다.

현재 문서 간 역할은 다음과 같이 분리한다.

- `PROJECT_STATUS.md`: 현재 구현·검증·미검증 현황
- `PROJECT_ROADMAP.md`: 목표·단계·완료 조건
- `SENSOR_MODEL_IMPLEMENTATION_PLAN.md`: 구현 데이터·좌표·스레드 계약
- `EXPERIMENT_PROTOCOL.md`: 실험 비교와 판정 기준
- `PROJECT_TACTICS_SOURCE.md`: 기획 원문 보존·근거 추적과 후속 설계의 경계

## 6. 근거 파일

- `AGENTS.md`
- `Docs/PROJECT_ROADMAP.md`
- `Docs/README.md`
- `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`
- `Docs/EXPERIMENT_PROTOCOL.md`
- `Docs/PROJECT_TACTICS_SOURCE.md`
- `Docs/INITIAL_STAGE_REPORT_DRAFT.md`
- `Config/DefaultRGLUnified.ini`
- `Plugins/RGLUnreal/Source/RGLUnreal/Public/`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/`
