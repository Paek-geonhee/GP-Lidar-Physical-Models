# N-AR-HPD-MATRIX — Angular-ray 8조건 결합 성능

- 2026-10-30 / main / 상태 [측정: 아래 CPU ablation 범위]

## 핵심 개념과 설계

[Noise01](../01_noise_research-plan.md), [Noise02](../02_noise_core-concepts.md), [정확도 선행 기록](N-API-RAY-ACCURACY.md), [실험 규약](../../../EXPERIMENT_PROTOCOL.md)의 2026-10-30 절을 따른다. 실제 unified async의 Angular-ray OFF/ON×post OFF/HP/D/both8조건이다. 각 조건10초예열+30초정상×3회, World 유지1개/재생성24개다. 10센서×1224ray×10Hz, 3/3/3/1 A/B/C/Off, AR sigma .1/3/10deg, HP .05/.15/.35deg, D base .01/.03/.08m+rise .002/m, native divergence0/FIRST/intensity100 alpha.1, 직접 원본10topic을 고정했다. ray1_both는 세 Noise CPU 선택이 모두 켜진 최종 조건이며 Off 센서는 대조군으로 유지한다.

CPU angular-ray는 GT Prepare, HP→D는 worker Postprocess다. 같은 특성의 native 효과는 중복 적용하지 않는다. latency는 요청→native publish-ready이고 외부 subscriber 수신 시각과 다르다. readback에는 GPU 완료 대기가 포함되며 postprocess에는 remap/좌표 변환이 포함된다. 아래는 반복별 median/p95의 산술 평균이며 모든 raw 통계와 반복 범위를 분석 JSON에 보존했다.

## 트러블슈팅

- keep-01 GPU95–98%, keep-03/04 유휴 spike, recreate-01 Chrome38–43%로 실행 전 gate 실패를 보존했다.
- keep-02 checker 기본 ROS 로그 권한 오류를 실행별 ros-checker-logs로 수정했다. keep-05는 제한된 환경의 FastDDS 공유 메모리/Unreal 시작 실패로 무효다. 이후 승인된 외부 실행을 사용했다.
- keep-06 도중 GitHub Desktop branch/stash 이동으로 준비/raw 파일이 사라져 해당 실행만 중단했다. main 복구 후 계산 소스는 줄바꿈 외 동일하고 DLL/map hash도 동일함을 확인했다.
- keep-07은 복구 중9850개 생성물 staged 상태에서 Git 조회가 CPU100%를 사용해12phase 후 중단했다. index를 백업하고 생성물만 unstage했으며 파일은 삭제하지 않았다. 실패 raw48000건을 보존했다.
- keep-08은 automation/receipt24phase를 통과했지만 마지막 반복 후반 Chrome GPU 부하33–39%가 섞여 최종 비교에서 제외했다. GPU 작업 종료 통보 후 keep-09/recreate-02를 처음부터 다시 수행했다. 과거 실행의 대조군을 임의로 이어 붙이지 않았다.

## 자동화 테스트 결과

- 최종 실행: `noise-ray-matrix-keep-20261030-09`, `noise-ray-matrix-recreate-20261030-02`. 각 automation1/1, warning0, 직접 원본 ROS24phase passed. 전체48phase, World1/24 및 key/sequence/point count/source audit passed.
- 정상 요청 144000, 완료 144000, busy-drop 0, 실패 0. 예열·late 요청은 raw에서 별도 분리한다.
- 세 Noise 모두 CPU인 ray1_both는 각 World3반복에서 직접 검사했다. 반복별 OFF 대비 median/p95 변화와 prepare/postprocess/publish는 final-audit.json에 기록했다. CPU ablation이므로 native API 대비 +10% 성능 gate를 소급 적용하지 않는다.
- 전체 module source/editor DLL/native DLL/map/config 54개 감사 및 최종 manifest source hash가 일치했다. API 정확도/기존 기능·Editor/Game 검증은 N-API-RAY-ACCURACY의 동일 알고리즘 근거를 따른다.

| World | Angular Ray | 후처리 | 지연 median ms | 지연 p95 ms | CPU 후처리 ms | drop/요청 |
|---|---|---|---:|---:|---:|---:|
| keep | ray0 | off | 42.467 | 49.240 | 0.000 | 0/9000 |
| keep | ray0 | hitpoint | 44.217 | 51.583 | 2.473 | 0/9000 |
| keep | ray0 | distance | 42.800 | 49.040 | 1.376 | 0/9000 |
| keep | ray0 | both | 44.533 | 51.642 | 3.409 | 0/9000 |
| keep | ray1 | off | 44.550 | 51.068 | 0.000 | 0/9000 |
| keep | ray1 | hitpoint | 45.083 | 51.702 | 2.464 | 0/9000 |
| keep | ray1 | distance | 44.583 | 52.370 | 1.375 | 0/9000 |
| keep | ray1 | both | 45.867 | 53.100 | 3.420 | 0/9000 |
| recreate | ray0 | off | 41.683 | 48.173 | 0.000 | 0/9000 |
| recreate | ray0 | hitpoint | 43.750 | 50.503 | 2.489 | 0/9000 |
| recreate | ray0 | distance | 43.333 | 50.908 | 1.391 | 0/9000 |
| recreate | ray0 | both | 45.883 | 53.572 | 3.498 | 0/9000 |
| recreate | ray1 | off | 45.467 | 52.137 | 0.000 | 0/9000 |
| recreate | ray1 | hitpoint | 47.417 | 54.652 | 2.509 | 0/9000 |
| recreate | ray1 | distance | 46.833 | 53.577 | 1.418 | 0/9000 |
| recreate | ray1 | both | 48.717 | 56.158 | 3.574 | 0/9000 |

명령: `Scripts/Run-RGLHitpointRuntime.ps1 -RunId <위 ID> -Mode keep|recreate -RayMatrix`. 분석: `python Scripts/Analyze-RGLNoiseRayMatrix.py --raw Artifacts/NoiseRuntime/noise-ray-matrix-keep-20261030-09 Artifacts/NoiseRuntime/noise-ray-matrix-recreate-20261030-02 --output Artifacts/NoiseRuntime/noise-ray-matrix-20261030-final/analysis`.

[분석 JSON](../../../../Artifacts/NoiseRuntime/noise-ray-matrix-20261030-final/analysis/analysis.json), 비교 그림 (당시 자료 · `Artifacts/NoiseRuntime/noise-ray-matrix-20261030-final/analysis/comparison.png`), [최종 감사](../../../../Artifacts/NoiseRuntime/noise-ray-matrix-20261030-final/final-audit.json).

### 모든 Noise CPU 활성의 paired 효과와 한계

- keep: ray0_off 대비 median 변화 평균 8.013% (반복 범위 5.140~10.047%), p95 변화 평균 7.855%. ray1_both GT prepare median 평균 2.317ms, publish 35.872ms. HP+D에 AR 추가 시 GT prepare 증분 1.613ms.
- recreate: ray0_off 대비 median 변화 평균 17.053% (반복 범위 3.517~26.017%), p95 변화 평균 16.663%. ray1_both GT prepare median 평균 2.588ms, publish 38.237ms. HP+D에 AR 추가 시 GT prepare 증분 1.800ms.

위 상대 변화는 반복별 비율의 평균이며 표의 평균 median 비율과 계산법이 다르다. 구간 median들을 합산해 end-to-end latency를 만들지 않는다. publish가 큰 구간으로 관측됐지만 이 상관만으로 지연 변동의 원인을 단정하지 않는다. 재생성 반복의 변동이 크므로 더 높은 부하·다른 장면의 결과로 일반화하지 않는다.

## 커밋 확정 근거

이 stage의 실제8조건/두 World CPU 증분 비용과 모든 Noise CPU 활성 조건을 측정했다. native API 동등 입력 성능, 운영 independent CPU 후처리, non-FIRST return/sample, 고밀도 ray/센서 수 sweep, 실센서 Sim-to-Real 판정은 포함하지 않는다. 기존 N-02/N-05/N-AR-03/N-HPD-PROTOTYPE의 미검증 항목을 이 결과로 통과시키지 않는다. 구현 커밋은 기존 단계 게이트를 별도로 만족해야 한다.

버전 관리용 요약·환경·원시 hash는 측정 요약 CSV ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NoiseRayMatrix_2026-10-30/summary.csv`), 분석 JSON ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NoiseRayMatrix_2026-10-30/analysis.json`), 비교 그림 (당시 자료 · `Docs/Reports/NoiseRayMatrix_2026-10-30/comparison.png`)에 복사했다. 원본 raw는 실행 ID별 Artifacts에 그대로 보존한다.
