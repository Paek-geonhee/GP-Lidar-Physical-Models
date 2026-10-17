# RGL 다중 LiDAR 연구 프로젝트 로드맵

## 1. 최종 목표

다중 가상 LiDAR의 Ray를 통합 연산하면서 센서별 Noise와 Beam Divergence를 유지할 수 있는지 검증하고, 통합 가능 범위와 성능 최적화 효과를 정량적인 최종 보고서로 제시한다.

프로젝트는 **초기 → 중기 → 후기 → 최종** 순서로 진행한다. 각 단계는 구현, ROS 2 시각화, 성능 측정과 문서화를 하나의 검증 루프로 취급한다. 이전 단계의 결과가 재현 가능하게 기록되기 전에는 다음 단계의 최적화를 기준 결과로 사용하지 않는다.

## 2. 공통 원칙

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

### 5.2 통합 연산 확장

중기 통합 파이프라인에 선택된 Noise 및 Divergence 방식을 추가한다.

확장 대상:

- 센서별 Angular Noise
- 센서별 Distance Noise
- 센서별 Beam Divergence
- 후속 후보: Return Mode, Intensity, Motion Distortion
- `RGL_FIELD_RAY_IDX_U32` 기반 compact 이후 재매핑
- CPU 및 GPU 전·후처리 경로 선택

완료 조건:

- 서로 다른 특성의 센서가 하나의 통합 graph를 공유함
- 각 센서 출력의 통계가 프로파일과 일치함
- 센서별 독립 방식과 비교 가능한 정확도를 유지함

### 5.3 ROS 2 기반 시각화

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
