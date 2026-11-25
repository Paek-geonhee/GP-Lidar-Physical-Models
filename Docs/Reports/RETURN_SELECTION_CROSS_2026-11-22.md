# 가시 후보 탐색을 고정한 LAST 리턴 선택 교차 검증

**측정한 StreetCanyon 10센서 LAST 조건에서는 기존 빠른 선택기 옵션이 유효하다.** 가시 표면과 원본 출력을 보존하면서 선택 평균을 2.17 ms, 전체 평균을 1.74 ms 줄였다. 세 seed와 추가 역순 시험에서 선택 시간과 전체 평균·p95가 모두 개선됐다. 이 조합의 후속 성능 실험에 적용할 후보로 권장한다. 운영 기본값의 변경은 이번 검증 범위 밖에 두었다.

## 실험 조건

A는 11월 22일 체크포인트의 일반 선택기, B는 같은 바이너리의 `-RGLBeamPairSelect`다. 전체 빔 가시 표면 CPU 탐색, 보조 방향 결정, RGL 중심·보조 교차와 발행 경로는 양쪽이 같다. B는 실제 교차 후 원 광선별 리턴을 고를 때 (1) 중심·보조 두 인덱스와 작은 임시 배열을 인라인 저장하고, (2) LAST에서 거리·강도 전체 정렬을 생략해 한 번 순회하며, (3) 단일 리턴의 출력 중복 집합 갱신을 건너뛴다. 같은 거리에서는 sample index가 큰 쪽을 유지한다. 세 변경을 묶은 기존 옵션의 효과를 검증했다. [선택 구현](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp) · [직전 선택기 시험과 보류 사유](BEAM_100MS_STABILITY_2026-11-22.md)

실행 ID는 `return-pairs-20261122-01`이다. Win64 UE 5.8 NullRHI PIE·StreetCanyon, Ryzen 7 8845HS·RTX 4070 Laptop, 원 광선 10 × 1,224개, CPU Noise 3종(3/3/3/1), 수평·수직 전각 0.5°, LAST, 버퍼 재사용 17, 수확 후 전용 워커 발행을 사용했다. 조건마다 새 World에서 10초 예열하고 10 Hz로 30초 측정했다. seed 104729·130363·155921의 순서는 A→B / B→A / A→B다. 매회 strict-v1 유휴 10표본(CPU 최대 15%, GPU 최대 5%)을 검사했다. [실행 A 명령](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01-0-A/editor.cmd) · [실행 B 명령](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01-0-B/editor.cmd)

[검증] 고정 4센서 CPU Noise ON에서 체크포인트의 동일 바이너리 기준과 38개 공통 시퀀스 × 원본 4토픽 = **152건**의 payload 해시가 일치했다. 후보 실행의 두 Automation이 통과했고 40배치 전부 중심·보조·발행 각 1회였다. 최초 제한 환경의 실행은 Editor 자동화 결과를 남기지 못해 집계에서 제외했다. 새 실행 ID로 재시도한 원본 기록을 사용했다. [4토픽 대조](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01-four-B2/payload-parity.json) · [기능 회귀](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01-four-B2/runner-result.json) · [제출 감사](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01-four-B2/graph-submissions.json)

[검증] CPU Noise OFF 기하 회귀는 마스크 17과 B를 켜고, 같은 입력에서 A/B 선택 키·리턴 종류·순번·XYZ 일치를 검사하는 옵션을 함께 사용했다. 고정 장면과 변형 장면 각각 FIRST/LAST 합계 **48/48**을 맞혔다. 장면별 32개 가시 앞면 반환과 16개 정상 무리턴을 확인했다. 중심 miss·다른 엔티티·부분 가림·완전 가림·뒷면·빈 빔을 모두 포함한다. 각 장면의 points·samples·geometry·표면 판정·제출 단계 CSV는 보관된 해당 장면 정답 실행과 바이트 단위로 같았다. [고정 장면](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01/geometry/rim-grade.json) · [변형 장면](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01/holdout/rim-grade.json)

## StreetCanyon 10센서 실측

**세 seed 모두 LAST 선택 시간, 전체 평균, p95와 p99가 줄었다.** 선택 평균은 **5.06→2.89 ms**(−2.17 ms, −42.9%), 첫 요청부터 수확까지 평균은 **69.80→67.78 ms**, 최종 ready까지 평균은 **79.95→78.21 ms**(−1.74 ms, −2.2%)였다. 완료율은 **894→899/900**, busy-drop은 **6→1**, 미발급은 양쪽 0건이었다. 드롭은 모두 수확 전에 발생했다. 같은 기간 실제 측정한 A를 비교 기준으로 사용했다. 이전 체크포인트 893/900은 다른 세 실행이다. [배치별 재집계 결과](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01/results.json)

| seed·실행 순서 | 선택 평균 A→B (ms) | 전체 평균 A→B (ms) | 전체 p95 / p99 / 최대 A→B (ms) | 완료 A→B / 300 | busy-drop A→B |
| --- | ---: | ---: | --- | ---: | ---: |
| 104729 · A→B | 5.09→2.94 | 79.54→78.28 | 85.55 / 88.95 / 97.64 → 84.11 / 87.18 / 88.43 | 299→299 | 1→1 |
| 130363 · B→A | 5.03→2.87 | 80.11→78.14 | 85.68 / 89.03 / 90.52 → 83.81 / 85.79 / 87.63 | 299→300 | 1→0 |
| 155921 · A→B | 5.07→2.87 | 80.20→78.23 | 85.57 / 88.02 / 89.51 → 82.84 / 85.03 / 90.67 | 296→300 | 4→0 |
| **합산** | **5.06→2.89** | **79.95→78.21** | **85.61 / 88.71 / 97.64 → 83.51 / 86.16 / 90.67** | **894→899 / 900** | **6→1** |

완료분에서 100 ms 이상은 양쪽 모두 0건이었다. 원본 10토픽에서 A는 8,940/8,940건, B는 8,990/8,990건을 각각 같은 Scene 시각으로 확인했다. 예열 포함 A 1,187배치, B 1,193배치 전부 중심·보조·발행 각 1회였다. 가시 후보 준비 평균은 35.84→35.90 ms, 발행은 10.11→10.40 ms였다. 원 광선과 보조 광선 합계는 평균 23,868.84→23,868.83개다. 실행별 평균 시스템 CPU 36.2~38.1%, GPU 8.5~9.0%였다. [검산 스크립트](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01/Analyze.py) · [원본 10토픽 수신 예시](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01-2-B/receipt.json) · [제출 감사 예시](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01-2-B/graph-submissions.json)

### 마지막 seed의 최대 지연 역순 재검사

155921 첫 쌍에서 후보 최대가 89.51→90.67 ms로 1.16 ms 증가해 같은 seed로 B→A를 추가했다. 역순 결과를 A→B 값으로 쓰면 선택 평균 **5.00→2.83 ms**, 전체 평균 **80.43→78.01 ms**, p95 **86.38→84.10 ms**, p99 **89.07→85.84 ms**, 최대 **91.44→88.53 ms**였다. 양쪽 300/300 완료, 3,000/3,000 원본 수신, 예열 포함 398배치에서 단계별 각 1회였다. 최초 최대 악화는 역순에서 재현되지 않았다. 세 seed 본 비교와 별도 집계했으며, 특정 플랫폼에서 한 번 관측한 최대를 지연 상한으로 일반화할 수 없다. [역순 후보 실행](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01-reverse-B/analysis.json) · [역순 기준 실행](../../Artifacts/DivergenceRuntime/return-pairs-20261122-01-reverse-A/analysis.json)

## 다른 단계에서 확인한 최적화 여지

후속 실험에서 교차 결과 메시 경로의 복사·할당을 직접 계측하고 요청 소유권을 이전한 A/B를 실행했다. [결과 복원 비용 및 10센서 실측](../PhysicalModels/divergence/stage-records/DVG-QUERY-PATH-MOVE.md)

| 단계 | 직접 대조한 기존 실험 근거 | 현재 판단 |
| --- | --- | --- |
| 스냅샷·각도 노이즈 | 스냅샷 절감은 마스크 17에 포함된다. 레거시 EC의 각도 선계산은 로컬 준비 1.417→0.478 ms였으나 세 seed 중 두 개에서 전체 p95가 늘었다. | 스냅샷 개선을 이번 선택기의 이득으로 중복 집계하지 않는다. 선계산을 재검토할 때는 캐시 누락과 실제 스레드 중첩까지 비교한다. |
| 중심·보조 Query | 과거 교차 배열 재사용은 해당 단계 1.99→1.96 ms, 그래프 재사용은 준비·정리 3.42→3.25 ms였다. 두 안 모두 전체 평균 개선은 2/3 seed였다. 현재 두 교차의 결과 복원 평균 2.95 ms에는 ray index 검증, 키·객체 구성, 실제 pose 저장이 함께 들어간다. | 추가 후보는 복원 중 반복 복사되는 표적 메타데이터다. 할당·복사 횟수와 바이트부터 측정하고 센서 귀속·세대·원본 필드의 등가성을 검증할 가치가 있다. |
| Hitpoint·Distance | 현재 두 후처리의 공동 평균 2.98 ms에는 좌표 변환과 저장이 포함된다. 과거 단일 모델 전환은 별도 EC 경로에서 측정했다. | 동일한 선택 결과를 입력으로 고정한 후처리 비교가 필요하다. 센서별 좌표 변환과 공통 저장 비용을 따로 계측한다. |
| 발행 | 현재 평균 10.04 ms 중 native 제출→완료가 7.31 ms, 발행 측 잠금 대기는 평균 0.0002 ms다. 원본 토픽 통합과 포장 버퍼 재사용은 이미 적용됐다. | 발행 지연을 더 줄이려면 입력 노드 갱신·포장과 native 서비스 내부를 계측한다. 남은 수확 전 드롭에 대한 직접 효과는 별도로 확인한다. |

[버퍼 재사용 단계별 교차](BUFFER_REUSE_CROSS_2026-11-22.md) · [각도 선계산](DivergenceConeAngularPrefetch_2026-11-15/README.md) · [후처리 조합 실험](DivergencePostNoise_2026-11-15/README.md) · [현재 단계별 원시 재집계](UNIFIED_LIDAR_PIPELINE_ANALYSIS_2026-11-22.md)
