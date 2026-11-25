# DVG-MESH-CONE-MODES-01 구현 기록

- 모듈 divergence, 작업 브랜치 main, 기준 commit `e53544f`, 기록일 2026-11-14.
- 상태 [측정]. Editor·Game 빌드, 여덟 모드의 출력 검증과 10센서 반복 측정을 마쳤다.

## 핵심 개념과 설계

공통 최적화는 `-MeshOptimization`, 원뿔 전용 알고리즘은 `-ConeMode`로 선택한다. 같은 바이너리에서 `baseline`과 개별 모드 및 조합을 비교할 수 있다. 기본 `baseline`은 새 원뿔 최적화 비트를 모두 끈다. 이전 EllipticalCone 14 조건을 재현하려면 공통 마스크 14를, 공통 후속 최적화를 포함한 비교에는 110을 선택한다. 공통 마스크 110에는 기존 모서리 거리 구간 검사, 후보 병렬화, 발행 일괄 완료 확인, 구조체 키와 FIRST 간소화가 들어 있다.

| `-ConeMode` | `-RGLDvgConeOptimization` | 동작 |
| --- | ---: | --- |
| `baseline` | 0 | 기존 원뿔 교차 계산 |
| `leaf-planes` | 1 | 같은 외접 측면 평면 밖에 놓인 삼각형을 `FindTarget` 전에 기각 |
| `depth-slab` | 2 | 세 정점의 축 깊이 범위로 기각 또는 불필요한 near/far 평면 절단 생략 |
| `inside-edges` | 4 | 두 끝점이 타원 원뿔 내부에 충분히 들어간 모서리의 원뿔 측면 이차방정식 풀이 생략 |
| `leaf-depth` / `leaf-edges` / `depth-edges` | 3 / 5 / 6 | 두 기법의 조합 |
| `all` | 7 | 세 기법의 조합 |

외접 평면은 빔 좌표의 `±x/tan(H/2) ≤ z`, `±y/tan(V/2) ≤ z`를 사용한다. 깊이 분류는 기존 절단 평면을 재사용한다. 내부 모서리는 전방 원뿔의 볼록성을 이용하며 유클리드 거리 경계, 모서리 최근점, 평면 후보 및 실제 RGL hit 판정은 기존 순서대로 계산한다. 경계 근처의 측면·모서리는 기존 solver로 보낸다. 조준점은 cm 단위의 빔 좌표에서 산출하고, 원 ray·sample ID 및 실제 hit 회수 계약을 따른다. 이 단계의 목표는 조준 결과를 보존하면서 CPU 연산을 줄이는 것이다. [연구 계획](../01_divergence_research-plan.md), [개념](../02_divergence_core-concepts.md), [공통 구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md), [Emre 외 §3.1.3–3.1.4](https://ssteinberg.xyz/2025elliptical_cones/2025_elliptical_cone_tracing.pdf)

## 트러블슈팅

실행기는 manifest에 이름과 비트값을 기록한다. Editor는 알고리즘에서 읽는 비트값을 `cone-mode.txt`에 기록하며 실행기는 두 값이 일치하는지 확인한다. 이전 Editor 바이너리나 다른 원뿔 모드의 4센서 게이트 결과를 사용하면 현재 비교를 진행할 수 없다. `mesh_visited_triangles`는 BVH에서 수집한 삼각형 수이고 `mesh_clipped_triangles`는 EllipticalCone의 실제 `FindTarget` 호출 수다. `mesh_clip_ms`에는 변환·조기 기각 비용도 포함된다. CPU 병렬화 조건의 세부 시계 합은 후보 구성 경과 시간과 구분한다.

## 자동화 테스트 결과

UE 5.8 Win64 Development의 [Editor 빌드](../../../../Artifacts/DivergenceRuntime/cone-modes-20261114-01/editor-host.log)와 [Game 빌드](../../../../Artifacts/DivergenceRuntime/cone-modes-20261114-01/game-host.log)가 통과했다. 여덟 모드에 각각 동일한 회귀 26건을 실행했다. 실패는 없었고 `leaf-edges`의 1건은 테스트 도중 Editor HTTP 시간 초과 경고와 함께 통과했다. 모든 모드의 실제 RGL 원뿔 query CSV 15행과 sample CSV 88행, 고정 4센서 선택 리턴 4,637행, 네 토픽의 원본 ROS 2 payload와 레이아웃이 기준 모드와 바이트 단위로 일치했다. [모드별 기능 근거](../../../../Artifacts/DivergenceRuntime/cone-modes-20261114-01/functional-summary.json)

재현 시 새 Editor Development 바이너리를 빌드한 뒤 프로젝트 루트에서 모드별 기능 게이트를 먼저 실행하고 해당 게이트 ID로 성능 반복을 실행한다. 아래 명령은 `Artifacts/DivergenceRuntime/<RunId>`에 원시 자료를 저장한다. 새 비교에는 고유한 접두어를 지정한다.

```powershell
function Invoke-ConeRetest([string]$Mode, [string]$RunPrefix) {
    $common = @{
        Variant = 2
        MeshPath = 'cone'
        MeshBudget = 57
        MeshOptimization = 110
        WorldMode = 'recreate'
        ConeMode = $Mode
    }
    $gate = "$RunPrefix-$Mode-gate"
    .\Scripts\Run-RGLDivergenceRetest.ps1 @common -RunId $gate -Gate -StaticGate
    .\Scripts\Run-RGLDivergenceRetest.ps1 @common -RunId "$RunPrefix-$Mode-recreate" -MeshGateRunId $gate -MeshCpuProfile
}

Invoke-ConeRetest baseline cone-modes-01
Invoke-ConeRetest leaf-planes cone-modes-01
Invoke-ConeRetest depth-slab cone-modes-01
Invoke-ConeRetest inside-edges cone-modes-01
Invoke-ConeRetest leaf-depth cone-modes-01
Invoke-ConeRetest leaf-edges cone-modes-01
Invoke-ConeRetest depth-edges cone-modes-01
Invoke-ConeRetest all cone-modes-01
```

고정 4센서의 동일 경로 조준점과 리턴, 원본 ROS 2 메시지를 기준 모드와 비교한다. 원뿔 접선, H/V 비대칭, near/far 경계, FIRST/LAST의 기하 fixture를 포함한다. 성능 비교는 동일 바이너리와 설정으로 Noise OFF·FIRST·StreetCanyon 이동 10센서에서 조건별 새 World 3회, 각 10초 예열·30초 측정을 사용한다. 전체 평균·p95·최대, 완료율과 누락, 후보 구성 경과 시간, 방문 및 교차 호출 수를 보존한다. [실험 프로토콜](../../../EXPERIMENT_PROTOCOL.md)

### 10센서 성능 결과 [측정]

Ryzen 7 8845HS, RTX 4070 Laptop GPU, UE 5.8 Win64 Development, RGL 0.21.0, ROS 2 Jazzy, PIE NullRHI에서 동일 바이너리로 각 3회 측정했다. StreetCanyon 이동 10센서×1,224 ray, H/V 전각 0.15°, FIRST, Noise OFF, 보조 한도 57, 공통 최적화 110, 목표 10 Hz를 고정했다. 아래 평균·p95·최대는 각 모드의 정상 구간에 요청돼 모든 센서가 완료한 배치를 합쳐 계산했다. 모든 모드가 원본 수신 및 계측 회계를 통과했고 busy-drop은 0이었다. 최초 기준은 미발급 2건으로 898배치였고 다른 모드는 모두 900배치였다. [반복별 원시 집계와 실행 ID](../../../../Artifacts/DivergenceRuntime/cone-modes-20261114-01/performance-summary.json)

| 모드 | 배치 평균 / p95 / 최대 (ms) | CPU 후보 구성 (ms) | 배치당 `FindTarget` 호출 | ≥100 ms |
| --- | ---: | ---: | ---: | ---: |
| `baseline` | 77.75 / 86.65 / 120.21 | 11.72 | 180,653 | 1 |
| `leaf-planes` | 75.41 / 86.37 / 94.40 | 9.38 | 77,441 | 0 |
| `depth-slab` | 70.40 / 77.54 / 91.77 | 10.58 | 180,637 | 0 |
| `leaf-depth` | 68.87 / 76.28 / 100.43 | 8.80 | 77,438 | 1 |
| `inside-edges` | 72.37 / 80.06 / 97.38 | 11.45 | 180,640 | 0 |
| `leaf-edges` | 68.82 / 75.59 / 85.27 | 9.05 | 77,445 | 0 |
| `depth-edges` | 70.23 / 78.03 / 86.45 | 10.78 | 180,644 | 0 |
| `all` | 68.24 / 75.62 / 84.30 | 8.80 | 77,438 | 0 |

측면 평면을 검사한 모드는 BVH 통과 삼각형 중 약 57%의 `FindTarget` 호출을 생략했다. 최초 순차 비교에서 `all`과 `leaf-depth`의 후보 구성은 약 8.80 ms로 같았다. 측정 중 시스템 GPU 평균은 반복별 1.93–2.97%였으며, 시스템 CPU 평균은 최초 기준 29.01–32.71%, 나머지 20.27–27.74%였다. 최초 기준 대비의 전체 지연 차이에는 실행 시점과 부하 차이가 포함된다.

모드 비교 뒤 같은 바이너리로 `baseline`을 한 세트 더 측정했다. 세 반복의 시스템 CPU 평균은 21.40–23.01%였고, 900배치에서 전체 평균 70.62 ms, p95 77.69 ms, 최대 93.40 ms, CPU 후보 구성 11.18 ms를 기록했다. `all`과의 관측 차이는 전체 평균 약 2.38 ms(3.4%), 후보 구성 약 2.38 ms(21%), 교차 호출 약 57%였다. 두 세트 모두 100 ms 이상 배치와 busy-drop은 0건이다. 순차 측정 결과이므로 작은 조합 간 차이는 반복 순서에 따른 변동 범위와 함께 해석한다.

동일 바이너리의 FrustumMask 110도 고정 4센서 게이트 및 이동 10센서 3회 측정을 통과했다. 900배치에서 전체 평균 72.92 ms, p95 81.07 ms, 최대 93.12 ms, CPU 후보 구성 12.26 ms였다. 두 경로는 교차 후보와 조준점을 서로 다르게 계산하므로 이 대조의 출력 검증은 각 경로의 원본 수신과 회계 기준이다. 타원 경로의 일반화를 위해 H/V 비대칭, 가림, 중심 miss·다른 entity, 같은 예산에서의 Native 대응 리턴 품질과 순서 교차 재측정을 남긴다. [기준 재측정과 FrustumMask 대조](../../../../Artifacts/DivergenceRuntime/cone-modes-20261114-01/controls-summary.json)

## 커밋 확정 근거

모드별 빌드, 출력 검증과 성능 측정을 `progress.json`에 기록했다. 순차 비교에서 후보 구성 개선을 확인했으며, 경로 채택은 별도의 조준·리턴 품질 검증과 교차 비교에 따른다.

독립 반영 범위는 타원 원뿔의 세 기하 최적화와 모드 비트 해석을 포함한다. 기준 모드와 all 모드에서 메쉬 기하 회귀를 수행했다. 공통 소스 빌드·회귀 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/geometry-verification.json`)

2026-11-14 [검증] 공통 capture·Scene·통합 운영 소스에 연결했다. 분리한 소스에서 Editor·Game 빌드, RGL 기능 회귀 및 ROS 2 원본 수신을 검증했다. 운영 단계와 재검증 근거 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceRuntime_2026-11-14/README.md`)
