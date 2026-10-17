# RGL Scene 메시 등록 구조 및 검증 현황

## 1. 문서 목적

이 문서는 Unreal Engine 레벨의 `UStaticMeshComponent`가 RGL Scene의 메시와 엔티티로 변환·등록되는 과정을 설명한다.

현재 검증된 범위는 다음과 같다.

- `/Game/TESTLEVEL_Merged`의 병합 Static Mesh 10개가 RGL Entity로 등록되는지 확인
- 각 메시의 LOD0 형상 정보가 RGL Mesh 생성 함수에 전달되는지 확인
- 생성된 RGL Entity에 ID와 월드 Transform이 설정되는지 확인
- 등록 결과와 실패/제외 사유를 Unreal Output Log에서 식별할 수 있는지 확인

다음 항목은 아직 검증되지 않았다.

- LiDAR ray 연산이 등록된 병합 메시와 실제로 교차하는지 여부
- 병합 전후 LiDAR hit 결과, 거리, intensity 또는 point cloud의 동등성
- 메시 이동 후 갱신된 Transform이 LiDAR 결과에 반영되는지 여부
- Collision 설정이나 Material이 RGL ray 연산 결과에 미치는 영향

즉, 현재 결과는 **RGL Scene 등록 성공을 검증한 것이며 LiDAR 센서 연산의 최종 정합성까지 보장하지 않는다.**

## 2. 주요 구현 위치

| 역할 | 파일 |
| --- | --- |
| RGL Scene 생명주기와 메시 등록 | `Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLSceneSubsystem.cpp` |
| Subsystem API와 내부 캐시 | `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLSceneSubsystem.h` |
| Unreal/RGL 좌표 변환 | `Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLCoordinateConverter.cpp` |
| RGL DLL 로드 및 모듈 초기화 | `Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnrealModule.cpp` |

## 3. 등록 흐름

```text
PIE/Game World 시작
        |
        v
URGLSceneSubsystem::OnWorldBeginPlay
        |
        v
RebuildScene
  - 기존 RGL Entity/Mesh 정리
  - World의 Actor 순회
  - UStaticMeshComponent 수집
        |
        v
컴포넌트 적합성 검사
  - Static Mesh 존재
  - Component 등록 상태
  - InstancedStaticMeshComponent 제외
        |
        v
RegisterStaticMeshComponent
        |
        +--> MeshCache에 동일 UStaticMesh 존재?
        |       |
        |       +-- 없음 --> LOD0 정점/인덱스 추출 --> rgl_mesh_create
        |       +-- 있음 --> 기존 rgl_mesh_t 공유
        |
        v
rgl_entity_create
        |
        +--> rgl_entity_set_id
        +--> rgl_entity_set_transform
        |
        v
Unreal Component <-> RGL Entity 매핑 저장
```

## 4. World Subsystem 생명주기

`URGLSceneSubsystem`은 `UTickableWorldSubsystem`이며 Game, PIE, Editor, Editor Preview World를 지원한다.

실제 초기 등록은 World의 Begin Play 시점에 실행된다.

1. `OnWorldBeginPlay()`가 `RebuildScene()`을 호출한다.
2. `RebuildScene()`은 이전 RGL 객체를 제거하고 현재 World를 다시 탐색한다.
3. 등록 종료 후 Entity 수, 공유 Mesh 수, 제외 수, 실패 수를 요약 로그로 출력한다.
4. 매 Tick마다 `SynchronizeTransforms()`가 등록 컴포넌트의 Transform 변경을 검사한다.
5. World가 해제되면 `Deinitialize()`가 RGL Entity와 Mesh를 정리한다.

요약 로그 예시는 다음과 같다.

```text
LogRGLScene: RGL scene initialized: 2123 entities, 220 shared meshes, 54 skipped, 0 failed
```

## 5. 등록 대상과 제외 조건

현재 자동 등록 대상은 World Actor가 보유한 일반 `UStaticMeshComponent`이다.

다음 컴포넌트는 등록 대상에서 제외된다.

- 컴포넌트 포인터가 유효하지 않은 경우
- `UStaticMesh`가 지정되지 않은 경우
- Unreal Component가 등록 상태가 아닌 경우
- `UInstancedStaticMeshComponent` 또는 그 하위 타입인 경우

따라서 Foliage, ISM, HISM은 현재 경로에서 개별 RGL Entity로 자동 등록되지 않는다. 병합 작업으로 생성된 결과물은 일반 `AStaticMeshActor`와 `UStaticMeshComponent`이므로 이 등록 경로에 포함된다.

## 6. RGL Mesh 생성

새로운 `UStaticMesh`가 처음 발견되면 `CreateMesh()`가 실행된다.

### 6.1 사용 형상

- Static Mesh의 LOD0만 사용한다.
- `PositionVertexBuffer`에서 정점을 읽는다.
- LOD0 Index Buffer를 세 개씩 묶어 삼각형을 구성한다.
- 정점 또는 인덱스가 없거나 인덱스 수가 3의 배수가 아니면 등록에 실패한다.

### 6.2 좌표 변환

각 정점은 `FRGLCoordinateConverter::Position()`을 거쳐 Unreal 좌표에서 RGL 좌표로 변환된다.

변환된 배열은 다음 RGL API에 전달된다.

```cpp
rgl_mesh_create(
    &OutMesh,
    Vertices.GetData(),
    Vertices.Num(),
    Triangles.GetData(),
    Triangles.Num());
```

### 6.3 Mesh 공유

`MeshCache`는 `UStaticMesh` 객체별로 하나의 `rgl_mesh_t`를 유지한다. 동일한 Static Mesh를 사용하는 컴포넌트가 여러 개 있으면 RGL Mesh를 중복 생성하지 않고 공유하며 참조 횟수만 증가시킨다.

## 7. RGL Entity 생성 및 매핑

각 등록 대상 컴포넌트마다 다음 순서로 RGL Entity를 만든다.

1. 캐시된 `rgl_mesh_t`를 사용해 `rgl_entity_create()` 호출
2. Subsystem 내부 증가값을 Entity ID로 할당
3. Unreal Component의 월드 Transform을 RGL 좌표계로 변환
4. `rgl_entity_set_id()` 호출
5. `rgl_entity_set_transform()` 호출
6. Unreal Component와 RGL Entity 간 매핑 저장

내부 매핑은 다음 목적으로 사용된다.

- Unreal Component로부터 RGL Entity ID 조회
- Entity ID로부터 Unreal Component 역조회
- Static Mesh별 RGL Mesh 참조 횟수 관리
- 마지막 동기화 Transform 저장
- 삭제되거나 비활성화된 Component의 RGL 객체 정리

## 8. Transform 동기화

`SynchronizeTransforms()`는 매 Tick마다 현재 Unreal Transform과 마지막으로 RGL에 전달한 Transform을 비교한다.

Transform이 변경되면 `rgl_entity_set_transform()`을 다시 호출한다. Component가 삭제되었거나 등록 해제된 경우에는 연관된 RGL Entity를 제거하고 Mesh 참조 횟수를 감소시킨다.

이 구현을 통해 런타임 중 이동하는 Static Mesh Actor의 Transform을 RGL Scene에 반영할 수 있다. 다만 실제 LiDAR 결과에 이동이 정확히 반영되는지는 별도 센서 통합 시험이 필요하다.

## 9. 병합 메시 진단 로그

`/Game/Merged/` 경로의 메시에는 `[MergedMesh]` 접두사를 사용한 상세 로그를 출력한다.

### 9.1 등록 성공

```text
[MergedMesh] REGISTERED entity=1504
actor=StaticMeshActor_0
component=StaticMeshComponent0
mesh=/Game/Merged/SM_SM_GroupActor_3_5D77187B.SM_SM_GroupActor_3_5D77187B
vertices=10086 triangles=19200
transform=Rotation: Pitch 0.000000 Yaw 0.000000 Roll -0.000000
```

성공 로그에는 다음 정보가 포함된다.

- RGL Entity ID
- Unreal Actor 이름
- Static Mesh Component 이름
- Static Mesh 전체 자산 경로
- LOD0 정점 수
- LOD0 삼각형 수
- 등록 시점의 월드 Transform

### 9.2 제외

```text
[MergedMesh] SKIPPED actor=... component=... mesh=... reason=...
```

컴포넌트 미등록 또는 지원하지 않는 컴포넌트 타입 등으로 탐색 단계에서 제외됐음을 의미한다.

### 9.3 실패

```text
[MergedMesh] FAILED actor=... component=... mesh=...
```

대상이 적합했지만 RGL Mesh 또는 Entity 생성 과정이 완료되지 않았음을 의미한다. 구체적인 RGL API 오류는 인접한 `LogRGLScene: Error` 로그에서 확인한다.

### 9.4 로그 확인 방법

Unreal Editor의 Output Log에서 다음 문자열로 필터링한다.

```text
MergedMesh
```

파일 로그는 다음 위치에 저장된다.

```text
Saved/Logs/GP.log
```

## 10. 현재 검증 결과

`/Game/TESTLEVEL_Merged`를 Simulate PIE로 실행하여 등록 로그를 확인했다.

| 항목 | 결과 |
| --- | ---: |
| 병합 메시 자산 | 10 |
| `[MergedMesh] REGISTERED` | 10 |
| `[MergedMesh] SKIPPED` | 0 |
| `[MergedMesh] FAILED` | 0 |
| 전체 RGL Entity | 2,123 |
| 공유 RGL Mesh | 220 |
| 전체 제외 Component | 54 |
| 전체 등록 실패 | 0 |

이 결과로 확인할 수 있는 사항은 다음과 같다.

- 병합 메시 10개 모두 World 탐색 대상에 포함됐다.
- 각 메시에서 유효한 LOD0 정점과 삼각형을 읽었다.
- 각 메시를 사용하는 RGL Entity가 생성됐다.
- Entity ID와 초기 Transform 설정 과정이 성공했다.

## 11. LiDAR 통합 후속 검증 계획

등록 여부와 센서 상호작용 여부는 서로 다른 검증 단계다. 다음 시험으로 LiDAR 연산을 별도 확인해야 한다.

1. 병합 메시 앞에 고정된 LiDAR와 기준 타깃을 배치한다.
2. 병합 전/후 동일한 센서 Pose와 파라미터를 사용한다.
3. 특정 메시 방향의 ray hit 존재 여부와 거리를 비교한다.
4. point cloud의 점 개수, 위치 오차, 누락 영역을 비교한다.
5. 병합 메시를 런타임에 이동한 뒤 point cloud가 새 위치를 반영하는지 확인한다.
6. 여러 재질 슬롯을 유지한 병합 메시의 intensity 또는 반사 속성 처리 여부를 확인한다.
7. Nanite, CPU 접근성, LOD, 음수 Scale 및 복잡한 Transform 사례를 추가 시험한다.

권장 판정 기준은 다음과 같다.

- 병합 메시마다 예상 영역에서 최소 한 개 이상의 유효 hit 발생
- 기준 거리 대비 허용 오차 이내
- 병합 전후에 의도하지 않은 대규모 누락 또는 추가 hit가 없음
- Actor 이동 후 다음 프레임들에서 RGL 결과가 새 Transform을 반영

## 12. 알려진 제약

- 현재 형상 생성은 LOD0에 고정되어 있다.
- Static Mesh의 렌더링 삼각형을 사용하며 Unreal Collision Mesh를 사용하지 않는다.
- Instanced Static Mesh와 Foliage는 현재 자동 등록 대상이 아니다.
- Material 정보는 현재 RGL Mesh 생성 코드에 전달되지 않는다.
- 병합 시 Material Baking은 UE 5.8 내부 assertion 문제로 사용하지 않았으며, 병합 메시의 기존 Material Slot은 유지됐다.
- 등록 성공 로그만으로 LiDAR hit 성공을 판단해서는 안 된다.

