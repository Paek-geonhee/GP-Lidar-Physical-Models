# RGL 다중 LiDAR 연구 프로젝트 로드맵

발산 운영 소스 검증 이후에는 Native 대비 지연·누락과 중심 miss·부분 가림의 후보 coverage를 같은 입력·예산으로 개선하고, 독립 CPU 발산의 확대를 별도로 판정한다. [현재 검증 범위](Reports/DivergenceRuntime_2026-11-14/README.md)

메쉬 조준점의 다음 판정은 현재 측정된 Native 성능 격차와 중심 miss·부분 가림의 coverage를 줄이고, 공통 capture·Scene의 소스 통합 범위를 검증하는 것이다. [현재 근거](Reports/DivergenceConePrerequisite_2026-11-14/UNIFIED_AB.md)

## 1. 최종 목표

다중 가상 LiDAR의 Ray를 통합 연산하면서 센서별 Noise와 Beam Divergence를 유지할 수 있는지 검증하고, 통합 가능 범위와 성능 최적화 효과를 정량적인 최종 보고서로 제시한다.

프로젝트는 **초기 → 중기 → 후기 → 최종** 순서로 진행한다. 각 단계는 구현, ROS 2 시각화, 성능 측정과 문서화를 하나의 검증 루프로 취급한다. 이전 단계의 결과가 재현 가능하게 기록되기 전에는 다음 단계의 최적화를 기준 결과로 사용하지 않는다.

2026-10-30 Hitpoint/Distance 후속 순서: 순수 계산 검증 이후 N-01의 남은 GUID/return metadata 공통 계약과 N-UT-02 운영 수명 검사를 완료하고, N-03 handoff → N-04 독립/통합 adapter → N-05 실제 씬 기능·통계 → 4센서 RViz export gate/10센서 확대 → N-06 A/B·성능 순서를 따른다. 순수 계산 표본은 운영/native/시각 게이트를 대체하지 않는다.

2026-10-30 통합 hit 후처리 4조건 이후 완료 조건: 독립 CPU 후처리 연결과 I-C/U-C 대응, native Angular-hitpoint/Distance의 센서 원점·축 기준선 연결, 실제 return 역할/sample 메타데이터, 센서 수·ray 밀도 확대를 순서대로 검증한다. 현재 FIRST/10센서 증분 비용 결과로 전체 API/CPU·Noise 완료를 대신하지 않는다.

2026-10-30 API/결합 정확도 이후 순서: AR OFF/ON×post4조건의 두 World 성능과 모든 Noise CPU 활성 조건은 [N-AR-HPD-MATRIX](PhysicalModels/noise/stage-records/N-AR-HPD-MATRIX.md)에서 측정했다. 다음 완료 조건은 native/CPU 동등 입력 성능, 운영 independent CPU adapter, non-FIRST return 계약과 모델 범위 확대다. CPU ablation 측정을 native API 대비 성능 목표나 전체 Noise 완료로 대신하지 않는다.

## 2. 공통 원칙

그룹별 Noise 가시성은 focused 진단 조건과 사용자가 재요청한 원래360° 조건을 구별한다. 360° 조건은 실제72×17 ray·원래range를 보존하고, 3/3/3센서 색 그룹과 별도 Off 센서를 전체 카메라에 배치한다. 정확도 로그·동일 zero-ray 대응 PCD 변위·무노이즈 repeat·실제 PIE 및 ROS/RViz 자료를 실행별로 연결한다. 좁은 FOV focused 조건은 이전 N-AR-05 결과로 유지하고 360° 자료와 혼합하지 않는다. 새 whole-layout 실험 [N-AR-06](PhysicalModels/noise/stage-records/N-AR-06.md)은 PIE/수치/ROS 수신을 통과했지만 RViz screenshot은 확보하지 못해 구현 상태로 유지한다.

2026-10-25 후속 우선순위: Angular-ray 운영 adapter의 부분 증거는 [N-AR-02](PhysicalModels/noise/stage-records/N-AR-02.md), 성능·보고 범위는 [N-AR-03](PhysicalModels/noise/stage-records/N-AR-03.md)에서 추적한다. 다음 완료 조건은 센서-local 원점·축이 검증된 U-native 기준선 확보와 비영 native Distance 병용 adapter 검증이다. 기존 통합 native의 원점 실패를 CPU 성능 성공으로 대체하지 않으며 Angular-hitpoint·Distance와 전체 Noise 단계의 완료 조건을 유지한다.

- 동일한 Unreal 레벨, Geometry, 센서 pose와 Ray pattern으로 성능을 비교한다.
- 모든 성능 결과에 RGL, Unreal Engine, CUDA, OptiX, GPU와 드라이버 버전을 기록한다.
- 평균값만 사용하지 않고 최소, 최대, 평균, 중앙값, p95와 표준편차를 기록한다.
- 최초 워밍업 구간은 측정에서 제외하고 고정된 capture 횟수를 반복한다.
- 시각화 결과와 성능 결과가 동일한 센서 출력에서 나온 것인지 실행 ID로 연결한다.
- 최적화 전후의 출력 정합성을 먼저 확인하고 성능을 비교한다.
- ROS 2 시각화는 단순 데모가 아니라 좌표계, frame ID, timestamp, point count 및 센서 분리 상태를 검증하는 단계로 사용한다.

## 3. 초기 단계

### 3.1 환경 설정

현재 기준 환경:

```text
Unreal Engine 5.8
RGL 0.21.0
CUDA Toolkit 12.8
OptiX SDK 7.2
Visual Studio 2022 / MSVC 14.44
Windows 11 / Win64
NVIDIA GeForce RTX 4070 Laptop GPU
```

작업:

- `RGLUnreal` 플러그인 로드 및 API 호출 검증
- Editor 및 Game target 빌드 검증
- RGL DLL 패키징 경로 검증
- 좌표계와 단위 변환 규칙 확정
- ROS 2 배포판, DDS 구현 및 브리지 방식 확정
- 재현 가능한 개발환경 및 빌드 절차 문서화

완료 조건:

- RGL 버전 조회 및 End-to-End GPU raytrace 성공
- 다른 개발 환경에서도 문서만으로 플러그인을 빌드할 수 있음
- Unreal ↔ RGL ↔ ROS 2 좌표계 및 timestamp 계약이 문서화됨

현재 상태: RGL 네이티브 빌드, Unreal 플러그인 등록, API 호출 및 UE 5.8 빌드는 완료했다. ROS 2 환경 구축 절차와 초기 런타임 계약은 `Docs/ROS2_RVIZ2_ENVIRONMENT.md`에 정의했다. ROS 2 Jazzy 설치, RGL ROS 2 standalone 빌드 및 실제 PointCloud2 검증이 남아 있다.

### 3.2 RGL LiDAR Component 및 Mesh Registry 구현

구현 대상:

- `URGLSceneSubsystem` 또는 동등한 World 단위 Scene 관리자
- `FRGLMeshRegistry`
- `URGLidarComponent`
- `URGLidarProfile`
- `FRGLCoordinateConverter`
- RGL handle RAII 래퍼와 공통 오류 처리

Mesh Registry 책임:

- `UStaticMesh`별 `rgl_mesh_t` 캐싱 및 참조 계수 관리
- `UPrimitiveComponent`별 `rgl_entity_t` 관리
- Entity ID와 Unreal Actor/Component 역매핑
- 동적 transform 갱신
- World 종료 및 PIE 재시작 시 안전한 해제

LiDAR Component 책임:

- 단일 센서 Ray pattern과 graph 소유
- range, ring ID, time offset 설정
- sensor transform 및 velocity 갱신
- 결과 회수와 센서 좌표계 복원
- Blueprint 및 C++ 출력 인터페이스 제공

완료 조건:

- 하나의 Static Mesh 장면과 하나의 LiDAR에서 예상 거리의 hit를 얻음
- 동일 Static Mesh를 사용하는 여러 Actor가 native mesh를 공유함
- 동적 Actor transform이 결과에 반영됨
- PIE 반복 실행에서 handle 누수와 크래시가 없음

### 3.3 ROS 2 기반 LiDAR 시각화

초기 시각화는 센서별 독립 그래프 결과를 기준으로 한다.

검증 항목:

- `sensor_msgs/msg/PointCloud2` 필드 구성
- `frame_id`와 TF tree
- Unreal/RGL 좌표계에서 ROS REP-103 좌표계로 변환
- capture timestamp 및 Ray time offset
- 센서별 topic 분리
- RViz2에서 위치, 방향, 거리 및 갱신 주기 확인

권장 topic 예:

```text
/rgl/sensor_01/points
/rgl/sensor_02/points
/tf
/tf_static
```

완료 조건:

- RViz2에서 PointCloud2가 실제 Unreal Geometry와 일치함
- 센서를 이동하거나 회전했을 때 TF와 포인트가 일관되게 갱신됨
- 센서별 point count, timestamp와 frame ID가 검증됨

### 3.4 초기 성능 체크 및 문서화

초기 단계는 **센서별 독립 RGL 그래프 방식**의 기준 성능을 측정한다.

측정값:

- 센서 수와 총 Ray 수
- Ray 생성 및 transform 시간
- RGL graph 실행시간
- 결과 readback 시간
- 전체 capture latency
- Game Thread 제출시간
- Worker queue 대기시간
- CPU 및 GPU 사용률
- 실제 scan frequency 달성률

실험 조건:

- 센서 수: 1, 2, 4, 8, 16
- 고정 장면과 이동 장면
- 고정된 저·중·고밀도 Ray profile
- 최소 30초 측정, 워밍업 구간 제외

산출물:

- 초기 구현 설계서
- 성능 원시 CSV
- Unreal Insights trace
- ROS 2/RViz2 캡처
- 초기 기준 성능 보고서

## 4. 중기 단계

### 4.1 Ray 통합 연산 파이프라인 구축

센서별 Ray를 World 좌표계로 변환하고 하나의 연속 배열로 결합하여 단일 RGL Raytrace graph에서 처리한다.

구현 대상:

- `URGLIntegratedLidarSubsystem`
- `FRGLRayBatchBuilder`
- `FRGLIntegratedGraph`
- `FRGLPointDemultiplexer`
- Sensor ID 및 Local Ray Index 메타데이터
- 센서별 batch range와 timestamp 보존
- 실행 주기가 다른 센서의 스케줄링

중기 단계에서는 Noise와 Beam Divergence를 통합하지 않는다. 센서별 Ray 방향, pose, range, ring ID와 time offset의 통합 및 재분배 정합성에 집중한다.

완료 조건:

- 여러 센서의 Ray가 하나의 RGL graph에서 처리됨
- 결과가 원래 센서와 Ray index로 정확히 재분배됨
- sensor pose, range, ring ID와 timestamp가 보존됨
- 독립 모드와 통합 모드를 런타임 설정으로 전환할 수 있음

### 4.2 ROS 2 기반 LiDAR 시각화

통합 graph 결과를 재분배한 후 초기 단계와 동일한 센서별 topic으로 발행한다.

검증 항목:

- 통합 전후 각 센서의 point count 일치
- 센서별 topic 교차 오염 여부
- sensor ID, frame ID와 timestamp 보존
- 독립 방식과 통합 방식의 point 위치 차이

완료 조건:

- 사용자는 RViz2에서 독립 방식과 통합 방식의 차이를 구분하지 못할 정도로 결과가 일치함
- 허용 오차 밖의 좌표 및 timestamp 차이가 없음

### 4.3 성능 체크 및 비교 문서화

비교 대상:

```text
A. 센서별 독립 RGL graph
B. Noise/Divergence 없는 Ray 통합 graph
```

비교 지표:

- 주기당 전체 처리시간
- graph 실행시간
- GPU 작업 제출 횟수
- CPU-GPU 동기화 대기시간
- 센서 수 증가에 따른 처리량과 latency
- Game Thread 및 Render Thread 영향
- 메모리 사용량

산출물:

- 초기 기준선 대비 중기 통합 방식 비교 보고서
- 센서 수 및 Ray 수별 표와 그래프
- 정합성 테스트 결과
- 재현 가능한 benchmark 실행 설정

## 5. 후기 단계

### 5.1 Noise 및 Divergence 통합 방식 연구

Angular-ray만 요청한 프로토타입은 Noise `N-AR-01`로 범위를 분리한다. 순수 계산 → 헤드리스 PIE의 개별/batch 실제 raytrace·분포·외부 ROS 2 수신을 선행 검증하고, 이후 B 구조 관리자·운영 adapter에 연결한다. 이 단계는 N-02의 세 Noise 하위 모델이나 N-04~N-06의 운영 연결·두 World 조건·정확도/성능 완료 조건을 대신하지 않는다. 현재 결과는 [현황 §2.5](PROJECT_STATUS.md#25-angular-ray-프로토타입-n-ar-01--2026-10-25)에 둔다.

사용자가 요청한 통합 연산 시각화는 센서별 Angular-ray 값을 크게 다르게 한 조건에서 공통native와 센서별CPU의 profile 보존을 보여주는 N-AR-01 보충 범위다. 운영 통합 연결의 완료 조건에는 별도로 비영 원점·두 World·latency/drop A/B를 유지한다.

N-AR-01의 추가 범위는 서로 다른 위치·자세10센서의 zero/CPU 개별·통합 대응과 실제 사용자 지정 StreetCanyon의 native/CPU 센서별 분포·외부ROS·실제PIE/RViz 근거다. prototype의 수치 입력 경계를 고정하고 운영 경로 연결·기존 통합native 원점·두 World/성능 완료 조건과 구분한다. 결과와 실패 이력은 현황 및 해당 stage 기록에 둔다.

RGL Noise Node와 Beam Divergence 설정은 graph 또는 Raytrace Node 전체에 공통 적용되므로 센서별 파라미터가 다른 통합 graph에 그대로 사용할 수 없다. 다음 방식을 연구한다.

Angular Noise 후보:

- CPU에서 센서별 Ray 방향을 개별 교란한 후 통합
- Unreal 병렬 작업으로 Ray 전처리
- 사용자 CUDA kernel 또는 RGL 확장 Node

Distance Noise 후보:

- 통합 raytrace 후 센서별 결과 후처리
- 거리 기반 표준편차 모델 적용 후 XYZ 재계산
- GPU 기반 결과 후처리

Beam Divergence 후보:

- 대표 Ray 방향을 확률적으로 변형
- 센서별 supplemental ray 생성
- 여러 sub-ray 결과를 return policy에 따라 축약
- 사용자 RGL/CUDA 확장 Node

평가 기준:

- 독립 RGL Node 방식과 출력 분포 일치도
- 전·후처리 비용
- 추가 Ray 수와 정확도 관계
- 재현 가능한 random seed
- 센서 수 증가에 따른 확장성

단계적 구현·평가 원칙 [계획]:

- **[추가·수정] B 구조의 공통 관리 경계를 먼저 마련한다.** World 센서 관리자에 전체 센서 등록·관리 ID/실험 키·센서별 요청 번호·측정 이력을 모으고, 기존 통합 subsystem은 참여 목록·주기·연산·publisher를 유지한다. 관리자/공통 요청 자료 → 개별 연결 → 통합 연결 → 담당 전환·공유 Scene 수명 검증 → 반복 실험 순서와 변경 표는 [구현 계획 §1.6](SENSOR_MODEL_IMPLEMENTATION_PLAN.md#16-b-구조-적용과-현재-코드-변경-요약-계획-설계-결정-확정-구현-전)을 따른다.
- 특정 물리 특성만 전처리기로 구현하는 동안 다른 특성은 기존 RGL API를 그대로 활용한다. 각 전처리기에 독립적인 API/전처리기 선택 플래그를 두며, 물리 특성의 활성/비활성과 구현 경로 전환을 분리한다.
- **[추가·수정 — 2026-10-25]** API 기준선의 센서 원점·축·거리 의미를 먼저 검증·정리하고 기존 통합 native 결과는 진단용으로 보존한다. 각 전처리기를 개별·통합 모두 검증하고 I-Z/U-Z, I-N/I-C, 검증된 U-N/U-C, 같은 CPU 입력·seed·키의 I-C/U-C를 필수 비교로 둔다. 나머지 특성은 API로 고정하고 목표 플래그만 바꾼다. 순수 CPU 시험은 기준선 조사와 독립적으로 수행할 수 있지만 동등 기준선 없이는 대응 A/B 완료로 표시하지 않는다. 여러 전처리기 조합과 I-N/U-C 종합 비교는 별도 조건이다. 순서·게이트는 [실험 프로토콜 §2.5](EXPERIMENT_PROTOCOL.md#25-기준선-원점-검증과-개별통합-교차-검증-계획-설계-결정-확정-미실행)를 따른다.
- 같은 World의 실행 중 경로 전환과 매 조건 World 재생성·예열을 모두 시험한다. 전환 직후·초기화/예열·정상 구간 성능을 분리하고, 유효 capture 요청마다 증가하는 sequence와 busy-drop 기록을 연결한다. 비교 구간·실행 조건은 [실험 프로토콜 §2.4](EXPERIMENT_PROTOCOL.md#24-world-유지재생성과-예열전환-비교-계획)를 따른다.
- 플래그·특성별 실제 경로 계약은 [구현 계획 §5.1–5.2](SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획), 비교 조건·측정·판정은 [실험 프로토콜 §2.3](EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다. 지원되지 않는 조합을 구현·측정 완료로 간주하지 않는다.

- [계획: 2026-10-24 성능 목표 확정, 미측정] 동일 실행 구조의 특성별 API/CPU 대응 비교는 capture latency median·p95의 signed 변화율이 각각 +10% 이하인 것을 목표로 한다. 음수는 처리시간 개선으로 보존한다. 정확도·동일 조건·완료/drop 확인과 적용 범위·측정 경계는 [실험 프로토콜 §7.1](EXPERIMENT_PROTOCOL.md#71-api-대비-cpu-처리시간-변화율-10-계획-판정-기준-확정-미측정)을 따른다. 실제 목표 달성은 측정으로 판정한다.

### 5.2 통합 연산 확장

중기 통합 파이프라인에 선택된 Noise 및 Divergence 방식을 추가한다.

확장 대상:

- 센서별 Angular Noise
- 센서별 Distance Noise
- 센서별 Beam Divergence
- 후속 후보: Return Mode, Motion Distortion
- `RGL_FIELD_RAY_IDX_U32` 기반 compact 이후 재매핑
- CPU 및 GPU 전·후처리 경로 선택

완료 조건:

- 서로 다른 특성의 센서가 하나의 통합 graph를 공유함
- 각 센서 출력의 통계가 프로파일과 일치함
- 센서별 독립 방식과 비교 가능한 정확도를 유지함
- 특성별 전처리기 선택 플래그로 API/CPU를 전환하고, 다른 특성의 API 유지·동일 특성 중복 적용 방지 및 개별 API/전처리기 성능 비교의 근거가 남음

- [계획: 2026-10-24 Noise 정확도 목표 확정, 미측정] Angular-ray·Angular-hitpoint·Distance의 센서/축/거리 조건별 노이즈 표준편차 상대오차는 설정 sigma 대비 5% 이하를 목표로 한다. 가변 sigma 정규화·sigma=0 처리·적용 범위와 남은 좌표/상관 기준은 [실험 프로토콜 §7.2](EXPERIMENT_PROTOCOL.md#72-noise-표준편차-상대오차-5-계획-판정-기준-확정-미측정)를 따른다. 실제 통과는 표본과 원시 기록으로 판정한다.

- [계획: 2026-10-24 Noise 평균 편향 목표 확정, 미측정] sigma>0에서 평균 오차는 설정 표준편차의 5% 이하로 한다. 가변 sigma 정규화 평균·sigma=0 결정론적 결과·나머지 수치 허용치는 [실험 프로토콜 §7.3](EXPERIMENT_PROTOCOL.md#73-noise-평균-편향-오차는-설정-표준편차의-5-계획-판정-기준-확정-미측정)을 따른다. 설정 mean=0에도 적용하며 실제 통과는 측정 기록으로 판정한다.

- [계획: 2026-10-24 Noise 유효 표본 수 확정, 미측정] sigma>0 분포 시험은 센서·하위 모델·평가 축·거리 구간별로 각 반복에서 최소 10,000개의 유효 표본을 수집하고 조건당 최소 3회 반복한다. 동일 키 재생·공유 오차를 독립 표본으로 중복 집계하지 않으며 부족한 조건은 보류한다. [실험 프로토콜 §7.4](EXPERIMENT_PROTOCOL.md#74-noise-분포-시험의-유효-표본-최소-10000개-계획-판정-기준-확정-미측정)를 따르며 실제 수집/판정은 아직 없다.

- [계획: 2026-10-24 반복 seed 운용 확정, 미실행] CPU 통계 반복은 서로 다른 사전 고정 seed를 사용하고 동일 seed/입력/키의 재현성 검사는 별도로 수행한다. seed·반복·조건 대응을 raw 기록에 보존하고 native seed 일치 제어를 가정하지 않는다. [실험 프로토콜 §7.5](EXPERIMENT_PROTOCOL.md#75-반복별-고정-cpu-seed와-별도-재현성-검사-계획-설계-결정-확정-미실행)의 미실행 계획이다.

- [계획: 2026-10-24 Distance return 간 상관 목표 확정, 미측정] 같은 원래 광선의 다른 정책 슬롯에 적용된 정규화 거리 노이즈의 Pearson 상관계수는 절댓값 0.05 이하를 목표로 한다. 유효 고유 짝·판정 예외·XYZ 상관과의 구분은 [실험 프로토콜 §7.6](EXPERIMENT_PROTOCOL.md#76-distance-return-간-pearson-상관계수-절댓값-005-이하-계획-판정-기준-확정-미측정)를 따른다. 실제 통과·독립성 주장은 키/stream과 paired 원시 기록을 함께 검증한 범위로 한정한다.

- [계획: 2026-10-24 경로 대응 오차 목표 확정, 미측정] zero-noise/동일 CPU 입력·seed·키의 독립/통합 비교에서 각 대응 점의 XYZ 유클리드 차이와 signed distance 차이는 각각 1 mm 이하로 한다. 센서·원래 ray/sample·return 슬롯과 point count는 정확히 대응시킨다. 좌표/단위 정렬·pure identity/분포 시험과의 구분은 [실험 프로토콜 §7.7](EXPERIMENT_PROTOCOL.md#77-독립통합-경로의-xyz거리-차이-1-mm-이하-계획-판정-기준-확정-미측정)을 따르며 실제 결과는 아직 없다.

- [계획: 2026-10-25 추가 busy-drop 없음 목표 확정, 미측정] 같은 실행 구조·요청 계획의 특성별 API/CPU 비교에서 CPU 센서별 busy-drop 비율이 API보다 증가하지 않아야 하며 latency median/p95 변화율 각각<=+10%와 함께 만족해야 한다. 빈 hit 완료·처리 실패·수신 누락·미완료와 actual scan rate를 분리한 판정은 [실험 프로토콜 §7.8](EXPERIMENT_PROTOCOL.md#78-cpu-경로의-센서별-추가-busy-drop-없음-계획-판정-기준-확정-미측정)을 따른다. 실제 성능 달성은 미측정이다.

### 5.3 ROS 2 기반 시각화

**[계획: 2026-10-27 공통 시각화 완료 조건]** 먼저 무렌더링 실제 PIE에서 개별 RGL·통합 RGL·통합 전처리의 3케이스×4센서(A/B/C/Off) 기능·live 수신·시각 유효성을 검증한다. 그 근거를 확보한 뒤 실제 테스트 씬에서 같은 profile을 10센서(3/3/3/1)로 확대하고 전체/그룹별 PNG 및 세 케이스 GIF/MP4를 확보한다. 새 실행별 gate를 적용하고 기존 stage/offscreen 자료는 소급 승격하지 않는다. 규약은 [공통 규약 §10](PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약), 실제 비교·수신·산출물·갱신/재생 판정은 [실험 프로토콜 §3.5](EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)를 따른다. 하네스의 4센서·NullRHI 대응과 실제 두 단계 실행은 후속 구현/검증 작업이며 이번 문서 변경으로 완료되지 않는다.

RViz2에서 다음 차이를 시각적으로 검증한다.

- Noise 수준별 점 분산
- Beam Divergence별 공간 분포
- 센서별 독립 방식과 통합 방식 overlay
- 이동 센서의 timestamp 및 TF 정합성

필요하면 비교용 topic을 병행 발행한다.

```text
/rgl/reference/sensor_01/points
/rgl/integrated/sensor_01/points
```

### 5.4 성능 체크 및 문서화

비교 대상:

```text
A. 센서별 독립 graph + RGL Noise/Divergence Node
B. 특성 없는 단순 통합 graph
C. 센서별 Noise/Divergence를 보존하는 통합 graph
```

추가 지표:

- 전처리 및 후처리시간
- supplemental ray 배수
- Noise 및 Divergence 오차 분포
- 독립 방식 대비 출력 통계 차이
- 정확도-성능 Pareto frontier

산출물:

- Noise 방식별 실험 결과
- Divergence 방식별 실험 결과
- 선택 근거와 기각된 방식
- 중기 방식 대비 후기 확장 비용

## 6. 최종 단계

최종 산출물은 다음 질문에 답하는 보고서다.

1. 센서별 Noise와 Beam Divergence를 단일 통합 연산에 적용할 수 있는가?
2. 적용 가능한 특성과 적용하기 어려운 특성은 무엇인가?
3. 어떤 전처리, 후처리 또는 GPU 확장 방식이 가장 적합한가?
4. 센서 수와 Ray 수에 따라 성능 이점은 어떻게 변하는가?
5. 독립 그래프 대비 처리시간, GPU 호출과 동기화 대기가 얼마나 감소하는가?
6. 성능 최적화를 위해 발생하는 정확도 또는 물리 모델 손실은 어느 정도인가?
7. Sim-to-Real 관점에서 허용 가능한 최적화 구간은 어디인가?

최종 보고서 필수 구성:

- 연구 목표와 가설
- 개발 및 실험 환경
- 초기·중기·후기 아키텍처
- A/B/C 비교 방법
- 정합성 및 통계 검증 결과
- 센서 수와 Ray 수별 성능 결과
- Noise 및 Divergence 방식별 성능과 정확도
- 최적화율과 적용 조건
- 한계 및 후속 연구
- 재현 절차와 원시 데이터 위치

최적화율은 최소한 다음 두 방식으로 제시한다.

```text
Latency reduction (%)
  = (IndependentLatency - IntegratedLatency) / IndependentLatency × 100

Throughput improvement (×)
  = IntegratedRaysPerSecond / IndependentRaysPerSecond
```

평균 최적화율만 제시하지 않고 센서 수, 총 Ray 수, scan frequency 및 특성 모델별 결과를 각각 명시한다.

## 7. 단계별 산출물 요약

| 단계 | 구현 산출물 | 검증 산출물 | 문서 산출물 |
|---|---|---|---|
| 초기 | LiDAR Component, Mesh Registry | 단일/다중 독립 센서 ROS 2 시각화 | 환경 및 초기 성능 보고서 |
| 중기 | Ray 통합 연산 파이프라인 | 통합 결과 재분배 및 ROS 2 시각화 | 독립/통합 성능 비교서 |
| 후기 | Noise, Divergence 통합 확장 | 특성별 ROS 2 비교 시각화 | 정확도-성능 비교서 |
| 최종 | 재현 가능한 최종 테스트베드 | 전체 A/B/C 실험 결과 | 최종 연구 보고서 |

## 8. 다음 작업

현재 다음 구현 항목은 초기 단계 2번인 **RGL LiDAR Component 및 Mesh Registry 구현**이다. 구현은 좌표 변환 자동 테스트, Mesh Registry, 단일 LiDAR Component, 결과 버퍼 순으로 진행한다. ROS 2 연결 전에 Unreal 내부 Debug Visualization으로 hit 위치와 거리를 먼저 검증한다.

## 9. 하네스 조회 운영의 완료 조건

물리 모듈의 단계·우선순위와 별도로 원본 브랜치의 조회 도구는 다음 조건을 유지한다.

- 기존 커밋 게이트 판정을 보존하면서 검사 기록과 완료 HEAD를 로컬 뷰어에 전달한다.
- 커밋 후 문서·진척 변경은 뷰어를 다시 열지 않고 반영하며, 기록된 시험 상태를 자동 승격하지 않는다.
- 수동 갱신·훅 우회·자료 읽기 실패를 실제 검사 통과와 구분한다. 공유 ZIP의 정적 스냅샷과 원본의 Git 훅 연동 모드를 구분한다.

데이터·실행 경로는 [하네스 공유 안내](HARNESS_SHARE_GUIDE.md), 현재 구현·검증 사실은 [현황](PROJECT_STATUS.md)에 기록한다.

2026-10-30 CPU 최적화 후속: [N-OPT-HASH](PhysicalModels/noise/stage-records/N-OPT-HASH.md)와 [N-OPT-GEOMETRY](PhysicalModels/noise/stage-records/N-OPT-GEOMETRY.md)의 CPU 절감 측정을 보존한다. 다음 완료 조건은 발행 구간 세부 profiling과 전체지연 개선의 독립 검증이다. 버퍼 재사용·병렬화·고밀도 부하는 별도 범위로 정하고, 미검증 native API/independent/return 계약을 완료로 바꾸지 않는다.
