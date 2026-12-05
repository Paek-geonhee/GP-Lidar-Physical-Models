# RGL 다중 LiDAR 연구 프로젝트 로드맵

## release 유지 범위

센서별 Noise와 단일 EC의 회귀, 원본 토픽과 동적 메시 이동 후 판정을 유지한다. 아래의 단계와 비교군은 연구 브랜치의 이력이다. 릴리스 사용법은 [실행 안내](../README.md)에 기록한다.

전체 빔 CPU의 선행 중심 교차 생략은 FIRST/LAST의 물리 정답과 배치당 실제 확인 제출, 기존 토픽과 수명 회귀를 먼저 통과한 후 10센서 세 seed에서 판정한다. Native 각도 노이즈가 필요한 조건은 별도로 검증한다. [교차 측정 조건](EXPERIMENT_PROTOCOL.md#2026-11-24-전체-빔-선행-중심-교차-생략)

가시 후보 탐색 이후 단계의 개선은 빠른 LAST를 기준으로 검증한다. 교차 결과 메타데이터의 소유권을 바꿀 때에는 경로 보존, 단계별 통합 제출, 원본 수신과 함께 복원 자체의 절감이 10센서 전체 지연·누락에서도 재현되는지 확인한다. [메타데이터 복원 교차 기준](PhysicalModels/divergence/stage-records/DVG-QUERY-PATH-MOVE.md)

발행 분리 이후에는 마스크 17의 후속 회귀에서 수확 완료·인계 시 계산 busy 해제·발행 완료를 분리한다. 앞 배치의 발행 중 실제 수락과 계산 중 드롭을 확인하고 완료율, 원본 수신, 단계별 통합 제출을 함께 판정한다. 구간별 계측 기준 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/PUBLICATION_WORKER_HANDOFF_2026-11-22.md`)

전체 빔 CPU 참조·CPU Noise 3종·통합 발행의 StreetCanyon 10센서 후속 비교에서는 스냅샷＋발행 버퍼(`-RGLBufferReuse=17`)를 기준 조합으로 명시한다. 소스·하네스 기본값 0과 구분하고, 이후 변경은 원본 토픽·단계별 실제 제출·예정 슬롯 대비 완료율·100ms 이상 건수를 함께 비교한다. 조합 채택 근거 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/SNAPSHOT_REUSE_PAIRS_2026-11-22.md`) · 이전 단독 선별 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BUFFER_REUSE_CROSS_2026-11-22.md`)

CPU 발산·native 후처리 혼합 경로를 이후 변경할 때에는 고정 4센서의 프로필별 원본 출력, 오류 복구·종료, 10센서의 단계별 실제 제출을 회귀 조건으로 유지한다. 지연은 seed별 p95, 100ms 이상 빈도, 최대, busy-drop과 미발급을 함께 판정한다. 혼합 경로 검증 기준과 기준값 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_POST_NOISE_BATCH_2026-11-22.md`)

2026-11-22 사용자 결정에 따라 전체 빔 CPU 경로의 채택 기준을 100 ms 미만의 전체 배치 지연으로 안정화되는 방향으로 정한다. 평균 60 ms·최대 약 80 ms는 이상 목표로 추적한다. 각 seed의 p95·100 ms 이상 비율·관측 최대와 완료율을 함께 보고하며, 4센서 물리 정답·단계별 공유 제출·원본 토픽·오류 및 종료 검증을 유지한다. 이전 기준 경로 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_BATCH_OPTIMIZATION_2026-11-22.md`) · 안정화 비교 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_100MS_STABILITY_2026-11-22.md`)

작은 고정 장면 비교 후의 정확도 과제는 CPU 참조의 LAST 빔 경계 오차를 재현하고, 독립 보류 장면에서 비대칭 발산각·경사면·좁은 틈의 정답과 가시 앞면을 대조하는 것이다. 출력이 빔 안에 있는지, 그림자 경계에서 정책 정답이 유지되는지를 각각 판정한 뒤 Native 대체 범위를 정한다. 고정 장면 결과와 경계 사례 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_VISIBILITY_FOUR_SENSOR_COMPARISON_2026-11-21.md`)

기존 EllipticalCone은 레거시 비교 경로로 보존한다. 후속 시제품은 장면 전체에서 빔과 겹친 표면을 찾고 가시 영역의 FIRST/LAST 방향을 통합 RGL 교차로 확인한다. 구현 순서는 소규모 CPU 기하 정답 대조, 4센서 기능·수신, 10센서 배치 비용과 정확도 비교다. 기술 선정 및 통과 조건 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_VOLUME_SURFACE_SELECTION_2026-11-21.md`)

EllipticalCone의 우선 조건은 실제로 보이는 표면 위의 리턴이다. 다음 단계는 중심 광선이 배경을 맞히거나 아무것도 맞히지 않았을 때의 다른 엔티티 탐색이다. 알려진 얇은 표적과 보류 배치를 분리하고 FIRST/LAST별로 물리적으로 부적합한 출력 0건을 먼저 요구한다. 그 조건에서 정책 정답 표면의 추가 검출·손실, 무리턴, 10센서 10 Hz 운용 비용을 직접 Native와 비교한다. 가시 표면 검증과 남은 사례 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/ELLIPTICAL_CONE_PHYSICAL_SURFACE_2026-11-21.md`)

최종 통합 성능 목표는 CPU Angular-ray, Angular-hitpoint, Distance와 센서별 CPU 발산(FrustumMask 또는 EllipticalCone)을 함께 활성화한 상태에서, 연산 요청부터 결과 회수와 발행 완료까지 배치 평균 60 ms, 관측 최대 약 80 ms를 유지하는 것이다.

센서별 발행 경로는 최종 통합 점군을 센서별로 분할한 뒤 한 번의 RGL 발행 그래프 제출로 기존 토픽에 전달한다. 출력 동등성, 빈 점군·센서 해제·World 종료 회귀와 10센서 배치의 발행 완료 지연을 검증한다.

10센서 운영 성능은 11월 17일의 EllipticalCone all·LAST·상한 57·통합 발행을 기준으로 평가한다. VisibleSurface 후보 탐색의 국소 최적화, 후보 간 조합, 미선별 후보의 추가 교차 측정은 종료했다. 기본 VisibleSurface의 중심 miss·부분 가림 검사는 기능 회귀에 남긴다. 종료 결정과 복원 범위 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_CLOSEOUT_2026-11-21.md`)

Native 실행 개선은 GraphRunCtx 상주 워커의 오류·종료·원본 출력 회귀와 새 World 교차 측정을 기준으로 판단한다. Raytrace 요청 컨텍스트 전송은 기존 전송 경로를 기준으로 독립 평가한다. 단계와 비교 순서 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_GRAPH_START_DESIGN_2026-11-15.md`)

요청 컨텍스트 전송의 채택 기준은 실제 첫 CUDA 커널 지연과 전체 배치 지연의 개선이다. 상주 워커와 조합한 조건은 독립 측정의 판정 범위에서 제외한다. 독립 비교 근거 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_RAYTRACE_REQUEST_H2D_2026-11-15.md`)

2026-11-15 Angular-ray 전용 스레드의 성능 판정은 같은 CPU 노이즈·발산·리턴 조건에서 선계산 OFF와 제출 후 선계산을 순서 교차하여 비교한다. 요청→발행 지연과 busy-drop을 준비 완료 시점·캐시 적중 및 sequence 공백과 함께 확인한다. [기능 검증](PhysicalModels/noise/stage-records/N-AR-PREFETCH-DISPATCH-01.md)

발산 운영 소스 검증 이후에는 Native 대비 지연·누락과 중심 miss·부분 가림의 후보 coverage를 같은 입력·예산으로 개선하고, 독립 CPU 발산의 확대를 별도로 판정한다. 현재 검증 범위 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceRuntime_2026-11-14/README.md`)

메쉬 조준점의 다음 판정은 현재 측정된 Native 성능 격차와 중심 miss·부분 가림의 coverage를 줄이고, 공통 capture·Scene의 소스 통합 범위를 검증하는 것이다. 현재 근거 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/UNIFIED_AB.md`)

EllipticalCone 채택 판단의 남은 조건은 좁은 수평각의 부분 가림에서 LAST 후면 누락을 개선하고, 중심 miss·다른 장면에서 같은 보조 예산의 리턴과 지연을 재검증하는 것이다. [교차 측정과 품질 결과](PhysicalModels/divergence/stage-records/DVG-MESH-CROSS-01.md)

2026-11-08 Insights의 UE CPU scope 참여·중첩 진단은 완료했다. 추가 최적화 평가를 요청받으면 풀의 메쉬 병렬구간과 직렬 query/선택/발행 비용을 구분하고, OS 스케줄링·native 내부 스레드가 필요하면 별도 권한과 도구로 확인한다. 추적1회 결과로 성능 채택을 바꾸지 않으며 기본cacheOFF를 유지한다. 이번 진단의 완료 범위 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/RGL_THREAD_INSIGHTS_2026-11-08.md`).

2026-11-08 순서교차3쌍에서Angular cache의전체지연·busy-drop개선을확인하지못했으므로기본OFF를유지한다. 다음평가를한다면GT준비시간만이아닌Worker증가·발행시작의task/할당·정리와tail원인을분리해야한다. 이번요청의교차측정은완료했으며새최적화나추가반복을자동시작하지않는다. 현재판단 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/ANGULAR_NOISE_PREFETCH_CROSS_2026-11-08.md`).

2026-11-08 Angular-ray 선계산 후속은 기본OFF를 유지한 채 실제 부하·GPU clock/전력·프로세스별GPU와 순서 교차를 통제해 전체 지연 효과를 분리하는 것이다. 이번 두 세트의 준비 감소·중첩과 기존계약 보존은 근거로 유지하되 다른경로·센서조건·최대지연 보장으로 확대하지 않는다. 현재검증과 남은비교 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/ANGULAR_NOISE_PREFETCH_2026-11-08.md`).

Query 저장 공간 후속의 완료 조건은 측정된 238 실험 설정의 적용 범위를 확대하고, 런타임에 함께 들어 있는 선행 메쉬 단계의 검증과 커밋 경계를 해소하는 것이다. 전체 coverage·Native 대비 성능·센서 조건 확대 기준을 유지한다. 이후 발행 서비스와 메쉬 후보 구성의 지연 편차를 같은 조건으로 평가한다. 현재 측정 범위 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceStorage_2026-11-14/README.md`).

2026-11-07 FrustumMask 후속 최적화는 XYZ 마스크 `14`를 비교 기준으로 삼는다. 원 ray 키·설정 검증과 첫 Scene 시간 설정 내부를 먼저 분리하고, 동일 출력의 후보 작업·결과 매핑 개선을 최대·p95·100 ms 이상 배치 수로 평가한다. [Worker 계측과 완료용 Yield 비교](PhysicalModels/divergence/stage-records/DVG-MESH-YIELD-01.md).

2026-11-06 사용자 결정에 따라 2번 메쉬 기반 조준점의 주력 경로는 FrustumMask다. 최대 지연 개선은 Worker 잔차·GT 잠금 계측 → Native 발행 지연 분해 → 후보 병렬 묶음 편차 감소 → RGL 매핑·FIRST 선택 간소화 순으로 평가한다. 판정은 같은 조건의 최대·p95·100 ms 이상 배치 수와 완료 주기·누락을 함께 사용한다. 재집계 및 우선순위 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_TAIL_LATENCY_2026-11-06.md`).

2번안의 출력 보존형 최적화는 불필요한 자료구조 제거 → 삼각형 조기 판정 → 후보 구성 CPU 병렬화 → 발행 대기 분리 순으로 진행한다. 단계별 A/B의 출력·계측·원본 수신을 확인한 뒤 다음 단계를 평가한다. [순차 A/B 계획](PhysicalModels/divergence/04_divergence_integrated-implementation-plan.md#dvg-mesh-opt-01--메쉬-발산-순차-ab).

2번안의 다음 판단은 평면 마스크와 타원 원뿔의 출력·전체 지연을 World 유지/재생성의 정식 반복과 동일 보조 ray 예산으로 비교하는 것이다. 보조 ray 한도 1개, grazing 조준 miss, 중심 miss·다른 entity 후보와 LAST 부분 가림을 분리해 검증한다. [DVG-MESH-CONE-01 구현과 남은 게이트](PhysicalModels/divergence/stage-records/DVG-MESH-CONE-01.md).

2026-11-03 사용자 결정: 1번 고정 링 CPU 모방안은 현재 구현·측정 결과를 비교 기준선으로 보존하고 추가 개선을 중단한다. 2번 메쉬 기반 적응형 표적 생성을 주력으로 삼아 BVH 후보 기각·clipping 비용과 중심 miss·다른 entity·삼각분할 의존성을 개선한다. 같은 조건의 후보 품질·전체 지연·처리량·drop 비교에서 진척이 없거나 coverage 보완 비용이 성능 이득을 상쇄하면, 시도와 측정 근거를 정리하고 다른 알고리즘을 재검토한다. 새 실험 범위·예산·전환 판정은 실행 전에 구체화한다. 기존 Native 비교·반복 성능·cadence·coverage 완료 기준은 유지하며 단일 반복으로 대체하지 않는다. [Divergence 우선순위와 범위](PhysicalModels/divergence/01_divergence_research-plan.md#개발-우선순위-전환--2026-11-03-계획사용자-결정).


DVG-SERVICE-TIMING 후속 완료 조건: host CPU 구간과 GPU 요청·회수/발행 native 서비스를 분리한 비용을 기준으로 후보 구성·clipping·mapping 최적화를 검토한다. 개선 후에는 원래 반복·coverage·cadence gate를 재검증하며1회 진단으로 대체하지 않는다.

2026-11-01 동일 pose4센서 후속 완료 조건: [DVG-COLOCATED-04](PhysicalModels/divergence/stage-records/DVG-COLOCATED-04.md)의 전체 RViz live·그룹별 산출물 게이트를 복구하고, 메쉬의 전경/배경 후보 coverage를 보강한 뒤 같은 FIRST/LAST 대응 조건으로 재검증한다. 이번4센서 제어 시험과 별개로10센서 확대·동적 scene·성능 비교·전체 모듈 완료 조건을 유지한다.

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

2026-10-31 점검: 초기 Scene·LiDAR component·통합 실행·ROS 2 기반은 이미 있으므로 이를 다음 신규 구현으로 다시 지정하지 않는다. [현황](PROJECT_STATUS.md)과 각 모듈 `04`·`progress.json`의 요구 범위를 대조해 다음 완료 조건을 진행한다.

1. Noise의 기존 N-01~N-06 요구와 후속 N-AR/N-HPD/N-OPT 실행 근거를 항목별로 연결한다. 이미 검증한 범위를 재구현하지 않고, GUID 저장·등록 순서 등 남은 요구와 독립 Hitpoint/Distance adapter·유효 native 기준선·특성별 API/CPU 비교의 공백을 구분한다. 최종 Noise는 사용자 요구대로 비영 native 발산·return·신호 처리와의 호환성을 검증해야 하며, 다른 두 CPU 모듈의 완성을 그 검증의 선행 조건으로 만들지 않는다. 미완료 시험을 근거 없이 통과로 바꾸지 않는다.
2. 공통 key·return/sample sidecar와 Intensity용 Noise 전 거리·입사각 전달 계약을 구체화한다. 현재 FIRST/10센서 범위를 다른 return 정책이나 전체 모듈 완료로 확장 해석하지 않는다.
3. Divergence S1의 실제 sample 계산과 Intensity S1의 입력·오류 계약을 각각 선행 조건에 따라 진행한다. 두 모듈의 CPU evaluator·adapter·기능 및 A/B 검증은 기존 단계 순서로 수행한다.

공통 3케이스×4센서→10센서 시각 gate와 정확도·성능 gate를 별도로 유지한다. CPU 최적화의 전체 지연 후속 profiling은 아래 기록 범위이며, 미완료 Noise 공통 계약·비교 조건을 대신하지 않는다. 세부 점검 근거는 2026-10-31 구현·검증 감사 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/IMPLEMENTATION_AUDIT_2026-10-31.md`)에 기록한다.

## 9. 하네스 조회 운영의 완료 조건

물리 모듈의 단계·우선순위와 별도로 원본 브랜치의 조회 도구는 다음 조건을 유지한다.

- 기존 커밋 게이트 판정을 보존하면서 검사 기록과 완료 HEAD를 로컬 뷰어에 전달한다.
- 커밋 후 문서·진척 변경은 뷰어를 다시 열지 않고 반영하며, 기록된 시험 상태를 자동 승격하지 않는다.
- 수동 갱신·훅 우회·자료 읽기 실패를 실제 검사 통과와 구분한다. 공유 ZIP의 정적 스냅샷과 원본의 Git 훅 연동 모드를 구분한다.

데이터·실행 경로는 [하네스 공유 안내](HARNESS_SHARE_GUIDE.md), 현재 구현·검증 사실은 [현황](PROJECT_STATUS.md)에 기록한다.

2026-10-30 CPU 최적화 후속: [N-OPT-HASH](PhysicalModels/noise/stage-records/N-OPT-HASH.md)와 [N-OPT-GEOMETRY](PhysicalModels/noise/stage-records/N-OPT-GEOMETRY.md)의 CPU 절감 측정을 보존한다. 다음 완료 조건은 발행 구간 세부 profiling과 전체지연 개선의 독립 검증이다. 버퍼 재사용·병렬화·고밀도 부하는 별도 범위로 정하고, 미검증 native API/independent/return 계약을 완료로 바꾸지 않는다.

## FIRST native 결합 시험 후 후속 완료 조건 (2026-10-31)

- N-NATIVE-FIRST의 동일10graph CPU/native 비교가 두 World에서 +10% 상한 및 drop 조건을 만족하도록 원인을 분리하고, 사전 고정한 후속 실험으로 검증한다. 관측 평균 감소만으로 통과 처리하지 않는다.
- native 기능을 유지한 단일 Noise 모델 전환 행렬, 운영 독립 CPU HP/Distance adapter와 return/sample provenance를 순서대로 확장한다. FIRST 음성 boundary 검사를 dual 지원 완료로 바꾸지 않는다.
- whole RViz 근거에 이어 공통 규약의 그룹별분리PNG 산출물 gate를 완료한다. 실센서 calibration/비교는 별도다.
- 현재 근거와 미완료 판정은 결합 보고서 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NOISE_NATIVE_COMPATIBILITY_2026-10-31.md`), 구현 단위는 Noise04/progress의 N-NATIVE-FIRST를 따른다.
# 2026-11-01 Divergence main 통합 순서

사용자 승인 범위는 공통 adapter 반영과 검증 진행이다. `DVG-MAIN-01`에서 main 소유 snapshot/query/selection/publish·이동 fixture를 연결하고 Editor/Game 및 공통 회귀를 먼저 확인한다. 이후 방안 1→2→3의 각 전체 테스트 session을 직렬 실행한다. 각 방안은 4센서 원본 기능·ROS 수신·live RViz 및 자원 해제 후 10센서로 확대한다. 빌드·기능 일부 통과만으로 물리 정확도·성능 또는 전체 모듈을 완료 처리하지 않는다. 실제 진행과 근거는 [stage 기록](PhysicalModels/divergence/stage-records/DVG-MAIN-01.md)을 따른다.

FIRST 기능 검증 뒤에는 경계/가는 표적의 coverage·정확도 비교, Strongest/dual의 authoritative score·정책, 독립 CPU 경로 및 World/모드 전환 수명, 그룹별 시각 산출물, 고정 예열·반복·drop/latency 성능을 별도 완료 조건으로 유지한다. GPU call 감소·정밀도 향상은 해당 비교를 통과한 뒤 판정한다.

후속 사용자 요청(2026-11-01): 다음 재시험은 방안1·2만 대상으로 하며 1번 종료·자원 해제 후2번 순서다. direct Native RGL 발산과 같은 조건의 전체 latency·처리량·drop 및 남은 기하/리턴 비교를 [DVG-RETEST-12](PhysicalModels/divergence/stage-records/DVG-RETEST-12.md)로 수행한다. 3번은 이번 재시험에서 제외한다. computer-use/RViz 없이 자동 수치 검증을 우선한다.

2026-11-01 재시험 후 후속 완료 조건: 사용자 요청으로 Noise 결합을 생략한 방안1·2 Noise OFF 비교 결과를 보고서 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_RETEST_12_2026-11-01.md`)에 연결한다. 다음 우선순위는2번의 BVH 후보 기각/삼각형 clipping 비용 축소, 중심 miss·다른entity 후보 보강, 삼각분할 의존성 완화와 Scene 세대/잠금 계약을 보존한 CPU 병렬화 검토다. 각 개선은 같은 Native 기준·정식 반복/latency·drop·실제 cadence 및 경계 coverage로 다시 검증한다. 성능·coverage 미달, 사용자 생략 Noise와 새 live/독립 CPU 검증을 완료로 바꾸지 않는다.
