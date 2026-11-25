# 센서별 빔 발산 구현과 최적화 정리

작성일: 2026-11-08 (Asia/Seoul). 범위는 고정 링 CPU 모방안과 메쉬 기반 조준점 생성안의 비교, 메쉬 방안의 최적화 이력, 현재 판단과 후속 과제다. 기존 소스·실행 기록을 정리한 문서이며 새 구현·성능 측정은 수행하지 않았다. `[구현]`, `[검증]`, `[측정]`, `[보류]`, `[계획]`을 구분한다.

## 1. 현재 결론

**2번 메쉬 기반 조준점 생성 방안을 주력으로 선택했고, 그 내부에서는 FrustumMask 경로를 개선했다.** 초기 두 방안 비교에서 메쉬 방식의 전체 지연이 더 짧았고, 처리 광선 수가 적었으며, CPU 비용이 삼각형 clipping에 집중돼 개선 대상을 구체적으로 찾을 수 있었다.

개선은 **검사할 삼각형 줄이기 → 불필요한 clipping 줄이기 → CPU 후보 구성 병렬화 → 센서별 발행의 즉시 대기 제거 → 문자열 키 제거 → FIRST 선택 간소화** 순서로 진행했다. 모든 변경이 유효했던 것은 아니다. spacing 자료구조 생략과 Intensity 완료용 Yield는 속도 이득을 확인하지 못했고, Angular 선계산 캐시도 전체 지연·busy-drop 개선을 확인하지 못했다. 배열 예약·결과 이동은 출력 검증을 통과했지만 정식 성능 비교가 보류됐다.

| 판단에 필요한 대표 결과 | 관측값 | 해석 |
|---|---|---|
| 초기 방안1 / 방안2, Noise OFF·World 재생성 | 평균 **517.29 / 340.20 ms** | 방안2의 개선을 우선할 근거. 두 세션의 환경 차이까지 제거한 인과적 개선율은 아님 |
| FrustumMask 조합 `0→14`, Noise OFF·World 재생성·각3회 | 반복 평균의 평균 **166.90→91.42 ms** | 기하 조기 판정·병렬화·발행 대기 분리 조합의 관측 결과 |
| 원 광선 키 `14→46`, Noise OFF·각3회 | 전체 평균 **74.60→64.06 ms**, 최대 **103.85→82.36 ms** | 같은 바이너리 안의 대응 A/B |
| FIRST 선택 `46→110`, Noise OFF·각3회 | 전체 평균 **65.27→63.57 ms**, p95 **70.60→68.25 ms** | 같은 바이너리 안의 대응 A/B. 변경군 busy-drop0 |
| 현재 `110`·Noise ON·캐시 OFF, 3회 교차 실험 | 평균 **86.25 ms**, p95 **95.21 ms**, 최대 **110.93 ms** | Noise OFF 결과와 다른 조건. 최대100 ms 미만 보장은 미달 |

각 행은 별도 비교다. 서로 다른 날짜·바이너리·실행 단위·Noise/발산각 조건을 한 줄의 통제 실험으로 이어 붙이거나 개선율을 곱하지 않는다. 현재 권장 **실험 조합은 FrustumMask `110`**, Angular 선계산 캐시는 기본 OFF다. 코드의 기존 경로·최적화 마스크 기본값 `0`을 자동으로 변경했다는 의미는 아니다.

## 2. 발산을 센서별로 분리한 이유

기존 통합 경로는 여러 센서의 원 광선·pose·range를 한 RGL raytrace node로 모은다. 이때 발산 H/V와 리턴 정책은 node의 공통 설정을 사용하므로 센서별 특성을 그대로 유지하기 어렵다. **한 node를 공유하는 현재 통합 구성의 제약**이다. RGL 자체가 개별 graph의 서로 다른 센서 설정을 지원하지 않는다는 뜻은 아니다.

프로젝트는 RGL의 Scene·GPU 교차 계산을 계속 사용하면서, 센서별 발산 방향 생성과 원 광선별 리턴 선택을 CPU 측으로 이동했다. 여기서 “CPU 방식”은 발산의 전·후처리 경로를 뜻하며 raytrace 전체를 CPU로 실행한다는 의미가 아니다.

고정 native source `d615cd52fcf34bbe14a300375296d55fc9455c1e`에서는 중심1개와 **19개×3개 링 = 보조57개**, 총58개 sample로 빔을 근사한다. 세 링은 센서의 수직 채널3개가 아니다. 각 sample의 실제 closest hit에서 리턴을 선택하고, 선택한 거리를 중심축에 투영해 XYZ를 구성한다. 이 내부 trace는 host의 GPU 호출57회를 뜻하지 않는다. [소스·플러그인 교차 조사](../PhysicalModels/divergence/01_divergence_research-plan.md#고정-rgl-source플러그인-교차-조사--2026-11-01)

공통 데이터 계약은 센서별 H/V 전각, 원 광선·sample 관계, capture 식별자와 `RGL_FIELD_RAY_IDX_U32` 기반 sidecar 복원이다. 방향 생성은 센서 pose·좌표 변환 계약을 따르고, compact 후 배열 순서로 센서를 추측하지 않는다. 조준점은 실제 교차를 요청하는 좌표이며 그 자체를 최종 hit로 발행하지 않는다. [핵심 개념](../PhysicalModels/divergence/02_divergence_core-concepts.md), [공통 구현 계약](../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)

## 3. 처음 비교한 두 개별화 방안

| 항목 | 방안1: 고정 링 CPU 모방 | 방안2: 메쉬 기반 조준점 생성 |
|---|---|---|
| 후보 방향 | 각 원 광선의 센서별 H/V로 중심+57개 방향을 미리 생성 | 중심 hit의 entity·mesh를 찾고 footprint와 겹치는 표면에서 추가 방향을 제안 |
| raytrace 순서 | 확장한 모든 방향을 한 번에 요청 | 중심 query → CPU 메쉬 검색 → 보조 query |
| 리턴 선택 | 실제 sample hit들을 원 광선별로 묶어 선택 | 중심·보조 방향의 실제 hit들을 원 광선별로 묶어 선택 |
| 장점 | 고정 RGL과의 기하·리턴 호환성 기준선을 만들기 쉽고 비용 규모를 예측하기 쉬움 | 표면 정보로 필요한 방향을 제안해 명시적 ray 수를 줄일 여지가 있고, 검색·clipping·예산 배분을 개선할 수 있음 |
| 주요 비용 | 확장 ray 입력, 결과 회수·메타데이터 매핑, CPU 선택. 고정 sample의 전체 처리량이 큼 | CPU BVH·삼각형 교차와 결과 의존 2차 query. 두 요청 사이 동기화도 필요 |
| 품질 한계 | 유한한 링 사이의 가는 표적을 놓칠 수 있음 | 중심 miss·다른 entity·부분 가림·삼각분할 의존성. 표면을 참고한다고 물리 정확도가 보장되지는 않음 |
| 현재 역할 | Native 호환 비교 기준선. 추가 개선 중단 | 주력 개선 대상 |

### 초기 비교 수치 [측정: 2026-11-01]

StreetCanyon, 10센서×1,224 원 광선, H/V 전각0.15°, FIRST, Noise OFF, 원본 ROS 2, 실제 PIE NullRHI, 예열10초·측정30초·조건별3회다. 아래 지연은 첫 요청부터 **10센서 모두의 native 발행 완료**까지이며 외부 subscriber 수신 지연은 아니다.

| World | 방안1 평균 / p95 | 방안2 평균 / p95 | 방안1 / 방안2 완료 batch/s |
|---|---:|---:|---:|
| 유지 | 520.38 / 588.61 ms | 320.30 / 353.93 ms | 1.78 / 3.06 |
| 재생성 | 517.29 / 583.29 ms | 340.20 / 388.15 ms | 1.78 / 2.87 |

공통 비영 발산 조건의 명시 제출량은 방안1 **709,920 ray/query1회**, 방안2 약 **40,775–40,780 ray/query2회**였다. 직접 Native는 원 ray12,240개를 제출하고 내부에서 발산을 처리했으며 평균 약47–52 ms였다. 명시 입력 ray 수만으로 native 내부 작업량과 동등 비교하거나, 58배 입력을 곧바로 58배 실행 시간으로 환산하지 않는다.

방안1은 SampleLookup 생략·공통 각도 pattern 재사용도 구현했지만, 이후1회 측정에서 전체 지연 개선을 확인하지 못했다. 이후 사용자 결정으로 기준선만 보존했다. 방안2는 적은 ray를 처리하면서도 **후보 구성285.16 ms 중 clipping238.42 ms, 83.61%**라는 병목이 드러났다. clipping 검사 중 약94.33%는 proposal로 이어지지 않았다. 이 수치는 별도 상세 진단이며 위 정식3회와 합치지 않는다. [초기 비교·품질 한계·원본](DIVERGENCE_RETEST_12_2026-11-01.md), [방안1의 마지막 개선](DIVERGENCE_NATIVE_OPT_2026-11-01.md)

**선택 이유는 방안2가 물리적으로 더 정확하다고 입증됐기 때문이 아니라, 당시 더 짧은 지연과 적은 명시 ray 수를 보였고 개선할 CPU 병목이 명확했기 때문이다.**

## 4. 메쉬 방안 안에서 비교한 두 논문 경로

위의 방안1·2와 별개로, **방안2 내부**에 다음 두 경로를 구현했다.

### FrustumMask: 빔 바깥의 메쉬를 일찍 제외

빔을 기존과 같은 내접16각형과 near/far 평면으로 표현하고, mesh-local BVH의 AABB가 그 평면들과 겹치는지 검사한다. 부모 상자가 어떤 평면 안에 완전히 들어갔으면 자식에서는 그 평면을 다시 검사하지 않는다. 필요한 평면만 bit mask로 내려보낸다. leaf에서 남은 삼각형을 clipping하고 기존 순서·대표점 규칙을 유지한다.

평면 안쪽을 `n·x+d≥0`, 상자 중심을 `c`, 반크기를 `e`라고 하면 중심값 `s=n·c+d`, 반경 `r=|n|·e`로 판정할 수 있다. `s+r`이 충분히 음수이면 기각하고, `s-r`이 충분히 양수이면 해당 평면의 자식 검사를 생략한다. 현재 코드는 경계 오기각을 줄이기 위해 연산 규모에 비례한 수치 slack을 사용한다.

핵심 참고는 Assarsson·Möller의 **계층적 평면 마스킹**이다. 논문의 일반 시야체 기각 원리를 GP의 빔 footprint와 local BVH에 적용했으며, 논문의 속도 수치를 프로젝트 결과로 사용하지 않았다. [저자 원문](https://www.cse.chalmers.se/~uffe/vfc_bbox.pdf), [GP 구현·회귀](../PhysicalModels/divergence/stage-records/DVG-MESH-CONE-01.md)

### EllipticalCone: 연속 타원 원뿔과 표면의 교차점 계산

16각형 내부 근사 대신 타원 원뿔과 삼각형의 정점·모서리·평면 극점 교차를 계산해 조준점을 제안한다. 외접 마스크로 BVH를 먼저 줄이고, 얻은 점들을 센서 원점에서의 거리로 순위화한다. 기하 후보를 더 직접 계산할 수 있지만, 실제 가림과 hit 여부는 여전히 추가 RGL raytrace로 확인해야 한다.

참고한 Emre·Kanak·Steinberg 논문의 축 깊이 기반 극점과 GP의 유클리드 거리 기준은 동일한 문제가 아니다. 현재 구현은 발견한 후보점의 제한된 순위 선택이며, 연속 표면 전체에서의 전역 최단·최장 거리와 완전한 가시 영역을 보장하지 않는다. [저자 자료](https://www.shlomisteinberg.com/2025/08/28/elliptical_cone_tracing_ads/), [GP 구현 범위](../PhysicalModels/divergence/stage-records/DVG-MESH-CONE-01.md)

### FrustumMask를 주력으로 남긴 근거

동일 소스의 World 유지·Noise OFF·경로별1회 진단에서 Legacy/FrustumMask/EllipticalCone의 배치 평균은 **512.60/195.43/206.67 ms**, 후보 구성은 **397.53/100.58/104.28 ms**였다. 삼각형 검사 진입은 약50.2만→18.1만개로 줄었고 명시 제출 ray는 약4.1만개로 비슷했다. FrustumMask는 기존 실제 query/sample CSV와 바이트 단위 일치도 확인했다.

다만 이1회에서 두 새 경로의 작은 성능 차이를 확정하지 않았다. 이후 FrustumMask는 양쪽3회 A/B를 확보했고, 타원 원뿔은 최적화군 평균99.39/102.56/150.91 ms를 얻었지만 마지막 반복 GPU 부하가69%였으며 대조군은 시작 유휴를 확보하지 못했다. **완전한 대응 비교가 없는 타원 방식의 열세를 일반화하지 않는다.** 출력 보존과 후속 최적화 근거가 더 명확한 FrustumMask를 주력으로 삼았다. [경로별 진단](../PhysicalModels/divergence/stage-records/DVG-MESH-CONE-01.md), [반복 비교와 타원 부분 측정](../PhysicalModels/divergence/stage-records/DVG-MESH-OPT-01.md)

## 5. FrustumMask에서 적용한 최적화

현재 실행 흐름은 다음과 같다. 센서 특성 전·후처리 순서와 원 ray/capture 식별 계약을 유지했다.

```mermaid
flowchart TD
    A[Game Thread: 설정·pose·capture snapshot] --> B[센서별 Angular-ray Noise]
    B --> C[RGL 중심 ray query·결과 회수]
    C --> D[원 ray별 mesh-local BVH 탐색·평면 마스크]
    D --> E[64 ray 묶음 병렬 clipping·조준점 생성]
    E --> F[원 ray·sample 순서로 병합]
    F --> G[RGL 보조 ray query·결과 회수]
    G --> H[sidecar 복원·원 ray별 FIRST 선택]
    H --> I[선택 hit 후처리·센서별 출력 구성]
    I --> J[센서별 발행 graph 모두 제출]
    J --> K[제출된 graph 완료 확인·결과 적용]
```

| 최적화 | 변경한 로직 | 측정 근거와 판단 |
|---|---|---|
| BVH 평면 마스크 | 느슨한 전체 AABB를 통과한 모든 삼각형 대신, 빔 평면과 BVH node를 먼저 비교하고 이미 통과한 평면을 생략 | 기존 후보·출력을 유지하면서 검사 진입 감소. 위 경로별1회 진단 근거 |
| 기하 조기 판정, 비트2 | clipping 전에 정점들이 같은 반공간에 있는지 확인. 전부 안이면 기존 polygon 유지, 전부 밖이면 종료, 교차 시 기존 수식 실행 | 수정안 삼각형 처리 **75.14→69.94 ms**. 첫 구현은 악화돼 거리 배열을 없애고 재검증함 |
| 후보 구성 병렬화, 비트4 | 중심 hit 회수 후 원 ray64개씩 분할. 불변 snapshot을 읽고 전용 결과에 쓴 뒤 묶음 순서로 병합. 보조 RGL 요청은 기존 Worker가 한 번 제출 | 후보 구성 wall **118.56→15.39 ms**, 전체 평균 **221.88→120.23 ms**. 단일 반복 단계 진단 |
| 발행 대기 분리, 비트8 | 센서마다 graph 제출 직후 기다리던 순서를, 입력/graph 준비→모두 제출→제출된 graph별 완료 확인으로 변경 | 발행 native 서비스 **44.00→24.32 ms**, 전체 평균 **120.30→109.14 ms**. 원본 topic·field·공통 stamp 확인 |
| 원 광선 구조체 키, 비트32 | GUID·capture sequence·local ray를 문자열로 만들던 중복 검사를 구조체 hash/equality로 변경. 잘못된 키·중복 검사는 유지 | `14→46` 각3회에서 평균 **74.60→64.06 ms**, p95 **80.82→68.73 ms** |
| FIRST 전용 선택, 비트64 | 비호환 모드 FIRST에서 거리·Intensity 이중 정렬과 불필요한 리턴 순위 계산을 생략하고 최소 거리만 추적 | `46→110` 각3회에서 평균 **65.27→63.57 ms**. 기존 sample 동률·유효성 검사 유지. 다른 정책·native exact 경로는 유지 |

앞의 기하·병렬화·발행1회 진단은 개별 병목을 확인한 자료다. 이후 조합 `0→14`를 각3회 재측정해 World 유지 **229.17→127.13 ms**, 재생성 **166.90→91.42 ms**를 관측했다. 유지 조건은 계측 중 GPU 부하 차이가 있었으므로 World 사이의 절대값 차이를 수명 효과만으로 해석하지 않는다. 2026-11-08 키와 FIRST 비교는 각 단계의 새 바이너리에서 직전 조합과 다시 비교했다. [초기 단계와 조합 검증](../PhysicalModels/divergence/stage-records/DVG-MESH-OPT-01.md), [키·선택 상세 A/B](DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md)

현재 비교 조합은 `110 = 2+4+8+32+64`다. 메쉬 검색 알고리즘과 CPU 병렬 실행을 결합한 것으로, RGL fork나 새 CUDA kernel을 추가한 것은 아니다. 발행 graph를 모두 제출해도 원본 ROS subscriber 수신 완료를 대신하지 않으므로 두 검사를 별도로 유지했다.

## 6. 채택하지 않았거나 판정을 보류한 시도

| 시도 | 검증한 내용 | 현재 판단 |
|---|---|---|
| 순수 메쉬 경로의 spacing 배열·lookup 생략, 비트1 | 출력 일치. 1회 전체 평균223.76→242.19 ms, 메쉬 밖 후보 비용17.35→17.32 ms | 목표 구간의 유의미한 절감 근거가 없어 현재 조합에서 제외 |
| 완료용 Yield를 XYZ→Intensity로 변경, 비트16 | 고정4센서 리턴4,637행·원본 payload 일치. 각3회 p95 **101.48→104.48 ms**, 최대 **112.34→129.67 ms**, ≥100 ms **63→117개** | 출력 보존은 확인했으나 성능 이득 미확인. XYZ 완료 경로 유지 |
| query 배열 예약·결과 이동, 비트128 | 관련 기능26/26·고정 리턴/원본 payload 일치. query CPU 부분 진단 **10.973→4.841 ms** | `110→238` 대조군3회차에 GPU 부하 혼입. 성능 채택 보류 |
| 발행 중 다음 capture의 Angular Noise 선계산 | DropNewest·capture ID·계산 동일성과 무효화/정리 검증. GT 준비 **5.809→4.826 ms** | Noise ON 교차3쌍에서 전체 평균 **86.25→86.29 ms**, busy-drop **25→40 batch**. 기본 OFF |

저장 공간 개선 `238`의 정상3회는 평균58.13/p95 63.29/최대77.92 ms였으나, 깨끗한 대조군이2회뿐이라 정식 효과 판정을 하지 않는다. 오염된 대조군 평균과 비교해 개선율을 계산하지 않았다. [저장 공간 후보](DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md), [완료용 Yield](../PhysicalModels/divergence/stage-records/DVG-MESH-YIELD-01.md), [Angular 캐시 교차 비교](ANGULAR_NOISE_PREFETCH_CROSS_2026-11-08.md)

Unreal Insights에서는 capture Worker 동시1개와 메쉬 chunk의 병렬 실행을 확인했다. ON의 선계산291회 모두 발행 scope와 겹쳤지만, 중첩이 곧 전체 지연 개선은 아니었다. context-switch 권한이 없어 scope 중첩을 실제 on-CPU 동시 실행 수로 표현하지 않는다. [스레드·타임라인과 계측 한계](RGL_THREAD_INSIGHTS_2026-11-08.md)

## 7. 후속 최적화 우선순위 [계획]

아래는 다음 구현·실험을 요청받았을 때의 순서이며 이번 문서 작성 중 추가 실행하지 않았다.

| 순서 | 다음 대상 | 구체적인 방법 | 채택 조건 |
|---|---|---|---|
| 1 | 이미 구현한 저장 공간 후보 `238`의 판정 완료 | `110/238`을 같은 바이너리·새 World·각3회로 재비교. 배열 Reserve·중간 결과 Move의 전체 효과 확인 | 고정 출력·원본 수신·회계 유지, 평균뿐 아니라 p95·최대·≥100 ms·busy-drop 개선. 부하 혼입 시 보류 |
| 2 | native 발행의 긴 완료 대기 | 센서별 준비·제출·완료 확인을 나눠 가장 늦은 graph를 찾고 format·복사·할당·DDS 비용을 구분. 재사용은 진행 중 입력·graph 수명을 보장한 뒤 검토 | topic·frame·stamp·field 유지, 원본 수신 통과. 단순 제출 시간만으로 완료 비용 절감 주장 금지 |
| 3 | 메쉬 병렬 작업의 지연 편차 | chunk32/64/128의 대기·실행 최댓값·병합 비용 비교. clipping 임시 버퍼 재사용과 반복 변환 감소를 각각 평가 | 원 ray/sample 순서·실제 hit·리턴 유지. worker를 더 늘리기 전에 느린 묶음과 할당 원인 확인 |
| 4 | query 구성·결과 매핑의 남은 비용 | 중심/보조 query를 나눠 graph 구성·field 회수·sidecar 매핑 계측. graph 재사용과 불필요한 복사는 별도 변경으로 검증 | `RGL_FIELD_RAY_IDX_U32` 복원·오류 검사·Scene 세대 유지. GPU/native 서비스와 host 경과 분리 |
| 5 | 표적 품질과 ray 예산의 동시 개선 | 중심 miss의 제한된 seed/fallback, 다른 entity broad phase, 공면 패치·중복 조준점 정리, 예산57/8/4/1 비교 | 가는 표적·경계·부분 가림·다른 삼각분할 fixture에서 coverage/선택 거리 평가. 이 항목은 출력 보존형 최적화와 분리 |

후보5처럼 표적 집합을 바꾸는 방법은 단순 성능 개선이 아니라 품질·비용 절충의 새 알고리즘 실험이다. 탐색을 줄여 빠르게 만든 뒤 누락을 숨기지 않는다. 현재 중심 hit entity만 검색하는 한계는 더 빠른 BVH만으로 해소되지 않는다.

정상 구간의 부분 진단에서 발행 native 서비스 약18.9 ms와 메쉬 구성 약12.2 ms가 남았다. 반면 첫 Scene 시간 설정은 약0.11 ms로, 이전 계측의 약4.6 ms를 현재의 상시 병목으로 가져오지 않는다. 공유 native 잠금을 줄이는 변경은 먼저 두 query 사이 Scene 일관성·세대·종료 수명을 보장해야 한다. [현재 비용과 다음 대상](DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md)

## 8. 참고 문헌과 실제 반영 범위

| 자료 | 프로젝트에서 가져온 원리 | 반영 상태와 한계 |
|---|---|---|
| **Assarsson, U.; Möller, T. (2000). _Optimized View Frustum Culling Algorithms for Bounding Boxes_. Journal of Graphics Tools 5(1), 9–22. DOI `10.1080/10867651.2000.10487517`.** [저자 PDF](https://www.cse.chalmers.se/~uffe/vfc_bbox.pdf) | AABB·평면 판정과 부모의 완전 포함 상태를 자식에 전달하는 마스킹 | FrustumMask의 직접 근거. 빔의16각형 표현·GP 메타데이터·실제 RGL 확인은 프로젝트 적용 설계 |
| **Emre, U.; Kanak, A.; Steinberg, S. (2025). _High-Performance Elliptical Cone Tracing_. Computer Graphics Forum 44(7), e70230. DOI `10.1111/cgf.70230`.** [저자 페이지·PDF·코드 안내](https://www.shlomisteinberg.com/2025/08/28/elliptical_cone_tracing_ads/) | 타원 원뿔과 AABB·평면·모서리·삼각형의 교차 및 탐색 | EllipticalCone 대안 구현에 반영. GP의 거리 순위·가림·리턴 정책을 논문이 그대로 해결하는 것은 아님 |
| **Schneider, B.-O. (1992). _Accelerating Polygon Clipping_. Eurographics Workshop on Graphics Hardware.** [IBM Research](https://research.ibm.com/publications/accelerating-polygon-clipping) | 같은 반공간의 정점들을 일찍 판정해 clipping 교차와 데이터 이동 줄이기 | FrustumMask leaf 조기 판정의 참고. GP는 기존 계산·출력 순서를 보존하는 별도 구현으로 A/B 수행 |
| **Winiwarter 외. _Virtual laser scanning with HELIOS++: A novel take on ray tracing-based simulation of topographic 3D laser scanning_.** arXiv v1(2021), 저널 DOI `10.1016/j.rse.2021.112772`. [저자 원문](https://arxiv.org/abs/2101.09154) | finite beam의 subray 분할, 계산량·표현 정밀도의 절충, 파형 기반 에코 모델 | 고정 subray 기준과 후속 품질 평가의 배경. GP에 full-waveform·에너지 적분·실센서 정확도 검증을 구현했다는 근거가 아님 |
| **RobotecGPULidar 고정 source `d615cd52…`** [MultiReturn](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/gpu/MultiReturn.hpp), [RaytraceNode](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/graph/RaytraceNode.cpp), [API 구현](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/api/apiCore.cpp) | 58 sample·return 축약, graph 비동기 제출과 완료 동기화 경계 | 방안1·Native 기준선과 발행 대기 분리의 직접 소스 근거. 현재 최신 버전이라는 의미는 아님 |
| **Epic UE 5.8 `ParallelFor` 문서·설치 소스** [공식 문서](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/ParallelFor) | 불균형 작업을 task 단위로 나눠 병렬 실행 | 64 ray chunk 구현과 계측의 기술 근거. 스레드 수 고정이나 최적 chunk 크기를 보장하지 않음 |

외부 자료는 원리·API의 근거이고 위 성능 수치는 GP 실행 기록의 근거다. 최초 조사일은 기존 [문헌 요약](../PhysicalModels/divergence/03_divergence_literature-summary.md)에 보존했다. 이번 확인일은2026-11-08이다. Assarsson·Möller의 저자 PDF는 재접근 시403이었으므로 기존 조사 기록과 서지 검색 결과를 사용했으며 새 전문 열람으로 표시하지 않는다. 저자 페이지(Emre), IBM 원문 초록, HELIOS++ arXiv, Epic 공식 문서는 재확인했다.

## 9. 검증된 범위와 남은 한계

검증 근거는 센서별 실제 후보·리턴 귀속, 고정 입력의 출력 동일성, 실제 PIE의 원본 ROS 2 수신, Editor/Game 빌드·관련 회귀, 원시 capture/요청·단계 시간 회계다. 최신 관련 회귀26/26은 정해진 계약의 통과이며 모든 리턴 정책·기하 조건의 물리적 정확도를 뜻하지 않는다.

메쉬 방식에는 중심 miss·다른 entity·부분 가림·삼각분할 의존성과 보조 예산 제한이 남았다. 초기 공통10센서 비교에서 Native에만 있던 hit key450개와 큰 거리 차이가 관측됐다. 이는 후보·표면 선택 차이이며 Native를 물리 정답으로 놓은 오차는 아니다. 현재 최적화는 주로 기존 출력을 유지하며 비용을 줄인 것이므로 이 품질 한계를 해결했다고 표현하지 않는다.

Noise OFF의 특정 씬·FIRST 조건에서는 `110`의3회 최대 지연이100 ms 미만이었지만, Noise ON 캐시 OFF에서는 최대110.93 ms와25개 busy-drop이 남았다. 따라서 “평균 처리 성능을 상당히 개선했고 후속 개선 기반을 확보했다”까지가 현재 결론이다. 모든 조건의100 ms 미만, Native 대비+10% 이내, 모든 정책의 성능·coverage 또는 실세계 Sim-to-Real 검증 완료를 선언하지 않는다.

## 10. 수치와 실행 근거를 다시 찾는 경로

| 근거 | 문서·원시 요약 |
|---|---|
| 초기 방안1·2와 Native 비교 | [재시험 보고서](DIVERGENCE_RETEST_12_2026-11-01.md), [원시 요약](../../Artifacts/DivergenceRuntime/dvg-retest12-zero-results-20261101-01/summary.json) |
| 두 논문 경로의1회 진단 | [stage 기록](../PhysicalModels/divergence/stage-records/DVG-MESH-CONE-01.md), [경로별 요약](../../Artifacts/DivergenceRuntime/mesh-papers-20261106-01/summary.json) |
| 조기 판정·병렬화·발행 및 조합3회 | [stage 기록](../PhysicalModels/divergence/stage-records/DVG-MESH-OPT-01.md), [World 재생성 A/B](../../Artifacts/DivergenceRuntime/mesh-opt-20261106-01/final-l0-l14-recreate-10.json) |
| 키·FIRST의 각3회 A/B | [후속 개선 보고서](DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md), [키 A/B](../../Artifacts/DivergenceRuntime/frustum-followup-20261108-01/keyrange-ab.json), [FIRST A/B](../../Artifacts/DivergenceRuntime/frustum-followup-20261108-01/firstipc-ab.json) |
| 저장 공간 후보의 부분 진단 | [정상 부분집합](../../Artifacts/DivergenceRuntime/frustum-followup-20261108-01/storage-clean-diagnostic.json). 대조2회·변경3회, 정식 효과 보류 |
| Noise ON 캐시 교차3쌍 | [전체 조건·반복별 지연·drop·자원](ANGULAR_NOISE_PREFETCH_CROSS_2026-11-08.md) |
| 실제 스레드·작업 중첩 | [Unreal Insights 보고서·utrace·CSV](RGL_THREAD_INSIGHTS_2026-11-08.md). 추적1회 진단이며 성능 A/B에 미합산 |

각 실행의 manifest에 당시 소스·Editor/native DLL·map·환경 해시가 있다. 과거 일부 점 단위 raw는2026-11-02 정리 대상이었으므로 보고서의 모든 과거 경로가 현재 남아 있다고 가정하지 않는다. 위 원시 요약의 존재와 이번 문서 링크는 별도로 확인한다. 실행을 재현할 때는 현재 HEAD만이 아니라 해당 source snapshot과 미커밋 작업 트리를 구분한다.
