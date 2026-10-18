# 센서 물리 특성 계획서 교차 검토 및 병렬 구현·병합 평가

- 검토일: 2026-10-18, Asia/Seoul
- 판정: **공통 계약을 먼저 확정하면 순수 계산 모듈의 병렬 개발은 가능하다. 현재 계획 그대로 세 브랜치가 공유 실행 코드까지 각자 완성한 뒤 병합하는 방식은 권장하지 않는다.**
- 검토 범위: 제출 문서, 모듈의 01·02 설계 문서, 공통 현황·로드맵·구현 계약·실험 프로토콜, 실제 선언·graph·publisher 경계, 현재 Git ref 간 소스 차이
- 문서 안의 작업 지시는 검토 대상이다. 이번 검토를 구현·병합·실험 실행 지시로 해석하지 않았다.
- 이 기록은 정적 검토다. 빌드·GPU 실행·ROS 2 수신 시험·실제 merge는 수행하지 않았다. 외부 논문의 원문·수치를 새로 검증한 결과가 아니다.

## 1. 검토 입력과 현재 Git 상태

| 제출 문서 | 원본 모듈 문서 | 동일성 |
|---|---|---|
| [노이즈 구현 계획.md](<C:/Users/user/Desktop/노이즈 구현 계획.md>) | [Noise 04](C:/Users/user/Desktop/GP-noise/Docs/PhysicalModels/noise/04_noise_integrated-implementation-plan.md) | SHA-256 동일 |
| [발산 구현 계획.md](<C:/Users/user/Desktop/발산 구현 계획.md>) | [Divergence 04](C:/Users/user/Desktop/GP-divergence/Docs/PhysicalModels/divergence/04_divergence_integrated-implementation-plan.md) | SHA-256 동일 |
| [감쇠 구현 계획.md](<C:/Users/user/Desktop/감쇠 구현 계획.md>) | [Intensity 04](C:/Users/user/Desktop/GP-intensity/Docs/PhysicalModels/intensity/04_intensity_integrated-implementation-plan.md) | SHA-256 동일 |

검토 시 main HEAD는 `71d1f3d`, Noise는 `0813f29`, Divergence는 `bd51bcb`, Intensity는 `3b543dd`다. 세 feature branch의 추적 소스와 `Config/DefaultRGLUnified.ini`는 main과 차이가 없고, feature branch끼리 추적 tree도 같다. 따라서 **현재 구현 변경의 실제 merge conflict는 관찰되지 않는다. 이후 구현이 충돌 없이 병합된다는 근거는 아니다.**

세 04 문서는 현재 각 branch HEAD의 `git ls-tree`에 없다. 작업 폴더의 문서를 읽을 수 있는 것과 Git 병합으로 전달되는 것은 다르므로, 후속 구현 기준으로 삼으려면 해당 문서를 커밋하거나 명시적으로 인계해야 한다. 기존 main의 로컬 변경은 이번 검토에서 수정하지 않았다.

## 2. 일치하는 핵심 원칙

세 계획은 다음 원칙에서 일치한다.

- Noise, Divergence, Intensity는 독립 모듈이며 native RGL 교차 계산은 공유한다.
- 상위 순서는 angular-ray Noise → Divergence sample/ray 생성·raytrace → compact·candidate 선택 → angular-hitpoint·distance Noise → Intensity → sensor-local 변환·publish다.
- Game Thread snapshot, Worker의 복사값 소유, ray index와 불변 capture metadata에 의한 재매핑, process-global Scene 수명 보장, DropNewest depth 1을 요구한다.
- zero/native/CPU 기준선을 분리하고 동일 출력에 중복 적용하지 않는다.
- 기능 검증, 통계, A/B 성능 측정과 실제 센서 검증을 구분한다.

이 원칙들은 모듈별 순수 함수와 해당 테스트를 분담할 수 있는 기반이다. 아래 미결정 항목은 문서에 언급된 위험도 포함하며, 이미 실행 중 발생한 결함으로 단정하지 않는다.

## 3. 병렬 구현 전에 해결할 문제

### P1-1. 공유 자료형과 실행 adapter의 수정 소유자가 없다

Noise의 단계 3·4, Divergence의 단계 3·4·5, Intensity의 단계 C는 모두 `RGLidarSensorComponent.*`, `RGLUnifiedLidarSubsystem.*`, `RGLPhysicalFeatureTypes.h`에 영향을 준다. 모듈 이름이 다르더라도 서로 겹치는 함수와 구조체를 변경하게 된다. 선언상 `FRGLPhysicalHit`에는 entity/return 식별자와 reflectivity 유효성 등이 아직 없고, 현재 sensor work에는 모듈별 설정 snapshot도 없다.

세 팀이 seed/metadata와 native mode, buffers, publisher를 따로 확장하면 텍스트 충돌을 해결하고도 중복 처리·누락·버퍼 수명 불일치가 남을 수 있다. **공통 schema와 pipeline adapter는 단일 담당자가 관리하고, 세 모듈은 고정된 입출력에 맞춰 순수 계산을 제공하도록 분리해야 한다.** 센서별 설정, baseline 경로 선택과 Scene 실행·갱신·해제 조정도 같은 공통 변경에 포함한다.

근거: [Noise 계획 단계](<C:/Users/user/Desktop/노이즈 구현 계획.md:69>), [Divergence 계획 단계](<C:/Users/user/Desktop/발산 구현 계획.md:51>), [Intensity adapter](<C:/Users/user/Desktop/감쇠 구현 계획.md:60>), [공통 타입](C:/Users/user/Desktop/GP/Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h:23).

### P1-2. Strongest 선택과 최종 Intensity 사이의 기준이 미정이다

Divergence는 Strongest를 후보 선택 단계에서 지원하려 하지만, Intensity는 후보 선택 및 Noise 후처리가 끝난 결과만 평가한다. native strength로 후보를 선택한 뒤 센서별 CPU 모델로 출력 strength를 바꾸면 CPU 모델에서 더 강한 후보가 이미 버려질 수 있다. 예를 들어 native 값이 A=100/B=50이고 CPU 값이 A=10/B=200이면 A를 먼저 선택한 뒤 B를 복구할 수 없다.

고정할 선택지는 다음 둘이다. (1) Strongest는 native 후보 강도로 정의하고 최종 CPU intensity와 다른 판단량임을 명시한다. (2) CPU 센서 응답이 Strongest를 결정해야 한다면 후보별 선택용 점수 평가를 앞단에 두고, 최종 출력 Intensity와의 데이터·stage 계약을 공통 문서와 모듈 01·02에 함께 개정한다. 어느 경우든 distance Noise 이전의 기하 거리와 이후 측정 거리 중 어떤 값을 선택 점수에 쓰는지 정해야 한다. 이번 검토는 처리 순서를 변경하지 않았다.

근거: [Divergence Strongest](<C:/Users/user/Desktop/발산 구현 계획.md:37>), [Intensity 적용 위치](<C:/Users/user/Desktop/감쇠 구현 계획.md:31>), [공통 처리 순서](C:/Users/user/Desktop/GP/Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md:50).

### P1-3. sensor-local 좌표의 길이 단위를 식과 adapter까지 고정해야 한다

Noise는 거리 필드를 m로 두면서 `P'=O+d'·u`, `distance=norm(P'-O)`를 쓴다. 동시에 공통 계약은 UE 위치의 cm 변환 경계를 명시하도록 요구한다. 현재 타입 이름만으로 위치의 길이 단위가 확정되지 않는다. O/P를 UE cm로 구현하면 식에 100배 환산이 필요하다.

공통 타입과 각 adapter에 위치·원점의 길이 단위를 하나로 정하고 식과 예제를 함께 고정해야 한다. UE cm를 유지한다면 `DistanceMeters=0.01*norm(Pcm-Ocm)`, `Pcm'=Ocm+100*dMeters'·u`다. 예를 들어 `(1000,0,0) cm` hit는 10 m이고 거리 1 m 증가 후 위치는 `(1100,0,0) cm`여야 한다. 이 변환 책임을 각 모듈에 중복 부여하지 않는다.

근거: [Noise 입출력 표](<C:/Users/user/Desktop/노이즈 구현 계획.md:38>), [좌표·거리 계약](C:/Users/user/Desktop/GP/Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md:16), [현재 hit 타입](C:/Users/user/Desktop/GP/Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h:26).

### P1-4. 센서별 CPU Intensity가 실제로 적용되는 경로가 아직 정의되지 않았다

Intensity 문서는 native 우선순위가 CPU material 모델을 무력화할 수 있음을 스스로 기록한다. 실제 unified graph는 항상 native intensity field를 회수한다. 모든 유효 native 값을 그대로 최종값으로 채택하면 CPU 모드에서 센서별 DefaultIntensity/material 설정이 결과에 영향을 주지 않을 수 있다. reflectivity 기본값 1에는 별도 존재 flag도 없어 입력 부재와 반사율 1을 구별할 수 없다.

native 관측값과 CPU 모델 입력/최종 출력의 의미를 경로별로 구분하고, material 입력 존재 여부와 fallback, off의 입력 보존 및 별도 zero 조건을 확정해야 한다. model 식과 alpha 의미는 아직 미결정이므로 현재 계획만으로 센서별 CPU 물리 응답 구현에 착수할 수 없다. 단순 default/reference 모델부터 시작할 수 있으나 그 범위·단위·기대값을 먼저 기록해야 한다.

근거: [Intensity 결정 목록](<C:/Users/user/Desktop/감쇠 구현 계획.md:37>), [현재 yield field](C:/Users/user/Desktop/GP/Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp:337), [입력 존재 표현](C:/Users/user/Desktop/GP/Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h:68).

## 4. 통합·검증 단계에서 추가로 막아야 할 문제

### P2-1. 후보와 return의 식별·축약 규칙이 부족하다

세 계획은 sample key와 중복 ray index를 인식하지만, 같은 emitted ray의 여러 return을 구분하는 안정 return 식별자, tie-break, 같은 표면을 맞힌 여러 sample의 중복 처리와 후보 부족 정책이 미정이다. 이 상태에서는 같은 평면의 두 sample을 별개 두 번째 표면 리턴으로 해석하거나, 결과 배열 순서가 바뀌면서 seed/선택이 달라질 수 있다.

원 ray/sample/native return 식별자, 거리·entity 기반 그룹/중복 정의, First/Second/Last의 의미, 동률 정렬, 원래 후보 거리와 Noise 후 거리 보존을 공통 계약에 추가해야 한다. angular-ray는 sample 확장 전에 원 ray에 적용하며, hitpoint/distance Noise가 동일 ray의 복수 return에서 난수를 공유할지 분리할지도 명시한다. 현재 Noise seed에는 return occurrence가 없다. 이는 의도된 상관일 수도 있으므로 독립성 정책 없이 오류라고 단정하지 않는다.

근거: [Noise metadata](<C:/Users/user/Desktop/노이즈 구현 계획.md:43>), [Noise seed](C:/Users/user/Desktop/GP/Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLNoisePreprocessor.h:20), [Divergence grouping](<C:/Users/user/Desktop/발산 구현 계획.md:33>).

### P2-2. raw field와 독립/통합 publisher adapter를 공통으로 연결해야 한다

현재 unified yield는 XYZ/ray-index/intensity만 회수한다. 계획이 요구하는 distance, entity/material lookup, native return identity는 필요한 field를 추가하거나 snapshot에서 복원할 방법을 명시해야 한다. hit entity를 worker에서 UObject 조회로 해결해서는 안 되며, Game Thread에서 준비한 capture별 entity/material 값의 복사본과 연결해야 한다.

unified는 CPU readback 뒤 point 배열을 publisher graph에 재입력하는 경계가 있어 이 경계 앞에 최종 보정 결과를 반영할 수 있다. 반면 독립 native graph는 publisher 뒤 completion yield를 읽는다. 그 readback 뒤의 CPU 보정만 추가하면 이미 ROS 2로 발행된 값은 바뀌지 않는다. 독립 CPU 기준선에는 후처리 완료 뒤 publish하는 adapter가 필요하다. single-topic과 per-sensor topic도 같은 최종 처리 결과에서 만들어야 한다.

CPU divergence 경로에서는 raw sample 교차를 수집할 때 native divergence를 끄고 native 단일-return 수집 정책과 최종 CPU multi-return 정책을 구분해야 한다. 현재 zero-native-divergence + dual 설정은 실행을 거부하므로 기존 설정을 그대로 재사용할 수 없다.

근거: [현재 yield](C:/Users/user/Desktop/GP/Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp:337), [unified publish 입력](C:/Users/user/Desktop/GP/Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp:501), [독립 publish→completion](C:/Users/user/Desktop/GP/Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLidarSensorComponent.cpp:325), [zero divergence와 dual 거부](C:/Users/user/Desktop/GP/Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp:341).

### P2-3. 구조 효과와 모델 효과, 모듈 간 상호작용을 따로 검증해야 한다

I-N 대 U-C는 실행 구조와 물리 알고리즘이 동시에 다르다. native/CPU 차이는 분포 비교에 유용하지만 통합 자체의 동등성을 입증하려면 같은 CPU reference를 쓰는 I-C 대 U-C가 필요하다. Noise는 이를 명시하지만 다른 두 통합 계획의 최소 행렬에는 I-C가 분명하게 포함되지 않는다.

모듈별 단독 조건 외에 조합 조건, sample 수 변경 시 원 ray noise 불변, Strongest+센서별 intensity, dual return+Noise 후처리, fallback/비활성 조합을 추가해야 한다. 각 모듈의 off는 입력 보존, 출력 intensity 0은 별도 실험 조건으로 구분하는 방식이 프로젝트의 비활성 identity 원칙에 맞는다. 모델의 native/CPU 경로 선택은 모듈별로 명시하되 한 공통 native node가 센서별 서로 다른 값을 지원한다고 가정하지 않는다.

GPU 성능 실험은 같은 GPU에서 여러 브랜치가 동시에 실행하지 않도록 순서를 정한다. 워밍업·반복 수 외에 표본 수, 오차·통계 허용차, 누락률과 sample별 비용 한계도 실험 전에 기록한다. 일부 구형 02 문서의 '프로토콜 부재', '허용차는 측정 후 결정' 표현은 현행 공통 문서/04와 정합화해야 한다.

근거: [Noise I-C/U-C](<C:/Users/user/Desktop/노이즈 구현 계획.md:85>), [Intensity 비교 행렬](<C:/Users/user/Desktop/감쇠 구현 계획.md:68>), [프로토콜](C:/Users/user/Desktop/GP/Docs/EXPERIMENT_PROTOCOL.md), [구형 Noise 허용차 서술](C:/Users/user/Desktop/GP/Docs/PhysicalModels/noise/02_noise_core-concepts.md:165).

### P2-4. 파일명과 사본 링크는 전달 시 보완해야 한다

`감쇠 구현 계획.md`는 실제로 Intensity 계획이며 거리 감쇠를 비범위로 선언한다. 담당 업무를 감쇠로 배정하면 문서 범위와 불일치한다. 명칭은 'Intensity/반환 강도'로 정리하고, 실제 거리 감쇠가 필요할 때 별도 범위를 결정해야 한다.

Desktop 사본은 내용이 원본과 같아도 위치가 달라 상대 링크가 모두 끊겼다. Noise는 로컬 링크 22/22, Divergence 10/10, Intensity 15/15가 현재 사본 위치에서 유효하지 않다. 병합 기준은 저장소의 원래 위치에 둔 문서로 삼고, 외부 배포 사본은 절대 링크나 문서 묶음으로 전달해야 한다. 이번 검토는 원본·사본을 변경하지 않았다.

근거: [Intensity 비범위](<C:/Users/user/Desktop/감쇠 구현 계획.md:16>), [Intensity 상대 링크 목록](<C:/Users/user/Desktop/감쇠 구현 계획.md:89>).

## 5. 권장 병렬 작업 범위와 병합 순서

| 작업 | 담당 범위 | 병렬 진행 조건 |
|---|---|---|
| 공통 기반/통합 담당 | 공통 타입·설정 snapshot·안정 ID/sequence·raw yield schema·sidecar·수명/실행 순서·독립/통합 publisher adapter | 먼저 인터페이스를 확정하고 세 브랜치가 같은 기반 commit을 사용한다. 공유 파일 변경은 이 담당자가 모은다. |
| Noise | Angular-ray, Angular-hitpoint, Distance의 순수 계산 및 해당 테스트 | 고정한 단위·seed·return 상관 계약에 맞춘다. 공유 adapter를 독자적으로 다시 작성하지 않는다. |
| Divergence | footprint sample 생성, 실제 후보 grouping/selection의 순수 정책 및 테스트 | 각도 convention·N 의미·중복/동률·Strongest 기준이 고정되어야 한다. |
| Intensity | 경로별 provenance, 결정적 default/material 계산·fallback·값 검증 및 테스트 | native-pass-through와 센서 CPU 모드, 입력 존재·스케일·식·off identity를 고정한다. |

권장 순서는 다음과 같다.

1. 공통 계약 결정 목록을 한 번에 합의하고, 01·02·04와 공통 구현 계약의 차이를 정리한다. 새 04 계획도 Git 인계 대상에 포함한다.
2. 공통 타입·snapshot·adapter 접점을 공통 기반 변경으로 먼저 반영한다. 원래 native 기준선을 보존한다.
3. 세 모듈의 순수 계산·테스트를 병렬 구현한다. 통합 담당자는 공통 wiring을 맡는다. 순수 계산 모듈끼리의 Git 병합 순서 자체는 고정할 필요가 없다.
4. 통합 경로에는 우선 Noise, 다음 Divergence 후보/선택, 다음 Intensity를 단계적으로 활성화한다. Strongest용 입력 계약은 Divergence 활성화 전에 결정되어 있어야 한다. 비활성 모듈은 identity를 보장한다.
5. 각 단계에서 zero/native/CPU 중복, 재매핑, 단위, Scene 수명, 독립/통합 출력과 ROS 2 field를 검증한다. 최종 조합 조건까지 통과한 뒤 동일 GPU의 A/B 측정을 순차 실행한다.

**검토 결론:** 개념 분리와 전체 pipeline 방향은 타당하다. 순수 함수 중심의 병렬 개발은 적합하지만, 공유 adapter·좌표/field·후보 식별·Strongest/Intensity 계약까지 각 브랜치가 독립적으로 결정한 뒤 마지막에 병합하는 계획은 불완전하다. 위 P1 항목을 먼저 고정하고 단일 통합 담당을 두면 충돌과 재작업 위험을 크게 줄일 수 있다.
