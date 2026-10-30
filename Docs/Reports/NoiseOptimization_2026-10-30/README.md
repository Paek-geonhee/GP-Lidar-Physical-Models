# CPU Noise 순차 최적화 검증 — 2026-10-30

A는 같은 바이너리의 기존 계산 경로, B는 공통 hash prefix 캐싱, C는 B에 중복 기하 제거를 더한 경로다. 각 조건은 10초 예열 후 30초를 측정해 3회 반복했다. 순서는 A-B-C/C-B-A/A-B-C다.

| 구간 | A ms | B ms | C ms |
|---|---:|---:|---:|
| 순수 계산 배치 | 4.9366 | 3.4573 | 3.1795 |
| 유지 World GT 준비 | 2.3939 | 1.9753 | 1.9341 |
| 유지 World 후처리 | 3.5402 | 2.9444 | 2.6039 |
| 재생성 World GT 준비 | 2.5965 | 2.0139 | 2.0273 |
| 재생성 World 후처리 | 3.9810 | 2.9909 | 2.6428 |
| 유지 World 전체 지연 | 50.5167 | 54.1833 | 53.0500 |
| 재생성 World 전체 지연 | 56.5833 | 53.0167 | 53.3000 |

표는 반복별 median의 산술 평균이다. paired log ratio로 구한 합산 감소율은 순수 계산 35.60%(95% 구간 32.32–38.72%), 유지 후처리 26.35%(12.46–38.04%), 재생성 후처리 33.62%(30.36–36.73%)다. 반복 3개를 독립 단위로 사용했으며 작은 표본과 정규성 가정을 포함한다. 전체 지연의 감소율 구간은 두 World 모두 0을 포함해 개선을 입증하지 못했다. 구간 median을 합산해 전체 지연을 계산하지 않는다.

실제 경로는 StreetCanyon, 10센서×1,224 rays, 10Hz, 3/3/3/1 profile, FIRST, 세 Noise CPU와 직접 원본 ROS 2 발행이다. 정상 요청 54,000건 모두 완료했고 drop·실패는 0이다. 순수 계산은 12,240 ray와 50m 합성 hit의 반복 key 배치이며 신규 분포 표본이나 live throughput으로 세지 않는다.

고정 이전 소스와 각 360,000 scalar 케이스, 실제 4→10센서의 4,674,328점에서 난수·XYZ·signed distance의 bit 일치를 확인했다. C의 direction만 최대 4.44e-16 차이가 있고 기준 1e-12 이내다. 원본 수신 192phase, 기존 회귀 포함 7개, Editor/Game 빌드와 source/World/key 감사를 통과했다. 실패 시도는 raw에 보존했다.

[요약 CSV](summary.csv), [효과·구간 CSV](effects.csv), [전체 분석](analysis.json), [그림](comparison.png), [감사](final-audit.json), [hash 단계 기록](../../PhysicalModels/noise/stage-records/N-OPT-HASH.md), [geometry 단계 기록](../../PhysicalModels/noise/stage-records/N-OPT-GEOMETRY.md)를 함께 확인한다. 실제 명령·환경·source hash는 세 manifest와 실행 ID별 `Artifacts/NoiseRuntime`에 보존했다.

CPU 계산 절감에 대한 검증 범위다. 전체지연·포화 throughput·native API 대비 성능 목표·전체 Noise 또는 Sim-to-Real 완료를 뜻하지 않는다. 이번 구현은 미커밋 작업 트리에 있으며 기존 단계 커밋 제한을 유지한다.
