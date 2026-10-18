# GP 프로젝트 작업 지침

이 지침은 `C:\Users\user\Desktop\GP` 프로젝트 전체에 적용한다. 기본 소통 및 문서 언어는 한국어다.

## 프로젝트 목적

다수의 가상 LiDAR 광선을 하나의 비동기 RGL raytrace로 처리하면서 **센서별 노이즈, 빔 발산, 리턴 정책을 보존**하고, 정확도와 처리시간의 절충을 재현 가능한 실험으로 설명한다. 실센서 데이터와의 비교 전에는 이를 실세계 Sim-to-Real 검증 완료라고 표현하지 않는다.

기획 원문은 [Docs/PROJECT_TACTICS_SOURCE.md](Docs/PROJECT_TACTICS_SOURCE.md), 문서 진입점은 [Docs/README.md](Docs/README.md)다. 작업 전 다음 순서로 확인한다.

1. [현황과 근거](Docs/PROJECT_STATUS.md): 구현된 것과 검증된 것을 구분한다.
2. [목표·일정·우선순위](Docs/PROJECT_ROADMAP.md): 현재 진행 단계와 완료 조건을 확인한다.
3. [구현 설계](Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md): 데이터·좌표·스레드 계약을 따른다.
4. [실험 및 판정 기준](Docs/EXPERIMENT_PROTOCOL.md): 기준선과 비교 조건을 고정한다.

병렬 개발은 [Docs/PARALLEL_DEVELOPMENT_CONVENTION.md](Docs/PARALLEL_DEVELOPMENT_CONVENTION.md)의 `GP-PARALLEL-1`을 따른다. `main`이 공통 계약·하네스·훅·통합 경계의 단일 소유자이며, Noise·Divergence·Intensity worktree는 각자 소유 모듈만 변경한다. 공통 파일을 feature worktree에서 임의로 수정하거나 다른 worktree 경로를 직접 변경하지 않는다. 현재 worktree의 역할과 금지 경로는 `.codex/parallel-worktree.json` 및 하네스 훅이 검사한다.

기획 의도는 원문, 현재 동작은 실제 소스·설정, 완료 판정은 검증 기록을 근거로 한다. 오래된 문서와 코드가 다르면 차이를 기록하고 관련 문서를 갱신한다. 제안 클래스·API·측정 수치를 이미 구현되었거나 측정된 것으로 쓰지 않는다.

## 현재 개발 방향

- 기반 Scene, 센서 컴포넌트, 통합 실행, ROS 2 발행은 구현되어 있다. 다시 만드는 일보다 센서별 특성 보존에 집중한다.
- 1차 목표: 2026-10-26까지 광선 각도·히트포인트 각도·거리 노이즈 3종의 전·후처리, 10개 센서 데모, 통계 검증 및 A/B 측정.
- 2차 목표: 2026-11-23까지 센서별 보조 광선과 리턴 선택, 정확도·성능 비교. 일정의 연도는 기획 원문에 없으므로 현재 프로젝트 기준일에 따라 2026년으로 해석했다.
- RGL은 공유 장면과 GPU 교차 계산에 계속 사용한다. 제안 경로에서는 RGL의 노이즈·발산·리턴 특성 API 의존성을 전·후처리로 이동한다. 기존 native 경로는 비교 기준선으로 유지한다.
- CUDA kernel, RGL fork, DataAsset 프로파일, 이종 주기 스케줄링, intensity/감쇠 모델 확대는 1차 목표의 필수 선행 작업으로 만들지 않는다. 측정 결과나 명시적 작업 범위에 따라 확장한다.

## 코드 위치와 환경

| 위치 | 역할 |
| --- | --- |
| `Plugins/RGLUnreal/Source/RGLUnreal/Public` 및 `Private` | 핵심 LiDAR·Scene·통합 실행 코드 |
| `Private/Tests` (위 모듈 내부) | 기존 `RGL.*` Unreal Automation 테스트 |
| `Plugins/RGLUnreal/Source/RGLROS2Test` | ROS 2 smoke 및 기존 standalone FPS 측정 |
| `Plugins/RGLUnreal/Source/ThirdParty/RGL` | 고정 native 헤더·import library·DLL |
| `Config/DefaultRGLUnified.ini` | 통합 실행 및 공통 센서 특성 설정 |
| `Scripts` / `Content/Python/init_unreal.py` | 실행·환경 설정·장면 생성 |
| `Content/RGLBenchmarks/Maps` | 기존 5개 벤치마크 장면 |

프로젝트 기준은 UE 5.8, Win64, ROS 2 확장 포함 RGL 0.21.0, CUDA 12.8, OptiX 7.2, ROS 2 Jazzy, `rmw_fastrtps_cpp`, domain 42다. native 출처 commit은 플러그인 README의 `d615cd52fcf34bbe14a300375296d55fc9455c1e`다. 이것은 현재 최신 버전이라는 뜻이 아니다. 머신별 설치 경로와 DLL 의존성은 [환경 문서](Docs/ROS2_RVIZ2_ENVIRONMENT.md)를 확인한다.

## 구현 규칙

- 실제 클래스 이름 `URGLidarSensorComponent`, `URGLUnifiedLidarSubsystem`, `URGLSceneSubsystem`, `FRGLCoordinateConverter`를 사용한다. 과거 문서의 `URGLIntegratedLidarSubsystem` 등은 구현된 이름이 아니다.
- UObject 조회와 설정·pose 스냅샷은 Game Thread에서 한다. Worker에는 값과 배열을 복사해 전달하고 UObject를 직접 접근하지 않는다.
- 현재 기본 Scene은 process-global이다. 독립 센서의 lock만으로 통합 실행·Scene 갱신까지 직렬화된다고 가정하지 않는다. 공유 native 실행·갱신·해제의 순서 보장을 먼저 설계하고 회귀 검증한다.
- 작업 중인 graph를 수정·파괴하지 않는다. 모드 변경, 센서 해제, World 종료 때 pending 작업을 정리하고 Scene 수명까지 확인한다.
- 현재 busy 정책은 실행 중 새 capture를 버리는 `DropNewest`, depth 1이다. 변경 시 dropped/완료 scan 수와 latency 비교 조건을 함께 갱신한다.
- 좌표 변환은 `FRGLCoordinateConverter`를 따른다. UE cm·왼손 좌표에서 RGL m·오른손 좌표로 변환하며 Y 부호가 바뀐다. 센서 원점을 월드 원점으로 대신하지 않는다.
- Compact 이후 배열 위치로 센서를 추측하지 않는다. `RGL_FIELD_RAY_IDX_U32`와 capture별 불변 메타데이터로 원래 센서·광선을 복원한다. dual return에서는 한 ray index가 여러 번 나올 수 있다.
- CPU 센서 모델과 native 노이즈를 같은 출력에 중복 적용하지 않는다. zero-noise, 공통 native, 센서별 CPU 경로를 구분한다.
- 난수 키는 안정된 실험 센서 ID·capture sequence·local ray·모델 종류를 포함한다. Actor 런타임 이름이나 등록 순서만으로 재현성을 정의하지 않는다.
- 거리 보정 후 XYZ와 distance를 함께 갱신한다. angular-ray와 angular-hitpoint를 서로 대체 가능한 모델로 취급하지 않는다.
- 발산과 multi-return은 교차 후보가 필요하다. 하나의 hit를 후처리해 숨겨진 다른 표면의 리턴을 만들 수 있다고 주장하지 않는다.
- 기본 설정 변경 시 C++ defaults, INI, 테스트, 실행 문서를 함께 확인한다. native DLL이나 외부 checkout 교체는 명시적 구현 작업으로 취급하고 버전·해시를 기록한다.

## 물리 특성 모듈 작업 및 문서 규약

프로젝트의 1차 센서 특성은 **Noise, Divergence, Intensity**의 세 모듈로 분리한다.
세 모듈을 하나의 보정 함수로 합치지 않으며, 각 모듈은 독립적으로 활성화·비활성화하고
센서별 파라미터와 검증 조건을 가져야 한다. Angular-ray, Angular-hitpoint, Distance는
세 개의 동급 모듈이 아니라 `Noise` 모듈 안의 서로 다른 하위 모델이다.

1. **Noise 모듈**
   - **Angular-ray 하위 모델**은 raytrace 전에 센서별 ray 방향의 수평(azimuth)·수직
     (elevation) 각도에 Gaussian 오차를 적용한다. 센서-local 방향, 월드 변환 시점,
     평균·표준편차 단위를 명시하고 `SensorId + capture sequence + local ray index +
     angular-ray`를 난수 키에 포함한다.
   - **Angular-hitpoint 하위 모델**은 raytrace 및 hit compact 이후, 좌표계 변환·publish
     전에 hitpoint 각도 오차를 적용한다. Angular-ray와 대체하지 말고 hitpoint XYZ·
     distance·ray index의 동기화 계약을 정의한다.
   - **Distance 하위 모델**은 hitpoint 결과에 거리 편향과 거리 의존 표준편차를 적용한다.
     보정 후 `distance`와 XYZ를 같은 ray 방향 기준으로 함께 갱신하며 Angular-hitpoint
     결과를 덮어쓰지 않는다.
   - Noise 모듈은 zero-noise identity, 센서별 분포, 평면·경계 표적의 오차 통계,
     고정 seed 반복 일치, 독립/통합 경로 A/B를 검증한다. RGL native noise와 CPU Noise를
     동일 출력에 중복 적용하지 않는다.
2. **Divergence 모듈**
   - 수평·수직 beam footprint와 센서별 보조 ray/sample 정책을 정의하고, 원래 ray와
     sample의 관계를 `SensorId`, 원래 local ray index, divergence sample index로
     보존한다.
   - 발산은 하나의 hit를 후처리해 숨겨진 표면을 만들어내는 방식으로 구현하지 않는다.
     실제 교차 후보를 생성·수집한 뒤 return 정책과 결합하며, compact 이후에도
     `RGL_FIELD_RAY_IDX_U32`와 capture별 불변 메타데이터로 센서와 ray를 복원한다.
   - zero divergence identity, 가는 표적·경계의 후보 수와 공간 분포, sample 배수,
     독립/통합 정확도와 처리시간을 검증한다. Multi-return은 Divergence 모듈의 후보
     계약에 의존하는 별도 출력 정책으로 기록한다.
3. **Intensity 모듈**
   - hit와 material/entity 정보에서 출력 intensity를 계산하는 입력·우선순위를 정의한다.
     현재 범위의 `DefaultIntensity`와 `ReflectivityAlpha`를 공통/native 기준선과
     센서별 CPU 경로로 구분하고, 감쇠 모델 확대는 별도 결정 없이는 1차 선행 작업으로
     만들지 않는다.
   - intensity는 Noise의 거리 보정이나 Divergence의 후보 생성을 대신하지 않는다.
     후보 선택과 필요한 거리·reflectivity 정보가 확정된 뒤 intensity를 평가하고,
     PointCloud 및 ROS 2 field에 동일한 값을 전달한다.
   - material 반사율·기본값·거리 조건별 field 값, zero/default identity, 센서별 차이,
     독립/통합 경로 A/B와 publisher의 point count·frame·topic 분리를 검증한다.

세 모듈의 기본 처리 순서는 `Noise(angular-ray 전처리) → Divergence sample/ray 생성
및 raytrace → hit compact·candidate 선택 → Noise(angular-hitpoint·distance 후처리)
→ Intensity 평가 → sensor-local 변환·publish`로 고정한다. 순서를 바꾸면 해당 설계
문서와 실험 기준을 함께 갱신한다. 비교에는 반드시 `zero`, `공통 native`, `센서별 CPU`
경로를 모듈별로 별도 조건으로 둔다.

각 모듈 작업은 다음 순서로 진행한다.

1. 해당 모듈의 설정·데이터 계약과 적용 stage를 먼저 확정한다. 입력·출력 필드, 단위,
   좌표계, Game Thread/Worker 소유권, seed 또는 sample 식별자, compact 이후 재매핑
   규칙을 기록한다.
2. 센서 단위의 순수 계산 경로를 구현하고 모듈 비활성 상태에서 입력을 보존하는 테스트를
   추가한다. 그 다음 통합 실행에 연결하며, worker에서 UObject를 조회하지 않는다.
3. 분포·경계·오류 처리·재현성을 기능 테스트로 검증하고, 10개 센서 데모와 동일 조건의
   독립/통합 A/B 성능·정확도 측정을 수행한다.
4. 측정 전후에 실행 ID별 원시 데이터를 보존하고, 결과가 해당 모듈의 기준을 통과하지
   않으면 모듈 완료로 표시하지 않는다.

모듈 관련 문서는 다음 규약을 따른다.

- 각 모듈은 자료 수집과 초기 계획을 담는 `01_<module>_research-plan.md`, 핵심 개념·
  설계 결정을 담는 `02_<module>_core-concepts.md`, 활용 논문과 권위 자료의 핵심을 요약하는
  `03_<module>_literature-summary.md`를 유지한다. `<module>`은 `noise`, `divergence`,
  `intensity` 중 하나를 사용한다. 첫 문서는 외부 자료, 기존 RGL API와의 차이, 후보 방식,
  위험, 단계별 완료 조건을 기록하고, 둘째 문서는 데이터 흐름·수식·의사코드·입출력 계약·
  테스트 불변식과 미결정 사항을 기록하며, 셋째 문서는 출처별 핵심 주장·적용 가능성·한계를
  기록한다.
- 설계와 구현은 해당 모듈의 01·02 문서를 모두 근거로 삼고, 03 문서는 근거 추적과 한계
  검토를 위한 보조 자료로 사용한다. 문서 하나만 읽고 API, 클래스, 파라미터 또는 측정값을
  추가하지 않으며, 계약·알고리즘·완료 조건이 바뀌면 관련 문서를 같은 변경에서 갱신한다.
  각 문서는 다른 두 물리 특성의 설계 근거를 대신하지 않는다.
- 자료 수집은 출처 URL·문서/커밋 식별자·접근일·관련 범위를 남긴다. 외부 자료의 설명과
  프로젝트에서 실제로 검증한 동작을 구분하고, 출처가 없거나 재현하지 못한 주장은
  `[계획]` 또는 `[보류]`로 표시한다.
- `Docs/PROJECT_STATUS.md`에는 현재 구현·검증된 범위만, `Docs/PROJECT_ROADMAP.md`에는
  목표·순서·완료 조건만, `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md`에는 데이터·좌표·스레드
  계약만, `Docs/EXPERIMENT_PROTOCOL.md`에는 비교 조건·측정·판정 기준만 기록한다.
  문서가 없거나 경로가 바뀌면 새 사실을 임의로 채우지 말고 상태를 명시한다.
- Noise, Divergence, Intensity의 각 문서 섹션에는 최소한 `목적/비범위`, `적용 stage`,
  `입출력·단위·좌표계`, `난수 키 또는 sample 식별자`, `zero/native/CPU 기준선`,
  `테스트와 완료 조건`, `근거·실행 ID`, `남은 한계`를 포함한다. Noise 내부의
  Angular-ray, Angular-hitpoint, Distance 하위 모델은 각각의 적용 위치와 검증 결과를
  별도로 기록한다.
- 상태 표현은 `[계획]`, `[구현]`, `[검증]`, `[측정]`, `[보류]`를 사용한다. 빌드 통과를
  통계 검증이나 성능 측정 완료로 표현하지 않으며, 실센서 비교 전 Sim-to-Real 검증
  완료라고 표현하지 않는다.
- 설정·C++ default·테스트·실행 문서 중 하나라도 바뀌면 같은 변경에서 관련 모듈의
  링크, 기본값, 파라미터 단위, 실제 실행 명령을 함께 확인한다. 측정값은 조건, 반복 수,
  warm-up, 하드웨어·소프트웨어 식별자와 원시 데이터 경로를 함께 기록하고 덮어쓰지 않는다.

## 검증과 기록

- 문서 변경은 링크·경로·소스 식별자·현재/계획 표현을 확인한다. 문서만 바뀌었으면 GPU 빌드나 장시간 성능 실험을 필수로 실행하지 않는다.
- 센서/Scene 코드 변경은 Editor 빌드와 관련 `RGL.*` 기능 회귀를 실행한다. Game target에 영향을 주면 Game target도 빌드한다.
- `Scripts\Run-RGLSceneTests.cmd`는 이름과 달리 현재 **전체 `RGL.*`**를 실행하고 FPS 시험도 포함한다. 실제 명령 범위는 `-Inner.cmd`에서 확인한다.
- GPU raytrace는 `-NullRHI`에서도 CUDA와 ROS 2 native 의존성이 필요하다. 기능 테스트 통과와 렌더링 FPS 성능 판정을 구분한다.
- 통계·성능 실험은 [프로토콜](Docs/EXPERIMENT_PROTOCOL.md)의 동일 조건·워밍업·반복·원시 데이터 규칙을 따른다. `rgl_graph_run()` 호출 시간만 GPU 완료 시간으로 보고하지 않는다.
- native publisher 완료는 외부 subscriber 수신 확인과 다르다. frame, timestamp, point count, topic별 분리를 별도로 확인한다.
- 완료 시 변경 내용, 검증한 범위, 남은 한계를 보고한다. 구현이 진행되면 현황·로드맵도 같이 갱신한다.

## 작업 범위 보호

`Content`의 기존 레벨·Blueprint와 native 바이너리를 문서 정리 과정에서 수정하지 않는다. `Binaries`, `Intermediate`, `DerivedDataCache`, `Saved`, `tmp`, `output`, `.vs`, `.codex` 등의 생성물·사용자 설정을 일괄 삭제하거나 재작성하지 않는다. 기존 벤치마크 장면 생성 스크립트는 asset을 저장하므로 목적 없이 실행하지 않는다. 원시 실험 기록은 덮어쓰지 않고 실행 ID별로 보관한다.
