# 센서 특성 모델 구현 계획

전체 빔 CPU 경로의 `-RGLBeamSkipCenter`는 native 각도 노이즈와 별도 발산 방식의 활성 광선이 없는 배치에 적용한다. Worker는 이후 후처리에 사용하는 원래 pose 배열을 스냅샷에서 유지한다. CPU 장면 탐색은 변환한 UE world cm와 반각의 타원을 사용한다. 확인 교차는 원래의 RGL world m pose와 m 거리 범위를 사용하며 실제 RGL 결과를 회수한다. 하나의 요청 배열에서 `RGL_FIELD_RAY_IDX_U32`로 원본을 복원하고, 무리턴 빔에는 가짜 교차를 추가하지 않는다. 장면 세대 검사, 공통 Native 잠금, 후처리 및 원본 ROS 2 발행은 기존 경계를 사용한다. [발산 구현 단계](PhysicalModels/divergence/04_divergence_integrated-implementation-plan.md)

명시적 dense 교차 결과의 메시 경로 소유권은 복원 시 한 번 이전할 수 있다. Worker는 제출 배열 인덱스의 범위와 중복을 검증한 후 요청이 소유하던 FString을 hit로 이동한다. 원시 결과와 선택된 리턴은 요청 배열 수명 이후에도 경로를 보유한다. 중심 요청의 빈 경로, 표적/실제 entity 구분, Scene 세대·센서·sample 키·실제 pose는 양쪽 경로에서 동일하다. [복원 경계와 검증](PhysicalModels/divergence/stage-records/DVG-QUERY-PATH-MOVE.md)

CPU 발산의 버퍼 재사용 실험에서 스냅샷이 센서별 경로·태그를 소유하고 광선에는 식별용 값만 복사할 수 있다. 중심·보조의 작업 배열과 비각도-native 그래프는 한 캡처에, 빔 표면 배열은 한 병렬 chunk에 귀속한다. 앞선 교차의 결과·키를 소유 배열에 복원한 뒤에만 같은 공간에 다음 입력을 쓴다. World의 발행 점군 배열은 직전 발행 완료 후 재사용하고 그래프 정리 시 해제한다. 버퍼 수명과 실험 조건 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BUFFER_REUSE_CROSS_2026-11-22.md`)

CPU 발산의 native 결과 노이즈는 capture의 센서별 설정을 불변 값으로 전달한다. 선택된 리턴의 실제 광선 원점을 기준으로 로컬 XYZ(m)·signed 거리(m)·고유 리턴 슬롯을 입력한다. 동일 활성 계수는 한 분기를 사용하고 전체 분기는 한 번 제출한다. 각도 Y→X 뒤 거리를 적용하며, CPU/native를 혼용해도 이 순서를 유지한다. Off·빈 입력을 우회하고 병합 결과를 행 키로 검증한 뒤 원래 리턴에 반영한다. 구현 경계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_POST_NOISE_BATCH_2026-11-22.md`)

통합 발산의 제출 관찰점은 RGL 네이티브 그래프 호출 직후에 둔다. 장면의 ns 시각, 중심·보조·발행 등 실제 호출 위치, 네이티브 반환 코드와 제출 입력의 센서 ID·capture sequence별 광선 수를 기록한다. 소유자는 Worker에 복사된 sidecar에서 읽는다. 보조 후보가 없는 센서는 해당 단계에 입력을 추가하지 않는다. 관찰을 위한 GPU 동기화는 수행하지 않는다. 통합 그래프를 센서 행마다 중복 집계하지 않고 원본 캡처와 장면 시각으로 연결한다. 진단 계약과 검증 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_100MS_STABILITY_2026-11-22.md`)

활성 MeshGuided/EllipticalCone에서 보조 조준점은 광선 방향만 결정한다. Worker는 RGL의 샘플별 실제 첫 교차·world normal·실제 제출 pose와 동일 세대 엔티티 변환의 반전 여부를 사용한다. 센서에서 본 앞면만 리턴 선택에 참여하며, 뒷면도 그 광선의 뒤쪽을 가린다. 기본 기하 XYZ는 선택한 샘플의 RGL world m 교차점을 보존한다. 중심축 호환 투영은 활성 EC에 적용하지 않는다. 선택 후 Angular-hitpoint·Distance는 기존 측정 좌표 계약을 따른다. 기하 판정 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/ELLIPTICAL_CONE_PHYSICAL_SURFACE_2026-11-21.md`)

발산 운영 기본은 공통 Native 경로다. 통합 CPU 발산을 선택하면 Game Thread에서 센서별 beam·return·pose, World 캡처 키, Scene 세대와 메쉬 스냅샷을 획득해 Worker에 전달한다. Scene 갱신·Native graph 수명·발행 완료는 프로세스 공통 잠금으로 직렬화한다. 출력은 원래 센서와 광선을 복원한 실제 교차 리턴이다. [운영 계약 및 검증](PhysicalModels/divergence/stage-records/DVG-RUNTIME-01.md)

통합 센서별 발행은 Worker가 교차 결과 회수와 후처리를 완료한 뒤, 캡처에 저장된 전역 광선 인덱스와 센서의 대응으로 최종 점군을 한 번 순회해 센서별 입력을 모두 준비한다. 점이 있는 센서의 포맷·ROS 2 발행 노드는 하나의 그래프에 연결해 한 번 제출하고 완료를 확인한다. 공통 완료 노드는 padding 필드로 점 개수만 집계한다. 센서별 좌표계·로컬 ray index·토픽·QoS와 캡처 시각을 보존한다. 분기 연결은 공통 Native 잠금 안에서 갱신하며, 센서 해제와 World 종료 때는 진행 중인 캡처가 끝난 뒤 그래프를 정리한다.

## 2026-11-21 VisibleSurface 후보 탐색 재사용 [구현]

빔 묶음의 프러스텀 마스크·후보 참조는 해당 캡처의 작업 로컬에 둔다. 각 빔의 위치와 전각·거리 한계는 기존 Angular-ray 적용 후 원본 pose에서 계산한다. 재조준용 표면 노드 인덱스는 LOD0 SurfaceGroups와 동일 세대의 불변 데이터다. 엔티티 transform은 현재 스냅샷에서 매번 적용하며 Worker의 UObject 접근을 추가하지 않는다. [데이터 수명·대체 경로](PhysicalModels/divergence/stage-records/DVG-MESH-SEARCH-REUSE-01.md)

## 2026-11-21 VisibleSurface 거리 경계와 블로커 계수 [구현·검증]

거리 기각에 쓰는 메시의 최단 삼각형 높이는 불변 메시 데이터에 저장한다. Worker는 캡처의 엔티티 변환으로 적용 가능 여부를 검사하고, 광선 원점과 메시 로컬 경계에서 거리 범위를 계산한다. 블로커 투영 계수는 동일 월드 또는 로컬 광선 검사 안에서 재사용한다. 배치의 `distance_rejected_nodes`는 기각한 경계 수, `prepared_blocker_rays`는 계수 재사용 경로에 진입한 블로커 검사 수다. 원시 배치 집계에서 센서별 반복 행은 한 번만 읽는다. [정확도 조건과 계측 범위](PhysicalModels/divergence/stage-records/DVG-MESH-BOUNDS-BLOCKER-01.md)

## 2026-11-20 VisibleSurface 후속 계측 [구현·검증]

후보 단계의 별도 계측은 기존 `VisibilityMs` 안의 `BlockerMs`와 `ReaimMs` 및 재조준 방문 수를 Worker 묶음에서 수집한다. `MeshParallelWallMs`는 dispatch→join, `MeshMergeMs`는 조립 시작→요청·계측 병합 완료다. 병렬 작업 누적은 센서별 행에 공통으로 기록되므로 집계는 배치 한 번만 읽는다. 실험용 표면 ID 범위는 실제 캡처의 불변 메시 스냅샷에서 준비한다. 세부 계측과 검증 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_CANDIDATE_COST_2026-11-21.md`)

기존 capture 소유권·공통 Scene 잠금·광선 provenance와 단계별 통합 제출을 유지한다. 내부 `FMeshGuidedProfile`의 가림 시간·검사/차폐/불확실 건수를 capture timing과 CSV로 연결했다. entity BVH 구축은 capture 단위 경과, 병렬 묶음은 실행 시간 합·최대와 dispatch부터 callback 시작까지 최대 지연을 기록한다. 이 시작 지연에는 앞선 묶음 실행과 스케줄링이 포함되며 순수 OS queue wait로 해석하지 않는다. 병렬 시간 합과 배치 벽시계를 구분한다. 누적 profile은 묶음 종료 후 Worker가 병합하며 UObject 접근이나 작업 중 Scene 갱신을 추가하지 않는다. 캡처 공통 `SceneStampNanoseconds`와 `PublicationSubmissions`로 원본 수신과 발행 회계를 연결한다. 실행 및 원본 출력 검증 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_2026-11-20.md`)

## 2026-11-01 발산 서비스 계측 계약

`FRGLCaptureTiming`의 QueryGpuSpanMs는 graph_run 직전부터 마지막 결과 field 회수 완료, QueryCpuMs는 그 밖 query 경과다. Probe/SupplementalGpuSpanMs는 중심/추가 query 누계다. PublishGpuSpanMs는 발행 graph 실행 직전~native completion이며 ROS/native CPU도 포함하는 발행 서비스다. PublishCpuMs는 나머지 발행 경과다. 상세 계측 ON일 때 기록하며 ms·host monotonic clock·동일 capture key를 사용한다. 순수 kernel/OS thread CPU 사용 시간으로 해석하지 않고 Scene/Worker/좌표 계약을 바꾸지 않는다. [범위와 한계](PhysicalModels/divergence/stage-records/DVG-SERVICE-TIMING.md).

FrustumMask 상세 계측에서는 첫 Scene 시간 설정, 원 ray·설정 검증, 중심 요청 생성, 중심 hit 인덱스, 선택 결과 배열 복사, 발행 전 재잠금 대기를 Worker 잔차의 별도 ms 필드로 기록한다. 발행 완료용 Yield의 입력 필드와 ROS 메시지용 포맷 필드는 독립이다. [계측과 발행 완료 비교](PhysicalModels/divergence/stage-records/DVG-MESH-YIELD-01.md).

- 상태: [계획]
- 목적: 통합 RGL raytrace에서 센서별 Noise, Divergence, Intensity 특성을 보존하기 위한 데이터·좌표·스레드 계약을 고정한다.
- 범위: Noise의 angular-ray·angular-hitpoint·distance, Divergence sample/candidate, Intensity 평가와 독립·통합 실행 연결
- 비범위: CUDA kernel, RGL fork, 새로운 native DLL, 실제 센서 calibration

현재 구현과 계획을 구분한다. native 통합 경로는 센서별 ray pattern·pose·range를 결합하지만 물리 특성 파라미터는 subsystem 전역 설정을 사용한다. 2026-10-25 Angular-ray CPU adapter만 실제 경로에 연결했다. 아래 전체 물리 계약의 구현 완료를 뜻하지 않는다.

## 2026-10-25 Angular-ray 운영 계약의 구현 범위

`URGLSensorManagerSubsystem`은 센서 초기화 전 준비되는 UWorldSubsystem이다. GT에서 관리ID(단조 증가, 해제 후 재사용 없음), 약한 센서 참조, FGuid와 capture 이력을 연결한다. 최초 sequence는0이며 요청마다 busy 판정 전에 소비한다. 같은 등록의 Stop/Start·경로 전환·예열은 ID/번호를 유지하고 World 종료 때 정리한다. FGuid는 구성 시 생성하고 저장하며 일반 복제는 새 GUID, PIE 복제는 기존 GUID, 중복 등록 GUID는 오류다. `FRGLCaptureContext`는 GUID128bit·ExperimentSeed·sequence·요청 시각·WorldID를 값으로 전달한다. Replay 시험은 저장 키를 사용하고 실운영 번호를 되감지 않는다.

`FRGLRuntimeRays`가 개별/통합 CPU의 동일 입력 경계를 소유한다. local UE pose(cm)에 Noise(내부 origin m)를 적용한 뒤 body transform을 적용하고 RGL float world pose(m)로 한 번 변환한다. native angular node는 CPU 선택 시 연결하지 않는다. 플래그 `bUseAngularRayPreprocessor=false` 기본값은 native 유지이며 모델 활성값과 분리한다. 통합 전체 noise 비활성도 CPU 경로에서 보존한다. Angular-hitpoint/Distance CPU 및 일반 FeaturePath 전체는 미구현이다.

공유 native graph 실행·Scene rebuild/update/register/unregister·해제는 `RGLNativeMutex()`의 process-global 잠금을 사용한다. 모드/설정 변경·종료 때 pending을 lock 밖에서 drain한 뒤 수정/파괴한다. Worker는 GT가 복사한 pose/settings/context/배열과 native graph 상태만 사용한다. compact 결과는 ray_idx로 센서/local ray에 복원한다. PerSensor publisher는 센서 설정 FrameId와 local XYZ/distance/ray_idx를 보존하며 SingleTopic은 map/world XYZ와 global ray_idx다. publish payload는 XYZ/intensity/distance/ray_idx의24bytes다.

CPU Angular-ray+비영 native Distance는 native 원점 의미를 보존하는 adapter가 없어 명시적 거부한다. 다른 효과를 조용히 비활성화하지 않는다. 기존 native 기본값 자체는 바꾸지 않는다. 진단 field yield는 선택 기능으로 성능 시험에서 꺼진다. 아래의 계획 표기는 전체 모델 계약에 대한 것이며 이 부분 범위의 구현 증거는 [N-AR-02](PhysicalModels/noise/stage-records/N-AR-02.md)에 있다.

## 1. 공통 데이터 계약

### 1.1 Ray

현재 소스의 `FRGLPhysicalRay`를 CPU 전처리 경계의 기준 타입으로 사용한다.

| 필드 | 단위·좌표 | 소유권 |
|---|---|---|
| `OriginSensorLocal` | 센서 local UE 좌표, 외부 snapshot은 cm; Noise 내부 계산 값은 m (§2.1) | capture snapshot 값 |
| `DirectionSensorLocal` | 센서 local 단위 방향 | capture snapshot 값 |
| `MinimumRangeMeters`, `MaximumRangeMeters` | m | 센서 설정의 복사본 |
| `SensorId` | World 관리자 서브시스템이 발급하는 실행 중 관리용 ID | capture 불변 메타데이터 |
| `[계획] StableSensorId` | 최초 구성 때 자동 생성·저장한 GUID(FGuid, 128비트); 관리용 ID와 연결하며 난수 재현에 사용 | Game Thread에서 capture snapshot으로 복사; 현재 참조 타입의 새 필드 구현 전 |
| `LocalRayIndex` | 센서 내부 원래 ray index | capture 불변 메타데이터 |
| `CaptureSequence` | 센서별 유효 capture 요청마다 증가하는 식별자; busy-drop도 번호 소비 [계획] | 요청 시 고정하고 해당 capture의 ray/hit·누락 기록에 보존 |
| `DivergenceSampleIndex` | 원래 ray는 0, 보조 sample은 고유 index | sample 메타데이터 |

### 1.2 Hit

현재 소스의 `FRGLPhysicalHit`를 hitpoint 후처리와 Intensity 입력의 기준 타입으로 사용한다. `PositionSensorLocal`, `DistanceMeters`, `DirectionSensorLocal`, `SensorId`, `LocalRayIndex`, `CaptureSequence`, `DivergenceSampleIndex`는 함께 갱신·보존한다.

[계획] ray/hit snapshot과 capture sidecar에 고정 실험 키 `StableSensorId`도 함께 전달하고, compact·후처리 뒤에도 관리용 `SensorId`와의 대응을 보존하도록 확장한다.

거리 보정 후 `DistanceMeters`와 `PositionSensorLocal`은 Distance 직전 방향을 보정축으로 같은 오차를 반영해야 한다. **[계획: 2026-10-24 사용자 결정, 구현 전] RGL처럼 보정 거리의 음수도 그대로 저장한다.** 음수만으로 return을 제거하거나 hit 상태를 바꾸지 않으며 norm으로 거리 필드를 재계산해 부호를 없애지 않는다. hit가 아닌 입력 항목은 물리 후처리 대상에서 제외한다.

[계획: 설계 결정 확정, 구현 전] 공용 snapshot의 위치·원점은 UE cm 표현을 유지하며, CPU Noise 내부에서는 위치·원점·거리를 모두 m로 계산하고 위치 결과를 cm로 되돌려 저장한다. Distance 후에는 signed 거리를 보존하므로 외부 snapshot의 불변식은 `abs(DistanceMeters)=norm(PositionSensorLocal-OriginSensorLocal)*0.01`과 `DistanceMeters=dot(PositionSensorLocal-OriginSensorLocal,u_before_distance)*0.01`이다. 보정 전의 정상 비음수 입력에서는 거리와 norm이 일치한다.

**[추가·수정 — 2026-10-24 ReturnOccurrence A 방식, 구현 전]** ReturnOccurrence는 capture에 고정한 리턴 정책의 출력 슬롯(0부터 시작)이다. FIRST+LAST는 FIRST=0/LAST=1이며 single LAST는 슬롯 0이므로 ReturnMode·ReturnType도 함께 보존한다. native는 RGL_FIELD_RETURN_TYPE_U8와 capture 정책으로 슬롯을 복원하고 CPU 후보 선택은 동일 역할/슬롯을 부여한다. compact 배열 순번·거리순·보정 거리 부호로 재번호하지 않는다. 누락 슬롯을 당기지 않으며 같은 후보를 가리키는 다른 역할도 별도 출력 슬롯과 Distance 난수 키를 유지한다. UNKNOWN/type 불일치 등 모호성은 기록하며 임의 순서로 대체하지 않는다. field/sidecar 확장은 main, 후보 선택·동률/중복 규칙은 담당 모듈 handoff의 남은 과제다. 근거·정책 표·미실행 회귀는 [Noise 구현 계획 §3.4](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#34-returnoccurrence의-정책-출력-슬롯--a-방식-계획-설계-결정-확정-구현-전)를 따른다.

**[추가·수정 — 2026-10-24 반복 seed 운용 확정, 구현 전]** CPU Noise capture context에 별도 값 ExperimentSeed를 추가한다. 반복별 서로 다른 고정 seed 목록을 사용하고 동일 seed 재생은 별도 검사한다. CaptureKey/RayKey/ReturnKey의 식별 의미는 유지하며 NoiseKey=Hash(ExperimentSeed, RayKey, ModelTag), DistanceKey=Hash(ExperimentSeed, ReturnKey, distance)로 seed를 반영한다. 전체 GUID·sequence·정책 슬롯과 함께 GT에서 고정해 Worker에 값으로 전달하고 raw 조건에 보존한다. runtime 필드·직렬화/hash는 미구현이며 같은 World sequence/저장 GUID의 수명 규칙은 바꾸지 않는다. native seed 제어를 가정하지 않는다. [실험 프로토콜 §7.5](EXPERIMENT_PROTOCOL.md#75-반복별-고정-cpu-seed와-별도-재현성-검사-계획-설계-결정-확정-미실행)를 따른다.

### 1.3 UObject와 worker 경계

- [구현] UObject 조회, 설정 읽기, component pose snapshot은 Game Thread에서 수행한다.
- [계획] worker에는 값과 배열의 복사본만 전달한다. worker가 UObject를 직접 조회하지 않는다.
- [구현] 독립 비동기 실행은 pending 작업 하나만 허용하며 새 요청은 DropNewest로 버린다.
- [주의] 기본 Scene은 process-global이므로 센서별 lock만으로 Scene 갱신·실행·해제의 순서가 보장된다고 가정하지 않는다.
- [계획] graph 변경·파괴, 센서 해제, World 종료 전에 pending 작업을 정리하고 Scene 수명을 확인한다.

### 1.4 센서 관리자와 ID 발급 [계획: 설계 결정 확정, 구현 전]

2026-10-24 사용자 결정:

- 센서 관리자는 `UWorldSubsystem`으로 설계하고 World별로 생성·초기화한다. 센서 초기화 전에 해당 World의 관리자를 준비하며, 각 센서는 초기화 과정에서 자신의 World 관리자에게 ID를 요청한다.
- 관리자는 요청 센서가 정상인지 확인한 뒤 ID를 부여하고 센서 ID와 `TWeakObjectPtr<URGLidarSensorComponent>`의 대응을 보관하여 **해당 World 안에서 전역 관리**한다. 다른 World·PIE 인스턴스의 센서를 같은 registry에 섞지 않는다. 약한 참조는 센서 UObject의 생존을 강제로 연장하는 소유권이 아니다.
- ID는 신규 등록마다 단조 증가하도록 발급한다. 동일하게 등록된 센서가 다시 요청하면 기존 ID를 반환하며 중복 등록하지 않는다. 센서 해제·파괴로 registry에서 제거된 ID는 해당 World 수명 동안 재사용하지 않는다. 해제 후 다시 등록하는 센서는 신규 등록으로 처리한다. World가 새로 생성되면 별도 발급 상태를 사용하며 이전 World의 센서 정체성을 ID 숫자만으로 추정하지 않는다.
- registry와 ID 발급 상태의 수명은 World에 종속된다. World 종료 시 관련 pending 작업·snapshot 수명을 정리하고 registry를 해제한다. 서로 다른 World의 ID를 process-global 식별자로 취급하지 않으며, World를 넘는 기록에는 소속 World/실행 맥락을 함께 둔다. process-global RGL Scene의 실행·갱신·해제 직렬화는 별도 공통 계약으로 보장한다.
- 등록·조회 시 센서 유효성을 확인하는 작업은 Game Thread에서 수행하고, Worker에는 capture에 고정한 ID와 값·배열만 전달한다. Worker가 관리자 registry의 센서 UObject를 직접 조회하지 않는다.
- 공통 센서 등록·ID 관리 기능으로 설계하며, 해당 기능과 기존 통합 실행 subsystem 사이의 연결은 main 소유 공통 구현으로 진행한다. 이 결정만으로 새 클래스·API가 구현되었다고 간주하지 않는다.

반복 실험의 센서 식별은 다음 A 방식으로 확정했다(2026-10-24 사용자 결정, 구현 전).

- 센서 설정에 고정 실험 키를 저장한다. 기존 난수 계약의 `StableSensorId`는 이 키를 뜻하며, World 관리자가 자동 발급하는 실행 중 `SensorId`와 구분한다.
- 관리자는 센서 초기화·등록 시 저장된 실험 키를 읽어 `SensorId ↔ StableSensorId ↔ 약한 센서 참조`를 연결한다. World나 API/CPU 조건이 바뀌어 관리용 ID가 달라져도 같은 실험 센서에는 같은 실험 키를 사용한다.
- 난수 생성에는 관리용 ID·Actor 런타임 이름·등록 순서 대신 고정 실험 키를 사용한다. Worker에는 두 식별자와 capture 값을 복사하며, 실행 중 결과 귀속과 실험 재현의 역할을 혼동하지 않는다.
- 키 누락·중복과 센서 복제에 따른 충돌을 검사한다. 키는 최초 구성 때 자동 생성·저장하는 GUID(FGuid)로 결정했다(§1.4.1). 구체 생성/저장 callback·복제/동적 생성 센서의 키 처리와 상세 오류 정책은 후속 설계로 확정한다. 현재 `FRGLPhysicalRay`/`FRGLPhysicalHit`에는 관리용 `SensorId`만 선언되어 있으므로 실험 키 전달 필드와 seed adapter의 확장은 구현 과제다.
- 실행별 기록에는 관리 ID와 실험 키의 대응을 보존한다. 반복 실험은 같은 World의 실행 중 경로 전환과 매 조건 World 재생성·예열을 모두 사용하도록 결정했다. 같은 World의 동일 등록 센서는 반복·예열·경로 전환에도 capture 번호를 유지하며 새 World에서 새 번호 체계를 시작하는 A 방식을 우선 채택했다. 반복별 CPU 난수는 §7.5의 서로 다른 고정 ExperimentSeed와 별도 동일 seed 재생 검사로 운용한다.

남은 세부 결정: 고정 GUID의 생성/저장 callback·복제/동적 생성·유효성 정책, 정상 센서의 상세 판정, 개별 센서 해제와 종료 시 정리 순서, 센서 제거/재등록 시 번호 연결 및 반복 실행의 장면 상태 복원. sequence 보관·발급은 §1.6의 B 구조에 따라 관리자 책임이며 동일 World의 반복만으로 번호를 초기화하지 않는다. 센서 키만으로 움직이는 장면과 전체 capture 입력의 재현성이 확보되었다고 간주하지 않는다.

#### 1.4.1 StableSensorId의 자동 생성 GUID — A 방식 [계획: 설계 결정 확정, 구현 전]

2026-10-24 사용자 결정: **StableSensorId는 센서를 처음 구성할 때 자동 생성하여 센서별 설정에 저장하는 GUID로 한다.** Unreal 측 표현은 `FGuid`(128비트)로 설계하고, 설정의 GUID를 관리자 등록·capture snapshot·worker 값 자료·원시 기록으로 전달한다. 이는 신규 필드·생성/저장 경로·seed adapter의 구현 계약이며 현재 코드에 구현되었다는 뜻은 아니다.

- 저장된 GUID가 있는 동일 실험 센서는 실행·World 재생성·PIE·API/CPU 전환·예열·반복 측정 때 재생성하지 않는다. 관리자는 저장값을 읽어 관리용 SensorId와 연결한다. 런타임 등록 순서나 Actor 이름으로 GUID를 다시 만들지 않는다.
- 센서별 설정값을 영속화하며 센서 클래스/공유 프로파일의 GUID 하나를 모든 인스턴스에 공용 식별자로 사용하지 않는다. 최초 구성에서 생성한 값을 저장하고 재로딩해 같은 값이 유지되는지 검증한다. 정확한 editor callback·기존 센서 마이그레이션과 저장 동작은 구현 단계에서 확정한다. 이번 문서 작업에서 기존 asset을 수정하지 않는다.
- Worker에는 GUID의 전체 값을 복사하고 UObject 설정을 조회하지 않는다. seed는 GUID의 전체 128비트를 입력으로 사용하도록 직렬화한다. 문자열 표시·메모리 배치·임의의 일부 정수만으로 재현성을 정의하지 않는다. byte 순서·hash/seed 축약 방식과 기준 vector는 N-01에서 별도 동결한다.
- World 관리용 단조 증가 SensorId와 native API의 정수 식별자는 기존 역할을 유지한다. GUID로 치환하거나 GUID를 직접 정수로 캐스팅하지 않는다. 로그에는 전체 StableSensorId GUID와 관리 ID·센서 표시 이름·World/실행 맥락을 함께 기록한다.
- 누락/invalid GUID·같은 World의 중복 키를 검사하되 상세 오류 처리는 후속 결정이다. **편집 중 별도 센서로 복제할 때의 GUID 처리와 동적 생성 센서의 키 전달/영속화는 아직 결정하지 않았다.** 같은 저장 센서의 실행용 World/PIE 재생성은 기존 GUID를 유지한다는 계약과 구분한다.

필수 검증 [계획]: 최초 구성→저장→재로딩의 GUID 보존, World/PIE·모드/경로 전환·등록 순서 변경의 실험 키 유지, 관리 ID와 GUID의 대응, 전체 GUID 전달·seed vector, invalid/중복 키 탐지와 로그 대응. 소스 구현·Editor/GPU 실행·물리 시험 근거는 없으며 전체 N-01은 [보류]다.

### 1.5 CaptureSequence와 반복 실행 경계 [계획: 설계 결정 확정, 구현 전]

- 2026-10-24 사용자 결정: 센서별 유효 capture 요청마다 `CaptureSequence`를 증가시키는 A 방식을 사용한다. 번호는 busy 여부 판정 전에 부여하고, `DropNewest`로 버려진 요청도 번호를 소비한다. 완료된 scan 번호에 공백이 생기는 것은 정상이며 재번호를 부여하지 않는다.
- 요청별로 World/실행 맥락, 관리 ID, 실험 키, sequence, 요청 시각, 적용 경로와 수락 또는 drop 사유를 연결한다. 성공한 capture의 모든 ray/hit는 같은 sequence를 유지한다. 요청·수락·완료·busy-drop을 별도로 집계하며, 번호 공백만으로 drop 원인을 추측하지 않는다.
- 번호 보관·발급은 센서 관리자 World Subsystem의 책임으로 확정했다(B 구조). 개별 센서와 통합 연산 subsystem은 모두 Game Thread에서 관리자에게 센서별 번호를 요청하고 snapshot을 고정한다. 초기 숫자·오버플로·오류 요청 및 센서 제거/재등록 시 연결의 상세 정책은 후속 결정이다.
- **2026-10-24 사용자 결정 — A 방식 우선 채택:** 같은 World의 동일 등록 센서는 API/CPU 전환·반복 측정·추가 예열에도 번호를 계속 증가시키고 초기화하지 않는다. 관리자 등록을 유지하는 Stop/Start도 같은 규칙을 따른다. 새 World에서 새 관리자·센서를 준비하면 새 번호 체계를 시작한다. World/실행 식별자와 함께 기록하며 서로 다른 World의 같은 숫자를 동일 capture로 해석하지 않는다.
- 예열 중 유효 요청과 busy-drop도 번호를 소비하고 측정 시작/종료는 sequence 구간 경계로 기록한다. 표시용 구간 번호를 계산할 때도 원래 sequence는 보존한다. 동일 노이즈 재생은 저장된 capture 입력·키·sequence를 사용하는 별도 재생 검사로 수행하며, 같은 World의 실운영 카운터를 되감는 방식으로 구현하지 않는다.
- 반복 실험은 (1) 같은 World를 유지하며 API/CPU 경로를 전환하는 조건과 (2) 매 조건 World를 재생성하고 예열하는 조건을 모두 사용한다. 기존 World에서의 전환은 pending 작업·native 실행을 정리한 안전한 capture 경계에서 수행하고, drain·graph 재구성·capture 재개 비용과 중단 구간을 기록한다. 실행 중 graph를 수정하지 않는다.
- 재생성 조건에서는 이전 World의 작업·registry·Scene 연결을 정리하고 새 World 관리자와 센서를 초기화한다. 두 조건 모두 고정 실험 키를 유지하며 각 World/반복/전환 구간을 기록으로 구분한다. World 재생성을 GPU·드라이버·프로세스 캐시까지 초기화한 상태라고 간주하지 않는다.
- 예열·전환 직후·정상 측정 구간의 분리, 경로 실행 순서와 비교 가능성은 [실험 프로토콜 §2.4](EXPERIMENT_PROTOCOL.md#24-world-유지재생성과-예열전환-비교-계획)를 따른다. 이는 실행 방식의 설계 결정이며 구현·측정 완료가 아니다.

### 1.6 B 구조 적용과 현재 코드 변경 요약 [계획: 설계 결정 확정, 구현 전]

2026-10-24 사용자 결정: **센서별 CaptureSequence와 측정 이력을 상위 센서 관리자에서 관리하는 B 구조를 적용한다.** 관리자는 전체 센서의 등록·식별·메타데이터를 관리하고, 기존 `URGLUnifiedLidarSubsystem`은 통합 연산·graph·publisher를 소유한다. 개별 모드의 요청 주체는 센서, 통합 모드의 요청 주체는 통합 연산 subsystem이며 두 경로가 동일한 관리자 발급·기록 계약을 사용한다. 한 센서의 요청 주체는 한 시점에 하나만 활성화한다.

아래 **[추가]·[수정]은 필요한 구현 변경을 강조한 계획**이다. 소스 분석에서 확인한 기존 동작과 구분하며, B 구조가 이미 구현되었다는 뜻이 아니다.

| 구분 | 대상 | 현재 코드 분석과 적용할 변경 |
|---|---|---|
| **[추가]** | 센서 관리자 `UWorldSubsystem` | 전체 대상 센서의 약한 참조 registry, 관리 ID·고정 실험 키 연결, 센서별 sequence, 요청/수락/완료/실패/drop 이력을 관리한다. Game Thread에서 capture 요청 단위로 동작하며 ray마다 관리자를 호출하지 않는다. |
| **[수정]** | `RGLUnifiedLidarSubsystem.h/.cpp`의 `Registry`, `NextSensorId`, `RegisterSensor`/`UnregisterSensor` | 현재 통합 실행 전용 등록·ID 발급을 전체 센서 관리와 분리한다. 관리용 ID의 단일 발급자는 신규 관리자이며, 기존 통합 registry는 현재 통합 참여 센서·연산용 정보만 유지한다. `GetRegistry()`의 참여 목록 의미와 테스트를 함께 확인한다. |
| **[수정]** | `URGLidarSensorComponent`의 초기화·시작/정지·종료 | 개별/통합 모두 관리자에 등록한다. capture 중단·통합 참여 해제와 센서 자체 등록 해제를 구분하고, 단순 모드 전환의 Stop/Start로 관리자 ID·실험 키·sequence·이력을 제거하지 않는다. 센서 종료 시 관련 작업을 정리한 뒤 관리자 등록을 해제한다. |
| **[수정]** | 개별 `RunScan()`과 통합 `Tick()`의 busy 분기 | 유효 요청에 대해 먼저 관리자에서 센서별 sequence와 가벼운 요청 정보를 발급받고 busy를 판정한다. 통합 busy 시 batch drop 1회와 참여 센서 각각의 drop을 구분해 기록한다. 전체 ray 배열 생성은 수락된 작업에 대해 수행한다. |
| **[추가·수정]** | `FScanSnapshot`/`FScanResult`, `FSensorWork`/`FUnifiedResult`, capture sidecar | 현재 작업 자료에 없는 고정 실험 키·sequence·World/실행 맥락·요청 주체·경로를 값으로 전달한다. 결과도 같은 요청과 연결하고, 부분 실패·zero-hit 완료를 구분해 관리자에 Game Thread에서 통지한다. Worker는 관리자/센서 UObject를 조회하지 않는다. |
| **[수정]** | `ExecutionMode` 변경과 capture 담당 전환 | 현재 속성 변경만으로 안전한 전환이 보장되지 않는다. 이전 요청 생성 중단 → pending 작업 완료/정리 → 이전 graph/참여 상태 정리 → 새 담당 설정 → 요청 재개의 명시적 전환 경로를 둔다. 전환 중 ID와 sequence를 유지하고 비용·중단 구간을 기록한다. |
| **[수정·선행 검증]** | 공유 native 실행·Scene 수명 | 개별 전용 lock만으로 통합 실행·Scene update/release까지 보장되지 않는다. 세 경로의 직렬화와 subsystem 초기화/종료 순서를 main 공통 경계에서 설계·검증한다. 약한 참조 등록이나 관리자 분리 자체를 native 동기화 보장으로 취급하지 않는다. |
| **[유지]** | 현재 통합 batch 주기·ray 결합·재분배·graph/publisher 소유 | 최대 센서 주파수 등을 기준으로 전체 참여 센서를 함께 처리하는 현재 정책과 `RGL_FIELD_RAY_IDX_U32` 재분배를 우선 유지한다. batch마다 참여 센서별 번호를 발급하며, B 도입을 위해 이종 주기 스케줄러를 선행 구현하지 않는다. |

요청 흐름은 `기존 실행 주체의 대상 결정 → 관리자에서 센서별 번호/요청 기록 → 실행 주체의 busy 판정 → drop 통지 또는 값 snapshot 기반 실행 → Game Thread에서 센서별 결과/완료·실패 기록`으로 한다. Native publisher 완료와 외부 subscriber 수신 확인은 별도 상태로 취급한다.

구현 순서: **관리자·공통 요청 자료 → 개별 경로 연결 → 통합 경로 연결 → 담당 전환·공유 Scene/World 수명 회귀 → World 유지/재생성 비교**. Noise의 순수 계산과 구분되는 main 소유 공통 작업이며 모듈의 N-03/N-04 handoff에 연결한다.

필수 검증 [계획]: 개별/통합 전환의 ID·키·번호 보존, 요청당 번호 1회 발급과 busy-drop 번호 소비, 통합 센서별 완료/실패/drop 귀속, 중복 요청 주체 0건, 약한 참조 무효화·센서 제거·World 종료의 pending 수명, 기존 ray/point·topic/frame 회귀. 관리자 메타데이터·로그 비용을 실제 GPU/연산 비용과 분리해 측정한다. 수치 허용치와 구체 API는 구현 전에 확정하며 현재 실행 결과는 없다.

소스 분석 근거: `RGLidarSensorComponent.cpp`의 `TickComponent`·`StartSensor`·`StopSensor`·`RunScan`, `RGLUnifiedLidarSubsystem.cpp`의 `RegisterSensor`·`Tick`·`PrepareUnifiedWork`·`ApplyUnifiedResult`, 두 클래스의 snapshot/result 선언과 `RGLSceneSubsystem.cpp`의 `SynchronizeTransforms`/`Deinitialize`. 기존 `RGLSensorExecutionModeTests.cpp`는 Stop → mode 변경 → Start 패턴을 사용한다. 이는 정적 분석 근거이며 이번 변경에서 빌드·GPU 테스트를 수행한 결과가 아니다.

## 2. 좌표와 단위 계약

- Unreal 입력은 cm·왼손 좌표다.
- RGL raytrace 입력은 m·오른손 좌표다.
- 좌표 변환은 `FRGLCoordinateConverter` 하나를 사용하며 Y 부호 반전을 포함한다.
- 센서 원점을 월드 원점으로 대체하지 않는다.
- angular-ray noise는 센서 local 방향에서 적용한 뒤 World pose를 적용한다.
- angular-hitpoint와 distance 후처리는 hit compact 이후, publish 전 센서 local 좌표 경계에서 적용한다.
- 거리 보정은 angular-hitpoint 이후 방향을 보정축으로 XYZ와 signed 거리 필드를 함께 갱신한다. 음수 결과에서는 원점 반대편에 점이 놓이는 동작도 보존한다.

### 2.1 CPU Noise 내부 길이 단위 — A 방식 [계획: 설계 결정 확정, 구현 전]

2026-10-24 사용자 결정: **CPU Noise 계산 내부의 위치·원점·거리를 모두 m로 통일한다.** 센서 local 축은 기존 UE basis(X forward, Y right, Z up)를 유지한다. 길이 단위 변환만으로 Y 부호나 좌표 기준을 바꾸지 않는다.

| 경계 | 길이 단위와 처리 |
|---|---|
| UE 설정/pose와 공용 `FRGLPhysicalRay`/`FRGLPhysicalHit` 외부 위치·원점 | 기존 cm 표현 유지. range·`DistanceMeters`·거리 편향·base sigma는 m, rise는 m/m |
| Noise 계산 진입 | 위치·원점의 계산용 값을 `P_m=P_cm*0.01`, `O_m=O_cm*0.01`로 만들고 거리 파라미터는 m 그대로 사용 |
| Noise 순수 계산 내부 | 보정 전 `d_m=norm(P_m-O_m)`, 보정 후 `P'_m=O_m+d'_m*u'`, `DistanceMeters=d'_m`(음수도 보존). `norm(P'_m-O_m)=abs(d'_m)`이며 거리 부호를 norm으로 덮어쓰지 않음. 수식의 위치·거리 단위를 모두 m로 해석 |
| 공용 snapshot으로 결과 반환 | 위치·원점의 외부 표현은 cm, 변경된 위치는 `P'_cm=P'_m*100`. 방향은 단위 벡터, 거리 필드는 m 유지 |
| UE/RGL adapter | 기존 `FRGLCoordinateConverter`의 cm/LH→m/RH 계약을 재사용한다. 이미 m인 내부 위치를 cm 입력 함수에 직접 전달하지 않으며 readback·sensor-local 복원의 역방향 경계도 공통 converter/adapter에서 명시 |

**[추가·수정]** 변환은 Noise 계산의 진입·반환 및 native adapter 경계에 모으고 모델 수식에 cm/m 혼용을 남기지 않는다. UE/RGL 변환기의 스케일·Y 부호를 중복 적용하지 않는다. 외부 필드명과 기존 engine pose 단위를 임의로 바꾸지 않으며, 내부 계산 자료형·함수 시그니처와 역변환 helper는 구현 단계에서 확정한다.

zero/disabled identity는 해당 경로에서 불필요한 변환 왕복을 생략해 입력 위치·거리·metadata를 보존한다. 회귀에는 cm↔m 왕복, nonzero sensor origin·이동/회전, Y 부호, m 단위 거리와 외부 cm 좌표의 동기화, native readback·재발행 경계의 이중 스케일 방지를 포함한다. 현재 API 구현·테스트 완료를 뜻하지 않으며 수치 tolerance는 N-01에서 별도 동결한다.

## 3. 처리 순서

고정 순서:

```text
Noise(angular-ray 전처리)
  → Divergence sample/ray 생성 및 raytrace
  → hit compact 및 candidate 선택
  → Noise(angular-hitpoint, distance 후처리)
  → Intensity 평가
  → sensor-local 변환 및 publish
```

현재 native 독립 graph는 angular noise → raytrace → compact → distance noise → transform → format/publish를 사용한다. 현재 CPU 참조 전처리기는 이 graph에 연결되지 않았으므로, 연결 시 native noise와 CPU noise가 중복되지 않는 조건을 별도로 검증한다.

## 4. 모듈별 계약

### 2026-10-31 Noise CPU/native 기능 호환성 [계획: 최종 계약; FIRST 부분 구현·검증]

N-NATIVE-FIRST는 진단을 켰을 때만 `FRGLRuntimeCloud`에 native world XYZ/distance, HP 직후world XYZ와 기존 native intensity를 보존한다. XYZ는 RGL m/basis, distance는m이며 센서별 demux는 기존RAY_IDX와 capture sidecar를 따른다. source buffer는 Worker 소유이고 GT가 완료 후 읽는다. 진단을 끄면 추가 배열을 채우지 않으며 native 신호 재평가에 사용하지 않는다. production return/sample 식별 field는 이번 변경에서 확장하지 않았으므로 FIRST/slot0 제한은 유지한다. C10 참조는 전체파이프라인 native lock, U1은 기존CPU후처리 lock해제를 유지한다. [구현·범위](PhysicalModels/noise/stage-records/N-NATIVE-FIRST.md).

Noise CPU 전처리 뒤 native RGL 발산·교차·return 선택을 수행하고, compact/readback 뒤 Noise CPU 후처리를 적용할 수 있어야 한다. native intensity/reflectivity처럼 raytrace 단계에서 이미 계산된 신호는 이때 재계산하지 않고 보존한다. 고정 pipeline의 `Intensity 평가`는 별도 CPU Intensity를 선택하는 경계이며, native 경로일 때 Noise 후처리로 native 신호 값을 다시 감쇠시키는 의미가 아니다.

main adapter는 Noise 전 물리 trace 거리·입사각 및 실제 native return 역할과 Noise 후 signed 거리·XYZ의 수명을 구분한다. 필요한 field와 capture sidecar는 GT 설정 snapshot/Worker 값 소유·compact 재매핑·비동기 drain 계약을 유지한다. 아직 yield하지 않는 신호·각도·return field와 공통 `FeaturePath`는 구현 과제이며 완료로 간주하지 않는다. native 내부 supplemental sample을 식별할 수 없다면 임의의 CPU sample index로 위장하지 않는다.

CPU가 맡는 동일 Noise만 native에서 중립화하며 native 발산·return·신호 설정은 보존한다. 현재 통합 FIRST/slot0 범위, 독립 Hitpoint/Distance 미연결 및 CPU Angular-ray+비영 native Distance 거부는 최종 호환성의 남은 범위다. 고정 헤더의 default intensity·reflectivity alpha와 프로젝트 별도 거리 감쇠식을 구분한다. 기존 native 통합 API의 공통 설정을 센서별로 보존한 것으로 확대 해석하지 않는다.

### 4.1 Noise

**[구현: 2026-10-25 Angular-ray 프로토타입 경계]** `FRGLNoisePreprocessor::ApplyAngularRay(FTransform&, Settings, FRGLAngularRayNoiseKey, OutSample)`는 월드 pose 적용 전 UE rigid ray pose(위치 cm, 회전 quaternion, scale=1)를 처리한다. 기존 방향/원점 전용 선언을 전체 pose API로 구체화해 roll 및 나머지 축도 보존한다. 전용 key에는 uint64 ExperimentSeed, FGuid 전체 A/B/C/D, uint64 CaptureSequence, int32 LocalRayIndex 및 원래 sample=0을 값으로 전달한다. full GUID·seed·sequence의 직렬화와 H/V tag를 분리하며 관리용 SensorId를 seed로 쓰지 않는다. 원점 offset은 내부 m로 회전 후 cm로 반환하고 sensor body pose는 호출자가 나중에 적용한다. 비활성/all-zero는 exact bypass, 활성 invalid key·음수/비유한 sigma·비유한 pose·nonrigid scale은 false/무변경으로 거부한다. 전용 sample은 적용 H/V radian을 기록한다. 상세 serializer v1·prototype stage·비범위는 [N-AR-01](PhysicalModels/noise/stage-records/N-AR-01.md)에 둔다.

이 API는 공용 `FRGLPhysicalRay/Hit`나 운영 capture snapshot의 필드를 구현한 것으로 간주하지 않는다. B 구조·영속 GUID·유효 요청 sequence·특성 경로 플래그는 아래 계획 계약을 유지한다. prototype PIE fixture의 개별/batch graph 연결과 운영 adapter 연결은 별개다.

**[구현: 비영 pose 비교 프로토타입의 수치 경계]** CPU helper 뒤 sensor body pose를 적용하고 RGL m/basis의 float world ray pose로 한 번 양자화한 값 snapshot을 만든다. 개별CPU와 통합CPU는 이 snapshot을 동일하게 복사하고 graph별 분할/병합만 다르게 한다. local-float+GPU transform과 double-body+CPU world transform을 혼합하면 grazing 교차에서 오차가 확대될 수 있으므로 서로 다른 수치 입력을 동일 snapshot으로 간주하지 않는다. Native 개별 기준선은 local noise 뒤 native body transform을 유지하고 서로 다른 난수 실현은 분포로 비교한다. 이 결정은 테스트 하네스 경계이며 운영 adapter 구현 완료가 아니다. [결정·실패 기록·근거](PhysicalModels/noise/stage-records/N-AR-01-posed-scenes.md).

**[추가·수정 — 2026-10-25 각도 A 방식, 구현 전]** Angular-ray/Angular-hitpoint는 RGL 선택 축 회전을 보존한다. 현재 독립 native angular-ray의 horizontal Y→vertical X 순서에 대해 UE sensor-local 적용은 `Q=C^{-1} R_X(e_v) R_Y(e_h) C`, `C=diag(1,-1,1)`를 따른다. 회전각은 radian이며 cm/m 경계는 §2.1 그대로다. 제안 CPU 경로의 ray pose는 월드 pose 적용 전에 회전하고 센서 body pose는 유지한다. 현재 U-native는 world-space ray 배열에 noise를 적용하므로 같은 원점 계약을 만족한다고 가정하지 않으며 Noise 구현 계획 §3.6의 기준선 frame 검토·회귀가 필요하다. hitpoint는 센서 원점 기준으로 회전한 위치·방향·거리를 함께 전달한 뒤 Distance를 적용한다. H/V draw를 구분하고 Angular-hitpoint는 ReturnKey별 표본을 사용한다. zero/native/CPU 분리·기존 활성값을 유지하며 pose/원점 adapter와 현재 미연결인 native hitpoint 비교 연결은 구현 과제다. azimuth/elevation 직접 가산·clamp를 채택 알고리즘으로 쓰지 않는다. 세부 수식·근거·필수 회귀는 [Noise 구현 계획 §3.6](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#36-각도-노이즈의-rgl-축-회전-재현--a-방식-계획-설계-결정-확정-구현-전)을 따른다.

**[추가·수정 — 2026-10-24 API 우선·0거리 입력 계산 생략, 구현 전]** 세 물리 모듈의 CPU 분리와 독립적으로 RGL range·raytrace·IS_HIT·compact API를 유지한다. non-hit는 API로 제외하고, CPU hit 후처리 진입 시 원점과 일치하며 입력 거리도 0인 유효 hit는 계산 없이 입력을 보존한다. CPU angular-hitpoint/distance 및 해당 입력의 CPU Intensity 생략 상태를 main 공통 adapter에서 전달하며 기존 native intensity·XYZ·거리·hit 상태·metadata를 보존한다. Divergence/Angular-ray의 이미 수행한 전처리와 capture 전체를 취소하지 않는다. 진입 상태를 고정해 보정 결과 0/음수는 이 guard로 제거하지 않는다. API 정규화가 예외를 해결한다고 가정하거나 native Noise를 CPU와 중복 적용하지 않는다. 상세 근거·범위·필수 회귀는 [Noise 구현 계획 §3.3](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#33-유효성-판정의-rgl-api-유지와-0거리-입력-계산-생략-계획-설계-결정-확정-구현-전)을 따른다.

- [구현] `FRGLNoisePreprocessSettings`가 angular mean/stddev와 거리 mean/base/rise를 보유한다.
- [구현] `FRGLNoisePreprocessor`가 angular-ray, angular-hitpoint, distance API를 제공한다.
- [계획] angular-ray 키는 `StableSensorId + CaptureSequence + LocalRayIndex + angular-ray`를 포함하며 관리자가 발급한 관리용 `SensorId`와 구분한다.
- [계획] hitpoint와 distance는 동일 hit의 ray index·capture metadata를 유지한다.
- **[추가·수정 — 2026-10-24 거리 표본 A 방식, 구현 전]** Distance는 선택된 유효 return마다 독립 Gaussian을 사용하고 `Hash(ExperimentSeed, StableSensorId, CaptureSequence, LocalRayIndex, DivergenceSampleIndex, ReturnOccurrence, distance)`로 난수 키를 확장한다. angular-ray에는 ReturnOccurrence를 넣지 않는다. 센서 파라미터는 공유하되 return끼리 표준정규 표본을 공유하지 않는다. Distance는 angular-hitpoint 이후 현재 점의 방향을 보정축으로 XYZ·distance를 함께 갱신한다. ReturnOccurrence는 정책 출력 슬롯으로 결정했으며 후보 동률/중복·직렬화·raw field/sidecar 전달은 main handoff에서 확정한다. 배열 순번으로 대신하지 않는다. 수식·공식 문서와 로컬 소스 근거·버전 확인 한계·미실행 시험은 [Noise 구현 계획 §3.1](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#31-거리-노이즈의-return별-독립-표본--a-방식-계획-설계-결정-확정-구현-전)을 따른다. **보정 후 음수 거리는 native처럼 그대로 저장하며 clamp/drop/재추출/abs 변환을 추가하지 않는다.** 부호 보존·음수/0/양수 회귀와 downstream 전달은 [§3.2](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#32-음수-보정-거리의-native-방식-보존-계획-설계-결정-확정-구현-전)를 따른다. d=0 입력은 API 우선·잔여 예외 bypass로 결정했다. invalid 처리와 수치 허용치는 미확정이다.
- [계획] zero-noise는 입력 identity, native는 공통 RGL 설정, CPU는 센서별 설정으로 분리한다.

### 4.2 Divergence

- [구현] `FRGLDivergencePreprocessSettings`와 `FRGLDivergencePreprocessor`가 footprint와 보조 sample 메타데이터를 표현한다.
- [계획] 보조 ray는 실제 교차 후보를 수집하기 위해 raytrace 입력으로 생성한다. 하나의 hit를 후처리해 숨은 표면을 만들지 않는다.
- [계획] `SensorId`, 원래 `LocalRayIndex`, `DivergenceSampleIndex`를 후보에 보존한다.
- [계획] return mode는 후보 수집 뒤 적용하며, compact 이후에는 `RGL_FIELD_RAY_IDX_U32`와 capture metadata로 원래 센서를 복원한다.
- [보류] 현재 통합 경로의 센서별 divergence 후보 생성·선택·재매핑은 구현되지 않았다.

### 4.3 Intensity

- [구현] `FRGLIntensityInput`과 `FRGLIntensityPreprocessSettings`가 native intensity, reflectivity와 기본값을 표현한다.
- [계획] 후보 선택과 거리·reflectivity 확정 뒤 intensity를 평가한다.
- [계획] PointCloud와 ROS 2 `intensity` field에 동일한 값을 전달한다.
- [보류] 센서별 CPU intensity 경로와 material/entity 입력 우선순위는 실행 경로에 연결되지 않았다.

## 5. 실행 모드와 기준선

| 기준선 | 처리 특성 | 용도 |
|---|---|---|
| zero | Noise/Divergence/CPU 특성 비활성 또는 identity | 입력 보존·좌표 계약 |
| native | 공통 RGL native node 설정 | 개별·통합 각각의 원점 검증된 API 기준선 |
| CPU | 센서별 CPU 전·후처리 | 개별·통합 모두 적용하고 센서별 특성 보존을 교차 검증 |

각 기준선은 독립 실행과 통합 실행에서 같은 Scene, pose, ray pattern, range, capture sequence를 사용한다. 같은 출력의 **동일 물리 특성**에 native와 CPU 처리를 중복 적용하지 않는다. 서로 다른 특성은 RGL API와 전처리기를 함께 사용할 수 있다.

### 5.1 특성별 전처리기 선택 플래그 [계획]

특정 물리 특성을 전처리기로 구현·검증하는 동안 다른 특성은 기존 RGL API로 계속 적용한다. 한 전처리기의 개발이나 비교를 위해 다른 특성까지 CPU 경로로 교체하거나 비활성화하지 않는다. 여기서 전처리기는 모듈의 raytrace 전·후처리 전체를 뜻하며, Noise 후처리와 Intensity 평가를 raytrace 앞으로 옮기지 않는다.

다음 이름은 **새 구현을 위한 제안**이며 현재 C++/INI에 있는 설정으로 간주하지 않는다. 전처리기 선택 플래그의 계획 기본값은 `false`(기존 API 경로 유지)다.

| 제안 플래그 | `false`: 해당 특성이 활성일 때 | `true`: 해당 특성이 활성일 때 |
|---|---|---|
| `bUseNoisePreprocessor` | RGL native Noise API | 센서별 CPU angular-ray·angular-hitpoint·distance 경로 |
| `bUseDivergencePreprocessor` | RGL native divergence/return API 경로 | CPU sample 생성·실제 교차 후보·return 선택 경로 |
| `bUseIntensityPreprocessor` | RGL native intensity API 경로 | 센서별 CPU Intensity 평가 경로 |

- 물리 특성 자체의 활성/비활성과 **구현 경로 선택**을 분리한다. 기존 참조 전처리기의 `bEnabled`를 API/CPU 선택 플래그로 재해석하지 않는다. 특성이 비활성이면 선택 플래그와 무관하게 그 특성의 `zero`/identity 계약을 적용한다. 전처리기 선택 `false`는 물리 특성 비활성을 뜻하지 않는다.
- 전처리기를 선택한 특성의 native 효과만 비활성/중립화하고 나머지 특성의 API 설정과 적용을 유지한다. CPU 경로에서 필요한 raw 입력 수집과 같은 특성의 native 보정 재적용을 구분한다. 각 native 효과의 중립화 방법, Intensity raw 입력·최종값 작성 경계와 Strongest score는 adapter 연결 전에 확정한다.
- `FeaturePath`는 결과 전체를 단일 경로로 단정하는 대신 **특성별** `zero`, `common-native`, `sensor-cpu`를 기록하도록 확장할 계획이다. 예: `Noise=sensor-cpu, Divergence=common-native, Intensity=common-native`. 이는 metadata 계약 제안이며 현재 자료형·필드가 구현되었다는 뜻이 아니다.
- 센서별 플래그·설정·실제 적용 경로를 Game Thread에서 capture snapshot으로 고정하고 Worker에는 값만 전달한다. 플래그 변경은 pending 작업 정리 후 다음 capture부터 적용하며 실행 중 graph를 수정하지 않는다.
- 단일 통합 native node가 서로 다른 센서 설정/경로를 표현하지 못하는 조합, supplemental ray에 대한 native Noise의 원점·적용 횟수 또는 native return/Intensity의 의미가 보장되지 않는 조합은 지원 여부와 이유를 명시한다. 다른 특성을 임의로 끄거나 CPU로 대체하지 않으며, native 비교에는 표현 가능한 공통 프로파일을 사용한다.
- API와 전처리기의 기능 대응을 확인한 범위에서 비교한다. 현재 graph에 없는 angular-hitpoint 연결이나 API 대응이 확정되지 않은 감쇠 모델을 실행 가능한 비교군으로 간주하지 않는다. 감쇠 확장은 기존 보류 범위를 유지한다.

### 5.2 구현 경로별 성능 비교 의무 [계획]

**[추가·수정 — 2026-10-25 검증 경계 확정, 구현 전]** 개별/통합 adapter는 동일한 sensor-local Noise 계산·설정·seed/키·원점 계약을 사용한다. CPU angular-ray는 각 센서 월드 pose 적용 전에 수행하고, 후처리는 capture별 pose/원점으로 센서 frame을 복원한 뒤 수행한다. 통합 batch의 전역 원점을 센서 원점으로 대체하지 않는다. API 기준선도 같은 원점 의미를 만족하는지 먼저 확인하고 기존 U-native와 정리된 기준선의 provenance를 구분한다. 두 경로 각각의 검증과 경로 간 대응이 필요하며 검증 순서·비교 행렬은 [실험 프로토콜 §2.5](EXPERIMENT_PROTOCOL.md#25-기준선-원점-검증과-개별통합-교차-검증-계획-설계-결정-확정-미실행)를 따른다. 기준선 수정·adapter 연결과 실행 검증은 미완료다.

각 전처리기는 다른 특성을 RGL API로 고정한 상태에서 해당 플래그만 전환해 API 적용과 전처리기 적용의 정확도·성능을 비교해야 한다. 동일 CPU 모델의 독립/통합 비교와 여러 전처리기를 함께 켠 조합 비교는 별도 조건으로 둔다. 플래그 조합, 실제 특성별 경로, 지원 여부와 중복 적용 검사 결과를 실행 ID에 연결한다. 비교 행렬·고정 조건·시간 분해와 판정은 [실험 프로토콜 §2.3](EXPERIMENT_PROTOCOL.md#23-특성별-api전처리기-전환-비교-계획)을 따른다.

## 6. 완료 조건

- [계획] zero-noise identity와 좌표 변환 자동 테스트 통과
- [계획: 2026-10-24 경로 대응 기준 확정, 미측정] zero-noise/동일 CPU snapshot·ExperimentSeed·키의 독립/통합 대응에서 같은 sensor-local frame/단위로 XYZ 유클리드 차이와 signed distance 차이 각각 1 mm 이하. StableSensorId·원래 ray/sample·정책 슬롯·point count는 exact이며 World 관리 ID/global ray offset은 원래 귀속으로 복원한다. pure identity와 다른 난수 실현의 분포 검사는 분리한다. [실험 프로토콜 §7.7](EXPERIMENT_PROTOCOL.md#77-독립통합-경로의-xyz거리-차이-1-mm-이하-계획-판정-기준-확정-미측정)을 따른다.
- [계획] 센서별 고정 seed 반복 결과 일치
- [계획] 평면·경계 표적에서 angular 및 distance 오차 통계 확인
- [계획] divergence sample 배수와 후보 공간 분포 확인
- [계획] intensity 기본값·reflectivity별 field 확인
- [계획] 독립/native와 통합/CPU의 정확도 A/B 및 성능 원시 데이터 보존
- [계획] 전처리기별 선택 플래그와 특성별 경로 기록, 다른 특성의 API 유지, 동일 특성 중복 적용 방지 및 API/전처리기 전환 비교
- [보류] 실제 센서 calibration 전에는 실세계 정확도 완료 판정 금지

## 7. 근거와 남은 결정

근거 파일:

- `AGENTS.md`
- `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h`
- `RGLNoisePreprocessor.h`, `RGLDivergencePreprocessor.h`, `RGLIntensityPreprocessor.h`
- `RGLidarSensorComponent.cpp`
- `RGLUnifiedLidarSubsystem.cpp`
- `Config/DefaultRGLUnified.ini`

남은 결정:

- [계획: 설계 결정 확정, 구현 전] capture sequence 보관·발급은 World 센서 관리자 책임(B 구조). 같은 World의 동일 등록 센서는 반복/전환 중 번호를 유지하고 새 World에서 새 체계를 시작한다(A 방식 우선 채택). 초기 숫자·오버플로·센서 제거/재등록 연결 등은 보류다.
- [보류] CPU 전처리와 RGL field buffer 사이의 실제 adapter
- [보류] multi-return 후보의 저장·정렬 규칙
- [보류] 센서별 topic과 single-topic 통합 frame의 최종 계약

## 2026-10-30 통합 비동기 hit 후처리 snapshot 계약 [구현: FIRST 범위]

- 적용 stage: native raytrace/compact/yield와 CPU 결과 수집 후 Angular-hitpoint → Distance → 기존 sensor-local 변환/ROS 발행. CPU Distance 선택 시 같은 출력의 native Distance mean/base/rise는 0으로 고정한다. 다른 물리 API 경로는 유지한다.
- 2026-10-30 CPU 최적화: `FRGLNoiseCaptureCache`는 version1·ExperimentSeed·128비트 StableSensorId·CaptureSequence 36byte prefix의 FNV 상태와 identity를 값으로 저장한다. GT에서 생성한 값을 Work.Sensors로 복사하며 Worker에서는 const 값으로 읽는다. ray/sample/return/model/axis suffix는 각 호출에서 기존 순서대로 이어 계산하며 다른 capture cache는 거부한다.
- `SetNoiseOptimization`은 GT에서 pending을 drain한 뒤 World별 Reference/CachedHash/CachedHashAndGeometry를 바꾼다. runtime 기본은 두 최적화가 켜진 CachedHashAndGeometry이며 scalar API의 cache 생략은 기존 경로다. profile 활성값·native/CPU 선택 플래그와 별개이고 INI profile 기본값은 바꾸지 않는다.
- geometry 최적화는 HP direction의 중복 정규화·회전과 Worker의 미사용 초기 방향만 제거한다. XYZ/signed distance 연산 순서와 작은 벡터 zero threshold를 유지하고 HP→D의 cm 재구성 뒤 norm은 그대로 계산한다. 버퍼 재사용·병렬화·RNG 변경은 포함하지 않는다.
- GT의 PrepareUnifiedWork가 센서별 설정·StableSensorId·ExperimentSeed·CaptureSequence, body/inverse, 원래 local ray origin(cm)과 global ray index→sensor index sidecar를 복사한다. worker는 이 값만 사용한다. 기본 grid pattern의 sensor-local ray origin은 0이며 사용자 정의 offset/비영 native Angular-ray 병용의 원점 정합성은 별도 회귀 대상이다.
- RGL world XYZ(m) → snapshot inverse로 sensor-local RGL(m) → Y 반전·100 배로 UE local(cm) → Noise 내부 m → UE local(cm) → Y 반전·.01 배로 RGL local(m) → snapshot body로 RGL world(m). 기존 converter 경계를 두 번 적용하지 않는다. CPU 보정 후 XYZ와 signed 거리 필드를 같이 저장한다.
- capture의 RGL_FIELD_RAY_IDX_U32로 immutable sidecar를 조회한다. 현재 FIRST만 지원해 sample=0/ReturnOccurrence=0이며 범위 밖 index와 중복 index는 실패 처리한다. 다른 return 정책은 실제 역할/sample 메타데이터 연결 전 명시적으로 거부한다. 배열 compact 순서로 센서를 추측하지 않는다.
- native mutex는 실행·완료/yield·readback 구간에서 잡고 CPU 후처리 중에는 푼다. 결과 배열은 pending worker가 독점하며 설정 변경/센서 해제/World 종료는 future를 drain한다. 발행 직전에 mutex를 다시 잡고 capture의 SceneTime을 복원해 다른 capture의 공통 시각과 섞이지 않게 한다.
- 신규 config 기본값 bUseAngularHitpointPreprocessor=false / bUseDistancePreprocessor=false. 센서의 bEnableAngularHitpointNoise=false 및 hitpoint 전용 mean/H/V sigma(degree)는 angular-ray 설정과 분리한다. Distance CPU는 기존 센서별 mean/base(m), rise(m/m)를 사용한다. 전체 bEnableNoise와 모델 활성값·route 선택을 구분한다. 경로 setter는 GT에서 pending drain 후 graph를 정리한다.
- timing 정의: NativeWaitMs는 native mutex 획득 대기 합계, ReadbackMs는 GPU 완료 대기와 CPU field 복사를 포함, PostprocessMs는 sidecar 검사·좌표 변환·CPU noise 포함, PublishMs는 재획득 이후 demux·native 발행 완료·진단(활성 시) 포함이다. QueueMs에는 초기 thread/native 대기가 함께 들어가므로 NativeWaitMs와 단순 합산하지 않는다. capture ReadySeconds는 worker의 native 발행 완료이며 외부 subscriber 수신 시각이 아니다.
- 입출력 검증과 4조건 측정 근거는 Noise stage N-HPD-RUNTIME에서 관리한다. 이 공통 계약 절에 측정 수치를 기록하지 않는다. 독립 CPU adapter·실제 dual return·native 대응 A/B·시각 게이트는 별도다.
# 2026-11-01 main Divergence adapter 계약 추가

[DVG-MAIN-01](PhysicalModels/divergence/stage-records/DVG-MAIN-01.md)의 공통 adapter를 구현·검증 중이다. GT의 센서별 immutable 설정/pose/식별자/LOD0 snapshot, worker의 실제 query 및 세대·mutex 보장, dense RAY_IDX 복원과 capture 실패, 원 ray별 후보 선택, 선택 후 기존 Noise 경로를 사용한다. 내부 raw는 실제 교차점과 조준 triangle/목표 좌표를 구분하며 ROS field는 유지한다. native-reference 비교 설정만 source의 중복 리턴·중심축 투영을 보존하고 일반 선택은 서로 다른 실제 후보를 사용한다. 이전 계획 전체의 완료를 뜻하지 않는다.



## 2026-11-08 FrustumMask 출력 보존형 최적화 계약 [구현·한정 검증]

원 ray 중복 키의 GUID·uint64 sequence·local index 의미와 관리 ID 검증은 유지하고 저장 형식만 문자열/구조체로 전환한다. FIRST 전용 축약도 전체 후보 유효성·중복·중심 sample·거리 동률 sample 우선순위를 유지한다. query 저장 공간 예약·이동은 raw miss 및 sample·메쉬 식별자를 보존하며 Worker에 UObject 접근을 추가하지 않는다. 메쉬 probe의 float range 반올림 허용오차는 검증 경계에만 적용하고 실제 query range·clipping·출력 XYZ·distance를 수정하지 않는다. 코드 비트32/64는 반복 비교,128은 출력 검증까지 확인했으며128의 정식 성능 비교는 보류다. 구현과 검증 경계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md`).


## N-AR-PREFETCH-01 — 발행과 다음 Angular-ray 준비 중첩 [계획·구현 중]

2026-11-15 후속 옵션 `RGLAngularNoisePrefetch=2`는 현재 비동기 capture 제출 뒤 다음 입력을 전용 단일 스레드에 전달한다. 복사한 로컬 패턴·설정과 예상 key를 사용하며 현재 pose와 Scene은 실제 capture 때 Game Thread가 읽는다. 기본값과 발행 중 선계산 옵션은 각각 `0`, `1`이다. 설정 변경·World 종료는 capture를 드레인한 뒤 전용 스레드의 준비를 정리한다. 계측 CSV의 `mode`, `dispatch_seconds`, `producer_thread_id`로 준비 시점과 실행 스레드를 기록한다.

사용자 요청(2026-11-08)에 따라 현재 capture 발행 시작 시 다음 sequence용 sensor-local noisy pose를 값 전용 Worker에서 준비한다. 이 추측은 관리자의 Request/Accept/Drop/Finish를 호출하거나 번호를 예약하지 않는다. 다음 실제 요청은 기존 DropNewest depth1 판정 뒤 GUID·World·관리ID·sequence·seed·Angular 설정·패턴·최적화 수준이 모두 일치하는 완료 캐시만 소비하고 현재 Body transform으로 월드 pose를 만든다. 준비 미완료·키 불일치는 대기 없이 원래 Build로 fallback한다. 요청 횟수와 sequence 공백은 유지한다. 모드·센서 수명 변경 및 World 종료는 capture drain 후 native lock 밖에서 준비 task를 정리한다. 캐시는 기본 OFF, SetAngularNoisePrefetch 또는 RGLAngularNoisePrefetch=0/1로 선택한다. 기존 계산·난수 키·native 경로는 유지한다.

기능 검증은 scalar bit exact(최적화3종·zero/off·변경pose), 키/설정/패턴/World 불일치, busy-drop 번호 소모 및 관리자 요청 수, 실제 async PIE와 teardown을 먼저 수행한다. 이후 동일 바이너리에서 기존 FrustumMask110·Noise ON·FIRST·보조예산57을 고정하고 cache OFF/ON의4센서 원본ROS 게이트 후10센서 World 재생성 각3회(예열10초·측정30초), ON종료 후OFF 순으로 비교한다. relaxed-v2 유휴(10초 평균CPU≤30%,GPU≤10%)를 통과해야 성능 측정을 시작하며 중간GPU부하 차이는 성능 판정에서 구분한다. 준비/lookup/hit/miss와 실제 발행·준비 task 중첩, request→ready·p95·최대·100ms 이상·busy-drop·미발급을 기록한다. 원시는 고유 run ID에 보존한다.


### N-AR-PREFETCH-01 실제 데이터·시간 경계 [구현·검증]

FRGLAngularRayPreparationInput은 Context·Angular 설정·원래 local FTransform 패턴·NoiseOptimization만 복사한다. 입력 local cm와 Gaussian sample rad, 기존 내부m 변환·좌표계는 그대로다. WorldId는 캐시 재사용 차단에만 사용하고 기존 난수 키에는 추가하지 않는다. local noisy pose와 주입각을 준비한 뒤 실제 요청 시 현재 Body를 적용해 FRGLRuntimeRays::Pose로 기존과 같은 연산 순서로 변환한다. manager 요청·번호 발급·busy gate에는 새 호출을 추가하지 않는다. ThreadPool task와 준비batch는 각각1개이며 GT는 미완료future를 기다리지 않고 fallback한다. 조회 잠금은 사용한다. 모드/센서/World 수명 변경은 capture drain 뒤 Native잠금 밖에서 Wait/Reset한다.

FRGLCaptureTiming.AngularPrepareMs는 GT의 noise 조회·pose결합 또는 원래Build 경과, AngularCacheLookupMs는 조회와 현재Body결합 경과(ms)다. Hits/Misses는 활성Angular센서 기준이고 Off/zero는 제외한다. 다음 입력복사 비용까지 포함한 전체GT준비는 기존PrepareMs다. AngularPublishStartSeconds/EndSeconds는 동일monotonic시계의초, AngularPrefetchTask는World내준비task번호로capture sequence가 아니다. audit은 Apply시점에 해당task가 완료된 경우만 정확한task시각을 붙인다. 실제 중첩·코드·실행 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/ANGULAR_NOISE_PREFETCH_2026-11-08.md`).
## 비동기 통합 캡처의 수확·발행 수명

비동기 통합 캡처의 admission busy는 계산 워커가 교차·리턴 선택·요청된 후처리와 진단 판독을 끝내고 완성된 필드와 센서 귀속 정보를 World 전용 발행 워커에 넘길 때 해제한다. Game Thread의 요청 번호 발급·DropNewest는 유지한다. 발행 워커 한 자리와 계산 한 자리만 사용하며, 앞선 발행이 남아 있으면 다음 계산이 인계 직전에 기다린다. 대기 중에는 native 잠금을 보유하지 않는다. 두 벌의 결과 필드 버퍼 소유권을 교환하고 발행 워커가 센서별 분할과 발행을 담당한다. 공유 Scene 시각 설정·발행 그래프 갱신·제출·완료 대기는 process-global native 잠금으로 보호한다. 원본 캡처의 시각과 센서별 설정을 패킷으로 전달한다.

Game Thread는 발행 결과를 캡처 순서대로 회수한다. 완료·오류 회계, 진단 출력 및 전체 지연의 종점은 발행까지 포함한다. 모드 전환·등록 변경·World 종료는 계산과 발행을 모두 drain한다. `IsUnifiedCaptureBusy()`는 새 계산의 수락 가능 여부를, `IsUnifiedScanInProgress()`는 회수할 작업의 존재를 나타낸다. 계측과 검증 기록 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/PUBLICATION_WORKER_HANDOFF_2026-11-22.md`)
