# Divergence 방향 요약

**초기 방향 설계 기록: [계획]** — 아래의 후보와 미결정 표시는 초기 작성 당시의 기록이다. 2026-11-08까지 실제로 구현·측정한 두 개별화 방안, FrustumMask 선택과 최적화 결과, 보류한 시도·후속 과제·문헌은 구현·최적화 정리 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_OPTIMIZATION_SUMMARY_2026-11-08.md`)를 먼저 확인한다. 해당 결과도 전체 물리 모델 완료를 뜻하지 않는다.

## 목표

기존 RGL divergence API에 의존하는 대신, 센서별 보조 ray와 실제 Scene 교차 후보를 직접 만들고 return 정책을 적용한다. RGL은 공유 Scene과 GPU raytrace에 계속 사용한다. Native RGL은 비교 기준선이다. 대화에서 3-ring·57 supplemental ray 구성이 비교 대상으로 언급되었으며, 정확한 source evidence는 상세 연구 문서에서 pinned source와 구분해 관리한다.

## 생각 중인 처리 흐름

```text
Angular-ray Noise
  → 기준 ray query
  → hit 주변 메쉬 삼각형 검색
  → footprint 안의 target point로 보조 ray 생성
  → RGL 실제 재-query
  → compact remap 및 원 ray별 후보 묶기
  → return 정책 적용
  → 선택된 실제 hit 결과 후처리·발행
```

메쉬에서 고른 vertex·triangle centroid·면적 sample은 보조 ray의 조준점 후보로 쓴다. 그 점 자체를 hit 결과로 발행하지 않는다. 재-query에서 얻은 실제 교차만 후보로 인정한다. Mesh-aware 샘플은 네 번째 후보인 적응형 추가 샘플링의 세부 방식으로 둔다.

## 비교할 샘플 방식

1. 고정 동심원 링
2. 균일 격자 또는 층화 샘플링
3. 저불일치 수열 기반 배치
4. 적응형 추가 샘플링 — 메쉬 footprint/topology 유도 방식 포함

기본 N, 배치·경계 규칙, 성능 우위는 아직 정하지 않았다. 같은 ray budget에서 얇은 표적·경계 검출, 후보 coverage와 처리시간을 비교한다.

## Topology 검색 구상

현재 [`URGLSceneSubsystem::CreateMesh`](../../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLSceneSubsystem.cpp)는 `UStaticMesh` LOD0의 vertex/index buffer를 이미 읽어 RGL mesh를 만든다. 이를 바탕으로 mesh asset별 immutable **local-space BVH**를 한 번 만들고 공유하는 것이 후보 경로다. Hit의 EntityId/위치를 mesh-local로 변환해 BVH bounds로 주변 삼각형을 좁힌다.

RGL 결과에는 EntityId와 hit triangle normal이 있지만 triangle index는 확인되지 않았다. 일반 output은 현재 EntityId/normal을 요청하지 않는다. 따라서 EntityId field·capture snapshot·mesh topology cache 연결이 선행 설계다. 첫 범위는 현재 지원되는 일반 StaticMeshComponent LOD0이며, ISM/HISM·변형 메쉬는 포함된다고 가정하지 않는다. Worker에는 UObject 대신 값 snapshot과 immutable topology만 전달한다.

## 확정한 계약과 남은 결정

- CPU H/V 발산 설정은 전각이며 내부 각도 계산은 H/2, V/2를 사용한다.
- 기준 ray는 `DivergenceSampleIndex=0`; `N`은 추가 supplemental ray 수다.
- compact 결과는 `RGL_FIELD_RAY_IDX_U32`와 불변 sidecar로 원 sensor/ray/sample을 복원한다. 식별값 누락·범위 오류는 capture 실패로 기록하며 추측 재매핑하지 않는다.
- 추가 provenance는 내부 결과/raw에 보존하고 기존 ROS 2 PointCloud2 필드는 유지한다.
- Strongest 입력 인터페이스는 정의하되 구체 비교값과 선택 규칙은 후속 단계에서 확정한다.
- 샘플 알고리즘·경계 포함·기본 N, mesh BVH 구축/무효화, 적응형 query 예산은 미결정이다.

## 현재 단계

초기 작성 당시에는 CPU divergence sample 생성 S1과 후속 통합·측정이 계획 단계였다. 이후 구현·부분 검증·성능 측정 기록을 이 문서의 과거 계획과 구분한다. 현재의 완료 범위와 한계는 [현황](../../PROJECT_STATUS.md), 최적화 정리 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_OPTIMIZATION_SUMMARY_2026-11-08.md`)와 개별 실행 stage 기록을 따른다. 이번 문서 정리는 기존 stage/test의 판정을 변경하지 않는다.

세부 근거와 설계는 [연구·초기 계획](01_divergence_research-plan.md), [핵심 개념](02_divergence_core-concepts.md), [통합 구현 계획](04_divergence_integrated-implementation-plan.md), [S0 인터페이스](DVG-S0-interface-v1.md)를 참조한다.
