# GP 연구 자료 Git 보존본

2026-11-25 정리에서 연구·설계·실험 자료 166개를 Git 커밋 `3d066c69ced6cc2db3e264bd76adcc5700b77c26`에 보관했다. 프로젝트 초기 기록부터 최근 실험까지 작업 인계, 채택·보류·폐기 근거, 요약 데이터와 중요도가 모호한 문서를 포함한다. 각 자료는 작성 시점의 상태를 기록한다.

## 보존본 열기

프로젝트 루트에서 실행한다.

```powershell
git ls-tree -r --name-only 3d066c69ced6cc2db3e264bd76adcc5700b77c26 -- Docs/Reports Docs/PhysicalModels/divergence/variants
git show 3d066c69ced6cc2db3e264bd76adcc5700b77c26:Docs/Reports/ANGULAR_NOISE_PREFETCH_2026-11-08.md
git restore --source=3d066c69ced6cc2db3e264bd76adcc5700b77c26 -- Docs/Reports/VISIBLE_SURFACE_OPTIMIZATION_CLOSEOUT_2026-11-21.md
```

첫 명령은 보존 파일을 나열하고 둘째는 내용을 읽는다. 셋째는 지정한 파일을 작업 디렉터리에 복원한다. 발산 경로의 채택·보류 근거와 주요 변경 이력은 [빔 발산 체크포인트](Reports/BEAM_DIVERGENCE_CHECKPOINT_2026-11-22.md)에서 확인할 수 있다.

과거 발산 worktree 인계 기록은 보존 커밋의 `Docs/Reports/DivergenceHandoffSnapshots_20261125.zip`에 원래 경로와 함께 들어 있다. 같은 `git restore --source=3d066c69ced6cc2db3e264bd76adcc5700b77c26 --` 명령으로 ZIP을 복원한 뒤 원하는 기록을 열 수 있다.

GP KCC 중간보고서 초안·최종본과 검토 기록 179개는 별도 보존 커밋 `74e999e1a719b432035880ea923ada19d964ba62`의 `Docs/Reports/GPInterimReportHistory_20261125.zip`에 있다. 압축본에는 정리 전 경로를 보존했다.

## 로컬 대표 시각 자료

아래 대표본은 로컬 실험 경로에 남겼다. 발표 파일·제작물, 중복 캡처와 검토용 프레임은 2026-11-25 정리에서 제거했다. 과거 시각화 QA 기록은 실행 당시의 검증 결과를 가리킨다.

| 모듈 | 조건 | 로컬 파일 |
| --- | --- | --- |
| Divergence | 전체 빔 가시 표면 · 10센서 | [live.mp4](../Artifacts/DivergenceRuntime/beam-stable-select-20261122-01/visual-10-beam-a2/visual/beam-reference-10/encoded-v1/live.mp4) |
| Divergence | 전체 빔 가시 표면 · 4센서 | [live.mp4](../Artifacts/DivergenceRuntime/beam-stable-select-20261122-01/visual-4-beam-a1/visual/beam-reference-4/encoded-v1/live.mp4) |
| Divergence | 경계 표적 리턴 비교 | [edge-cpu-matrix.png](../Artifacts/DivergenceRuntime/dvg-colocated-native4-20261101-03/analysis-02/edge-cpu-matrix.png) |
| Divergence | 얇은 표적 리턴 비교 | [thin-cpu-matrix.png](../Artifacts/DivergenceRuntime/dvg-colocated-native4-20261101-03/analysis-02/thin-cpu-matrix.png) |
| Noise | StreetCanyon Angular-ray 세 경로 · 10센서 | [RViz2_three_case_comparison.mp4](../Artifacts/NoisePosedVisuals/streetcanyon-unified-rgl-grid360-live-20261025-03/replacement-media-v3/RViz2_three_case_comparison.mp4) |
| Noise | Angular-hitpoint·Distance · 10센서 | [rviz-10-comparison.mp4](../Artifacts/NoiseRuntime/hpd-runtime-live-20261030-02/rviz-10-comparison.mp4) |
| Noise | Native 특성과 Noise CPU 호환성 · 10센서 | [RViz2_native_cpu_10sensors.mp4](../Artifacts/NoiseRuntime/native-compat-live-20261031-01/media/RViz2_native_cpu_10sensors.mp4) |
| Noise | Native 특성과 Noise CPU 호환성 · 4센서 | [RViz2_native_cpu_4sensors.mp4](../Artifacts/NoiseRuntime/native-compat-live-20261031-01/media/RViz2_native_cpu_4sensors.mp4) |
