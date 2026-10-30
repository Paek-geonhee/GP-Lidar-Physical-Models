# N-AR-01 통합 연산·극단적 센서별 노이즈 시각화

- 상태: [검증], 2026-10-25 (Asia/Seoul), main 순차 작업. 커밋하지 않음.
- 실행 ID: `unified-extreme-20261025-02`
- 근거: [Noise 01](../01_noise_research-plan.md), [Noise 02](../02_noise_core-concepts.md), [기존 단계](N-AR-01.md), [프로토콜](../../../EXPERIMENT_PROTOCOL.md).
- 원시 데이터·환경: [실행 폴더](../../../../Artifacts/NoiseUnifiedVisuals/unified-extreme-20261025-02/), `manifest.json`의 HEAD·source hash·GPU 식별자. UE5.8 Win64, RGL0.21.0, CUDA12.8, OptiX7.2, RTX4070 Laptop/596.36, Jazzy/FastDDS/domain42.
- UE automation 장치 보고의 D3D12 렌더 GPU는 AMD Radeon780M이며, RGL CUDA 교차 GPU인 RTX4070 Laptop과 구분한다. CPU는 Ryzen7 8845HS, RAM32GB다. 성능 수치로 비교하지 않는다.

## 핵심 개념과 설계

목적은 하나의 raytrace에 병합해도 Angular-ray 설정이 센서별로 보존되는지 실제 PIE/RViz2와 원시 각도로 확인하는 것이다. 운영 `URGLUnifiedLidarSubsystem` CPU adapter나 성능 완료는 범위 밖이다. 추가 하네스 `RGLUnifiedAngularRayVisual.inl`은 기존 `ApplyAngularRay`를 사용하고 물리 계산·기본값·Content/native 바이너리를 바꾸지 않는다.

| 조건 | 그래프 | S0 / S1 / S2 / S3의 H·V 표준편차 |
| --- | --- | --- |
| 개별 native 기준선 | 센서별 4개 | 0° / 0.01° / 1° / 5° |
| 통합 native 공통 설정 진단 | 병합 1개 | 모두 0.10° |
| 통합 extension | CPU 센서별 전처리 → 병합 1개 | 0° / 0.01° / 1° / 5° |

각 조건 평균은 0°다. 통합 native 진단은 의도적으로 공통값만 적용한 조건이다. 이종 파라미터 보존의 제한을 보여주며 native API 자체의 정확도 실패나 동일 설정 성능 A/B로 해석하지 않는다. 개별 native와 CPU 난수 표본의 bitwise 일치는 요구하지 않는다.

센서당 33 yaw(-4..4°) ×17 pitch(24..28°), 간격0.25°, 561 rays를 사용한다. 통합은 2,244 rays/1 raytrace다. 네 센서의 body pose는 같은 원점·identity로 고정해 파라미터 효과를 분리한다. RGL m·오른손 좌표의 plane x=20m, y/z=-10..10m, FIRST, divergence0, native intensity100·alpha0.1이다. Angular-hitpoint/Distance 효과는 0이다. 표적 위쪽 경계를 향한 패턴이므로 노이즈에 따라 hit/miss·hit count도 변한다. 비영 센서 pose에서 기존 U-native 원점을 보존하는 문제의 해결 근거로 확대하지 않는다.

CPU는 sensor-local UE pose(cm)를 raytrace 전 helper에 전달하고 변환 경계에서 RGL pose(m)로 바꾼다. native angular node는 CPU graph에 없다. batch 센서 순서를 2,0,3,1로 섞고 `sidecar.csv`의 불변 global index → sensor/local ray 대응을 사용한다. compact 후 `RAY_IDX`로 복원한다. 동일 CPU 입력으로 별도 개별 CPU 그래프도 실행해 I-C/U-C를 대응 검사한다. Worker에서 UObject를 조회하지 않으며 테스트는 readback 완료 후 그래프를 해제한다.

CPU 키는 seed104729/130363/155921, 명시적 전체 FGuid(A=0x10203040+sensor, B=0x50607080, C=0x90abcdef, D=0xfedcba09), frame별 sequence, 원래 local ray, sample0, angular-ray 및 H/V tag다. 관리자/영속 GUID/운영 sequence를 검증한 것은 아니다. Native 공개 seed 제어는 없고 반복별 fresh graph를 생성한다. raw native seed0은 제어 불가의 표시값이다.

통계는 compact 전 전체 ray의 pose를 같은 실행에서 회수해 miss도 포함한다. `Q=R_out*R_base^T=Rx(v)Ry(h)`에서 h=atan2(Q02,Q00), v=atan2(Q21,Q11)로 적용 각도를 복원한다. 점의 최종 구면각 차이를 sigma로 판정하지 않는다. CPU 주입각과 복원각 차이도 별도 검사한다. 3반복×18 frames×561 rays=각 센서·축·반복당 10,098 고유 입력이며, 3조건×4센서×2축×3반복=72 cells, 727,056 scalar angles다. 그림의 hit만으로 표본 수를 계산하지 않는다.

PIE는 실제 `UnrealEditor-Cmd -RenderOffscreen -d3d12`와 transient World의 SceneCapture640×360을 사용한다. 실제 GPU hit를 지름6cm의 표시 sphere로 그린다. 표시 sphere는 native 교차 장면에 없으며 beam divergence가 아니다. 54 frames×12장=648 PNG를 보존하고 재질 준비 초기10 frames를 GIF에서 제외해44 frames를 사용한다. 성능 warmup을 수행한 것은 아니다.

ROS 실행은 프로젝트 `Enter-ROS2Environment-Inner.cmd`를 호출한다. 외부 relay는 native source6topics를 수신하고 RAY_IDX로 센서별 분리한12display topics를 발행한다. 원래 XYZ를 보존하고 display frame의 TF y=6×sensor(m)로 RViz에서만 가로 분리한다. 화면 색은 S0흰색/S1청록/S2주황/S3분홍이다. RViz 세 창을 실제 활성화해 각각20frames를 캡처했으며 GlobalStatusOk를 확인했다. 창들은 순차 캡처다. GIF는 크기 조절·설명 띠·palette 인코딩만 하며 원시 좌표를 재구성하지 않는다.

## 트러블슈팅

- 첫 실행01은 불필요한 MarkerArray display 설정을 정리하다 YAML이 손상되어 RViz 오류 창/작은 캡처가 섞였다. 해당 raw는 보존하고 최종 산출물에서 제외했다. 설정 생성기를 수정하고 새 실행02에서 정상 창을 다시 캡처했다. 캡처기는 최소640×360을 강제한다.
- relay가 자동 시험 종료를 기다리지 못하던 문제는 automation report 또는 capture 완료 신호로 정상 종료하도록 고쳤다. 최종 wrapper exit0과 외부 수신 receipt passed를 확인했다.
- GIF 생성기의 지역 변수 `zip`이 내장 함수를 가린 오류를 `archive`로 수정했다. 실패 시 생성된 빈 output만 재사용하며 파일이 들어 있는 output은 덮어쓰지 않는다.
- Shader/instance 준비 초기10 frames를 최종 GIF에서 제외하고 원시 PNG는 보존했다. 화면 준비 시간을 통계의 독립 입력 표본이나 성능 warmup과 혼동하지 않는다.

## 자동화 테스트 결과

- Editor Development 빌드: passed, `Artifacts/NoiseUnifiedVisuals/build-20261025/editor-build-final.log`. 변경한 C++는 Editor 시험 경계이며 Game 코드 변경은 없다.
- `RGL.Noise.AngularRay.UnifiedVisualCapture`: passed, 실제 rendered PIE 시험1개. 648 PNG·compact hit raw·전체 ray pose에서 복원한 각도 raw·72통계 cells를 보존했다.
- Python 독립 원시 재집계: passed, [analysis.json](../../../../Artifacts/NoiseUnifiedVisuals/unified-extreme-20261025-02/analysis.json). 적용 sigma 대비 최대 표준편차 상대오차 **2.04464%**, 최대 평균오차 **0.0315092σ**로 사전5%/0.05σ 기준 이내다. 각 sigma0 복원 오차는1e-4° 이내다.
- 개별 native와 통합 CPU는 요구한 센서별 profile을 보존한다. 통합 native 공통 조건은 실제0.1° 분포를 충족하지만 요구 profile은 네 센서 모두 보존하지 않는다(의도한 진단 결과).
- 복원각/CPU 주입각 최대차이3.57477e-6°, I-C/U-C 원래 ray별 XYZ·distance 최대차이0m, hit 집합·point count exact. 1mm 기준을 충족했다.
- 외부 receipt: passed,12display topics 모두 수신·frame/field/byte/RAY_IDX/거리 일관성 검사, 오류0. 수신 수는 통계의 고유 입력 표본 수가 아니다.
- GIF8개(개별6·비교2): PIE44/RViz20frames, 첫/중간/마지막 디코딩·실제 창 크기·프레임 변화 검사 및 두 preview 육안 확인. [GIF manifest](../../../../Artifacts/NoiseUnifiedVisuals/unified-extreme-20261025-02/gifs/manifest.json).
- 통합 시각화 하네스 추가 후 전체 NullRHI `RGL.*` 회귀: passed, `angular-ray-20261025-post-unified-extreme`, succeeded8·failed0·notRun0·process exit0. 두 rendered visual 시험은 `NonNullRHI` 요구로 제외된다. FPS 시험 결과는 기능 회귀이며 성능 판정이 아니다.
- 최종 `final-qa.json`: 실행 manifest의 source hash와 현재 하네스 일치, GIF8개 모든 프레임 디코딩·서로 다른 프레임 수(PIE44/RViz20), 단계 기록 링크 및 회귀 report 재확인. progress validator와 viewer unittest15개, `git diff --check` 통과.

재현은 항상 새 RunId를 사용한다.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File Scripts/Run-RGLUnifiedNoiseVisual.ps1 -RunId <new-run-id>
```

실행 중 ready와54frames를 확인한 뒤 초기화한 sky client에서 `Scripts/Capture-RGLUnifiedNoiseRViz.mjs`의 `captureUnifiedNoiseRViz(sky, '<absolute raw path>', 20)`를 호출한다. 완료 시 raw의 `capture-complete.txt`를 생성한다(최대180초 자동 종료). 종료 후 다음을 실행한다.

```powershell
python -B Scripts/Analyze-RGLUnifiedNoiseVisual.py Artifacts/NoiseUnifiedVisuals/<new-run-id>
python -B Scripts/Make-RGLUnifiedNoiseGifs.py Artifacts/NoiseUnifiedVisuals/<new-run-id>
```

## 커밋 확정 근거

실제 한 그래프의 센서별 Angular-ray 보존을 극단적 설정과 전체 입력각·I-C/U-C 대응·외부 ROS·실제 화면으로 연결했다. N-AR-01의 프로토타입 보충 근거이며 운영 adapter/비영 원점 문제/10센서 이종운영/두 World 전환/latency·drop 판정은 미완료다. N-01~N-06 전체를 승격하지 않는다. 이 기록은 커밋 승인이나 실행하지 않은 시험의 통과를 뜻하지 않으며 이번 작업은 커밋하지 않았다.
