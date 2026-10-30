# Noise CPU 결합 성능 측정 — 2026-10-30

실제 통합 비동기 경로에서 Angular-ray OFF/ON과 후처리 OFF/Angular-hitpoint/Distance/둘 다를 교차한 8조건을 측정했다. StreetCanyon, 10센서×1,224 rays, 10Hz, FIRST, 직접 원본 ROS 2 발행을 사용했다. 조건마다 10초 예열 후 30초 정상 측정을 3회 반복했으며 World 유지·재생성을 각각 실행했다.

- 실행 ID: `noise-ray-matrix-keep-20261030-09`, `noise-ray-matrix-recreate-20261030-02`
- 정상 요청 144,000건 전부 완료, 실패·busy-drop 0건. 자동화·원본 수신 48phase, World·sequence·source 감사를 통과했다.
- 세 Noise 모두 CPU인 조건의 지연 중앙값 반복평균: World 유지 45.867ms, 재생성 48.717ms. 후처리는 3.420ms, 3.574ms다.
- 지연은 요청부터 native 발행 준비까지이며 외부 subscriber 수신 시각과 다르다. 구간 median을 합산해 전체 지연을 계산하지 않는다.
- 이 실험은 CPU 조합별 증분 비용 측정이다. native API 대비 성능 목표, 전체 Noise 완료 또는 실센서 Sim-to-Real 검증을 뜻하지 않는다.

[조건별 요약](summary.csv), [반복별 요약](phase-summary.csv), [전체 분석](analysis.json), [비교 그림](comparison.png), [최종 감사](final-audit.json), [설계·문제 해결·한계](../../PhysicalModels/noise/stage-records/N-AR-HPD-MATRIX.md)를 함께 확인한다. 하드웨어·소프트웨어와 실행 당시 소스 해시는 두 manifest와 source-audit-before.json에 기록했다.

이 보고서가 설명하는 구현은 manifest의 기준 HEAD에 미커밋 소스를 더한 작업 트리에서 검증한 것이다. 이번 문서 커밋에는 구현 소스·실험 하네스·대용량 원시 데이터를 포함하지 않는다. 구현 커밋은 기존 미완료 단계의 커밋 게이트가 해소될 때까지 보류한다. 원본 raw는 실행 ID별 `Artifacts/NoiseRuntime`에 보존하며, CPU 포화·Chrome GPU 부하가 섞인 이전 실행은 최종 비교에서 제외했다.
