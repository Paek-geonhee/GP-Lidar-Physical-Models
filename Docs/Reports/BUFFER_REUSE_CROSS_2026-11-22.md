# 통합 10센서 경로의 단계별 버퍼 재사용 A/B

## 판정

**스냅샷 변경을 첫 채택 후보로 선정한다.** 중복 native 광선 입력 구성과 광선별 진단 문자열 복사를 함께 줄여 준비 시간이 5.23→2.68ms로 감소했다. 세 seed 모두 전체 평균이 단축됐고, 900개 예정 배치를 전부 완료했다. 두 변경의 개별 기여도는 이 실험에서 분리하지 않았다. 선택 그룹과 센서별 발행 버퍼도 세 seed 모두 전체 평균이 개선됐지만 해당 단계에서 확보한 시간은 각각 0.35ms와 0.16ms였다.

**여섯 변경의 일괄 기본 적용은 보류한다.** 인접한 기준·전체 조합 세 쌍의 완료 배치를 합치면 전체 평균 77.93→76.78ms, p95 90.15→89.06ms, 최대 137.50→115.13ms, 100ms 이상 5→3건이었다. 반면 900개 예정 배치 중 완료는 893→876건, busy-drop은 7→24건, 미발급은 양쪽 모두 0이었다. 원본 10토픽은 완료분 기준 각각 8,930/8,930건과 8,760/8,760건을 수신했다. 완료되지 않은 배치는 지연 분포에서 빠지므로 최대·p95 감소만으로 안정성 개선을 판정할 수 없다. [인접 3쌍 합산](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01/paired-final.json)

seed 155921에서 전체 조합은 기준보다 평균이 2.93ms 늘고 busy-drop이 6→24건으로 증가했다. 평균 CPU/GPU 부하는 오히려 43.4%/9.0%에서 38.0%/7.8%로 낮아졌고, 같은 seed의 두 기준 실행 평균도 77.53ms와 82.84ms로 벌어졌다. 실행 시점의 영향과 변경 간 상호작용을 이 자료만으로 구분할 수 없다. 교차 CPU 버퍼·후보 면·교차 그래프의 개별 배치 개선도 각 2/3 seed에서만 관측됐다. 기본값은 0이며 다음 채택 비교는 스냅샷 단독을 기준으로 선택 그룹·발행 버퍼를 하나씩 추가하는 순서다.

10센서 27회 전체에서 예정 8,100배치 중 8,067건 완료, busy-drop 33건, 미발급 0건이었다. 완료분 원본 수신은 80,670/80,670건이다. 예열을 포함한 완료 10,729배치 모두 실제 중심 교차·보조 교차·통합 발행을 단계별 한 번씩 제출했다. 메모리 할당 횟수, VRAM 점유량 및 개별 CUDA 커널 시간은 계측 대상에서 제외했다. [27회 집계](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01/summary.json)

## 변경과 비교 조건

측정 환경은 Ryzen 7 8845HS, GeForce RTX 4070 Laptop GPU(드라이버 596.36), UE 5.8 Win64 Development, 헤드리스 PIE다. 실행별 manifest에 모듈·native DLL·소스·맵 해시와 플래그를 보존했다. [실행 환경 및 식별자](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r0-i1-m1-a1/manifest.json)

CPU 노이즈 3종·빔 전체 가시 표면 탐색·LAST·통합 발행을 켠 동일 빌드에서 `-RGLBufferReuse=<mask>`로 비교한다. 0은 기존 경로다. 모든 후보의 연산·리턴 정책과 센서별 설정은 동일하다. 상주 워커·비동기 H2D·Angular-ray 선계산은 OFF다. [선행 할당 점검](UNIFIED_BUFFER_REUSE_AUDIT_2026-11-22.md) · [실험 스위치](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLBufferReuse.h)

| mask | 시험하는 변경 | 해당 단계 지표 |
|---:|---|---|
| 1 | 스냅샷에만 센서별 진단 문자열을 소유하고 발산 ray는 숫자 식별자를 제자리에서 구성한다. 발산 경로에서 일반 native 입력용 pose·ring·range의 중복 배열을 생략한다. | Game Thread 준비 |
| 2 | 캡처 안에서 두 순차 교차의 호스트 입력 3개·판독 8개 배열 용량을 공유한다. | 두 교차 입력 채우기＋필드 판독 |
| 4 | 병렬 후보 탐색의 각 chunk가 로컬 Faces 용량을 유지하고 다음 빔에서 길이를 초기화한다. | 후보 준비 |
| 8 | 동일 선택 알고리즘에서 광선별 그룹의 첫 두 인덱스를 연속된 그룹 배열 내부에 보관한다. 후보가 더 많은 그룹은 기존처럼 확장된다. | 리턴 선택 |
| 16 | World 소유 센서별 CPU 점군 포장 버퍼를 발행 완료 후 재사용한다. 발행 그래프 정리 때 해당 용량도 해제한다. | 발행 CPU 구간 |
| 32 | 같은 캡처 내 비각도-native 중심·보조 교차의 동일 토폴로지를 재사용한다. 두 번째 교차는 입력을 갱신한 뒤 별개로 한 번 제출한다. 실패·종료 시 그래프를 파괴한다. | 두 교차 그래프 구성＋정리 |
| 63 | 위 여섯 변경을 동시에 적용한다. | 최초 요청에서 마지막 센서 ready까지 |

## 판정 방법

- 고정 4센서에서 각 단독 조건과 전체 조건의 외부 원본 4토픽을 기준과 비교한다. World마다 ROS 장면 시각이 달라서, 각 World의 시각을 해당 capture sequence에 연결한 뒤 같은 센서·같은 sequence의 PointCloud2 레이아웃과 payload SHA-256을 비교한다. 전체 조합은 별도 작은 고정 물리 장면의 중심 miss·다른 엔티티·부분 가림·앞/뒷면과 FIRST/LAST 결과, 발행 오류 주입·종료도 검사한다.
- 10센서는 StreetCanyon 새 World, 1,224원본 광선/센서, 3/3/3/1 프로필, seed 104729·130363·155921이다. 매 실행 유휴 10표본 최대 CPU 15%·GPU 5% 이하, 예열 10초, 10Hz 측정 30초다. 전체 지연은 개별 센서 처리시간을 합산하지 않고 완료 캡처당 한 번 집계한다.
- seed별 단독 조건의 기준은 해당 블록의 두 기준 실행 평균이다. 첫 seed와 둘째 seed의 실행 순서를 뒤집고 셋째 seed에서 위치를 바꾼다. 매 단독 조건에는 해당 비트 하나만 켠다. 전체 조합은 각 seed에서 바로 인접한 기준과 별도로 대조한다. 전체 평균·p95와 seed별 방향, 최대·100ms 이상 건수·busy-drop·미발급을 함께 본다. 단계가 빨라진 결과와 전체 배치가 빨라진 결과를 따로 기록한다.
- 모든 비교는 원본 토픽과 실제 RGL 제출 이벤트를 확인한다. 중심·보조·발행 1회, 센서 귀속·입력 광선 수, 원본 토픽 10개와 완료 배치의 장면 시각을 원시 로그로 대조한다. 호스트 구간의 시간에는 실제 연산과 완료 대기가 포함된다. 이번 실험 지표는 입력 준비·후보·선택·발행·전체 벽시계 지연이며 allocator 자체의 호출당 시간은 별도 지표다. [실행 순서](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01/Campaign.ps1) · [원본 출력 대조](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01/Parity.py) · [재집계](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01/Analyze.py)

## 빌드·출력·안정성 검증

같은 비교를 새 실행 ID로 재현하는 최소 명령은 다음과 같다. 첫 명령의 4센서 실행 ID를 둘째 명령에 전달한다. `RepeatIndex` 0/1/2가 위 세 seed에 대응한다.

```powershell
$settings = @{
    Variant = 2; MeshPath = 'beam-reference'; MeshBudget = 57; MeshOptimization = 238
    CPUNoise = $true; PostMode = 'both'; LastReturn = $true; MeshCpuProfile = $true
    WorldMode = 'recreate'; IdlePolicy = 'strict-v1'; BufferReuse = 63
}
Scripts/Run-RGLDivergenceRetest.ps1 @settings -RunId reuse-repeat-four-01 -Gate -StaticGate
Scripts/Run-RGLDivergenceRetest.ps1 @settings -RunId reuse-repeat-ten-01 -ProfileRun -RepeatIndex 0 -MeshGateRunId reuse-repeat-four-01
```

Win64 Development Editor·Game 빌드에 성공했다. StreetCanyon 고정 4센서에서 기준과 7개 변경 조건 각각 완료 39배치의 실제 제출을 확인했다. 7개 변경 조건 모두 기준과 공통인 37개 sequence × 원본 4토픽 = 148메시지씩, 총 1,036개 대조에서 레이아웃·payload 해시가 일치했다. [전체 조합 원본 대조](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-four-63-a1/payload-parity.json) · [실제 제출](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-four-63-a1/graph-submissions.json)

작은 고정 물리 장면의 전체 조합에서 CPU 참조 경로의 FIRST/LAST 정답은 48/48, 가시 앞면 32건, 정상 무리턴 16건이었다. 기준과 전체 조합 사이에 실제 점·샘플·장면·제출 단계 CSV의 바이트 차이가 없었다. 전체 조합의 오류 주입 발행·종료, Scene 세대, 부분 가림, FIRST/LAST와 동률·리턴 귀속 회귀도 7/7 통과했다. [정답 표](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01/geo-63/surface-and-beam.csv) · [회귀 결과](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01/lifecycle/automation/index.json)

별도로 표적 배치를 바꾼 고정 장면에서도 CPU 참조 FIRST/LAST 48/48, 가시 앞면 32건·정상 무리턴 16건을 확인했다. 기준과 전체 조합의 점·기하·샘플·표면 판정·제출 단계 CSV 5개는 바이트가 일치했다. 이동 센서 통합 회귀는 첫 실행에서 전용 출력 경로 인자 누락으로 네 fixture 모두 시작 전 실패했다. 경로 인자를 바로잡고 각 fixture에 새 디렉터리를 지정해 NativeReference·ResultGuided·SpacingAdaptive·MeshGuided 4/4 통과를 확인했다. [변형 장면 판정](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01/holdout-63/surface-and-beam.csv) · [최초 실행](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01/integration/automation/index.json) · [통합 회귀 최종 결과](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01/integration-results.json)

## 단독 A/B와 전체 조합

차이는 B−A이며 음수일수록 짧다. 단계·전체 차이는 seed별 차이의 산술평균이다. 단독 시험의 A는 같은 seed에서 두 번 측정한 기준 평균, 전체 조합의 A는 아래 표에 표시한 인접 기준이다. p95 차이는 seed별 p95 차이의 평균이다.

| 변경 | 해당 단계 A → B(ms) | 해당 단계 차이(ms) | 전체 평균 차이(ms) | 전체 p95 차이(ms) | seed별 전체 평균 차이(ms) | 전체 평균 개선 seed |
|---|---:|---:|---:|---:|---:|---:|
| 스냅샷 | 5.23 → 2.68 | -2.55 | -3.44 | -4.43 | -2.54 / -2.53 / -5.26 | 3/3 |
| 교차 CPU 버퍼 | 1.99 → 1.96 | -0.03 | -0.69 | -1.27 | -0.11 / +0.04 / -2.00 | 2/3 |
| 빔 후보 Faces | 36.03 → 35.46 | -0.57 | -1.03 | -1.37 | -0.40 / +0.27 / -2.96 | 2/3 |
| 선택 그룹 | 4.35 → 4.00 | -0.35 | -2.16 | -3.08 | -0.29 / -0.65 / -5.52 | 3/3 |
| 발행 CPU 버퍼 | 2.43 → 2.27 | -0.16 | -1.55 | -2.18 | -0.58 / -0.37 / -3.70 | 3/3 |
| 교차 그래프 | 3.42 → 3.25 | -0.16 | -0.92 | -1.78 | -0.57 / +0.13 / -2.31 | 2/3 |
| 전체 조합 | 77.96 → 77.02 | -0.93 | -0.93 | -2.48 | -2.88 / -2.85 / +2.93 | 2/3 |

스냅샷 단독 세 실행의 p95는 77.89 / 77.31 / 79.85ms, 관측 최대는 81.23 / 82.04 / 85.36ms였다. 900배치 중 100ms 이상 0건, busy-drop 0건, 미발급 0건이고 원본 토픽은 9,000/9,000건 수신했다.

## 전체 조합의 인접 세 쌍

| seed · 순서 | 조건 | 완료 / busy-drop / 미발급 | 평균 / p95 / 최대(ms) | ≥100ms | 원본 수신 | CPU / GPU 평균 |
|---|---|---:|---:|---:|---:|---:|
| 104729 · 기준→전체 | [기준](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r0-i7-m0-a1/analysis.json) | 299 / 1 / 0 | 75.45 / 80.06 / 105.15 | 1 | 2990 | 35.1% / 8.1% |
| 104729 · 기준→전체 | [전체](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r0-i8-m63-a1/analysis.json) | 300 / 0 / 0 | 72.57 / 76.41 / 81.51 | 0 | 3000 | 34.8% / 8.6% |
| 130363 · 전체→기준 | [기준](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r1-i1-m0-a1/analysis.json) | 300 / 0 / 0 | 75.58 / 80.11 / 84.74 | 0 | 3000 | 35.3% / 8.5% |
| 130363 · 전체→기준 | [전체](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r1-i0-m63-a1/analysis.json) | 300 / 0 / 0 | 72.73 / 78.15 / 81.76 | 0 | 3000 | 35.4% / 8.5% |
| 155921 · 기준→전체 | [기준](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r2-i7-m0-a1/analysis.json) | 294 / 6 / 0 | 82.84 / 93.67 / 137.50 | 4 | 2940 | 43.4% / 9.0% |
| 155921 · 기준→전체 | [전체](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r2-i8-m63-a1/analysis.json) | 276 / 24 / 0 | 85.77 / 91.84 / 115.13 | 3 | 2760 | 38.0% / 7.8% |

## 실행 이력

각 행은 300개 예정 슬롯이다. ROS 2는 완료 배치마다 기대한 원본 10개를 해당 장면 시각으로 대조했다. 제출 감사 수치는 예열과 측정 구간을 합친 완료 배치 수이며, 각 완료 배치에서 실제 중심·보조·발행 제출은 각각 1회다.

| 실행 raw | seed | mask | 평균 / p95 / 최대(ms) | 완료 / busy-drop / 미발급 | ≥100ms | 수신 | 제출 감사 배치 | CPU / GPU 평균 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [r0-i0-m0-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r0-i0-m0-a1/graph-submissions.json) | 104729 | 0 | 75.63 / 80.61 / 103.91 | 299 / 1 / 0 | 1 | 2990 | 398 | 37.4% / 9.0% |
| [r0-i1-m1-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r0-i1-m1-a1/graph-submissions.json) | 104729 | 1 | 73.00 / 77.89 / 81.23 | 300 / 0 / 0 | 0 | 3000 | 399 | 36.1% / 8.5% |
| [r0-i2-m2-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r0-i2-m2-a1/graph-submissions.json) | 104729 | 2 | 75.43 / 81.32 / 100.20 | 300 / 0 / 0 | 1 | 3000 | 399 | 36.0% / 8.4% |
| [r0-i3-m4-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r0-i3-m4-a1/graph-submissions.json) | 104729 | 4 | 75.14 / 80.02 / 83.87 | 300 / 0 / 0 | 0 | 3000 | 399 | 33.7% / 8.0% |
| [r0-i4-m8-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r0-i4-m8-a1/graph-submissions.json) | 104729 | 8 | 75.25 / 80.07 / 84.18 | 300 / 0 / 0 | 0 | 3000 | 399 | 34.6% / 8.2% |
| [r0-i5-m16-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r0-i5-m16-a1/graph-submissions.json) | 104729 | 16 | 74.96 / 79.07 / 84.25 | 300 / 0 / 0 | 0 | 3000 | 399 | 34.0% / 8.4% |
| [r0-i6-m32-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r0-i6-m32-a1/graph-submissions.json) | 104729 | 32 | 74.97 / 80.01 / 99.79 | 300 / 0 / 0 | 0 | 3000 | 399 | 36.0% / 8.7% |
| [r0-i7-m0-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r0-i7-m0-a1/graph-submissions.json) | 104729 | 0 | 75.45 / 80.06 / 105.15 | 299 / 1 / 0 | 1 | 2990 | 398 | 35.1% / 8.1% |
| [r0-i8-m63-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r0-i8-m63-a1/graph-submissions.json) | 104729 | 63 | 72.57 / 76.41 / 81.51 | 300 / 0 / 0 | 0 | 3000 | 399 | 34.8% / 8.6% |
| [r1-i0-m63-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r1-i0-m63-a1/graph-submissions.json) | 130363 | 63 | 72.73 / 78.15 / 81.76 | 300 / 0 / 0 | 0 | 3000 | 399 | 35.4% / 8.5% |
| [r1-i1-m0-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r1-i1-m0-a1/graph-submissions.json) | 130363 | 0 | 75.58 / 80.11 / 84.74 | 300 / 0 / 0 | 0 | 3000 | 399 | 35.3% / 8.5% |
| [r1-i2-m32-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r1-i2-m32-a1/graph-submissions.json) | 130363 | 32 | 75.50 / 80.44 / 95.98 | 300 / 0 / 0 | 0 | 3000 | 399 | 36.4% / 9.2% |
| [r1-i3-m16-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r1-i3-m16-a1/graph-submissions.json) | 130363 | 16 | 74.99 / 80.09 / 85.10 | 300 / 0 / 0 | 0 | 3000 | 399 | 36.4% / 8.7% |
| [r1-i4-m8-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r1-i4-m8-a1/graph-submissions.json) | 130363 | 8 | 74.71 / 79.82 / 82.90 | 300 / 0 / 0 | 0 | 3000 | 398 | 36.1% / 8.4% |
| [r1-i5-m4-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r1-i5-m4-a1/graph-submissions.json) | 130363 | 4 | 75.64 / 81.26 / 98.64 | 299 / 1 / 0 | 0 | 2990 | 398 | 35.4% / 8.5% |
| [r1-i6-m2-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r1-i6-m2-a1/graph-submissions.json) | 130363 | 2 | 75.40 / 79.57 / 82.04 | 300 / 0 / 0 | 0 | 3000 | 398 | 34.1% / 8.5% |
| [r1-i7-m1-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r1-i7-m1-a1/graph-submissions.json) | 130363 | 1 | 72.84 / 77.31 / 82.04 | 300 / 0 / 0 | 0 | 3000 | 399 | 34.5% / 8.3% |
| [r1-i8-m0-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r1-i8-m0-a1/graph-submissions.json) | 130363 | 0 | 75.15 / 79.99 / 83.95 | 300 / 0 / 0 | 0 | 3000 | 399 | 34.9% / 8.3% |
| [r2-i0-m8-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r2-i0-m8-a1/graph-submissions.json) | 155921 | 8 | 74.66 / 79.19 / 83.84 | 300 / 0 / 0 | 0 | 3000 | 399 | 34.8% / 8.4% |
| [r2-i1-m4-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r2-i1-m4-a1/graph-submissions.json) | 155921 | 4 | 77.23 / 82.94 / 87.87 | 300 / 0 / 0 | 0 | 3000 | 398 | 38.1% / 8.7% |
| [r2-i2-m0-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r2-i2-m0-a1/graph-submissions.json) | 155921 | 0 | 77.53 / 82.21 / 85.40 | 300 / 0 / 0 | 0 | 3000 | 399 | 37.8% / 8.6% |
| [r2-i3-m16-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r2-i3-m16-a1/graph-submissions.json) | 155921 | 16 | 76.48 / 82.63 / 102.00 | 300 / 0 / 0 | 1 | 3000 | 399 | 39.9% / 7.4% |
| [r2-i4-m1-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r2-i4-m1-a1/graph-submissions.json) | 155921 | 1 | 74.93 / 79.85 / 85.36 | 300 / 0 / 0 | 0 | 3000 | 398 | 37.4% / 8.6% |
| [r2-i5-m32-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r2-i5-m32-a1/graph-submissions.json) | 155921 | 32 | 77.87 / 82.53 / 89.18 | 300 / 0 / 0 | 0 | 3000 | 398 | 36.7% / 8.6% |
| [r2-i6-m2-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r2-i6-m2-a1/graph-submissions.json) | 155921 | 2 | 78.18 / 83.62 / 89.19 | 300 / 0 / 0 | 0 | 3000 | 398 | 36.0% / 8.5% |
| [r2-i7-m0-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r2-i7-m0-a1/graph-submissions.json) | 155921 | 0 | 82.84 / 93.67 / 137.50 | 294 / 6 / 0 | 4 | 2940 | 392 | 43.4% / 9.0% |
| [r2-i8-m63-a1](../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01-r2-i8-m63-a1/graph-submissions.json) | 155921 | 63 | 85.77 / 91.84 / 115.13 | 276 / 24 / 0 | 3 | 2760 | 371 | 38.0% / 7.8% |
