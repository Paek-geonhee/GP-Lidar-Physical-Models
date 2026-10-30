# GP 프로젝트 작업 지침

이 지침은 `C:\Users\user\Desktop\GP` 프로젝트 전체에 적용한다. 기본 소통 및 문서 언어는 한국어다.

## 프로젝트 목적

다수의 가상 LiDAR 광선을 하나의 비동기 RGL raytrace로 처리하면서 **센서별 노이즈, 빔 발산, 리턴 정책을 보존**하고, 정확도와 처리시간의 절충을 재현 가능한 실험으로 설명한다. 실센서 데이터와의 비교 전에는 이를 실세계 Sim-to-Real 검증 완료라고 표현하지 않는다.

기획 원문은 [Docs/PROJECT_TACTICS_SOURCE.md](Docs/PROJECT_TACTICS_SOURCE.md), 문서 진입점은 [Docs/README.md](Docs/README.md)다. 작업 전 다음 순서로 확인한다.

1. [현황과 근거](Docs/PROJECT_STATUS.md): 구현된 것과 검증된 것을 구분한다.
2. [목표·일정·우선순위](Docs/PROJECT_ROADMAP.md): 현재 진행 단계와 완료 조건을 확인한다.
3. [구현 설계](Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md): 데이터·좌표·스레드 계약을 따른다.
4. [실험 및 판정 기준](Docs/EXPERIMENT_PROTOCOL.md): 기준선과 비교 조건을 고정한다.

병렬 개발은 [Docs/PARALLEL_DEVELOPMENT_CONVENTION.md](Docs/PARALLEL_DEVELOPMENT_CONVENTION.md)의 `GP-PARALLEL-1`을 따른다. `main`이 공통 계약·하네스·훅·통합 경계의 단일 소유자이며, 별도 Noise·Divergence·Intensity worktree는 서로 충돌 없이 동시에 진행해야 하는 기능 구현·자료 조사 작업에만 임시로 생성한다. 각 worktree는 소유 모듈만 변경하고, 완료·검증 즉시 `main`에 병합한 뒤 회수한다. 공통 파일을 feature worktree에서 임의로 수정하거나 다른 worktree 경로를 직접 변경하지 않는다. 생성된 worktree의 역할과 금지 경로는 `.codex/parallel-worktree.json` 및 하네스 훅이 검사한다.

기획 의도는 원문, 현재 동작은 실제 소스·설정, 완료 판정은 검증 기록을 근거로 한다. 오래된 문서와 코드가 다르면 차이를 기록하고 관련 문서를 갱신한다. 제안 클래스·API·측정 수치를 이미 구현되었거나 측정된 것으로 쓰지 않는다.

## 현재 개발 방향

- 기반 Scene, 센서 컴포넌트, 통합 실행, ROS 2 발행은 구현되어 있다. 다시 만드는 일보다 센서별 특성 보존에 집중한다.
- 1차 목표: 2026-10-26까지 광선 각도·히트포인트 각도·거리 노이즈 3종의 전·후처리, 10개 센서 데모, 통계 검증 및 A/B 측정.
- 2차 목표: 2026-11-23까지 센서별 보조 광선과 리턴 선택, 정확도·성능 비교. 일정의 연도는 기획 원문에 없으므로 현재 프로젝트 기준일에 따라 2026년으로 해석했다.
- RGL은 공유 장면과 GPU 교차 계산에 계속 사용한다. 제안 경로에서는 RGL의 노이즈·발산·리턴 특성 API 의존성을 전·후처리로 이동한다. 기존 native 경로는 비교 기준선으로 유지한다.
- CUDA kernel, RGL fork, DataAsset 프로파일, 이종 주기 스케줄링, 감쇠 모델 확대는 1차 목표의 필수 선행 작업으로 만들지 않는다. 측정 결과나 명시적 작업 범위에 따라 확장한다.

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
- [계획: 설계 결정 확정, 구현 전] B 구조를 적용해 센서 관리자 World Subsystem이 센서별 `CaptureSequence`와 측정 이력을 관리한다. 개별 센서와 통합 연산 subsystem은 관리자에게 유효 요청마다 번호를 발급받으며 busy-drop도 번호를 소비한다. 같은 World의 동일 등록 센서는 반복/예열/경로 전환에도 번호를 유지하고 새 World에서 새 번호 체계를 시작하는 A 방식을 우선 채택한다. 전체 센서 등록과 통합 참여 목록을 분리하고 모드 전환 시 ID·키·sequence를 유지한다. 추가/수정할 코드 경계는 `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md` §1.6을 따른다. 반복 비교는 동일 World 경로 전환과 매 조건 World 재생성·예열을 모두 사용하며 `Docs/EXPERIMENT_PROTOCOL.md` §2.4에 따라 구간별 비용을 분리한다.
- 좌표 변환은 `FRGLCoordinateConverter`를 따른다. UE cm·왼손 좌표에서 RGL m·오른손 좌표로 변환하며 Y 부호가 바뀐다. 센서 원점을 월드 원점으로 대신하지 않는다.
- [계획: 설계 결정 확정, 구현 전] CPU Noise 내부의 위치·원점·거리 계산은 m로 통일한다(A 방식). UE/공용 snapshot의 위치·원점은 cm, 거리 필드는 m를 유지하고 Noise 진입·반환 경계에서 변환한다. 내부 m 값을 cm 입력의 RGL converter에 직접 넘기거나 Y 부호·스케일을 중복 변환하지 않는다. 상세 경계·불변식은 `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md` §2.1을 따른다.
- Compact 이후 배열 위치로 센서를 추측하지 않는다. `RGL_FIELD_RAY_IDX_U32`와 capture별 불변 메타데이터로 원래 센서·광선을 복원한다. dual return에서는 한 ray index가 여러 번 나올 수 있다.
- 같은 출력의 동일 물리 특성에 CPU 모델과 native 효과를 중복 적용하지 않는다. 특정 특성을 전처리기로 구현할 때 나머지 특성은 RGL API로 적용하며, 전처리기별 독립 선택 플래그로 API/CPU 경로를 전환한다. 특성 자체의 활성값과 경로 선택을 분리하고 특성별 zero/native/CPU 경로를 기록한다. 다른 특성을 API로 고정한 단일 전처리기 전환의 정확도·성능 비교를 필수로 수행한다. 제안 플래그와 비교 행렬은 `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md` §5.1–5.2 및 `Docs/EXPERIMENT_PROTOCOL.md` §2.3을 따른다.
- 난수 키는 반복별 고정 CPU ExperimentSeed와 센서 최초 구성 때 자동 생성·저장한 GUID `StableSensorId`(계획: FGuid 128비트)·capture sequence·local ray·모델 종류를 포함한다. 관리자가 자동 발급한 관리용 `SensorId`와 구분하고 등록 시 두 ID를 연결한다. Actor 런타임 이름이나 등록 순서만으로 재현성을 정의하지 않는다. 고정 실험 키 전달 필드·seed adapter는 [계획]이며 현재 구현 완료로 간주하지 않는다.
- [계획: 설계 결정 확정, 구현 전] 센서 관리자는 `UWorldSubsystem`으로 두고 센서 초기화 전에 준비한다. 해당 World의 정상 센서에 단조 증가 ID를 발급하고 약한 참조로 등록하여 World 안에서 전역 관리한다. 동일 등록 센서의 재요청은 기존 ID를 반환하고, 해제된 ID는 World 수명 동안 재사용하지 않으며 World 종료 시 정리한다. 센서 설정에 저장된 고정 실험 키와의 연결 및 남은 세부 계약은 `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md` §1.4를 따른다.
- 거리 보정 후 XYZ와 distance를 함께 갱신한다. [계획: 2026-10-24 사용자 결정, 구현 전] Distance 보정 결과는 RGL처럼 음수도 그대로 저장하며 clamp/drop/abs를 추가하지 않는다. 보정 직전 방향 u에 대해 `P_out=O+d_out*u`, `norm(P_out-O)=abs(d_out)`로 검사하고 norm으로 signed 거리 필드를 덮어쓰지 않는다. 상세 계약·회귀는 Noise 통합 구현 계획 §3.2를 따른다. angular-ray와 angular-hitpoint를 서로 대체 가능한 모델로 취급하지 않는다.
- 발산과 multi-return은 교차 후보가 필요하다. 하나의 hit를 후처리해 숨겨진 다른 표면의 리턴을 만들 수 있다고 주장하지 않는다.
- 기본 설정 변경 시 C++ defaults, INI, 테스트, 실행 문서를 함께 확인한다. native DLL이나 외부 checkout 교체는 명시적 구현 작업으로 취급하고 버전·해시를 기록한다.

## 물리 특성 모듈 작업 및 문서 규약

프로젝트의 1차 센서 특성은 **Noise, Divergence, Intensity**의 세 모듈로 분리한다.
세 모듈을 하나의 보정 함수로 합치지 않으며, 각 모듈은 독립적으로 활성화·비활성화하고
센서별 파라미터와 검증 조건을 가져야 한다. Angular-ray, Angular-hitpoint, Distance는
세 개의 동급 모듈이 아니라 `Noise` 모듈 안의 서로 다른 하위 모델이다.

1. **Noise 모듈**
   - **Angular-ray 하위 모델**은 raytrace 전에 센서별 ray pose에 RGL 선택 축 Gaussian
     회전(Y→X, A 방식)을 적용한다. UE basis는 C의 켤레 변환으로 맞추며 azimuth/elevation
     직접 가산·clamp로 대체하지 않는다. 센서-local 원점·방향, 월드 변환 시점,
     평균·표준편차 단위를 명시하고 `StableSensorId + capture sequence + local ray index +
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
- [공통 시각화 규약: 2026-10-27 확정] 물리 특성의 신규/재검증은 렌더링 없는 실제 PIE(-NullRHI)에서 **개별 RGL·통합 RGL·통합 전처리** 3케이스에 서로 다른 설정의 센서 4개(A/B/C/Off)를 배치해 기능·수신·시각 유효성을 확인한 뒤, 실제 테스트 씬의 센서 10개(3/3/3/1)로 같은 비교를 확대한다. ROS 2 checker 구독 준비 → PIE 원본 발행/모든 기대 topic 검사 통과 → RViz2 직접 구독/live 캡처 순서를 지키고 replay/relay 재발행·원본 field/XYZ 수정은 금지한다. 단계별 raw·manifest·수신 검사·PNG/GIF/MP4·frame 갱신/재생 QA를 실행 ID로 연결한다. 기존 통합 RGL의 특성 손실은 진단으로 보존하며 과거 offscreen 결과나 표시용 fps를 새 검증/성능 통과로 승격하지 않는다. 상세 게이트와 현재 하네스 미지원 범위는 [공통 규약 §10](Docs/PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약), [실험 프로토콜 §3.5](Docs/EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)를 따른다.
- 완료 시 변경 내용, 검증한 범위, 남은 한계를 보고한다. 구현이 진행되면 현황·로드맵도 같이 갱신한다.

## 단계 기반 구현·커밋 규칙

- 물리 모듈 구현은 해당 모듈 `04_*_integrated-implementation-plan.md`의 stage와 `progress.json`을 작업 단위로 사용한다. 구현 변경은 임의의 큰 묶음으로 커밋하지 않는다.
- 구현 source/test를 커밋할 때는 같은 커밋에 해당 모듈 `progress.json` 갱신을 포함한다. 갱신에는 대응 stage의 상태, 근거와 관련 test 결과를 기록한다.
- 구현 커밋에는 `Docs/PhysicalModels/<module>/stage-records/<STAGE-ID>.md`도 함께 포함한다. 기록에는 `핵심 개념과 설계`, `트러블슈팅`, `자동화 테스트 결과`, `커밋 확정 근거`를 반드시 작성하고, `progress.json` stage의 `documentation.path`, `coreConcepts`, `design`, `troubleshooting`, `testResults`, `commitRationale`와 연결한다. 템플릿은 `Docs/PhysicalModels/STAGE_IMPLEMENTATION_RECORD_TEMPLATE.md`를 사용한다.
- 대응 stage가 `[검증]` 또는 `[측정]`이 아니거나 관련 test 중 하나라도 `not_run`, `blocked`, `failed`이면 구현 커밋을 금지한다. 모든 관련 test가 `passed`이고 stage 완료 근거가 있어야 한다.
- `.codex/hooks/gp_tactics_harness_hook.py`의 Codex PreToolUse 검사와 `.githooks/pre-commit`의 Git 검사 모두 위 규칙을 적용한다. 구현 경로가 아닌 계획·자료 조사 문서 커밋은 계획 상태를 유지할 수 있지만, 구현 완료로 표시하지 않는다.
- 커밋 전에 stage 구현 → 관련 검증 실행 → `progress.json` 갱신 → `git add` → commit 순서를 지킨다. 검증을 커밋 후에 수행하거나 문서·도구 검사만으로 `[검증]`을 기록하지 않는다.
- 원본 하네스 뷰어는 `.githooks/pre-commit`의 기존 게이트 결과와 `post-commit`의 완료 HEAD를 `Scripts/Sync-GPHarnessLive.py`를 통해 `Artifacts/HarnessLive/state.json`·`state.js`에 게시한다. 뷰어 갱신 실패가 게이트의 기존 종료 코드를 바꾸면 안 된다. 게이트의 staged 검사와 뷰어의 작업 트리 표시는 구분한다.
- 위 로컬 상태 경로와 생성된 루트 `HarnessViewer.html`은 Git에서 제외한다. 수동 갱신을 검사 통과나 물리 모델 검증 기록으로 승격하지 않는다. 실행·데이터 계약은 `Docs/HARNESS_SHARE_GUIDE.md`를 따른다.

## 작업 범위 보호

`Content`의 기존 레벨·Blueprint와 native 바이너리를 문서 정리 과정에서 수정하지 않는다. `Binaries`, `Intermediate`, `DerivedDataCache`, `Saved`, `tmp`, `output`, `.vs`, `.codex` 등의 생성물·사용자 설정을 일괄 삭제하거나 재작성하지 않는다. 기존 벤치마크 장면 생성 스크립트는 asset을 저장하므로 목적 없이 실행하지 않는다. 원시 실험 기록은 덮어쓰지 않고 실행 ID별로 보관한다.
