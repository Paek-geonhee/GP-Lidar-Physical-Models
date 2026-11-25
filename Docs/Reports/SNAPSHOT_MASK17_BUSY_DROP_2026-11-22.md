# 마스크 17의 10Hz 요청과 busy-drop 36건

**36건 모두 다음 요청이 직전 배치의 통합 발행 종료보다 빨랐다.** 드롭 직전 배치는 원래 슬롯보다 평균 26.49ms 늦게 시작했고, 다음 슬롯의 요청은 평균 3.65ms 늦게 시작했다. 슬롯은 100ms 간격을 유지했지만 두 실제 캡처 요청 사이에는 평균 77.16ms만 남았다. 직전 배치는 요청 후 평균 87.67ms에 ready가 됐다. 따라서 다음 요청이 도착했을 때 평균 10.50ms의 처리가 남아 있었다.

## 36건이 걸린 구간

아래 표는 seed별로 측정 구간에서 드롭된 요청만 모은 값이다. 요청 시점은 해당 배치에서 첫 센서가 캡처 번호를 발급받은 시각이다. 발행 전·중 분류는 마지막 센서의 번호 발급부터 dispatch 반환까지의 구간 전체로도 재확인했다.

| seed | 드롭 | 발행 시작 전 | 발행 중 | 발행 종료 후 | 실제 요청 간격 평균 | 다음 요청에서 직전 발행 종료까지 평균 |
|---|---:|---:|---:|---:|---:|---:|
| [104729](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r0-i2-m17-a1/boundaries.csv) | 10 | 5 | 5 | 0 | 79.74ms | 10.91ms |
| [130363](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r1-i0-m17-a1/boundaries.csv) | 18 | 16 | 2 | 0 | 77.14ms | 10.27ms |
| [155921](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r2-i2-m17-a1/boundaries.csv) | 8 | 7 | 1 | 0 | 73.99ms | 10.52ms |
| 전체 | 36 | 28 | 8 | 0 | 77.16ms | 10.50ms |

- **요청 스케줄**. 하네스는 경과 시간에 10을 곱한 뒤 내림해 현재 슬롯을 결정한다. Game Thread가 늦게 슬롯을 실행해도 다음 100ms 슬롯의 기준은 최초 시작 시각에 고정된다. 드롭 직전 호출의 예정 대비 지각은 19.59~31.23ms, 드롭 호출은 0.01~14.25ms였다. 두 요청 간격은 69.67~86.45ms였다. 측정 중 900개 슬롯의 미발급은 0건으로, 36건 모두 실제 발급 후 DropNewest로 폐기됐다. Game Thread의 슬롯 관측이 늦어진 세부 원인(OS 스케줄링, 다른 틱 작업 등)은 이 기록으로 분리되지 않는다. [실행 당시 요청 스케줄러](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r0-i2-m17-a1/source-snapshot/Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLDivergence/RGLDivergenceRetestPerformance.cpp)
- **직전 배치의 처리**. 첫 요청 기준 28건은 발행 시작 최대 1.76ms 전에, 8건은 시작 후 최대 0.66ms 안에 들어왔다. 직전 배치의 전체 발행 구간은 평균 9.98ms였고, 다음 요청부터 발행 종료까지 8.45~13.18ms가 남았다. 여기서 발행 종료는 통합 native 발행의 완료 대기를 거친 뒤 Worker가 기록한 `publish_end`다. 외부 구독자의 수신 시각은 이 계산에 쓰지 않았다. 발행 스팬에는 센서별 점군 준비와 native 처리도 포함된다. [발행·ready 시각 기록 코드](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r0-i2-m17-a1/source-snapshot/Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp)
- **busy 해제**. Game Thread는 `ConsumePendingScan(false)`에서 future가 준비된 경우에만 결과를 회수하고 `PendingScan`을 초기화한다. 강제 캡처도 이 검사를 거친 뒤, 번호 발급 후 pending이 유효하면 새 요청을 버린다. Worker가 기록한 `ready_seconds`와 future 초기화 사이에는 별도 해제 시각 로그가 없다. 36건 모두 드롭 분기가 반환한 후에야 직전 Worker가 ready가 됐다. 각 건의 해제 시각은 **직전 ready 이후부터 다음 수락 요청의 첫 센서 번호 발급 시각까지**로 좁힐 수 있다. 모든 드롭 바로 다음 시퀀스가 수락됐다. 이 범위의 폭을 실제 해제 대기로 해석하면 안 된다. [36건의 원시 시각과 해제 하한·상한](../../Artifacts/DivergenceRuntime/snapshot-busy-20261122-01/drops.csv)

## 한 배치의 시간순 대조

seed 130363, 시퀀스 303의 첫 요청을 0ms로 둔다. 시퀀스 303의 호출은 예정 슬롯보다 30.89ms, 시퀀스 304의 호출은 0.56ms 늦었다.

| 직전 배치 요청으로부터 | 관측 사건 |
|---:|---|
| 0.00ms | 시퀀스 303 요청 수락 |
| 69.67ms | 시퀀스 304 요청, 직전 배치가 pending 상태여서 드롭 |
| 69.96ms | 시퀀스 303 통합 발행 시작 |
| 82.36ms | 시퀀스 303 발행 종료 |
| 82.37ms | 시퀀스 303 Worker ready |
| 194.78ms | 시퀀스 305 요청 수락. 이 시점까지 시퀀스 303의 pending 해제 완료 |

표의 ready와 발행 종료는 실제로 약 0.0002ms 차이다. 소수 둘째 자리 반올림 경계 때문에 다르게 표시된다. 시퀀스 304 요청 때 발행 종료까지 12.70ms가 남았다. [원본 요청](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r1-i0-m17-a1/requests.csv) · [원본 캡처](../../Artifacts/DivergenceRuntime/snapshot-pairs-20261122-01-r1-i0-m17-a1/captures.csv)

## 재집계

[기존 3회 마스크 17 실행](SNAPSHOT_REUSE_PAIRS_2026-11-22.md)의 원본을 읽었다. 각 실행의 `boundaries.csv`로 측정 창을 고정하고, `captures.csv`에서 World·시퀀스별 10센서를 한 배치로 묶었다. 각 배치의 센서 요청 전부가 `requests.csv`의 고유 dispatch 구간에 들어가는지, 직전 수락·드롭·다음 수락의 슬롯과 시퀀스가 연속인지 확인했다. 세 실행은 864배치 완료, 36배치 드롭, 미발급 0으로 원래 집계와 일치한다. 새 PIE 실행이나 부하 추정 없이 기존 기록만 사용했다. [재집계 코드](../../Artifacts/DivergenceRuntime/snapshot-busy-20261122-01/analyze.py) · [구간별 통계](../../Artifacts/DivergenceRuntime/snapshot-busy-20261122-01/summary.json)
