# N-AR-06 — 기존 360° 3/3/3/1 whole-layout PCD 검증

- 모듈: noise
- 단계: N-AR-06
- 작업 branch/worktree: main / C:\Users\user\Desktop\GP
- 기준 commit: 62ba44cc5a39efca3f8029a0bf37dfac56c6006a
- 기록일: 2026-10-25
- 상태: [구현] — 각도/PCD/PIE/ROS 검증은 통과했지만 RViz 화면 캡처가 미완료라 stage 완료와 commit 근거로 승격하지 않는다.

## 핵심 개념과 설계

- 01/02의 Angular-ray 계약은 raytrace 전 sensor-local full-pose 선택축 회전이다. 각도는 RGL Y→X 순서이고 H/V Gaussian은 무제한 표준편차 모델이며 clamp를 넣지 않는다.
- N-AR-05 focused 시야의 결과를 덮지 않도록 본 실행에서 기존 수평72×수직17=1224 rays/sensor, -180°..175°/5° 및 -16°..16°/2°, range0.01–100m를 유지했다.
- S0–2 A 노랑 σ=.1°, S3–5 B 빨강 σ=3°, S6–8 C 파랑 σ=10°, S9 Off 검정으로 배치했다. group A/B/C의 실제 UE X는 -82.5/-7.5/67.5m, 세 센서 UE Y는 -75/0/+75m, Off는 (-145,+145)m, 모두 Z=2.5m와 identity rotation이다. PIE camera만 top-down 520×390m로 바꿨다.
- 회색 overlay는 별도 noise-off baseline hit을 표시한다. 이는 sensor ray hit에서 추출한 시각화 레이어이며 noisy points.csv 또는 Noise/Scene 입력을 바꾸지 않는다. FPS/latency 성능 데이터로 쓰지 않는다.
- zero baseline의 sensor/local-ray 키에 대해 54 capture의 native·개별CPU·통합CPU hit XYZ 위치 변위를 같은 logical ray에서 집계했다. unmatched baseline hits는 변위에 섞지 않고 match coverage와 point count를 함께 기록했다. 표면 교차가 바뀌는 효과도 거리 변위에 포함하므로 이 결과를 각도 σ와 같은 물리량으로 보지 않는다.

## 트러블슈팅

- 첫 360° profile 초안의 PointCloud/MarkerArray topic은 relay publisher가 없어 화면 표시가 비어 있었다. relay에 실제 zero-noise reference PointCloud2와 실제 sensor pose의 color-circle MarkerArray 발행을 연결하고, 매 timer에서 reference를 다시 publish하도록 했다.
- RViz 화면 캡처는 처음에는 window activation API 오류로 실패했다. 재생용 비고가시 세션의 RViz 창을 복원해 캡처했으나, 실제 viewport가 회색 빈 화면이고 PCD가 보이지 않았다. 따라서 그 화면은 비교 자료로 쓰지 않았고, N-AR-06 media QA는 검증 가능한 RViz frame이 없음을 표시한다. ROS 수신이 보이지 않은 원인은 확정하지 않았다.
- PIE full-cloud PNG에서 A/B/C 열과 별도 Off 위치, 전체 scene points가 한 프레임에 들어오는 것을 확인했다. ROI 확대나 표시 위치 이동을 추가하지 않았다.
- 360° 100m ray 사양에서 group별 world-X PCD 범위는 서로 크게 중첩한다. 분석은 겹침을 숨기지 않으며 color/센서 배치를 이용한 가시성만 보장한다. 360° 범위와 실제 Scene geometry에서는 group point clouds가 서로 독립 spatial partitions라고 주장하지 않는다.
- 회귀는 NullRHI accuracy-only이다. 결과에 UE rendered FPS, GPU performance 또는 실센서 일치 주장을 포함하지 않는다.

## 자동화 테스트 결과

| ID | 결과 | 실행 / 근거 |
|---|---|---|
| N-AR-06-BUILD | passed | GPEditor Win64 Development, [build log](../../../Artifacts/NoisePosedVisuals/editor-grouped-grid360-20261025.log) |
| N-AR-06-REG | passed | 9 passed / 0 failed, ROS subscriber 10 topics; [RGL regression](../../../Artifacts/NoiseRuntime/grouped-grid360-regression-20261025-01/automation/index.json) |
| N-AR-06-RAW | passed | [raw run](../../../Artifacts/NoisePosedVisuals/streetcanyon-grouped-grid360-20261025-01), 120 cells/2,643,840 angles, max relative std error 1.140183%, max mean error .0207018σ, I-C/U-C 476,043 matched hit XYZ/distance exact, Off=417 points per capture with 1 unique set across 54 captures/mode, map 2505 entities/0 failures, ROS 30 streams/12 groups passed |
| N-AR-06-PCD | passed | [same-ray displacement](../../../output/StreetCanyon_Grouped_360_2026-10-25_Final/grid360-pcd-displacement.json): extension median A/B/C/Off=.055724/1.764619/5.219202/0m; p95=1.000440/19.238690/38.475518/0m |
| N-AR-06-PIE-MEDIA | passed | [GIF/MP4](../../../output/StreetCanyon_Grouped_360_2026-10-25_Final), 44 real PIE frames, displayed at 5fps, each decoded frame verified; source PIE captured54 frames/mode |
| N-AR-06-RVIZ-SCREEN | blocked | Actual RViz window was activated, but its viewport remained blank during replay, so no valid RViz UI GIF/MP4 was produced. The cause was not established. ROS payload/group publishing passed independently in relay receipt. |

The primary PIE preview uses three complete top-down camera frames side-by-side, each at the same 520×390m extent. [PCD displacement CDF](../../../output/StreetCanyon_Grouped_360_2026-10-25_Final/PCD_Displacement_From_Zero.png) and [group angle summary](../../../Artifacts/NoisePosedVisuals/streetcanyon-grouped-grid360-20261025-01/group-statistics.csv) are supplementary actual-data summaries.

## 커밋 확정 근거

- 구현 소유는 main으로 두고 production angular-ray, native RGL binary, Content map, sensor physics, 360° ray pattern/range는 바꾸지 않았다.
- Raw run source hashes, RGL DLL hash, map pre/post hash, native/CPU angle samples, PCD same-ray displacement, relay receipt and decoded media are retained under the linked run paths.
- RViz UI capture remains blocked, so N-AR-06 is [구현]; no commit is authorized by the project stage gate. N-AR-05 focused evidence remains unchanged. This is an in-engine prototype result, not Sim-to-Real validation.
