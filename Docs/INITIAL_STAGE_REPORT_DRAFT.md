# RGL 기반 가상 LiDAR 초기 단계 개발 보고서 초안

| 항목 | 내용 |
| --- | --- |
| 문서 상태 | 초기 단계 초안(계속 갱신 예정) |
| 기준일 | 2026-09-27 |
| 대상 환경 | Unreal Engine 5.8 / Robotec GPU Lidar 0.21.0 / ROS 2 Jazzy / RViz2 |
| 현재 범위 | 단일 센서 및 독립 센서 그래프의 기반 기능 검증 |

## 1. 보고서 목적과 현재 단계

본 프로젝트의 최종 목적은 Unreal Engine의 가상 환경에서 여러 LiDAR 센서를
운용하면서 RGL 기반 GPU 연산의 정확성과 성능을 검증하고, 이후 센서별 ray를
통합 처리할 수 있는 최적화 구조를 마련하는 것이다.

현재는 **초기 단계**다. 환경 구성, Static Mesh의 RGL Scene 등록, 단일 센서의
PointCloud2 발행 및 RViz2 연결, 기본 sim-to-real 파라미터 구현까지 진행했다.
다중 센서 동기식 연산의 정량 성능과 데이터 정합성은 아직 측정하지 않았으므로,
본 초안에서는 해당 수치를 결과로 제시하지 않고 실험 계획과 판정 기준만 정의한다.

보고서는 다음 네 부분으로 관리한다.

1. 환경 설정
2. 레지스트리 및 LiDAR 연산 시각화
3. Sim-to-real 적용
4. 동기식 연산 성능 검증

현재 상태 표기는 다음 기준을 사용한다.

- **완료**: 구현과 재현 가능한 검증 기록이 모두 존재함
- **부분 완료**: 구현 또는 연결 검증은 완료했으나 정량·육안 검증이 남아 있음
- **계획**: 실험 방법과 판정 기준만 정의되었으며 결과는 아직 없음

## Part 1. 환경 설정

### 1.1 목표

Windows Unreal 프로세스에서 RGL CUDA raytrace를 실행하고, ROS 2
`sensor_msgs/msg/PointCloud2`를 발행하여 동일 호스트의 RViz2에서 구독 가능한
재현 환경을 구축한다.

### 1.2 구성

| 구성 요소 | 적용 내용 |
| --- | --- |
| Unreal Engine | 5.8 |
| RGL | ROS 2 extension이 포함된 0.21.0 빌드 |
| ROS 2 | Jazzy Patch 6 Windows 배포본 |
| RMW | Fast DDS 계열 런타임 |
| CUDA | 프로젝트 기준 12.8 |
| OptiX | 7.2.0 SDK 경로 사용 |
| 환경 관리 | Pixi 0.81.0 및 Jazzy overlay |
| ROS domain | 42 |

RGL core DLL만 사용하는 일반 에디터 실행에서는 ROS 2 extension을 사용할 수
없었으므로, ROS 2 extension을 포함해 별도 빌드한 RGL DLL과 Pixi/Jazzy overlay를
사용했다. Unreal과 RViz2는 동일한 ROS domain과 호환 QoS를 사용하도록 구성했다.

추가로 에디터 시작 Python hook이 기존 ROS 2 환경 배치 스크립트를 실행하고, 그
결과를 현재 Unreal 프로세스에 적용하는 bootstrap을 구현했다. 환경 설정은 기존
배치 파일을 단일 원본으로 유지하며 RGL DLL 로딩은 PIE/Game 시작까지 지연한다.
런타임을 찾지 못한 경우에는 Scene 등록을 중단하여 delay-load 예외로 에디터가
종료되지 않도록 했다. Python startup, on-demand RGL 로드 및 RViz2 연결의 최종
통합 검증 결과는 후속 실행에서 갱신한다.

### 1.3 자동화 스크립트

- `Scripts/Check-ROS2Prerequisites.ps1`: 설치 경로와 주요 런타임 확인
- `Scripts/Run-RGLLidarDemo.cmd`: ROS 2 환경에서 Unreal Editor와 시험 레벨 실행
- `Scripts/Check-RGLLidarTopic.cmd`: publisher 및 PointCloud2 한 건 확인
- `Scripts/Run-RGLLidarRViz.cmd`: 사전 설정된 RViz2 실행
- `Scripts/Run-RGLROS2SmokeTest.cmd`: 최소 RGL/ROS 2 연동 smoke test

### 1.4 검증 결과

| 검증 항목 | 결과 | 상태 |
| --- | --- | --- |
| ROS 2 talker/listener | `/chatter` 수신 확인 | 완료 |
| RViz2 및 Qt 런타임 | 실행 확인 | 완료 |
| RGL ROS 2 extension | 컴파일·링크 및 Unreal 로드 성공 | 완료 |
| CUDA raytrace → PointCloud2 | 실제 메시지 수신 | 완료 |
| RViz2 subscriber | topic 연결 확인 | 완료 |
| 독립 standalone 패키징 | OpenSSL 1.1 고정 의존성 문제 | 미완료 |

현재 환경은 개발 및 검증에는 사용할 수 있지만 완전 독립 배포본은 아니다. 최종
보고서에서는 Unreal, RGL, CUDA, OptiX, GPU, 드라이버 및 ROS 2 버전을 실행별로
함께 기록해야 한다.

## Part 2. 레지스트리 및 LiDAR 연산 시각화

### 2.1 RGL Scene 레지스트리 구현

`URGLSceneSubsystem`이 현재 World의 `UStaticMeshComponent`를 탐색하여 RGL
Mesh와 Entity로 등록한다. 동일한 Static Mesh asset은 공유 RGL Mesh를 재사용하고,
각 Component에는 개별 Entity와 World Transform을 적용한다. 런타임 Transform
변화도 Scene에 동기화하도록 구성했다.

병합된 Static Mesh는 일반 `AStaticMeshActor`/`UStaticMeshComponent` 형태이므로
등록 대상에 포함된다. Foliage, ISM 및 HISM 인스턴스는 현재 자동 등록 범위에
포함되지 않는다.

### 2.2 등록 검증

`/Game/TESTLEVEL_Merged`의 Simulate PIE 로그 기준 결과는 다음과 같다.

| 항목 | 결과 |
| --- | ---: |
| 전체 RGL Entity | 2,123 |
| 공유 RGL Mesh | 220 |
| 제외 Component | 54 |
| 전체 등록 실패 | 0 |
| 병합 Mesh asset | 10 |
| 병합 Mesh 등록 성공 | 10 |
| 병합 Mesh 등록 실패 | 0 |

이 결과는 Mesh/Entity 생성과 초기 Transform 등록의 성공을 의미한다. Material,
collision 및 병합 전후 hit 동등성 전체를 보장하는 결과는 아니다.

### 2.3 LiDAR 센서 구현

`URGLidarSensorComponent`는 형상이 없는 Actor 또는 차량/로봇 Actor에 부착할 수
있는 Scene Component다. Component Transform을 센서 pose로 사용하고 RGL 기본
Scene을 대상으로 GPU raytrace를 수행한다.

초기 시험 설정은 다음과 같다.

| 설정 | 값 |
| --- | ---: |
| 수평 해상도 | 1° |
| 수직 해상도 | 1° |
| 수평 범위 | 360° |
| 수직 범위 | 360° |
| 전체 ray 수 | 129,600 |
| 거리 범위 | 0.1–100 m |
| scan rate | 10 Hz |
| ROS 2 topic | `/rgl/lidar/points` |
| frame ID | `lidar` |

RGL graph는 ray 생성, ring/range 설정, sensor world pose 적용, raytrace, hit compact,
sensor-local 좌표 복원, PointCloud2 format 및 ROS 2 publish 순서로 구성한다.

### 2.4 ROS 2 및 RViz2 검증 결과

| 검증 항목 | 결과 | 상태 |
| --- | --- | --- |
| 입력 ray 수 | 129,600 | 완료 |
| 수평 단일 채널 hit | 306 points | 완료 |
| 수평·수직 360° hit | 51,262 points | 완료 |
| PointCloud2 fields | `x`, `y`, `z`, `intensity` | 완료 |
| PointCloud2 byte 정합성 | `51,262 × 16 = 820,192` | 완료 |
| Publisher | `/RobotecGPULidar`, 1개 | 완료 |
| RViz2 subscriber | 1개, Best Effort | 완료 |
| 최종 형상 육안 정합성 | 사용자 확인 및 캡처 축적 필요 | 부분 완료 |

ROS 2 CLI를 통해 실제 메시지가 수신되고 RViz2 subscriber가 연결되는 것까지
확인했다. 최종 보고서에는 Unreal viewport와 RViz2 point cloud를 동일 시점에
캡처하여 바닥, 건물, 병합 Mesh 윤곽의 대응을 시각 자료로 추가한다.

## Part 3. Sim-to-real 적용

### 3.1 목적

이상적인 ray와 실제 LiDAR 계측 사이의 각도 오차, 거리 오차, beam footprint 및
반사 강도 차이를 RGL native graph 내부에서 모사한다. 현재 구현은 센서 특성 모델의
기반 단계이며 특정 상용 센서에 대한 calibration 완료를 의미하지 않는다.

### 3.2 RGL API 기반 구현

CPU에서 PointCloud를 임의 변형하지 않고 다음 RGL API를 graph에 직접 연결했다.

| 특성 | RGL API |
| --- | --- |
| 수평·수직 각도 Gaussian noise | `rgl_node_gaussian_noise_angular_ray` |
| 거리 Gaussian noise | `rgl_node_gaussian_noise_distance` |
| Beam divergence | `rgl_node_raytrace_configure_beam_divergence` |
| 기본 intensity | `rgl_node_raytrace_configure_default_intensity` |
| Reflectivity 계수 | `rgl_node_raytrace_configure_reflectivity_alpha` |

처리 순서는 다음과 같다.

```text
ray 생성
  -> 수평/수직 각도 noise
  -> sensor world pose
  -> raytrace(beam divergence, intensity, reflectivity)
  -> hit compact
  -> 거리 noise
  -> sensor-local 좌표 변환
  -> PointCloud2/ROS 2 publish
```

### 3.3 현재 기본 파라미터

| 파라미터 | 기본값 |
| --- | ---: |
| Noise 활성화 | `true` |
| 수평 각도 표준편차 | 0.10° |
| 수직 각도 표준편차 | 0.10° |
| 거리 noise base 표준편차 | 0.03 m |
| 거리별 표준편차 증가 | 0.002 m/m |
| 수평 beam divergence | 0.5° |
| 수직 beam divergence | 0.5° |
| Return mode | First + Last |
| 기본 intensity | 100.0 |
| Reflectivity alpha | 0.1 |

모든 값은 Unreal Details와 Blueprint에서 조정할 수 있다. Noise 비활성화 시 각도와
거리 noise의 mean/stddev는 0으로 전달한다. Beam divergence와 intensity는 noise와
독립적으로 유지된다.

### 3.4 현재 검증 수준

| 검증 항목 | 결과 | 상태 |
| --- | --- | --- |
| RGL API 및 graph 연결 | 구현 완료 | 완료 |
| Unreal Header Tool 처리 | 성공 | 완료 |
| Win64 Development 전체 빌드 | 성공 | 완료 |
| 시작 로그의 설정값 출력 | 구현 완료 | 완료 |
| Noise on/off RViz2 A/B 비교 | 측정 및 캡처 필요 | 미검증 |
| 거리별 오차 통계 | 기준 표적 실험 필요 | 미검증 |
| Beam divergence 경계 효과 | 가는 표적/경계 실험 필요 | 미검증 |
| 실제 센서 데이터 calibration | rosbag 또는 실측 데이터 필요 | 미검증 |

따라서 현재 결론은 **RGL 기반 sim-to-real 기능 구현 및 빌드 검증 완료**이며,
물리적 정확도 검증은 아직 완료되지 않았다.

### 3.5 후속 검증 방법

1. 5 m, 20 m, 50 m에 평면 표적을 배치한다.
2. 동일 pose에서 noise off/on PointCloud2를 각각 기록한다.
3. 표적 평면에 대한 거리 bias, 표준편차와 outlier 비율을 계산한다.
4. 가는 기둥과 물체 경계를 사용하여 divergence 변화에 따른 return을 비교한다.
5. RViz2 `Intensity` transformer와 ROS 2 field 통계로 intensity 반영을 확인한다.
6. 실제 센서 rosbag 또는 정적 실측 결과와 비교하여 파라미터를 보정한다.

## Part 4. 동기식 연산 성능 검증 계획

### 4.1 범위와 현재 상태

본 파트는 아직 **계획 단계**다. 센서 컴포넌트를 부착한 Actor 수를 점진적으로
늘리면서 각 센서가 동일한 frame/tick 경계에서 RGL graph를 실행하는 초기 독립
그래프 방식을 측정한다. 이 결과는 이후 통합 ray 처리 방식과 비교하기 위한 baseline이
된다.

### 4.2 핵심 질문

1. 센서 수 증가에 따라 Game Thread와 GPU/RGL 연산 시간이 어떻게 증가하는가?
2. 목표 scan rate와 Unreal frame budget을 어느 센서 수까지 유지할 수 있는가?
3. 동기식 실행 중 센서별 point count, timestamp, frame ID 및 좌표가 유지되는가?
4. 결과 대기 또는 CPU-GPU 동기화가 병목이 되는 시점은 언제인가?
5. Noise와 beam divergence 활성화가 처리시간에 미치는 추가 비용은 얼마인가?

### 4.3 고정 조건

성능 비교에서 다음 항목을 고정한다.

- Level 및 RGL Scene Entity 수
- 센서 pose 배열
- 센서별 ray 수와 range
- scan rate
- RGL return mode
- Noise/divergence profile
- ROS 2 publish 여부
- 해상도, RHI와 그래픽 설정
- GPU/CPU clock 및 전원 설정
- Unreal, RGL, CUDA, OptiX와 드라이버 버전

### 4.4 센서 수 증가 시나리오

우선 `1, 2, 4, 8, 16`개 센서로 측정하고, frame budget이 허용되면 `32`개까지
확장한다. 각 조건은 warm-up 이후 동일 시간 동안 최소 3회 반복한다. 모든 센서에는
동일한 `URGLidarSensorComponent` 설정을 적용하되 topic과 frame ID는 센서별로
구분한다.

권장 실행 단계:

1. Level 로드 후 RGL Scene 등록 완료 대기
2. 10초 warm-up
3. 30–60초 Unreal Insights trace 기록
4. 같은 구간의 센서별 ROS 2 메타데이터 및 point count 기록
5. 조건별 3회 이상 반복
6. median, p95, p99와 최대값 산출

### 4.5 Unreal Insights 측정 항목

| 영역 | 측정값 |
| --- | --- |
| Frame | Game Frame, Game Thread, Render Thread, RHI Thread |
| Sensor | 전체 scan 호출 시간, 센서별 `RunScan` 시간, graph 실행 호출 시간 |
| RGL/GPU | raytrace 구간, GPU 작업 시간, CPU-GPU wait/동기화 시간 |
| ROS 2 | format/publish 호출 시간, publish rate, 누락 또는 지연 |
| Memory | CPU/GPU memory 사용량, sensor 수 증가분 |

정확한 분석을 위해 `StartSensor`, `RunScan`, pose update, `rgl_graph_run`, 결과
확인 및 publish 경계에 Unreal trace scope/counter를 추가한다. RGL graph 실행이
비동기 API인 점을 고려하여 단순 CPU 함수 시간과 실제 GPU 완료 시간을 구분한다.

### 4.6 데이터 정합성 검증

성능만 좋아지고 결과가 섞이거나 누락되는 경우를 방지하기 위해 각 실행에서 다음을
함께 기록한다.

- 센서 ID, topic, frame ID
- scan sequence와 timestamp
- 입력 ray 수와 출력 point 수
- 유효 hit 수와 non-finite point 수
- 좌표 bounding box 및 거리 min/max/mean
- intensity min/max/mean
- 기준 pose에서 선택한 ray/표적의 거리 오차
- 예상 publish 횟수 대비 실제 수신 횟수

센서별 topic을 동시에 기록하고, 동일 실행 ID를 Unreal Insights trace와 ROS 2 기록에
부여한다. 정합성 기준은 다음과 같이 시작하되 baseline 측정 후 수치 한계를 확정한다.

- frame ID/topic 혼선 0건
- non-finite 또는 손상된 point 0건
- scan 누락 0건 또는 사전에 정의한 허용률 이하
- 고정 입력에서 기준 표적의 좌표·거리 오차가 정한 tolerance 이내
- 반복 실행의 point count 변화가 noise 설정으로 설명 가능한 범위 이내

### 4.7 A/B 실험 구성

| 실험 | 목적 |
| --- | --- |
| A: Noise/divergence off | 순수 raytrace baseline |
| B: Noise/divergence on | sim-to-real 기능의 추가 비용 측정 |
| C: ROS 2 publish off | 연산 자체와 publish 비용 분리 |
| D: ROS 2 publish on | 실제 운용 경로 측정 |

초기 독립 graph 결과가 확보된 뒤, 동일 조건으로 통합 ray 처리 구조를 측정하여
센서 수별 속도 향상률과 동기화 대기 감소량을 비교한다.

### 4.8 결과 기록 표

아래 표는 측정 후 채운다. 현재 초안에는 추정값을 입력하지 않는다.

| 센서 수 | 총 ray/scan | Game Thread median/p95 | GPU/RGL median/p95 | 동기화 wait | 실효 scan rate | 누락률 | 정합성 판정 |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 1 | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| 2 | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| 4 | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| 8 | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| 16 | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| 32 | TBD | TBD | TBD | TBD | TBD | TBD | TBD |

### 4.9 완료 조건

다음 조건을 충족하면 Part 4의 초기 baseline 검증을 완료한 것으로 판정한다.

1. 센서 수별 Unreal Insights trace와 동일 실행의 데이터 기록이 존재한다.
2. CPU 함수 시간, GPU 실행 시간 및 동기화 대기시간이 분리되어 있다.
3. median뿐 아니라 p95/p99 및 반복 편차가 제시된다.
4. 성능 저하가 시작되는 센서 수와 원인이 식별된다.
5. 센서별 topic/frame/timestamp/point data 정합성 판정이 포함된다.
6. Sim-to-real on/off와 ROS 2 publish on/off 비용이 분리된다.

## 5. 초기 단계 종합 상태

| 파트 | 현재 상태 | 다음 핵심 산출물 |
| --- | --- | --- |
| 환경 설정 | 완료(standalone 패키징 제외) | 버전 고정표 및 재현 로그 |
| 레지스트리 및 시각화 | 부분 완료 | viewport/RViz2 대응 캡처와 병합 전후 정합성 |
| Sim-to-real | 부분 완료 | 거리별 통계, divergence 및 intensity A/B 결과 |
| 동기식 성능 검증 | 계획 | 센서 수별 Insights trace와 정합성 표 |

본 문서는 초기 단계의 근거와 후속 측정 틀을 고정하기 위한 초안이다. 이후 보고서
갱신 시 구현 완료와 검증 완료를 구분하고, 측정하지 않은 수치를 추정값으로 채우지
않는다.

