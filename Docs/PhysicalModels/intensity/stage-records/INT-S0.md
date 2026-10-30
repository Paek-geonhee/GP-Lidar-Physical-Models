# INT-S0 조사 기록과 S1 결정 질문

- 모듈/단계: Intensity / `INT-S0` 기존 자료형·native 경로 inventory
- 기록일: 2026-10-25 (Asia/Seoul)
- 조사 checkout: `main` / `C:/Users/user/Desktop/GP`
- 기준 HEAD: `62ba44cc5a39efca3f8029a0bf37dfac56c6006a`
- 조사 대상: 기존 미커밋 변경이 있는 작업 트리. HEAD 단독의 결과로 해석하지 않는다.
- 범위: 정적 조사와 문서 작성. 구현 코드·설정·asset·native binary는 변경하지 않는다.
- 상태 경계: 기존 S0 `[구현]`은 선언/inventory를 뜻한다. CPU evaluator 구현·물리 검증 완료가 아니다. S1 `[보류]`와 기존 기능 시험 `not_run`을 유지한다.

## 핵심 개념과 설계

### 사용자 범위 결정 Q2 [계획: 방향 확정, 구현 전]

2026-10-25 사용자 답변: 재질 정보는 이번 모델에 넣지 않고 거리·각도에 따른 감쇠만 검토한다. 별도 지시 전까지 entity에 texture가 있어도 이를 읽지 않고 센서 snapshot의 `DefaultIntensity`를 기준값으로 사용한다. 이에 따라 `Reflectivity`·material fallback·material texture 연동은 현재 Intensity 1차 범위에서 제외한다. native RGL 결과는 비교 기준으로 두되, RGL은 texture가 있으면 이를 사용하므로 native 비교 fixture에는 intensity texture가 없어야 두 경로의 기본값 기준이 맞는다. 이를 RGL 계산의 구현 확정식이나 native 결과의 수치 대체로 보지 않는다.

프로젝트 공통 지침의 “감쇠 모델 확대는 별도 결정 없이는 1차 선행 작업으로 만들지 않는다” 조건에 사용자가 이번 모듈 범위로 명시했으므로, Intensity 계획에 한정해 거리·입사각 감쇠를 조사할 수 있다. 역제곱·대기/투과 모델이나 calibration 확장은 이 답변만으로 범위에 포함하지 않는다.

고정 RGL header의 `RGL_FIELD_INCIDENT_ANGLE_F32`는 ray와 hit 삼각형의 입사각을 radian으로 제공하며, 0 rad는 수직 입사다. 이 field를 Unified graph가 현재 yield하지 않는 것도 확인했다. 2026-10-25 사용자 답변으로 이번 모델의 “반사각”은 이 RGL 입사각(표면 법선에 대한 각도)을 뜻한다. native의 INTENSITY_F32가 입사각 의존이라는 API 설명은 계산식을 확정하지 않는다.

### 목적/비범위와 적용 stage

기존 native 경로와 CPU 선언의 차이를 기록하고 S1 질문을 분리한다. [01 조사 계획](../01_intensity_research-plan.md), [02 핵심 개념](../02_intensity_core-concepts.md), [04 통합 계획](../04_intensity_integrated-implementation-plan.md)을 함께 따른다. 수식 구현·공통 adapter 구현·감쇠 확장·GPU/ROS 동작 판정은 이번 범위 밖이다.

현재 native intensity는 raytrace에서 생성되어 compact를 거쳐 발행된다. 계획의 CPU 적용 위치는 후보 선택·Noise 후처리 이후, sensor-local 변환·publish 이전이다. Strongest 선택 score와 최종 intensity의 관계는 아직 미결정이다.

### 1. 자료형·기본값 [구현: 선언 확인]

| 대상 | 확인 내용 | 한계 |
|---|---|---|
| `FRGLPhysicalHit` | hit 여부, sensor-local 위치·원점·방향, distance, intensity, sensor/local-ray/capture/sample 필드 | StableSensorId·ReturnOccurrence·특성별 FeaturePath 필드 없음 |
| `FRGLIntensityInput` | native 존재 flag=false, native 값=0, reflectivity=1 | reflectivity 존재 flag 없음. 기본값 1은 유효 재질 입력의 증거가 아님 |
| `FRGLIntensityPreprocessSettings` | enabled=true, default=0, alpha=0, attenuation=0 | 참조 선언의 기본값. 실제 센서/native 기본값과 다름 |
| `FRGLIntensityPreprocessor::Apply` | static 함수 선언 | 모듈 소스 검색에서 정의·호출 및 대응 cpp가 확인되지 않음 |
| 센서·Unified 설정/subsystem·INI | default=100, alpha=0.1 | 독립은 센서 값, Unified는 공통 값. native configure 시 각각 Max(0, value) 적용 |

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Public/`의 `RGLPhysicalFeatureTypes.h`, `RGLIntensityPreprocessor.h`, `RGLidarSensorComponent.h`, `RGLUnifiedLidarSettings.h`, `RGLUnifiedLidarSubsystem.h` 및 `Config/DefaultRGLUnified.ini`.

### 2. native 흐름 [구현: 소스 확인]

| 경계 | 독립 센서 | 통합 센서 |
|---|---|---|
| 입력 설정 | 센서의 default/alpha를 raytrace에 전달 | subsystem 공통 default/alpha를 전달 |
| compact 이후 | distance noise → point transform → XYZ/intensity format → native publisher → completion yield | distance noise → XYZ/ray_idx/intensity yield → 세 배열 회수 |
| CPU intensity 처리 | completion에서 XYZ 요청·회수. CPU evaluator 연결 없음 | native intensity를 FUnifiedPoint에 복사. ray index 구간으로 센서 재분배하며 scalar도 복사 |
| 발행 | 기존 native graph에서 직접 발행 | 단일 topic은 world 좌표, 센서별 topic은 sensor inverse 변환 후 별도 publisher graph에 XYZ/intensity 전달 |
| 부족한 입력 | reflectivity·존재 flag·선택 score를 CPU evaluator에 전달하는 경로 없음 | yield에 reflectivity·return type이 없고 sensor work에 Intensity 설정 snapshot 없음 |

근거: `Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLidarSensorComponent.cpp`의 graph 생성·결과 회수, `Private/RGLUnifiedLidarSubsystem.cpp`의 PrepareUnifiedWork/ExecuteUnifiedWork/PublishSensorResult/PublishUnifiedResult, `Public/RGLUnifiedLidarSubsystem.h`의 work/point 구조체.

`Private/RGLSceneSubsystem.cpp`의 entity 등록은 ID·transform 설정을 수행한다. 모듈 전체에서 `rgl_entity_set_intensity_texture` 호출은 확인되지 않았다. API 선언의 존재를 Unreal material 자동 연결 구현으로 해석하지 않는다.

### 3. API 설명과 미확정 수식

고정 번들 `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h`는 INTENSITY_F32를 texture·입사각 의존 값, REFLECTIVITY_F32를 hit-point material reflectivity로 설명한다. default API는 texture 없는 entity fallback을, alpha API는 hit-point reflectivity 계산 상수를 설명한다. `RGL_FIELD_INCIDENT_ANGLE_F32`는 ray와 mesh triangle 사이 각도(rad)를 설명하며 0은 수직 입사다. `RGL_FIELD_NORMAL_VEC3_F32`도 정의되어 있다. 이 고정 API header는 field/API 계약을 보여주지만 GPU intensity 계산 구현 자체를 증명하지는 않는다.

RobotecAI 공개 [RGL GPU source](https://github.com/RobotecAI/RobotecGPULidar/blob/develop/src/gpu/optixPrograms.cu)는 `defaultIntensity`를 시작값으로 두고 texture가 연결된 entity에서 texture 값을 읽은 뒤 `intensity *= cosIncidentAngle`을 적용한다. 같은 함수에서 `incidentAngle = acos(abs(normal · rayDir))`로 계산한다. 따라서 공개 코드의 각도 계수는 `cos(theta)=abs(n·r)`이며 표면 normal 방향 부호와 무관한 비음수 항이다. 이는 공개 `develop` branch의 현재 source fact이며, 프로젝트 고정 commit source 또는 DLL과 일치한다고 확인한 결과는 아니다. 따라서 CPU의 입사각 항은 `cos(theta)`를 RGL-compatible 후보로 제시할 근거가 있다.

공개 [RGL CHANGELOG](https://github.com/RobotecAI/RobotecGPULidar/blob/develop/CHANGELOG.md)의 0.20.0 항목은 별도 reflectivity field를 `(alpha * intensity * distance^2)`로 계산한다고 설명한다. 이는 최종 INTENSITY 감쇠가 아니라 별도 reflectivity 산출이다. 공개 GPU source의 intensity 계산에는 직접적인 거리 감쇠 항이 보이지 않는다. 사용자는 자체 거리 계수 `f_d(d)=(1m/d)^2`를 선택하고 1m 미만 증폭도 허용했다. 2026-10-25 추가 결정으로 이 거리 입력은 Noise 전 raytrace의 물리 이동 거리다. Intensity 평가가 Noise distance 후처리 뒤에 오므로 원래 trace distance를 결과까지 보존하는 sidecar/metadata 계약이 필요하다. d=0/near-zero는 센서의 양수 `MinimumRangeMeters`를 분모 하한으로 사용한다. 현재 component 기본값은 0.1m지만 UPROPERTY metadata는 0을 허용한다. CPU 모델의 positive validation과 snapshot 전달은 미구현이다. 이 조사는 공개 `develop` source/changelog 비교이며 고정 RGL commit·DLL 검증이 아니다.

따라서 default×alpha×reflectivity 같은 CPU 식을 만들지 않는다. yield reflectivity가 독립 입력으로 적합한지, alpha가 이미 반영된 결과인지도 조사 과제였으나 재질 제외 결정에 따라 우선순위를 낮춘다. native source의 식과 실제 DLL의 대응·수치 동등성은 미확정이다. 플러그인 README의 출처 commit은 `d615cd52fcf34bbe14a300375296d55fc9455c1e`이며 이번 작업에서 바이너리/source 일치를 새로 검증하지 않았다.

### 4. 단위·식별자·소유권 [계획: 공통 계약 참조]

- [공통 구현 계획](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md) §1.2·§2.1의 공용 UE sensor-local 위치·원점 cm, 거리 m를 따른다. 단위를 다시 사용자에게 선택받지 않는다. Intensity adapter 구현은 아직 없다.
- Intensity 자체는 결정적이며 난수를 사용하지 않는다. 계획상의 CaptureKey/RayKey/ReturnKey를 보존한다.
- ReturnOccurrence는 이미 결정한 정책 출력 슬롯이다. compact 순번을 새 번호로 사용하지 않는다. 실제 필드 전달·후보 동률/중복 선택은 후속 공통 구현 과제다.
- GT가 UObject/material·설정 snapshot을 만들고 worker에는 값만 복사한다. 새 adapter의 계약 준수는 미검증이다.
- zero/common-native/sensor-cpu는 별도 조건이며 같은 Intensity 효과를 중복 적용하지 않는다. Intensity 단독 전환에서는 Noise·Divergence/return API를 유지한다.

### 5. 사용자 결정 Q1 [계획: 방향 확정, 구현 전]

2026-10-25 사용자 답변: 자체 물리 모델 설계를 수행하되 내부 로직은 A안(고정 RGL 계산 조사·재현)을 따른다. 최종 목표는 Noise·Divergence 구현 후 결합 검증이며 이때 Intensity 호환성이 깨질 가능성을 고려한다.

이에 따라 자체 모델의 초기 계산 근거는 고정 RGL에서 조사하고, native 출력 재사용과 CPU 계산을 구분한다. 구체 식·동등성 허용차는 미확정이다. 향후 S1에서는 다음 호환성 항목을 명시하는 것을 제안한다: native/material provenance와 특성별 경로, 선택 score/최종값의 구분, Noise 전후 geometry 사용 시점, ReturnKey·정책 슬롯 보존, GT/worker 경계. 공통 schema·타 모듈 변경을 이번 결정만으로 구현하지 않는다.

단독 Intensity 검증과 Noise×Intensity·Divergence×Intensity·최종 세 모듈 결합 검증을 구분한다. 기존 S6 결합 검증을 보강하는 설계 입력이며, 단독 통과를 최종 호환성 완료로 간주하지 않는다. XYZ/distance/key를 Intensity가 변경하지 않는 기존 불변식을 유지한다.

## 트러블슈팅

### 질문을 세부 분류한 결정표

| 분류 / ID | 질문·선택지 | 상태·이유 |
|---|---|---|
| 목표 Q1 | RGL 재현 / 자체 모델 / 조사까지만 | 사용자 답변 반영: 자체 모델 설계 + 초기 RGL 내부 로직 참고. 위 §5 참조 |
| 입력 범위 Q2 | A: 센서 default와 각도·거리 감쇠, 재질 제외 / B: 수동 entity 재질 포함 / C: UE material/texture 연동 | 사용자 답변 반영: A. texture가 설정되어 있어도 별도 지시 전에는 무시하고 `DefaultIntensity` 사용. B/C는 현재 범위 밖 |
| 비활성 Q3 | A: 입력 intensity 보존·zero 조건 별도 / B: off면 0 / C: API/CPU 관계 설명 후 결정 | 사용자 답변 반영: A. CPU 보정 off는 입력/native intensity를 보존한다. zero 비교 조건은 별도다. |
| 오류 Q4: 후속 | native/material/default의 NaN·Inf·음수는 source fallback, 값 보정, scan 오류 중 어떻게 처리할 것인가? | Q1/Q2에 맞는 입력별 제안 필요. 현재 native 설정 Max(0)와 CPU 출력 정책은 별개. miss를 hit로 승격하지 않음 |
| 각도 Q5 | 여기서 말한 반사각은 RGL `INCIDENT_ANGLE`(ray와 표면 normal 사이의 입사각)인가, 광선의 반사 방향 각도인가? | 사용자 답변 반영: RGL 입사각, radian, 0=수직 입사. Unified yield 입력은 미구현 |
| 기준값 Q6 | 새 CPU 감쇠 전 값은 센서 DefaultIntensity인가, native RGL 출력인가? | 사용자 답변 반영: 센서 snapshot의 DefaultIntensity를 CPU 입력 기준으로 사용하고 native 결과는 비교용으로 둔다. |
| 거리식 Q7 | 정규화 역제곱 `f(d)=(1m/d)^2`를 쓸 것인가? | 사용자 답변 반영: 예. 1m에서 기준 intensity 유지. RGL 재현이 아니라 자체 거리 모델 선택 |
| 근거리 Q8 | 1m 미만에서 기준보다 큰 intensity를 허용하나? d=0/near-zero는 어떻게 할까? | 사용자 답변 반영: 증폭 허용, 양수 sensor `MinimumRangeMeters`를 분모 하한으로 사용. 현재 기본값은 0.1m지만 설정 metadata가 0을 허용하므로 positive validation이 필요함 |
| range timing Q9 | 감쇠에 사용할 거리는 Noise 전 raytrace range인가, Noise 후 corrected range인가? post-Noise signed range이면 절댓값을 쓸까? | 사용자 답변 반영: Noise 전 raytrace 물리 이동 거리를 사용한다. Noise는 출력 거리만 바꾼다. Intensity stage가 Noise 뒤이므로 trace range를 compact·Noise 이후까지 전달하는 immutable sidecar/metadata가 필요하다. 실제 공통 schema는 main handoff에서 확정 전 |
| 선택 Q10: 후속 | Strongest는 native score를 유지할 것인가, CPU 모델 score로 고를 것인가? | 선택 전 score 평가와 Noise 후 최종값의 관계·후보 입력 지원을 먼저 조사 |
| 출력·판정 Q11: 후속 | native F32 스케일 유지 또는 별도 정규화인가? native 재현 오차·자체 모델 fixture 중 무엇으로 정확도 판정할 것인가? | 정규화는 별도 범위 제안. tolerance는 모델·fixture·native 근거 확인 후 실행 전에 제안 |

### 조사자가 해결할 항목

고정 RGL commit/DLL의 계산식과 공개 `develop` source의 차이는 계속 구분한다. 재질 없이 native output을 comparison baseline으로 둘 수 있는지, 거리·입사각 입력 획득과 Noise 처리 후 일관성을 확인한다. 공개 source에서 angle cosine은 확인했지만 distance attenuation은 확인하지 못했다.

기존 01/02의 valid native → material → default는 이전 검토안이며 Q2에 따라 재질 분기는 현 범위에서 제외한다. Q6에 따라 CPU 감쇠 입력은 `DefaultIntensity`, native 결과는 비교 기준으로 분리한다. CPU 보정 off는 입력/native 값을 보존하고 zero 조건은 별도로 둔다. 정확한 감쇠식과 API/native 경로 중립화 방법은 미결정이다.

## 자동화 테스트 결과

- 물리 실행 ID·raw 없음. Unreal/GPU/ROS 시험·빌드·성능 측정 미실행.
- RGL.Sensor.FiveSensorExecutionModes는 기존 not_run 유지. CPU Intensity 제안 시험도 not_run/blocked 유지.
- 이번 정적 조사·문서·JSON 검사는 물리 시험 passed의 근거가 아니다. 도구 검사 결과는 작업 응답에 별도로 보고한다.

## 커밋 확정 근거

구현 source/test 커밋 대상이 아니다. 사실·미결정 질문을 문서로 연결하며 커밋은 수행하지 않는다. 기존 S0 `[구현]`과 물리 시험 상태는 유지한다. S1은 질문 답변·기술 조사·공통 계약 반영 전까지 `[보류]`다.

남은 한계: DLL/source 대응·native 실제 수치·센서별 CPU evaluator·필드 전달·compact/dual-return 매핑·subscriber·A/B·10센서 측정은 미검증이다.
