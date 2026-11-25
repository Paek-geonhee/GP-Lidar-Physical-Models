# 통합 10센서 경로의 버퍼 수명과 반복 할당

2026-11-22. StreetCanyon 새 World, CPU Noise 3종·전체 빔 CPU 발산·LAST·통합 발행, 센서당 원본 광선 1,224개, RTX 4070 Laptop. 세 seed(104729, 130363, 155921)의 10초 예열 뒤 30초 창에서 완료한 834배치를 분석했다. 매 캡처의 센서 10행에서 공통 타이머는 한 번만 집계했다. 실행 당시 소스 스냅샷에서도 광선별 컨텍스트 복사와 별도 입력 배열 생성을 확인했다. 이번 점검은 기존 원시 자료와 코드 분석이다. 현재 경로의 할당 이벤트별 시간 및 변경안 A/B는 미측정이다. [실행별 지표](../../Artifacts/DivergenceRuntime/beam-stable-select-20261122-01/decision-metrics.json) · [실제 프리셋](../../Config/RGLBeamReferenceStable.txt)

## 반복되는 작업

| 위치 | 현재 동작과 규모 | 독립 비교할 변경 |
|---|---|---|
| Game Thread 스냅샷 | 센서 하나의 동일한 캡처 컨텍스트를 광선마다 임시 구조체에 복사하고, 그 구조체를 다시 배열에 복사한다. 컨텍스트 안의 Path·Tag는 소유권이 있는 FString이다. 12,240광선에서 컨텍스트 복사 경로가 배치당 24,480회다. pose·ring·range 역시 공통 입력과 발산 입력 양쪽에 보관한다. 이 세 필드의 공통 배열 페이로드만 약 0.70MiB다. | 센서별 불변 컨텍스트와 설정을 Work 안에 한 번 보관하고 ray는 안정된 센서 인덱스로 참조한다. 작은 독립 변경으로는 배열 원소를 제자리에서 구성해 두 번째 복사를 제거한다. 공통 배열 생략 시 FirstRayIndex 계산과 range 공급 경로를 대체하고 원본 센서 귀속용 RayOwners는 유지한다. [스냅샷](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp) · [컨텍스트 정의](../../Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLCaptureRuntime.h) |
| 중심·보조 교차의 CPU 버퍼 | 각 Query에서 pose·range·ring 입력 배열 3개와 판독 배열 8개를 지역 생성한다. 입력은 이미 Reserve한다. 출력은 크기를 설정한 후 8개 필드를 전부 읽는다. 중심·보조 합계 평균 23,868.64광선을 기준으로 정상 처리하는 논리적 데이터는 입력 1.37MiB, 출력 2.09MiB다. 이 수치는 양 단계의 합이며 동시 상주량이나 allocator가 실제 요청한 바이트가 아니다. | 우선 한 캡처의 두 순차 Query 사이에서 임시 배열 용량을 공유한다. 다음 비교에서 World별 단일 진행 워커까지 수명을 연장한다. 판독 완료 후 복원된 sample과 center pose는 별도로 소유한다. [Query](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp) |
| CPU 빔 탐색 | 빔마다 참조 객체를 만들고 내부 Faces 배열에 후보 삼각형을 추가한다. 채택 옵션 RGLBeamStorage는 같은 탐색 안에서 차폐 다각형의 일부 용량을 보존한다. Faces의 수명은 해당 빔에서 끝난다. | 병렬 작업의 chunk마다 Faces용 임시 저장소 하나를 두고 다음 빔에서 길이만 초기화한다. 첫 시험에서 차폐 알고리즘 및 정렬 순서를 고정한다. 큰 장면 후 유지 용량도 기록한다. [객체 생성](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLVisibleSurface.cpp) · [후보 추가와 분할](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLBeamVisibilityReference.cpp) |
| LAST 리턴 선택 | 채택 경로는 원본 광선마다 기본 allocator의 가변 인덱스 배열을 만든다. 중심 hit/miss 행이 모든 광선에 있으므로 정상 완료마다 최소 12,240개 그룹이 빈 배열에서 한 번 이상 커진다. 세 seed 합계 10,208,160개 그룹이다. UE allocator 내부의 재활용 및 OS 페이지 할당은 별도다. | 선택 정책·정렬은 유지하고 그룹 인덱스만 연속 버퍼로 바꾸는 안을 비교한다. 기존 compact 실험에는 인라인 저장과 선택 로직 변경이 함께 들어갔다. [선택 코드](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp) |
| 통합 발행 | 발행 노드는 재사용하고 참여 센서 구성이 같으면 연결도 유지한다. 반면 CPU의 PointsBySensor는 매번 새로 만들고 각 센서 배열에 점을 추가한다. 평균 11,610점/배치였다. | 센서별 CPU 포장 버퍼의 용량을 유지한다. 이전 발행 완료 후 재사용하고 센서 해제·World 종료 때 정리한다. 발행 그래프는 배치당 1회로 유지한다. [발행 버퍼와 그래프](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp) |

별도로 중심·보조 Query마다 지역 FGraph가 RGL 노드를 구성하고 종료 시 파괴한다. 그래프 준비 평균 3.75ms, 정리 평균 0.30ms였다. 이 시간에는 노드 설정·연결과 API 작업이 섞인다. 실제 장치 할당 호출 수와 대기는 확인되지 않았다. 그래프 재사용을 시험한다면 호스트 배열 재사용과 분리해 중심·보조 단계별 핸들을 유지하고 그래프 완료·Scene 세대·World 수명을 확인한다. 실행 중인 노드나 다음 캡처의 입력을 수정하면 안 된다. 이미 수명을 유지하는 ResultPositions 등 결과 배열, World 세대별 빔 BVH, ROS 2 발행 노드는 기존 재사용을 보존한다. [그래프 수명](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp) · [World BVH 캐시](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLBeamWorldIndex.cpp)

## 어느 구간에서 지연이 확인됐는가

| 현행 호스트 구간 | 평균 | p95 | 가장 느린 전체 배치에서 |
|---|---:|---:|---:|
| 스냅샷 | 6.03ms | 7.79ms | 7.61ms |
| 중심·보조 그래프 준비 | 3.75ms | 6.14ms | 2.72ms |
| CPU 빔 후보 준비 | 38.39ms | 41.11ms | 49.70ms |
| LAST 선택 | 5.32ms | 6.92ms | 6.54ms |
| 전체 배치 | 86.40ms | 93.01ms | 100.87ms |

가장 느린 배치에서 후보 준비는 평균보다 11.31ms 길었고 그래프 준비는 오히려 짧았다. 후보 방문량, 할당, CPU 스케줄링 중 각각의 몫은 현재 타이머로 분리되지 않는다. [104729 raw](../../Artifacts/DivergenceRuntime/beam-stable-select-20261122-01-104729-prior-a1/captures.csv) · [130363 raw](../../Artifacts/DivergenceRuntime/beam-stable-select-20261122-01-130363-prior-a1/captures.csv) · [155921 raw](../../Artifacts/DivergenceRuntime/beam-stable-select-20261122-01-155921-prior-a1/captures.csv)

## 과거 실험과 후속 판정

- Query 배열의 선예약과 hit·return 이동을 묶은 110→238 교차 비교는 레거시 EC에서 전체 평균 4.86ms, FrustumMask에서 7.94ms 단축을 기록했다. FIRST·Noise OFF 조건이며 현재 프리셋에는 이미 비트 128이 들어간 마스크 238이 적용돼 있다. [교차 검증](../PhysicalModels/divergence/stage-records/DVG-MESH-STORAGE-01.md)
- 현재 전체 빔 계열에서는 같은 seed에서 표적 간 다각형 배열 재사용 단독으로 전체 평균 112.09→111.23ms였다. 리턴 선택기의 인라인 저장과 선택 변경을 묶은 실험은 세 seed에서 선택 평균 5.32→2.89ms를 기록했지만 100ms 이상 배치가 1→2건이었고 역순 확인에서도 채택 조건을 충족하지 못했다. [다각형 재사용](BEAM_BATCH_ATTEMPT_LOG_2026-11-22.md) · [리턴 선택 실험](BEAM_100MS_STABILITY_2026-11-22.md)
- 다음 실험의 첫 두 안은 **스냅샷에서 컨텍스트 복사 제거**, **교차 호출의 호스트 작업 버퍼 재사용**이다. 서로 다른 단계이므로 각각 켜서 비교한다. 후보 단계는 빔마다 Faces의 용량 증가 횟수·바이트, chunk별 최고 용량을 먼저 센다. 계측 전용 실행에서 할당·재할당·해제와 호출 스택을 수집하고, GPU 할당 가설은 native 또는 CUDA API 관찰로 별도 확인한다.
- 같은 4센서에서 중심 miss·부분 가림·FIRST/LAST·원본 토픽·입력 오류 후 복구·종료를 확인한다. 10센서는 같은 새 World·seed 세 쌍에서 진단 계측을 끈 뒤 평균·p95·최대, 100ms 이상 건수, busy-drop·미발급·원본 수신과 중심/보조/발행 각 1회를 함께 비교한다. 버퍼 확장 직후의 지연과 정상 상태 지연, World 종료 후 잔류 용량을 구분한다.
