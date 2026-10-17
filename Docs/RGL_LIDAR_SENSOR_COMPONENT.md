# RGL LiDAR Sensor Component

## 문서 정보

| 항목 | 내용 |
| --- | --- |
| 작업 레벨 | `/Game/TESTLEVEL_Merged` |
| 구현 모듈 | `Plugins/RGLUnreal/Source/RGLUnreal` |
| RGL 버전 | 0.21.0, ROS2 extension 포함 빌드 |
| ROS2 환경 | Jazzy, `rmw_fastrtps_cpp`, domain 42 |
| 검증일 | 2026-09-27 |
| 최종 상태 | RGL raytrace 및 ROS2 PointCloud2 수신 성공, RViz2 subscriber 연결 확인 |

## 목표와 검증 범위

목표는 렌더링 형상이 없는 Actor에 LiDAR Sensor Component를 부착하고,
이미 등록된 RGL Scene을 대상으로 GPU raytrace를 수행한 뒤 결과를 ROS2
`PointCloud2`로 발행하여 RViz2에서 확인할 수 있게 하는 것이다.

이번 작업에서는 다음 범위를 구현하고 검증했다.

- Actor에 부착 가능한 Transform 기반 LiDAR Scene Component
- 수평·수직 360° 스캔과 각 방향 1° 해상도
- RGL 기본 Scene을 대상으로 한 raytrace
- 유효 hit만 남기는 point cloud compact 처리
- 센서 로컬 frame으로의 결과 좌표 변환
- ROS2 `sensor_msgs/msg/PointCloud2` 발행
- ROS2 CLI를 통한 publisher, QoS, frame, point count 확인
- RViz2용 사전 설정과 subscriber 연결 확인

RViz2 창에서 보이는 형상이 실제 레벨 형상과 정확히 일치하는지에 대한 사람의
최종 시각 판정은 별도 육안 확인 항목이다. 자동 검증은 RViz2 subscriber 연결과
실제 PointCloud2 수신까지 수행했다.

## 구현 상태

`URGLidarSensorComponent`는 렌더링 형상이 없는 Actor에 부착하여 RGL 기본 Scene을 스캔하고 ROS2 `sensor_msgs/msg/PointCloud2`를 발행하는 Scene Component다.

편의를 위해 Sensor Component만 Root로 갖는 `ARGLidarSensorActor`도 제공한다.

현재 `/Game/TESTLEVEL_Merged`에는 `RGL_Lidar_360_1deg` Actor가 월드 위치
`(22.14, 1458.91, 400.0) cm`에 배치되어 있다.

## 기본 센서 설정

| 항목 | 기본값 |
| --- | --- |
| 수평 시야 | 360° |
| 수평 각 해상도 | 1° |
| 수평 ray 수 | 360 |
| 수직 시야 | 360° |
| 수직 각 해상도 | 1° |
| 수직 채널 | 360개 |
| 총 ray 수 | 64,800 |
| 측정 거리 | 0.1–100 m |
| 스캔 주기 | 10 Hz |
| ROS2 topic | `/rgl/lidar/points` |
| frame ID | `lidar` |
| QoS | Best Effort, Volatile |

스캔 패턴은 센서 전방을 중심으로 한 `HorizontalFieldOfViewDegrees`(HFOV), `HorizontalResolutionDegrees`(HRES), `VerticalFieldOfViewDegrees`(VFOV), `VerticalResolutionDegrees`(VRES) 네 값으로 정의한다. 기본값인 HFOV 360°, HRES 1°, VFOV 180°, VRES 1°는 360 × 180 = 64,800개의 ray를 생성한다.

Unified 실행은 프로젝트 설정의 `RGL Unified LiDAR > Sim To Real` 값을 통합 광선 전체에 적용한다. 각도·거리 Gaussian noise, 수평/수직 beam divergence, 기본 intensity와 reflectivity alpha를 설정할 수 있으며 단일 및 센서별 Unified 토픽은 모두 XYZ와 intensity를 발행한다.

`RGL Unified LiDAR > Publication > bPublishPerSensorTopics`가 꺼져 있으면 통합 결과를 `/rgl/unified/points`에 `map` 프레임으로 한 번 발행한다. 켜져 있으면 `RGL_FIELD_RAY_IDX_U32`를 사용해 결과를 센서별 구간으로 분리하고 각 센서 토픽에 `lidar` 프레임으로 발행한다.

수직 elevation을 360° 전체로 회전하면 구면 방향 일부가 중복 샘플링된다.
구면을 중복 없이 덮는 일반적인 설정은 수직 `-90°~+90°`지만, 이번 설정은
요구사항에 맞춰 수직 회전도 360°로 유지한다.

## 구현 파일

| 파일 | 역할 |
| --- | --- |
| `Public/RGLidarSensorComponent.h` | 센서 설정값, Blueprint API 및 RGL node handle 선언 |
| `Private/RGLidarSensorComponent.cpp` | ray 생성, RGL graph 구성, scan 실행 및 ROS2 발행 |
| `Public/RGLidarSensorActor.h` | 렌더링 형상이 없는 편의 Actor 선언 |
| `Private/RGLidarSensorActor.cpp` | Sensor Component를 Root로 생성 |
| `Private/RGLUnrealModule.cpp` | ROS2 확장판 RGL DLL 우선 로드와 core DLL fallback |
| `Config/RGLLidar.rviz` | Fixed Frame과 PointCloud2 display가 설정된 RViz2 구성 |
| `Scripts/Run-RGLLidarDemo.cmd` | ROS2 환경에서 Unreal Editor 실행 |
| `Scripts/Check-RGLLidarTopic.cmd` | publisher 정보와 실제 메시지 한 건 검증 |
| `Scripts/Run-RGLLidarRViz.cmd` | 사전 설정을 적용한 RViz2 실행 |

## 클래스 구조

### `URGLidarSensorComponent`

`USceneComponent`를 상속한다. 따라서 Component의 위치와 회전이 곧 센서 Pose가
되며, 빈 Actor뿐 아니라 차량이나 로봇 Actor의 하위 Component로도 부착할 수 있다.

주요 설정값:

- `HorizontalResolutionDegrees`
- `HorizontalFieldOfViewDegrees`
- `VerticalResolutionDegrees`
- `VerticalFieldOfViewDegrees`
- `MinimumRangeMeters`, `MaximumRangeMeters`
- `ScanRateHz`
- `bEnableNoise`
- `AngularNoiseMeanDegrees`
- `HorizontalAngularNoiseStdDevDegrees`, `VerticalAngularNoiseStdDevDegrees`
- `DistanceNoiseMeanMeters`, `DistanceNoiseStdDevBaseMeters`, `DistanceNoiseStdDevRisePerMeter`
- `HorizontalBeamDivergenceDegrees`, `VerticalBeamDivergenceDegrees`
- `DefaultIntensity`, `ReflectivityAlpha`
- `TopicName`, `FrameId`
- `bAutoStart`

주요 Blueprint API:

- `StartSensor()`
- `StopSensor()`
- `IsSensorRunning()`
- `GetRayCount()`

### `ARGLidarSensorActor`

시각적 Mesh나 Collision이 없는 편의 Actor다. `URGLidarSensorComponent` 하나만
Root Component로 가진다. 레벨에 즉시 배치해 시험하거나, 동일 Component를 다른
Actor에 직접 추가하는 방식의 기준 구현으로 사용할 수 있다.

## Ray 생성 방식

수평 ray 수와 수직 채널 수는 다음과 같이 결정한다.

```text
horizontal_count = round(360 / horizontal_resolution)
vertical_count   = round(360 / vertical_resolution)
total_ray_count  = horizontal_count * vertical_count
```

현재 설정에서는 다음과 같다.

```text
horizontal_count = 360
vertical_count   = 360
total_ray_count  = 64,800
```

각 ray는 RGL ray의 로컬 `+Z` 축이 계산된 구면 방향을 향하도록 3×4 affine
matrix로 생성된다. Unreal 좌표계의 Y축 방향은 RGL 좌표계 변환 규칙에 맞게
반전한다. 각 수직 channel에는 ring ID가 지정된다.

## RGL 그래프

```text
rays_from_mat3x4f
  -> rays_set_ring_ids
  -> rays_set_range
  -> gaussian_noise_angular_ray(horizontal)
  -> gaussian_noise_angular_ray(vertical)
  -> rays_transform(sensor world pose)
  -> raytrace(default RGL scene, beam divergence/intensity/reflectivity)
  -> compact_by_field(IS_HIT)
  -> gaussian_noise_distance
  -> points_transform(sensor world pose inverse)
  -> points_format(XYZ, intensity)
  -> ros2_publish_with_qos
```

raytrace 입력은 센서의 World Transform을 사용하고, 결과점은 RViz2의 `lidar` frame에 맞게 센서 로컬 좌표로 역변환한다.

### 그래프 생성

그래프는 `StartSensor()`에서 한 번 생성한다. 고정된 ray 배열, ring ID, range,
format 및 ROS2 publisher는 매 scan마다 다시 만들지 않는다.

### Scan 실행

`TickComponent()`는 `ScanRateHz`에 맞춰 다음 작업을 수행한다.

1. 현재 Component World Transform을 ray transform node에 적용한다.
2. World Transform의 역행렬을 point transform node에 적용한다.
3. Unreal World 시간을 nanosecond 단위 RGL Scene time으로 설정한다.
4. `rgl_graph_run()`으로 GPU raytrace 및 ROS2 publish pipeline을 실행한다.

### 결과 frame

ray는 World Pose로 RGL Scene에 투사되지만 hit point는 publisher 앞에서 센서 Pose의
역변환을 적용한다. 따라서 PointCloud2의 XYZ는 `frame_id=lidar` 기준 센서 로컬
좌표이며, 최초 RViz2 시험에서 별도의 TF 없이 표시할 수 있다.

## Sim-to-real 센서 모델

센서의 이상적인 ray와 실제 계측값 사이의 차이를 모사하도록 RGL native node를
사용한다. 기본값은 기능 확인을 위한 일반적인 시작점이며, 실제 센서 데이터시트와
정적 표적 측정 결과로 다시 보정해야 한다.

| 항목 | 기본값 | 처리 방식 |
|---|---:|---|
| 수평 각도 표준편차 | `0.10 deg` | raytrace 전에 ray의 azimuth에 Gaussian noise 적용 |
| 수직 각도 표준편차 | `0.10 deg` | raytrace 전에 ray의 elevation에 Gaussian noise 적용 |
| 거리 표준편차 base | `0.03 m` | hit point 거리에 Gaussian noise 적용 |
| 거리별 표준편차 증가 | `0.002 m/m` | 거리가 증가할수록 거리 noise 표준편차 증가 |
| 수평/수직 beam divergence | 각각 `0.5 deg` | raytrace beam footprint 계산에 사용 |
| Return mode | `First + Last` | 발산 영역의 가까운 후보와 먼 후보를 모두 발행 |
| 기본 intensity | `100.0` | intensity texture가 없는 Entity의 fallback 값 |
| reflectivity alpha | `0.1` | RGL hit-point reflectivity 계산 상수 |

`bEnableNoise=false`이면 각도와 거리 noise의 mean 및 표준편차를 모두 0으로
전달한다. Beam divergence와 intensity는 noise와 독립적인 광학/출력 설정이므로
그대로 유지된다. Beam divergence를 끄려면 두 divergence 값을 `0`으로 설정한다.

개별 센서는 컴포넌트의 `ReturnMode`, Unified 연산은 프로젝트 설정의
`ReturnMode`를 사용한다. 지원 모드는 `First`, `Second`, `Last`, `Strongest`와
`Last+Strongest`, `First+Last`, `First+Strongest`, `Strongest+SecondStrongest`,
`First+Second`이다. Dual 모드는 하나의 입력 ray에서 최대 두 포인트를 만들 수
있으며 RGL의 후보 탐색을 위해 수평 또는 수직 beam divergence가 0보다 커야 한다.
Unified 센서별 발행에서는 각 return이 보존한 원본 ray index를 사용하므로 두
포인트 모두 해당 ray를 소유한 센서 토픽으로 분리된다.

개별 및 Unified 비동기 모드는 모두 queue depth 1을 사용한다. 정해진 주기에 새
연산 요청이 도착했을 때 이전 RGL 연산이 아직 진행 중이면 대기하거나 중첩 실행하지
않고 해당 요청을 폐기한다. 폐기 후에는 다음 정상 주기로 스케줄을 이동하며 누적
폐기 횟수는 각각 `GetDroppedAsyncScanCount()`로 확인할 수 있다.

각도 noise는 센서 로컬 ray에 먼저 적용한 후 World Transform을 적용한다. 거리
noise는 raytrace와 hit compact 이후, 센서 로컬 frame으로 역변환하기 전에 적용한다.
따라서 센서가 이동하거나 회전해도 noise 축과 거리 오차는 센서 기준으로 일관된다.

### 보정 및 시각 검증

1. 평면 표적을 알려진 거리(예: 5 m, 20 m, 50 m)에 배치한다.
2. `bEnableNoise=false` 상태의 PointCloud2를 기준 데이터로 기록한다.
3. noise를 활성화하고 RViz2에서 평면의 두께와 장거리 방향 분산 증가를 비교한다.
4. beam divergence 값을 높여 물체 경계와 가는 구조물 주변의 return 변화를 확인한다.
5. RViz2의 `Intensity` transformer로 색상을 표시하고 `DefaultIntensity` 변경이
   intensity field에 반영되는지 확인한다.
6. 실제 센서 rosbag의 거리별 표준편차, 각도 분산, intensity 분포와 비교하여 값을
   조정한다.

시작 로그에는 적용된 noise, divergence, intensity와 reflectivity 설정이 모두
기록된다. 예시는 다음과 같다.

```text
LogRGLidarSensor: LiDAR STARTED ... noise=enabled angular_std=[0.0500, 0.0500]deg distance_std=[0.0200 + 0.001000/m]m beam_divergence=[0.2000, 0.2000]deg intensity=100.00 reflectivity_alpha=0.100
```

## RGL DLL 및 ROS2 런타임 처리

작업 중 일반 Unreal Editor 실행에서는 다음 core DLL이 먼저 로드됐다.

```text
C:/Users/user/Desktop/GP/Binaries/Win64/RobotecGPULidar.dll
```

이 DLL은 RGL Scene과 raytrace는 지원하지만 `RGL_EXTENSION_ROS2`를 제공하지 않았다.
그 결과 최초 시험에서 다음 오류가 발생했다.

```text
Cannot start ... RGL ROS 2 extension is unavailable
```

ROS2 확장판 DLL은 다음 위치에 존재한다.

```text
Plugins/RGLUnreal/Source/ThirdParty/RGL/bin/Win64/RobotecGPULidar.dll
```

이 DLL은 `rclcpp.dll`, `rcl.dll`, `rmw.dll`, Fast DDS 및 ROS message typesupport
DLL에 의존하므로 일반 환경에서는 Windows error 126으로 로드되지 않는다.

해결 방식:

1. `RGLUnrealModule`이 ROS2 확장판 DLL을 먼저 시도하도록 검색 순서를 변경했다.
2. ROS2 의존성이 PATH에 없으면 core DLL로 fallback한다.
3. `Run-RGLLidarDemo.cmd`가 Pixi/Jazzy 환경을 구성한 뒤 Unreal Editor를 실행한다.
4. 해당 환경에서는 ROS2 확장판 RGL 0.21.0이 정상 로드된다.

성공 로그:

```text
LogRGLUnreal: RobotecGPULidar 0.21.0 loaded from
.../Plugins/RGLUnreal/Source/ThirdParty/RGL/bin/Win64/RobotecGPULidar.dll
```

## 실행

Unreal/RGL Publisher를 ROS2 Jazzy 환경에서 실행한다.

```bat
Scripts\Run-RGLLidarDemo.cmd
```

`/Game/TESTLEVEL_Merged`에서 Simulate 또는 PIE를 시작한다. 다음 로그가 나오면 센서 그래프가 시작된 것이다.

```text
LogRGLidarSensor: LiDAR STARTED ... rays=64800
hfov=360.000deg hres=1.000deg vfov=180.000deg vres=1.000deg
vertical_channels=180
topic=/rgl/lidar/points frame=lidar
```

토픽과 실제 메시지를 확인한다.

```bat
Scripts\Check-RGLLidarTopic.cmd
```

RViz2를 사전 설정으로 실행한다.

```bat
Scripts\Run-RGLLidarRViz.cmd
```

RViz2 설정은 다음과 같다.

- Fixed Frame: `lidar`
- Display: `PointCloud2`
- Topic: `/rgl/lidar/points`
- Reliability: `Best Effort`
- Color Transformer: `Intensity`

## 1차 통합 검증 결과

- RGL ROS2 확장판 0.21.0 로드 성공
- RGL Scene 등록: 2,123 entities, 220 shared meshes, 0 failures
- Sensor graph 시작: 64,800 rays, HFOV 360°, VFOV 180°, 수평/수직 1°, 10 Hz
- ROS2 Publisher 발견: 1개, node `/RobotecGPULidar`
- 메시지 타입: `sensor_msgs/msg/PointCloud2`
- 수신 메시지 frame: `lidar`
- 수평 단일 채널 시험 스캔 hit point: 306개
- 수평 360°/수직 180° 시험 스캔 정상 동작
- Point fields: `x`, `y`, `z`, `intensity`
- RViz2 subscriber 연결: 1개, Best Effort QoS

이는 RGL Scene 기반 raytrace 결과가 ROS2까지 전달됨을 확인한 결과다. 최종 육안 판정은 실행 중인 RViz2 화면에서 레벨 주변 형상과 point cloud 형태를 비교하여 수행한다.

## 구현 및 검증 과정

### 1. RGL Scene 등록 상태 확인

PIE 시작 시 `URGLSceneSubsystem::RebuildScene()` 결과를 확인했다.

```text
RGL scene initialized: 2123 entities, 220 shared meshes, 54 skipped, 0 failed
```

판정:

- RGL Scene 생성 성공
- 병합 메시를 포함한 Static Mesh Entity 등록 성공
- Entity 등록 실패 없음

### 2. 수평 단일 채널 초기 시험

최초 구현은 수평 360°, 1° resolution, elevation 0°의 단일 channel로 시험했다.

```text
rays: 360
PointCloud2 width: 306
```

이를 통해 ray 생성, RGL Scene raytrace, hit compact, ROS2 publish의 기본 pipeline을
검증했다.

### 3. 수직 FOV 확장

`VerticalFieldOfViewDegrees`와 `VerticalResolutionDegrees`를 사용해 센서 전방을
중심으로 수직 채널을 생성한다.

센서 시작 로그:

```text
LiDAR STARTED ... rays=64800 hfov=360.000deg hres=1.000deg
vfov=180.000deg vres=1.000deg vertical_channels=180
range=[0.10, 100.00]m rate=10.00Hz
topic=/rgl/lidar/points frame=lidar
```

판정:

- 예상 ray 수 `360 × 180 = 64,800`과 로그 일치
- 그래프 생성 및 반복 scan 중 RGL 오류 없음

### 4. 센서 높이 변경

센서 Actor의 Z 위치를 200 cm에서 400 cm로 변경하고 레벨을 저장했다.

```text
Before: (22.14, 1458.91, 200.0) cm
After:  (22.14, 1458.91, 400.0) cm
```

센서가 `USceneComponent`이므로 변경된 Actor Transform이 매 scan의
`rgl_node_rays_transform`에 반영된다.

### 5. ROS2 publisher 검증

`ros2 topic info /rgl/lidar/points -v` 결과:

```text
Type: sensor_msgs/msg/PointCloud2
Publisher count: 1
Node name: RobotecGPULidar
Reliability: BEST_EFFORT
Durability: VOLATILE
```

판정:

- RGL ROS2 publisher 생성 성공
- RViz2 설정과 호환되는 QoS 사용

### 6. 실제 PointCloud2 수신

`ros2 topic echo --once`로 메시지 한 건을 수신했다.

```text
frame_id: lidar
height: 1
width: 51262
point_step: 16
row_step: 820192
is_dense: true
fields: x, y, z, intensity
```

`width`는 64,800개 입력 ray 중 range와 Scene geometry 조건을 만족해
실제 hit로 compact된 point 수다. `row_step`도 `51,262 × 16 = 820,192 bytes`로
point count 및 format과 일치한다.

### 7. RViz2 연결 검증

RViz2는 `Config/RGLLidar.rviz`로 실행했다. ROS2 endpoint 검사에서 다음 subscriber가
확인됐다.

```text
Subscription count: 1
Node name: rviz
Reliability: BEST_EFFORT
Durability: VOLATILE
```

이는 RViz2가 해당 PointCloud2 topic을 실제 구독하고 있으며 QoS도 호환됨을 의미한다.

## 재현 절차

### 1. Unreal Publisher 실행

```bat
cd /d C:\Users\user\Desktop\GP
Scripts\Run-RGLLidarDemo.cmd
```

에디터에서 `/Game/TESTLEVEL_Merged`가 열리면 Simulate 또는 PIE를 시작한다.

### 2. 센서 로그 확인

Output Log에서 다음 문자열로 검색한다.

```text
LogRGLUnreal
LogRGLScene
LogRGLidarSensor
```

확인 항목:

- ROS2 확장판 DLL 경로
- RGL Scene failed count가 0인지
- ray count가 64,800인지
- topic과 frame ID가 올바른지
- `rgl_graph_run` 오류가 없는지

### 3. ROS2 메시지 확인

```bat
Scripts\Check-RGLLidarTopic.cmd
```

확인 항목:

- Publisher count가 1 이상인지
- type이 `sensor_msgs/msg/PointCloud2`인지
- `frame_id`가 `lidar`인지
- width가 0보다 큰지
- `x`, `y`, `z`, `intensity` field가 존재하는지

### 4. RViz2 실행

```bat
Scripts\Run-RGLLidarRViz.cmd
```

확인 항목:

- Global Fixed Frame: `lidar`
- Topic: `/rgl/lidar/points`
- PointCloud2 status: OK
- Error panel에 TF 또는 QoS 오류가 없는지
- 센서 주변의 바닥, 건물 및 배치된 메시 윤곽이 point cloud로 나타나는지

## 판정 기준

| 검증 항목 | 성공 기준 | 현재 결과 |
| --- | --- | --- |
| RGL Scene | Entity 등록 실패 0 | 성공 |
| Sensor graph | 예상 ray 수로 시작 | 64,800, 성공 |
| RGL raytrace | 반복 graph 실행 오류 없음 | 성공 |
| ROS2 publisher | Publisher 1개 이상 | 1개, 성공 |
| PointCloud2 | width > 0 | 51,262, 성공 |
| Frame | `lidar` | 성공 |
| Fields | XYZ 및 intensity | 성공 |
| RViz2 연결 | subscriber 1개 이상 | 1개, 성공 |
| 최종 육안 정합성 | 레벨 형상과 point cloud 비교 | 사용자 육안 확인 대상 |

## 알려진 제약과 주의점

- 수직 360° elevation은 구면 방향을 중복 샘플링한다.
- 64,800 rays를 10 Hz로 실행하므로 단일 수평 channel보다 GPU 부하가 크다.
- 현재 반환 모드는 RGL 기본 first return이다.
- miss point는 `compact_by_field(IS_HIT)`에서 제거된다.
- PointCloud2는 센서 로컬 `lidar` frame이며 map/base_link TF는 발행하지 않는다.
- intensity는 기본값 100을 사용한다. 재질별 반사도 모델은 아직 적용하지 않았다.
- beam divergence, 거리 noise, angular noise 및 motion distortion은 아직 적용하지 않았다.
- 센서 자체에는 렌더링 형상과 Collision이 없다.
- RViz2 육안 검증 시 수직 중복 ray 때문에 동일 표면의 point density가 높아질 수 있다.

## 후속 작업 권장사항

1. 수직 범위를 `-90°~+90°`로 제한한 비중복 full-sphere preset 추가
2. 일반적인 멀티채널 LiDAR용 사용자 지정 elevation preset 추가
3. `map -> base_link -> lidar` TF 발행
4. RGL intensity/reflectivity와 Unreal Material 연계
5. beam divergence, 거리 noise 및 angular noise 설정 노출
6. 스캔 실행시간, GPU 사용률 및 10 Hz 유지 여부 계측
7. 병합 전후 point cloud 정합성과 누락 영역 비교
8. RViz2 화면 캡처와 기준 이미지 기반 회귀 검증
