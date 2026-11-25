# N-OPT-GEOMETRY — 중복 기하 계산 제거

- 상태: [측정], main / 2026-10-30; 기준 HEAD2433d1b + manifest의 미커밋 source SHA.

## 핵심 개념과 설계

[연구 계획](../01_noise_research-plan.md), [핵심 개념](../02_noise_core-concepts.md), [통합 계획](../04_noise_integrated-implementation-plan.md), [실험 규약](../../../EXPERIMENT_PROTOCOL.md)의 CPU Noise 최적화 절을 따른다. 기존검증용 길이와 최종 XYZ/distance 연산 순서는 보존한다. HP direction만 이미 회전한 offset과 계산된 길이로 구해 중복 정규화2개·추가 quaternion 회전을 없애고, Worker의 사용하지 않는 초기 방향 정규화도 생략한다. GetSafeNormal의 작은 벡터0 임계값을 유지한다. HP→D 사이 cm 재구성 후 거리 norm은 bit 동일성을 위해 재계산하며 무리하게 공유하지 않는다.


입력·단위·스레드 계약은 Noise01/02와 SENSOR_MODEL_IMPLEMENTATION_PLAN을 유지한다. GT에서 seed·128비트GUID·sequence의 prefix를 값으로 만들고 Work.Sensors에 복사하며 Worker는 UObject를 조회하지 않는다. local ray/sample/return/model/axis suffix와 FNV version1·SplitMix64·Box-Muller는 유지한다. zero/miss/invalid/signed 거리 정책을 바꾸지 않는다. 내부 meter 계산과 UE cm/RGL m 경계도 그대로다.

A=동일 바이너리의 기존 계산 경로, B=hash만, C=hash+geometry다. 기존 소스를 별도 RGLNoiseLegacyReference.inl로 고정해 두 새 경로를 독립 비교했다. pure fixture는12,240 local ray와50m synthetic hit를 반복 계산하며 이 반복 key를 신규 통계 표본으로 세지 않는다. 실제 경로는 StreetCanyon10센서×1224ray×10Hz, A/B/C/Off3/3/3/1, 세 Noise CPU, FIRST, 기존profile/native설정/원본10topic을 고정한다. 각variant10초예열+30초×3회, A-B-C/C-B-A/A-B-C, keep1World/recreate9World다. 버퍼 재사용·병렬화·RNG 변경은 하지 않았다. 기준선은 과거 수치 대신 이번 실행에서 새로 수집했다.

## 트러블슈팅

- 최초 회귀 필터가 listener 의존 PIE까지 포함해 해당 실행만 중단하고 unit/functional을 분리했다.
- -01/-02 accuracy는 점군 bit 비교를 통과했지만 짧은 phase의 DDS 수신이 부족했다. -02는 후속 FiveSensor 시험 설정도 오염됐다. Configure가 publisher graph를 매 variant 재생성하는 것을 확인해 같은 profile의 B/C에는 재생성하지 않는다. 실제 원본 구독자가 topic별3개를 받은 discovery ACK 뒤 비교를 시작하며 checker 기준은 그대로다.
- -03은 ROS192phase를 통과했지만 Editor World subsystem의 설정 cache가 남았다. CDO snapshot 복원과 PIE 종료 후 Editor World 재생성을 추가한 -04가7/7·warning0·ROS192phase를 통과했다.
- compute -01/-02는 monitor 시작 CPU20.8/22.0%로 UE 실행 전 준비 실패였다. 시작 대기12초를 분리한 새10초 구간에서 동일 CPU15%/GPU5% 조건을 확인했다. 모든 실패 raw를 보존했다.

## 자동화 테스트 결과

- Editor hash build, geometry build, fixture isolation build 및 Game Development build passed. 실제 명령·toolchain은 Artifacts/NoiseRuntime/noise-opt-20261030-01의 build log에 보존했다.
- 해시 단독 선행 noise-opt-hash-contract-20261030-01 1/1 passed 뒤 geometry를 구현했다. 최종 scalar noise-opt-geometry-contract-20261030-02는2/2·warning0, 각360000케이스 passed. 난수·XYZ·signed distance bit 동일, B direction bit 동일, C direction max4.440892098500626e-16(기준1e-12). zero/negative input/output/invalid/cache mismatch/tiny range를 포함했다. 실제 multi-return 검증은 아니다.
- noise-opt-runtime-accuracy-20261030-04: 실제4→10센서,144비교+48discovery warmup, 최적화4674328점의 XYZ/distance max0 및 ray pose/귀속/출력 bit 동일. 원본ROS192phase와 기존회귀 포함7/7·warning0 passed.
- 성능: noise-opt-compute-20261030-03, noise-opt-keep-20261030-01, noise-opt-recreate-20261030-01. 각automation1/1, 실제원본ROS9phase×2, 정상54000요청/완료54000/실패0/drop0, key/World/seed/source58파일 감사 passed. 세manifest의 DLL/source/map hash가 일치했다.
- 아래 ms는 반복별 median의 산술 평균, 감소율은 paired log ratio의 기하 평균이다. 반복3개를 독립 단위로95% Student-t(df2) 구간을 구했다. 작은 반복 수와 정규성 가정을 포함하며 구간median을 합산해 전체지연을 계산하지 않는다. 전체지연 개선은 두 World 모두 입증되지 않았다.

| 데이터 | 구간 | 기준 ms | 개선 ms | 감소율 % | 95% 구간 % | 감소 근거 |
|---|---|---:|---:|---:|---|---|
| compute | ray_ms | 1.0992 | 1.1034 | -0.38 | [-4.15, 3.26] | 미확정 |
| compute | hit_ms | 2.2910 | 2.0082 | 12.35 | [8.15, 16.36] | 확인 |
| compute | total_ms | 3.4573 | 3.1795 | 8.04 | [3.63, 12.25] | 확인 |
| keep | prepare_ms | 1.9753 | 1.9341 | 2.11 | [-5.24, 8.94] | 미확정 |
| keep | postprocess_ms | 2.9444 | 2.6039 | 11.59 | [3.65, 18.87] | 확인 |
| keep | latency_ms | 54.1833 | 53.0500 | 2.12 | [-4.20, 8.04] | 미확정 |
| recreate | prepare_ms | 2.0139 | 2.0273 | -0.65 | [-7.12, 5.43] | 미확정 |
| recreate | postprocess_ms | 2.9909 | 2.6428 | 11.64 | [8.75, 14.44] | 확인 |
| recreate | latency_ms | 53.0167 | 53.3000 | -0.55 | [-10.64, 8.63] | 미확정 |

전체분석 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NoiseOptimization_2026-10-30/analysis.json`), 비교그림 (당시 자료 · `Docs/Reports/NoiseOptimization_2026-10-30/comparison.png`), 감사 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NoiseOptimization_2026-10-30/final-audit.json`). raw·실행명령·소스snapshot은 각 실행ID 폴더에 보존했다.

## 커밋 확정 근거

이 단계의 CPU 계산 절감과 출력 유지 근거를 확보했다. 전체지연/처리량 개선, native API 대비 성능 목표, 전체 Noise/실센서 Sim-to-Real 완료는 주장하지 않는다. 유효 요청률100sensor scans/s에서 drop0은 유지됐으나 더 높은 포화부하의 처리량 여유는 측정하지 않았다. 기존 N-02/N-05/N-AR-03/N-HPD-PROTOTYPE 미완료 상태와 source 커밋 게이트는 그대로 유지한다.
