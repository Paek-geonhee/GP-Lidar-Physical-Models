# 실험 및 판정 프로토콜

- 상태: [계획]
- 목적: 독립·통합 LiDAR 실행의 정확도, 특성 보존과 처리비용을 같은 조건에서 비교한다.
- 현재 결과: 이 문서는 측정값을 포함하지 않는다. 실행 ID와 원시 데이터가 없는 수치는 결과로 기록하지 않는다.

## 1. 고정 조건

각 비교군은 다음을 동일하게 유지한다.

- Unreal level과 RGL Scene entity 구성
- 센서 pose와 ray pattern
- ray 수, range, scan rate, ring ID
- Return mode
- Noise/Divergence/Intensity profile
- ROS 2 publish on/off
- RHI, 그래픽 설정, 전원·clock 상태
- Unreal, RGL, CUDA, OptiX, GPU, 드라이버와 ROS 2 식별자

센서별 topic/frame을 구분할 때에도 geometry와 입력 ray 조건은 유지한다. 장면·설정 변경은 별도 실행 ID를 발급한다.

## 2. 비교 조건

### 2.1 실행 구조

- `I`: 센서별 독립 graph
- `U`: 하나의 통합 graph
- `Z`: zero/noise identity 기준선
- `N`: 공통 RGL native 특성 기준선
- `C`: 센서별 CPU 특성 후보
- `P0`: ROS 2 publish off
- `P1`: ROS 2 publish on

최소 비교 행렬은 `I-Z`, `I-N`, `U-Z`, `U-C`, `I-N` 대 `U-C`다. 구현되지 않은 조건은 결과 표에 `미구현`으로 기록하고 성공률 계산에서 제외한다.

### 2.2 센서 수와 반복

- 센서 수: 1, 2, 4, 8, 16; frame budget이 허용될 때 32까지 확장
- warm-up: 10초
- 측정 구간: 30–60초
- 반복: 조건당 최소 3회
- 통계: min, max, mean, median, p95, p99, 표준편차

위 값은 로드맵에 정의된 계획이며 실제 실행 결과가 아니다. 실행 환경이 이를 충족하지 못하면 사유와 실제 조건을 기록한다.

## 3. 기능·정확도 측정

### 3.1 공통 기록

각 capture에 다음을 기록한다.

- 실행 ID, 조건 ID, timestamp
- 센서 ID, capture sequence, topic, frame ID
- 입력 ray 수, 출력 point 수, 유효 hit 수
- non-finite point 수
- XYZ bounding box, 거리 min/max/mean
- intensity min/max/mean
- dropped scan 수와 latency
- 기준 표적의 선택 ray 거리·좌표 오차

### 3.2 Noise

- zero-noise에서 입력 ray/hit identity와 좌표 변환을 확인한다.
- 평면 표적을 5 m, 20 m, 50 m에 배치해 거리 bias·표준편차·outlier 비율을 계산한다.
- angular-ray, angular-hitpoint, distance를 각각 단독 활성화한 조건을 유지한다.
- 고정 seed와 동일한 `SensorId + CaptureSequence + LocalRayIndex + 모델`에서 반복 결과가 일치하는지 확인한다.

### 3.3 Divergence와 return

- 가는 기둥과 표면 경계를 사용해 보조 sample 수, 후보 수, 후보 공간 분포를 기록한다.
- 하나의 hit 후처리로 숨겨진 표면을 생성하지 않는다.
- dual return에서는 같은 ray index가 여러 번 나올 수 있으므로 point index가 아니라 `RGL_FIELD_RAY_IDX_U32`와 capture metadata로 센서·ray를 복원한다.
- zero divergence와 활성 divergence의 point count·candidate 분포를 비교한다.

### 3.4 Intensity

- native/default intensity와 CPU intensity를 분리한다.
- reflectivity 입력과 기본값 조건별 `intensity` field를 기록한다.
- PointCloud 결과와 ROS 2 PointCloud2의 field 값이 동일한지 확인한다.

## 4. 성능 측정

다음 시간을 분리한다.

- Game Thread snapshot 및 ray preparation
- worker queue 대기
- graph 실행 호출
- 실제 GPU 완료 또는 terminal yield 대기
- 결과 readback
- CPU 후처리
- ROS 2 format/publish
- 전체 capture latency

`rgl_graph_run()` 호출 시간만 GPU 완료 시간으로 사용하지 않는다. Unreal Insights trace와 ROS 2 수신 기록은 동일 실행 ID로 연결한다.

기록할 결과 표:

| 센서 수 | 조건 | 총 ray/scan | Game Thread median/p95 | GPU/yield median/p95 | CPU 후처리 | publish | scan rate | 누락률 | 정합성 |
|---:|---|---:|---:|---:|---:|---:|---:|---:|---|
| TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |

## 5. 실행 명령

프로젝트 스크립트가 요구하는 환경을 사용한다.

```bat
Scripts\Run-RGLSceneTests.cmd
Scripts\Run-RGLFpsBenchmark.cmd
```

`Run-RGLSceneTests.cmd`는 현재 이름과 달리 `RGL.*` 전체 자동화 테스트와 FPS 시험을 포함하므로 실제 `-Inner.cmd`의 `Automation RunTests` 범위를 함께 보존한다. 문서 전용 변경에서는 이 명령을 자동으로 실행하지 않는다.

ROS 2 기능 확인은 다음 스크립트와 환경 문서를 따른다.

```bat
Scripts\Run-RGLLidarDemo.cmd
Scripts\Check-RGLLidarTopic.cmd
Scripts\Run-RGLLidarRViz.cmd
```

## 6. 원시 데이터 보존

실행마다 다음 구조를 사용한다.

```text
<raw-root>/<run-id>/
  manifest.json
  conditions.json
  unreal.log
  insights.utrace
  ros2/
  pointcloud/
  summary.csv
```

- run ID는 조건, 센서 수, 실행 시각을 식별하되 Actor runtime name이나 등록 순서만으로 재현성을 정의하지 않는다.
- 기존 원시 기록은 덮어쓰지 않는다.
- `manifest.json`에는 commit 또는 작업 트리 식별자, 설정 파일 해시, 하드웨어·소프트웨어 버전을 기록한다.
- 측정값이 없으면 표의 값을 `TBD`로 유지한다.

## 7. 판정 기준

- topic/frame 혼선: 0건
- 손상되거나 non-finite인 point: 0건
- scan 누락: 사전에 정한 허용률 이하; 허용률은 실행 전에 기록
- 고정 표적 좌표·거리 오차: 조건별 tolerance 이내
- 반복 실행 point count 변화: noise 및 return 조건으로 설명 가능
- 통합 경로: 독립 경로 대비 센서·ray 재분배 오류 0건
- 성능 결론: median만이 아니라 p95/p99와 반복 편차를 포함

위 기준을 충족하지 못하면 해당 조건은 [측정] 또는 [검증] 완료로 승격하지 않는다. 빌드 성공만으로 정확도·통계·성능 완료를 판정하지 않는다.

## 8. 근거와 현재 한계

근거 파일:

- `AGENTS.md`
- `Docs/PROJECT_ROADMAP.md`
- `Docs/INITIAL_STAGE_REPORT_DRAFT.md`
- `Docs/RGL_LIDAR_SENSOR_COMPONENT.md`
- `Scripts/Run-RGLSceneTests-Inner.cmd`
- `Scripts/Run-RGLFpsBenchmark-Inner.cmd`

현재 확인된 한계:

- [미측정] 이 프로토콜에 연결된 실행 ID와 원시 데이터가 없다.
- [미검증] 통합 경로에서 센서별 CPU 물리 특성 보존
- [보류] 실제 센서 rosbag 또는 실측 데이터 calibration
