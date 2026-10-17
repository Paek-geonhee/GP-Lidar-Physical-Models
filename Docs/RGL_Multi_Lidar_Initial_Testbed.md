# 다중 가상 LiDAR 센서 특성 개별화 및 통합 연산 초기 테스트베드

## 1. 문서 목적

이 문서는 `기초조사서_v0.1.pdf`의 핵심 연구 주제인 **다중 가상 LiDAR의 센서별 물리 특성 보존과 통합 GPU 연산 최적화**를 현재 Unreal Engine 프로젝트에서 검증하기 위한 초기 테스트베드 설계 기준을 정의한다.

현재 프로젝트에는 Robotec GPU Lidar(RGL) 0.21.0 API를 로드하고 호출할 수 있는 `RGLUnreal` 플러그인이 등록되어 있다. 본 테스트베드는 이 기반 위에 다음 두 목표를 동시에 검증한다.

1. 여러 가상 LiDAR의 Ray를 하나의 입력 배열과 하나의 RGL Raytrace 그래프로 통합하여 GPU 호출 및 동기화 비용을 줄인다.
2. 센서별 Angular Noise, Distance Noise, Beam Divergence, 감지 범위와 시간 정보를 Ray 단위 전처리 및 결과 후처리로 보존한다.

본 단계의 목적은 완성된 상용 센서 플러그인이 아니라, 독립 그래프 방식과 통합 그래프 방식의 성능 및 정합성을 반복 측정할 수 있는 연구용 기반을 구축하는 것이다.

## 2. 연구 배경과 테스트베드 가설

센서마다 독립 RGL 그래프를 생성하고 매 주기 실행하면 다음 비용이 센서 수에 비례해 반복된다.

- CPU에서 GPU로 전달하는 실행 요청
- 그래프 실행 및 완료 동기화
- 센서별 결과 회수
- Game Thread와 작업 스레드 사이의 대기
- 동일 장면에 대한 반복적인 Raytrace 작업 제출

선행 구현에서는 각 센서의 Ray를 World 좌표계로 변환하여 하나의 배열로 결합하고 단일 RGL 그래프에서 처리했을 때 주기당 연산 시간이 독립 실행 방식의 약 1/6 수준으로 감소했다. 그러나 RGL의 Noise Node, Beam Divergence, Return Mode 등은 기본적으로 Node 또는 Raytrace Node 전체에 공통 설정되므로, 서로 다른 센서의 Ray를 한 Node에서 처리하면 센서별 특성이 사라질 수 있다.

초기 테스트베드의 중심 가설은 다음과 같다.

> 센서별 특성을 통합 Ray 배열을 만들기 전의 Ray 전처리와 Raytrace 결과 분배 후의 후처리로 이동하면, 단일 통합 RGL Raytrace의 성능 이점을 유지하면서 센서별 출력 특성을 보존할 수 있다.

## 3. 검증 범위

### 3.1 초기 범위

- Win64, Unreal Engine 5.8
- RGL 0.21.0, CUDA 12.8, OptiX 7.2
- `UStaticMeshComponent` 기반 정적 및 단순 이동 물체
- 2개 이상 가상 LiDAR의 동시 실행
- 센서별 Ray pattern, 감지 범위, 주기, Angular Noise, Distance Noise
- Beam Divergence의 대표 Ray 또는 보조 Ray 방식 비교
- 하나의 공유 RGL Scene과 하나의 통합 Raytrace 그래프
- 센서 ID 및 센서 내부 Ray index 기반 결과 재분배
- XYZ, Distance, Entity ID, Ring ID, Timestamp 결과 검증
- 처리시간, 동기화 대기시간, Game Thread 시간 계측

### 3.2 후속 범위

- Intensity texture 및 Laser Retro
- Multi-return 및 센서별 Return Mode
- Motion Distortion
- ROS 2 PointCloud2 발행
- Skeletal Mesh, Landscape, Instanced Static Mesh, Nanite
- 완전한 GPU 기반 센서별 전·후처리 커널

초기 단계에서는 센서 모델 정확도와 통합 구조의 타당성 검증에 집중한다. ROS 2 발행은 결과의 센서 ID, timestamp, 좌표계 정합성이 확인된 후 연결한다.

## 4. 비교 실험군

동일한 장면, 센서 수, Ray 수와 실행 주기에서 아래 세 방식을 비교한다.

### A. 센서별 독립 그래프

각 `URGLidarComponent`가 자체 Ray Node, Raytrace Node, Noise Node와 결과 버퍼를 소유한다.

- 장점: RGL 기본 Node로 센서별 특성을 직접 설정할 수 있다.
- 단점: 센서 수만큼 그래프 실행, GPU 작업 제출 및 동기화가 반복된다.
- 역할: 정확도와 기존 방식의 성능 기준선.

### B. 단순 통합 그래프

센서별 Ray 방향, 센서 pose와 감지 범위만 통합하고 Noise 및 Beam Divergence는 공통 설정하거나 비활성화한다.

- 장점: 가장 단순하고 빠른 통합 연산 기준선.
- 단점: 센서별 물리 특성이 손실된다.
- 역할: 통합 자체의 최대 성능 이점 측정.

### C. 센서 특성 보존 통합 그래프

센서별 Angular Noise와 Beam Divergence를 Ray 전처리에 적용하고, 단일 RGL Raytrace 이후 Distance Noise와 일부 센서 보정을 후처리한다.

- 장점: 통합 연산과 센서별 특성 보존을 함께 목표로 한다.
- 단점: Ray 수 증가와 전·후처리 비용이 발생할 수 있다.
- 역할: 본 연구의 제안 방식.

## 5. 목표 아키텍처

```text
URGLSceneSubsystem
  ├─ Static Mesh → rgl_mesh_t 캐시
  ├─ Primitive Component → rgl_entity_t 매핑
  ├─ Entity ID 관리
  └─ 동적 Transform 동기화

URGLIntegratedLidarSubsystem
  ├─ 등록된 URGLidarComponent 목록
  ├─ FRGLRayBatchBuilder
  ├─ FRGLIntegratedGraph
  ├─ FRGLPointDemultiplexer
  ├─ FRGLPerformanceRecorder
  └─ 통합 실행 스케줄러

URGLidarComponent
  ├─ URGLidarProfile
  ├─ Sensor ID
  ├─ 센서 pose 및 velocity
  ├─ 센서별 출력 버퍼
  └─ OnPointCloudReady

URGLidarProfile : UPrimaryDataAsset
  ├─ Ray pattern / Ring ID / Time offset
  ├─ Range / Frequency
  ├─ Angular Noise
  ├─ Distance Noise
  ├─ Beam Divergence
  └─ Output field 설정
```

### 5.1 `URGLSceneSubsystem`

공유 RGL Scene과 Unreal World의 Geometry 동기화를 담당한다.

- 동일한 `UStaticMesh`는 하나의 `rgl_mesh_t`로 캐시한다.
- 각 `UPrimitiveComponent`는 별도의 `rgl_entity_t`로 등록한다.
- Actor transform이 바뀌면 `rgl_entity_set_transform`으로 갱신한다.
- Entity ID를 Unreal Actor 및 Component와 역매핑할 수 있게 유지한다.
- 센서 본체나 차량을 제외할 때 `rgl_entity_set_ignored_by_sensor`를 사용한다.
- 센서 그래프는 장면 리소스를 직접 소유하거나 해제하지 않는다.

### 5.2 `URGLIntegratedLidarSubsystem`

다중 센서 스케줄링과 통합 Raytrace를 담당하는 핵심 연구 컴포넌트다.

- 활성 센서를 실행 주기별로 수집한다.
- 같은 프레임에 실행할 센서의 Ray를 하나의 연속 배열로 결합한다.
- Ray마다 `SensorId`, `LocalRayIndex`, `RingId`, `TimeOffset` 메타데이터를 유지한다.
- 단일 RGL 그래프를 실행한다.
- 결과를 센서 ID와 Ray index로 다시 분배한다.
- 성능 계측값을 프레임별로 기록한다.

### 5.3 `URGLidarComponent`

센서 인스턴스의 Unreal 인터페이스다. 통합 모드에서는 자체 RGL 그래프를 소유하지 않는다.

주요 속성:

```cpp
UPrimaryDataAsset* SensorProfile;
int32 SensorId;
bool bUseIntegratedExecution;
bool bEnabled;
float PhaseOffsetSeconds;
```

주요 기능:

```cpp
bool RegisterSensor();
void UnregisterSensor();
void RequestCapture();
void ReceivePointCloud(FRGLPointCloud&& PointCloud);
```

Blueprint 이벤트:

```cpp
OnPointCloudReady
OnCaptureFailed
OnSensorRegistered
```

### 5.4 `URGLidarProfile`

센서 모델을 인스턴스 코드와 분리한다.

```cpp
USTRUCT(BlueprintType)
struct FRGLAngularNoiseSettings
{
    float MeanDegrees;
    float StandardDeviationDegrees;
};

USTRUCT(BlueprintType)
struct FRGLDistanceNoiseSettings
{
    float MeanMeters;
    float StandardDeviationBaseMeters;
    float StandardDeviationPerMeter;
};

USTRUCT(BlueprintType)
struct FRGLBeamDivergenceSettings
{
    float HorizontalDegrees;
    float VerticalDegrees;
    int32 SupplementalRayCount;
};
```

프로파일은 다음 데이터를 저장한다.

- 수평 및 수직 Ray 방향
- Ring ID
- 한 스캔 내부의 발사 시간 오프셋
- 최소 및 최대 감지 거리
- Scan frequency
- Angular Noise 파라미터
- Distance Noise 파라미터
- Beam Divergence 파라미터
- 센서별 random seed
- 출력 필드 구성

## 6. 통합 Ray 메타데이터

RGL 입력 배열과 동일한 순서의 CPU 측 메타데이터 배열을 유지한다.

```cpp
struct FRGLIntegratedRayMetadata
{
    int32 SensorId;
    int32 LocalRayIndex;
    int32 RingId;
    float TimeOffsetSeconds;
    int32 DivergenceSampleIndex;
};

struct FRGLSensorBatchRange
{
    int32 SensorId;
    int32 FirstRayIndex;
    int32 RayCount;
    FTransform SensorTransformAtCapture;
    double CaptureTimestampSeconds;
};
```

센서별 Ray가 연속 구간을 유지하도록 결합하면 결과 재분배에서 전체 메타데이터를 매번 탐색하지 않고 `FirstRayIndex`와 `RayCount`로 슬라이스할 수 있다.

```text
Integrated Ray Array

[ Sensor 1 rays ][ Sensor 2 rays ][ Sensor 3 rays ]
  start=0          start=N1         start=N1+N2
```

## 7. 센서 특성 전처리

### 7.1 좌표 변환

각 센서의 Local Ray pose를 센서 transform과 결합하여 World 좌표계의 `rgl_mat3x4f`로 변환한다.

좌표 변환은 반드시 `FRGLCoordinateConverter` 한 곳에서 수행한다.

- Unreal: 왼손 좌표계, X forward, Y right, Z up, cm
- RGL: 오른손 좌표계, RGL API에서 사용하는 축 방향, m
- 위치: cm에서 m로 변환
- 회전: 축 교환 및 handedness 변환 행렬로 변환

단일 Ray와 4 m 앞 큐브를 사용하는 자동 테스트로 변환 결과를 고정한다.

### 7.2 Angular Noise

RGL Noise Node를 통합 그래프에 넣으면 모든 센서에 동일한 파라미터가 적용된다. 제안 방식에서는 각 센서 프로파일의 평균과 표준편차로 Ray 방향을 개별 교란한 후 통합한다.

초기 구현은 재현 가능한 CPU 난수 생성기를 사용한다.

```text
Seed = Hash(SensorId, ScanSequence, LocalRayIndex)
NoisyDirection = ApplyAngularNoise(BaseDirection, Profile.AngularNoise, Seed)
```

성능 비교를 위해 아래 두 경로를 제공한다.

- CPU 전처리: 초기 정확도 기준선
- 병렬 전처리: Unreal Task 또는 후속 CUDA 커널

### 7.3 Beam Divergence

두 방식을 비교한다.

1. 대표 Ray 변형: 발산각 분포에서 하나의 방향을 샘플링한다.
2. 보조 Ray 생성: 원래 Ray 주변에 여러 sub-ray를 생성하고 결과를 하나의 측정값으로 축약한다.

보조 Ray 방식은 물리적 표현력이 높지만 총 Ray 수가 증가한다. 다음 관계를 계측한다.

```text
TotalRayCount = BaseRayCount × (1 + SupplementalRayCount)
```

정확도와 처리시간의 절충점을 찾기 위해 `SupplementalRayCount = 0, 2, 4, 8`을 초기 비교값으로 사용한다.

### 7.4 Range와 시간 정보

- 센서별 최소 및 최대 감지 범위는 Ray 배열과 동일한 길이의 `rgl_vec2f` 배열로 확장한다.
- `TimeOffset`은 센서 내부 firing sequence를 유지한다.
- 센서별 capture timestamp와 Ray time offset을 합쳐 최종 timestamp를 복원한다.

## 8. 통합 RGL 그래프

초기 제안 그래프:

```text
rgl_node_rays_from_mat3x4f
  ↓
rgl_node_rays_set_ring_ids
  ↓
rgl_node_rays_set_range
  ↓
rgl_node_rays_set_time_offsets
  ↓
rgl_node_raytrace
  ↓
rgl_node_points_yield
```

초기 출력 필드:

```cpp
RGL_FIELD_XYZ_VEC3_F32
RGL_FIELD_IS_HIT_I32
RGL_FIELD_DISTANCE_F32
RGL_FIELD_ENTITY_ID_I32
RGL_FIELD_RING_ID_U16
RGL_FIELD_TIME_STAMP_F64
```

통합 그래프에서는 센서별 파라미터를 공통 Node 설정으로 넣지 않는다. Angular Noise와 Beam Divergence는 Ray 생성 이전에 적용하고, Distance Noise는 결과 분배 이후 센서별로 적용한다.

`RGL_FIELD_IS_HIT_I32`를 Ray index 대응이 유지되는 상태에서 회수한 후 센서별로 분배한다. 초기 구현에서는 `rgl_node_points_compact_by_field`를 사용하지 않는다. Compact로 non-hit을 제거하면 원래 Ray index와 결과 index의 직접 대응이 사라질 수 있기 때문이다. Compact 적용은 명시적 `RGL_FIELD_RAY_IDX_U32` 기반 재매핑을 구현한 후 활성화한다.

## 9. 결과 후처리와 재분배

1. RGL 결과를 통합 출력 버퍼로 회수한다.
2. `FRGLSensorBatchRange`로 센서별 구간을 얻는다.
3. `SensorId`와 `LocalRayIndex` 대응을 검증한다.
4. 센서별 Distance Noise를 적용한다.
5. Beam Divergence sub-ray가 있으면 대표 측정값으로 축약한다.
6. RGL 좌표를 Unreal 좌표로 변환한다.
7. 센서별 timestamp와 좌표계로 복원한다.
8. 각 `URGLidarComponent`의 출력 버퍼와 이벤트로 전달한다.

Distance Noise는 최소한 다음 모델을 지원한다.

```text
sigma(distance) = sigma_base + sigma_per_meter × distance
noisy_distance = distance + Normal(mean, sigma(distance))
```

위치도 noisy distance와 원래 Ray 방향으로 다시 계산하여 XYZ와 Distance가 서로 모순되지 않게 한다.

## 10. 스레드 및 프레임 실행 모델

```text
Game Thread
  1. 센서 pose와 동적 Entity transform 스냅샷
  2. 실행 대상 센서 결정
  3. 작업 요청 제출
          ↓
RGL Worker Queue
  4. 센서별 Ray 전처리
  5. 통합 배열 구성
  6. 공유 Scene transform 반영
  7. 단일 RGL 그래프 실행
  8. 결과 회수와 센서별 후처리
          ↓
Game Thread
  9. 결과 이벤트 발행
 10. Debug visualization 또는 ROS 2 전달
```

규칙:

- Worker thread에서 UObject를 직접 읽거나 수정하지 않는다.
- Game Thread에서 필요한 값을 POD 스냅샷으로 복사한다.
- RGL handle 생성, 갱신, 실행과 해제를 하나의 직렬 작업 큐에서 처리한다.
- 이전 capture가 완료되지 않았을 때의 정책을 설정한다.
  - `DropNewest`: 새 요청 폐기
  - `DropOldest`: 대기 중 이전 요청 교체
  - `Queue`: 제한된 깊이까지 보관
- 기본 실시간 정책은 `DropOldest`, queue depth 1로 한다.

## 11. 테스트 레벨 구성

초기 레벨 이름은 `L_RGL_MultiLidar_Testbed`로 한다.

### 장면 구성

- 4 m, 10 m, 20 m 거리에 평면 표적
- 좌우 및 상하 방향 검증용 큐브
- 서로 다른 Entity ID를 가진 복수 물체
- 이동하는 표적 하나
- 센서가 장착된 정지 rig와 이동 rig
- 추후 Intensity 검증용 서로 다른 반사 재질 표적

### 센서 구성

최소 세 센서를 배치한다.

| 센서 | Ray 구성 | Noise | Beam Divergence | 주기 |
|---|---:|---:|---:|---:|
| Sensor A | 저밀도 | 없음 | 없음 | 10 Hz |
| Sensor B | 중밀도 | 낮음 | 낮음 | 10 Hz |
| Sensor C | 고밀도 | 높음 | 보조 Ray 사용 | 20 Hz |

센서 수 확장 실험은 `1, 2, 4, 8, 16`개 순서로 수행한다.

## 12. 성능 계측

각 capture에 다음 값을 기록한다.

```cpp
struct FRGLCaptureMetrics
{
    uint64 FrameNumber;
    int32 ActiveSensorCount;
    int32 BaseRayCount;
    int32 ExpandedRayCount;
    double PreprocessMilliseconds;
    double SceneSyncMilliseconds;
    double GraphRunMilliseconds;
    double ResultReadbackMilliseconds;
    double PostprocessMilliseconds;
    double TotalCaptureMilliseconds;
    double GameThreadSubmitMilliseconds;
    double WorkerQueueWaitMilliseconds;
};
```

측정 대상:

- 주기당 전체 처리시간
- RGL 그래프 실행시간
- CPU-GPU 동기화 및 결과 대기시간
- 전처리 및 후처리시간
- Game Thread 제출시간
- Unreal Insights의 Game Thread 및 Render Thread 시간
- 센서 수 및 Ray 수 증가에 따른 처리량
- 누락되거나 지연된 capture 수

초기 결과는 CSV로 저장하고 Unreal Insights trace와 동일한 실행 ID를 기록한다.

## 13. 정합성 평가

### 13.1 기하 정합성

- 알려진 거리 표적에 대한 평균 절대 거리 오차
- 센서 pose 변경 후 World 좌표 hit 위치
- 좌표계 변환의 좌우 및 상하 부호
- 이동 Entity transform 반영 여부

### 13.2 센서 특성 정합성

- Angular Noise 출력의 평균과 표준편차
- Distance Noise 출력의 거리별 분산
- Beam Divergence에 따른 점 분산
- 독립 그래프 방식과 제안 방식의 분포 차이

### 13.3 메타데이터 정합성

- Sensor ID 보존
- Local Ray index 보존
- Ring ID 보존
- Entity ID와 Unreal Actor 매핑
- 센서별 capture timestamp와 Ray time offset 보존
- 결과 재분배 후 센서별 포인트 수

## 14. 자동화 테스트 초안

```text
RGL.Coordinates.ForwardRayHitsExpectedPoint
RGL.Coordinates.RoundTripTransform
RGL.Scene.MeshCacheSharesNativeMesh
RGL.Scene.EntityTransformUpdates
RGL.Batch.PreservesSensorRanges
RGL.Batch.PreservesLocalRayIndices
RGL.Batch.DemultiplexesResults
RGL.Noise.AngularDistributionMatchesProfile
RGL.Noise.DistanceDistributionMatchesProfile
RGL.Divergence.IncreasesSpatialDispersion
RGL.Performance.IntegratedBeatsIndependentBaseline
RGL.Lifecycle.WorldShutdownReleasesHandles
```

성능 테스트는 일반 단위 테스트와 분리하여 고정된 GPU, 드라이버 및 전원 설정에서 실행한다.

## 15. 초기 완료 기준

초기 테스트베드는 다음 조건을 모두 만족하면 완료로 본다.

1. 3개의 서로 다른 센서 프로파일을 동시에 등록할 수 있다.
2. 세 센서의 Ray가 하나의 RGL Raytrace 그래프에서 처리된다.
3. 결과가 Sensor ID와 Local Ray index에 따라 정확히 분리된다.
4. 센서별 Angular Noise 및 Distance Noise 통계가 설정값과 허용 오차 내에서 일치한다.
5. Beam Divergence 활성 센서만 공간 분산 증가가 나타난다.
6. Entity ID, Ring ID, pose와 timestamp가 재분배 후에도 유지된다.
7. 독립 그래프, 단순 통합, 제안 통합 방식의 성능을 같은 조건에서 비교할 수 있다.
8. 센서 수 증가에 따른 total, preprocess, graph, readback, postprocess 시간이 CSV로 기록된다.
9. PIE 시작과 종료를 반복해도 RGL handle 누수나 크래시가 발생하지 않는다.
10. Game Thread가 RGL 그래프 완료를 직접 blocking하지 않는다.

## 16. 프로젝트 진행 순서

상세 단계 게이트와 산출물은 `Docs/PROJECT_ROADMAP.md`를 기준으로 한다.

### 초기

1. 환경 설정
2. RGL LiDAR Component 및 Mesh Registry 구현
3. ROS 2 기반 LiDAR 시각화
4. 초기 성능 체크 및 문서화

초기 단계에서는 센서별 독립 RGL graph를 정확도 및 성능 기준선으로 확립한다.

### 중기

1. Ray 통합 연산 파이프라인 구축
2. ROS 2 기반 LiDAR 시각화
3. 성능 체크 및 비교 문서화

중기 단계에서는 Noise와 Divergence를 제외하고 Ray, pose, range, ring ID 및 timestamp의 통합과 결과 재분배를 검증한다.

### 후기

1. Noise, Divergence 통합 방식 연구
2. 통합 연산 확장
3. ROS 2 기반 시각화
4. 성능 체크 및 문서화

후기 단계에서는 독립 graph, 단순 통합 graph, 특성 보존 통합 graph를 비교한다.

### 최종

Noise와 Divergence를 통합 연산에 활용할 수 있는지 결론을 내리고, 적용 조건, 정확도 영향과 정량적인 성능 최적화율을 명시한 최종 보고서를 작성한다.

## 17. 현재 프로젝트 상태와 다음 구현 지점

현재 완료된 기반:

- `RGLUnreal` 플러그인 등록
- RGL DLL 동적 로딩
- RGL 공개 C API 헤더 및 import library 연결
- Blueprint 진단 API
- Unreal Editor 및 Win64 게임 타깃 빌드
- RGL End-to-End GPU 테스트

다음 코드 구현은 `URGLSceneSubsystem`, `URGLidarProfile`, `URGLidarComponent`, `FRGLCoordinateConverter`의 최소 수직 슬라이스부터 시작한다. 단일 센서에서 좌표 정합성을 먼저 고정한 후 통합 배치로 확장해야 여러 센서의 오류가 좌표 변환 문제인지 결과 분배 문제인지 분리해 진단할 수 있다.

## 18. 참고 자료

1. 프로젝트 기초조사서, 「다중 가상 LiDAR의 센서 특성 개별화와 통합 연산 최적화 연구」, v0.1.
2. RobotecAI, Robotec GPU Lidar, <https://github.com/RobotecAI/RobotecGPULidar>.
3. RobotecAI, Robotec GPU Lidar Core API, `include/rgl/api/core.h`.
4. Epic Games, Unreal Engine Documentation, <https://dev.epicgames.com/documentation/>.
5. Open Robotics, ROS 2 Documentation, <https://docs.ros.org/>.
