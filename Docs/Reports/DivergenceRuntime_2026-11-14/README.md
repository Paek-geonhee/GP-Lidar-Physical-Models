# 발산 운영 런타임 재검증

2026-11-14 · UE 5.8 Win64 Development · RGL 0.21.0 · ROS 2 Jazzy, Fast DDS, domain 42 · CUDA 12.8, OptiX 7.2 · `-NullRHI`

커밋 후보는 `e59e905`의 트리에 발산 운영 소스와 관련 테스트를 추가해 구성했다. 기존 작업 트리에 섞인 CPU Noise 설정·모델에 의존하지 않고 Native Noise를 호출한다. 공통 World 센서·capture 식별자와 `DropNewest`, Scene 스냅샷과 RGL 작업 순서, compact 이후 센서·원래 광선 귀속을 유지한다. 검증한 파일과 바이너리의 SHA-256 및 실행별 원시 데이터 경로는 [verification.json](verification.json)에 있다.

## 빌드 및 회귀

- `GPEditor Win64 Development`, `GP Win64 Development` 빌드 통과.
- `dvg-runtime-02-core`의 발산·Scene·센서 자동화 26건 통과. `dvg-runtime-02-quality`의 RGL FIRST/LAST 교차 회귀 1건 통과. 비대칭 빔과 동일·별도 엔티티 부분 가림에서 예산 1·8·57의 144개 결과를 남겼다.
- 첫 이동 시험 `dvg-runtime-01-native-ref-off-4`는 실제 PointCloud2를 수신했지만 거리 차이 1.1654 mm로 기준 1.0 mm를 초과했다. Native 각도 노이즈가 0이면 UE에서 센서·광선 pose를 합성한 뒤 한 번 변환하도록 수정했다. 재시험의 FIRST 190,709쌍에서 거리 최대 0.0229 mm, XYZ 축별 최대 0.1374 mm, intensity 차이 최대 0.0000496을 기록했다. 동일한 허용치 1.0 mm / 2.0 mm / 0.01을 적용했다.

## ROS 2 원본 수신

4센서 이동 시험에서 독립 Native·통합 Native·통합 CPU 경로마다 41개 자세를 요청했다. 각 실행의 구독기는 센서별 총 12개 원본 토픽을 직접 확인했다.

| 실행 ID | 통합 CPU 발산 조건 | 검증 |
| --- | --- | --- |
| `dvg-runtime-02-native-ref-off-4` | NativeReference, Noise OFF | 12개 토픽, 원래 ray 귀속, FIRST 기준 비교 |
| `dvg-runtime-02-mesh-off-4` | MeshGuided, Noise OFF | 12개 토픽, 원래 ray 귀속 |
| `dvg-runtime-02-mesh-native-noise-4` | MeshGuided, Native Noise ON | 12개 토픽, 4,637개 선택 리턴의 거리 후처리 원점 오차 최대 21.61 µm (허용 50 µm) |
| `dvg-runtime-02-spacing-off-4` | 사전 생성형 간격, Noise OFF | 12개 토픽, 원래 ray 귀속 |
| `dvg-runtime-02-result-off-4` | 결과 기반 간격, Noise OFF | 12개 토픽, 원래 ray 귀속 |
| `dvg-runtime-02-frustum-static-4` | FrustumMask 238, 예산 57 | 고정 4센서, 통합 zero·Native·CPU, 토픽·layout·payload 및 회계 |
| `dvg-runtime-02-cone-static-4` | EllipticalCone all, 공통 마스크 238, 예산 57 | 고정 4센서, 통합 zero·Native·CPU, 토픽·layout·payload 및 모드 확인 |

이동 시험은 `Run-RGLDivergence.ps1 -Mode moving -SensorCount 4 -Frames 41`에 Variant 1·2·3, `-ResultGuided` 또는 `-NativeNoise`를 적용했다. 고정 메쉬 시험은 `Run-RGLDivergenceRetest.ps1 -Variant 2 -Gate -StaticGate -MeshBudget 57 -MeshOptimization 238`에 `-MeshPath frustum` 또는 `-MeshPath cone -ConeMode all`을 적용했다. 기능 검증의 결과는 장시간 지연·busy-drop 판정에 사용하지 않는다.

고정 메쉬의 두 경로 모두 기존 World 재생성 고정 시험과 비교해 선택 리턴 4,637행 및 통합 CPU 토픽 4개의 PointCloud2 payload 해시가 각각 일치했다. 새 고정 시험은 World 유지 조건으로 수행했다.

이동·고정 시험에서 StreetCanyon의 기존 `BP_LidarTesterActor`에 `LidarSensor` 서브오브젝트 로딩 경고가 있었다. 런타임에 생성한 센서는 기대 토픽을 발행했고 구독·데이터 검사 및 회계를 통과했다. 저장된 Blueprint 배치의 동작은 별도 확인 범위다.

[운영 단계 기록](../../PhysicalModels/divergence/stage-records/DVG-RUNTIME-01.md) · [기존 성능 판정](../../PhysicalModels/divergence/stage-records/DVG-RETEST-12.md)
