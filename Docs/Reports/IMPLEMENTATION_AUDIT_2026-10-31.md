# 구현·계획 진척 및 검증 공백 점검 — 2026-10-31

main HEAD `5799fec`와 미커밋 작업 트리를 함께 점검했다. 현재 상태의 기준은 [PROJECT_STATUS](../PROJECT_STATUS.md), 목표·완료 조건은 [로드맵](../PROJECT_ROADMAP.md), 계약은 [구현 계획](../SENSOR_MODEL_IMPLEMENTATION_PLAN.md), 판정은 [실험 규약](../EXPERIMENT_PROTOCOL.md)이다. 각 모듈의 01·02·04와 progress 기록을 실제 소스·기존 실행 산출물에 대조했다.

이번에는 정적 대조·SHA 확인·진척 도구 시험만 수행했다. 새 Unreal 빌드, 물리 통계 실험, GPU 성능 측정, live PIE/ROS/RViz 재검증은 실행하지 않았다. 기존 측정값은 해당 실행일의 결과다. 소스·설정·native 바이너리·asset·progress 상태·Git index는 변경하지 않았다.

## 1. 전체 판정

Noise의 세 CPU 계산과 통합 FIRST adapter는 구현·범위 한정 검증 근거가 있다. Divergence/Intensity의 CPU 모델은 선언·계획 단계다. 최종 센서별 특성 보존, 모든 native 기능과의 Noise 호환성, 전체 정확도·성능 및 실센서 비교의 완료 근거는 없다. 1차 목표의 일부 산출물은 확보했지만 목표 전체 완료로 판정하지 않는다.

| 모듈 | stage 수 | 검증/측정 상태이면서 관련 시험 전부 passed | 누적 시험 기록 | 실제 구현 범위 |
|---|---:|---:|---|---|
| Noise | 20 | 10 | 104개: passed82 / not_run17 / blocked5 | Angular-ray 순수 계산·독립/통합 adapter, Hitpoint/Distance 순수 계산·통합 FIRST 후처리, hash/geometry 최적화 |
| Divergence | 8 | 0 | 11개: not_run5 / blocked6 | public 타입·BuildSamples 선언·S0 문서 계약; CPU sample 생성·후보 수집 adapter 없음 |
| Intensity | 8 | 0 | 12개: not_run10 / blocked2 | public 타입·Apply 선언·S0 조사; CPU evaluator·adapter 없음 |

이는 progress.json의 기록 집계다. stage별 크기·범위가 다르고 후속 실험 stage가 추가되어 있으므로 10/20을 Noise 구현 완료율 50%로 해석하지 않는다. `[측정]`인 N-AR-03에도 유효 U-native 기준선 시험 하나가 blocked다. Divergence의 `[구현]` 2개와 Intensity의 `[구현]` 1개는 선언·문서·조사 산출물이며 CPU 기능 완성이 아니다.

근거: [Noise progress](../PhysicalModels/noise/progress.json), [Divergence progress](../PhysicalModels/divergence/progress.json), [Intensity progress](../PhysicalModels/intensity/progress.json).

## 2. 확인된 Noise 성과의 유효 범위

- 최신 측정의 `source-before-performance.json` 58개 파일을 현재 소스·설정·Editor/native DLL·map과 다시 해시 비교해 모두 일치했다. 측정 당시 소스와 현재 작업 트리 사이의 임의 차이를 가정할 필요는 없다. 다만 이 소스가 Git HEAD에 모두 들어 있다는 뜻은 아니다.
- `noise-opt-geometry-contract-20261030-02`는 scalar 2/2, `noise-opt-runtime-accuracy-20261030-04`는 기존 회귀 포함 7/7이며 모두 warning/failed/notRun 0 기록이다. compute/keep/recreate 최종 실행도 각각 1/1 성공 기록이다.
- 기존 CPU reference 대비 최적화 경로의 실제 4→10센서 점 4,674,328개에서 XYZ/signed distance bit 일치와 원본 ROS 수신 192phase 통과를 기록했다. native RNG와 CPU RNG의 표본별 일치를 검증한 결과가 아니다.
- 순수 CPU 계산 35.60% 감소, 실제 worker 후처리 keep26.35%·recreate33.62% 감소는 기존 3회 paired 측정 범위의 근거다. 전체 latency 감소율의 95% 구간은 두 World 조건 모두 0을 포함하므로 전체 지연 개선은 입증하지 못했다. 고정 10Hz·drop0은 포화 처리량 증가의 증거가 아니다.
- native API 재현은 정상 입력 영역의 기하·분포 비교 범위다. 0/음수/거리 field와 XYZ가 불일치하는 입력에서는 CPU와 native 의미 차이가 있으며 전 입력의 API 복제 완료가 아니다.

수치·원시 경로·표본/반복·한계는 [최적화 보고서](NoiseOptimization_2026-10-30/README.md)와 [N-API-RAY-ACCURACY](../PhysicalModels/noise/stage-records/N-API-RAY-ACCURACY.md)를 따른다. 이번 점검에서 이 물리 시험을 다시 실행한 것은 아니다.

## 3. 우선 해결할 공백

### A. 최신 구현이 작업 트리에만 있어 Git 재현성이 미완료

Noise 핵심 cpp, capture 관리자, 운영 adapter와 새 테스트 일부가 미커밋이다. 이전 선별 커밋 후 원래 신규 파일 56개가 staging에 남아 있고 추가 untracked Noise 테스트도 있다. 빌드된 DLL·소스 해시는 보존됐으나 HEAD만 checkout하면 최신 Noise 구현을 재현할 수 없다.

N-02는 `[구현]`, N-UT-02는 `blocked`다. N-01/N-03/N-04/N-05/N-06에도 미완료 요구가 있다. 완료된 N-AR/N-HPD/N-OPT가 같은 파일을 확장했어도 legacy 요구를 자동 충족시키지 않는다. 이전 커밋 검토 문서의 N-UT-02 `not_run` 오기는 `blocked`로 바로잡았다.

조치: 기존 실행과 각 원래 요구의 coverage 표를 먼저 만든다. 이미 있는 직렬화·key·분포·adapter 시험 근거는 연결하고, 실제 누락 항목만 추가 검증한다. 미완료 stage 전체를 일괄 passed로 바꾸거나 게이트를 약화하지 않는다.

근거: [커밋 검토](COMMIT_REVIEW_2026-10-30.md), [단계 규칙](../../AGENTS.md), [Noise 04](../PhysicalModels/noise/04_noise_integrated-implementation-plan.md).

### B. CPU Noise와 native 발산·신호 처리의 최종 호환성 미검증

사용자는 최종 CPU Noise 전·후처리가 native RGL 발산·감쇠 기능과 호환되어야 한다고 요구했다. 목표 경계는 다음과 같다.

```text
CPU Angular-ray
  → native 발산 / raytrace / return 선택 / 신호 산출
  → compact·원본 hit/field readback
  → CPU Angular-hitpoint → CPU Distance
  → native 신호 보존 / 발행
```

현재 graph는 native 발산·intensity API를 계속 호출하고, CPU 후처리는 intensity 배열을 바꾸지 않는다. 그러나 주요 Noise 성능·정확도 fixture는 `RGLRuntimeNoiseTests.inl`의 설정에서 발산0/FIRST로 고정돼 있다. 코드에 native API 호출이 있다는 사실만으로 비영 발산·복수 return·신호 보존의 결합 검증 완료를 주장할 수 없다.

native 신호는 물리 교차에서 계산된 값이다. Hitpoint/Distance는 측정 오차이므로 native 신호를 Noise 후 거리로 다시 감쇠시키거나 Strongest를 재선택하지 않는다. Angular-ray는 실제 교차·입사각을 바꾸므로 원래 ray와 신호가 달라지는 것이 가능하다. 고정 헤더의 default intensity·reflectivity alpha와 별도 프로젝트 역제곱 거리 모델을 구분한다.

조치: Noise 01·02·04, 공통 구현 계획·실험 규약에 사용자 요구를 `[계획]`으로 반영했다. 비영 native 발산, 지원 return 정책, 실제 native 신호 설정을 유지한 조합을 독립/통합에서 검증해야 한다. 다른 두 CPU 모듈의 완성을 native 호환성의 필수 선행 작업으로 만들지 않는다. stage/test 상태는 승격하지 않았다.

근거: [통합 graph·후처리](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp), [고정 native header](../../Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h), [새 비교·판정 절](../EXPERIMENT_PROTOCOL.md).

### C. 독립 후처리·native Hitpoint 연결과 유효 비교 기준선 미완료

독립 component에는 CPU Angular-ray 선택이 있지만 CPU Hitpoint/Distance adapter는 없다. 운영 독립/통합 graph에는 native Angular-hitpoint node 호출이 없으며, 해당 API 호출은 별도 검증 fixture에 있다. 따라서 순수 API 정확도 시험을 운영 경로 API/CPU 전환 완료로 취급하면 안 된다.

현재 CPU Angular-ray+비영 native Distance도 원점 adapter 부재로 명시적으로 거부한다. 세 Noise를 모두 CPU로 켠 8조건 측정이 이 단일 모델 전환 의무를 대신하지 않는다. 기존 통합 native graph의 공통 설정·원점 문제 역시 별도다. 기존 U-native 진단을 유효한 동등 성능 기준선으로 바꾸지 않는다.

조치: 같은 pose/range/return/publish 의미를 갖는 native 기준선을 확인하고 독립/통합 adapter를 연결한다. 비영 native 기능은 유지한 채 해당 Noise만 전환해 정확도와 median/p95·drop 기준을 확인한다.

근거: [독립 component](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLidarSensorComponent.cpp), [통합 subsystem](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp), [N-AR-03](../PhysicalModels/noise/stage-records/N-AR-03.md).

### D. FIRST 외 return/sample 메타데이터가 운영 경로에 없음

통합 후처리는 `ReturnMode != First`이면 거부한다. 현재 key는 sample0/slot0이며 같은 ray index 반복은 오류 처리한다. native dual return은 같은 원 ray에 여러 출력이 있을 수 있으므로 이 구현을 그대로 확장할 수 없다. public FRGLPhysicalRay/Hit에도 공통 StableSensorId·ReturnOccurrence·특성별 FeaturePath가 모두 들어간 상태가 아니다.

조치: ray index와 불변 capture sidecar, return type·정책 출력 슬롯을 함께 전달한다. compact 순번·거리순으로 역할을 추측하지 않는다. native 내부 sample ID가 노출되지 않는 경우와 CPU 생성 sample index를 구분한다. synthetic sample/slot 난수 시험은 실제 compact/dual-return 귀속 시험을 대신하지 않는다.

이 공백은 Noise native 발산 호환성, Divergence 후보 grouping, Intensity Strongest 경계의 공통 선행 조건이다. 현재 INI는 CPU 경로 false·FirstLast이므로 후처리 플래그만 켜면 지원되는 설정이 되는 것도 아니다.

근거: [통합 후처리](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp), [공용 타입](../../Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLPhysicalFeatureTypes.h), [INI](../../Config/DefaultRGLUnified.ini).

### E. Divergence는 샘플 계산, Intensity는 입력·수식 연결부터 필요

`FRGLDivergencePreprocessor::BuildSamples`와 `FRGLIntensityPreprocessor::Apply`는 public 선언만 있고 정의·운영 호출을 찾지 못했다. 기존 native 발산/intensity가 실행된다는 사실과 별도 CPU 모델 구현은 구분해야 한다.

Divergence의 H/V 전각·중심/보조 ray·sidecar 문서 계약은 있으나 sample algorithm·경계 포함·기본 N과 기하 tolerance는 fixture 전에 확정해야 한다. 실제 후보 수집·return grouping·tie/duplicate policy와 Strongest score 경계가 남아 있다.

Intensity 계획은 DefaultIntensity에서 시작해 입사각과 Noise 전 물리 거리·양수 MinimumRange를 사용하는 방향이다. 현재 공용 input과 hit 구조, 통합 yield에는 이 경계가 연결돼 있지 않다. 특히 native Distance node나 CPU Distance 적용 후 field를 물리 trace 거리로 사용하면 계획과 달라진다. 초기 선언의 Reflectivity/RangeAttenuationPerMeter를 현재 선택된 수식으로 오인해서도 안 된다.

조치: 공통 입력·소유권 handoff를 먼저 정리하고 각 모듈 S1→순수 계산→adapter→기능/수신→A/B 순서로 진행한다. 새로운 후보 생성·Intensity evaluator를 Noise 안에 합치지 않는다.

근거: [Divergence 선언](../../Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLDivergencePreprocessor.h), [Intensity 선언](../../Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLIntensityPreprocessor.h), [Divergence 02](../PhysicalModels/divergence/02_divergence_core-concepts.md), [Intensity 02](../PhysicalModels/intensity/02_intensity_core-concepts.md).

### F. 실제 수명·시각 gate·성능 해석의 남은 범위

- GUID/property roundtrip, normal/PIE duplication, 중복 GUID 거부, 경로 전환 ID 보존은 runtime fixture에 있다. 실제 asset 저장/재로드와 등록 순서 전체 요구가 통과했다는 뜻은 아니다. N-UT-02 coverage도 이 차이를 blocked로 기록한다.
- 원점 offset·비영 native Angular-ray와 CPU hit 후처리의 병용, 혼합 경로 pending 중 센서 해제/World 종료 등은 기존 시험의 범위와 새 필드 수명에 맞춰 coverage를 확인해야 한다. 기본 drain/World 재생성 시험이 전혀 없다는 의미는 아니다.
- 과거 N-AR-06·N-HPD-PROTOTYPE의 미확보/미완료 RViz gate는 blocked다. 후속 CPU 4조건 영상이나 미디어 파일 재인코딩으로 native 3케이스×4센서→10센서 gate를 대신하지 않는다.
- 이전 커밋 검토에서 오래된 posed 시각화 raw 3개 source-snapshot 불일치가 확인됐다. 이번 최신 측정 manifest 58개 일치와 구분한다. 과거 시각 근거의 provenance를 새 검증으로 자동 승격하지 않는다.
- CPU 계산 절감과 전체 publish 포함 지연·API 대비 +10% 성능 gate는 별도다. 기존 publish 구간에는 native 실행·복사·대기 등이 섞여 있어 순수 CPU 비용으로 해석할 수 없다. 다음 profiling도 기존 정확도·drop 기준을 유지해야 한다.

## 4. 진척·문서 정합성 점검 결과

진척 도구를 현재 파일로 실행했다. Noise15개 중 13개, Divergence5개, Intensity6개가 통과해 전체 26개 중 24개 통과·2개 실패다. 두 실패는 Noise 도구의 main 출처/evidence scope 허용 목록과 새 stage/계획 heading 목록 정합성 문제다. 물리 알고리즘 실패가 아니며 시험 기준을 완화하거나 물리 상태를 바꾸지 않았다.

문서상 다음 drift를 수정했다.

- PROJECT_STATUS의 관리자 부재·CPU 미연결·10센서/수신/성능 전부 미검증 설명을 최신의 범위 한정 결과와 구분했다. 과거 dated 실행 근거는 유지했다.
- 로드맵 §8의 다음 작업이 이미 있는 Component/Mesh Registry를 신규 구현으로 지정하던 설명을 남은 Noise 계약·호환성·모듈 handoff 조건으로 바꿨다. 새 완료 수치나 임의 성능 목표는 만들지 않았다.
- 이전 커밋 검토 기록의 N-UT-02 상태 오기를 `blocked`로 정정했다.
- 사용자 native 호환성 요구를 Noise 01/02/04와 공통 구현·실험 계약에 계획으로 반영했다. Divergence/Intensity 문서·구현과 기존 progress 상태는 변경하지 않았다.

Noise 계획 본문과 progress에서 이미 후속 stage가 검증한 항목이 legacy stage 요구에 연결되지 않은 부분은 추가 coverage 정리가 필요하다. 문서 제목에 `[계획]`이 있거나 후속 실험 수가 많다는 이유만으로 구현 전체가 미실시/완료라고 단정하지 않는다.

## 5. 다음 작업의 권장 순서

1. 기존 run과 N-01~N-06의 요구를 항목별 연결하고 GUID 실제 저장/등록 순서 등 진짜 공백만 검증한다. 진척 도구의 스키마·출처·단계 목록도 실제 계약에 맞춰 정리한다.
2. native 기능 호환성에 필요한 원본 trace/신호·ReturnKey 경계, 독립 Hitpoint/Distance와 운영 native Hitpoint adapter를 구체화한다. 기존 지원 외 조합을 조용히 다른 설정으로 바꾸지 않는다.
3. 비영 native 발산·return·신호 설정을 유지한 Noise 단독 전환과 지원 조합의 정확도·원본 수신·성능·공통 시각 gate를 수행한다. 전체 Noise 완료와 커밋 가능 범위는 실제 근거로 판정한다.
4. CPU Divergence/Intensity는 각 S1과 공통 handoff를 따라 독립적으로 구현한다. native 기능과의 Noise 호환성 검증을 두 CPU 모델의 완성까지 미루지 않는다.

상세 집계·SHA 대조·진척 시험 로그는 로컬 `Artifacts/ImplementationAudit/20261031-01/`에 보존했다. 이번 문서 변경은 커밋·푸시하지 않았으며 기존 staging을 보존한다.
