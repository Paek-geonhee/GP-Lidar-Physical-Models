# N-AR-01 비영 pose·실제 벤치마크 10센서 검증

- 상태: [검증], 2026-10-25 (Asia/Seoul), main 순차 작업. 커밋하지 않음.
- 근거: [Noise 01](../01_noise_research-plan.md), [Noise 02](../02_noise_core-concepts.md), [공통 구현 계약 §4.1](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md#41-noise), [실험 프로토콜](../../../EXPERIMENT_PROTOCOL.md), [기존 단계](N-AR-01.md).
- 최종 실행: `posed-10-20261025-03`, `streetcanyon-10-20261025-02`. 보조: `openfield-10-20261025-02`.
- 원시 root: [NoisePosedVisuals](../../../../Artifacts/NoisePosedVisuals/). 실행별 manifest, source-snapshot, source/DLL/map hash, automation, angles/points/summary/metrics CSV, 외부 receipt, PNG/JPG/GIF, validation-summary.log를 보존한다.

## 핵심 개념과 설계

목적은 서로 다른 센서 위치·자세·Angular-ray 설정을 하나의 실제 RGL 교차 계산으로 병합해도 개별 CPU 결과를 보존하는지 검증하는 것이다. 사용자가 지정한 실제 레벨은 `/Game/RGLBenchmarks/Maps/LV_RGL_04_StreetCanyon`이다. 답변 전에 실행한 OpenField는 보조 근거로 구분한다. 운영 센서 컴포넌트·통합 subsystem의 CPU adapter, 다른 Noise 하위 모델, 성능 완료는 범위 밖이다.

`RGL.Noise.AngularRay.PosedVisualCapture`는 기존 `FRGLNoisePreprocessor`와 테스트 FGraph를 사용한다. 실제 레벨은 `FAutomationEditorCommonUtils::LoadMap`으로 읽고 transient PIE를 만든다. 기존 센서는 메모리에서 정지·auto-start 해제하고 actor tick을 멈춘다. `URGLSceneSubsystem::RebuildScene`이 기존 StaticMeshComponent를 같은 process-global native Scene에 등록한다. StreetCanyon은 **2,505 entities / 2 shared meshes / failed0**, OpenField는189/3/0이다. `scene-inventory.csv`에 actor/component/entity를 보존한다. level/Blueprint/material/native DLL은 저장·교체하지 않으며 map hash 전후 일치를 확인한다.

### 설정·stage·입출력·키

| 센서 | S0 | S1 | S2 | S3 | S4 | S5 | S6 | S7 | S8 | S9 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| H/V sigma(°) | 0 | .01 | .03 | .1 | .25 | .5 | 1 | 2 | 3 | 5 |

평균0°, angular-ray만 활성이다. hitpoint/Distance 효과와 divergence는0, native FIRST·intensity default100·alpha.1, range .01..100m다. CPU graph에는 native angular node가 없다. 나머지 특성은 native API 설정을 유지한다.

- 평면: sensor당561 rays(33 yaw -16..16° ×17 pitch -8..8°, 1° 간격), batch5,610. 표적 RGL x20m, y=-15..15m, z=-10..15m. 센서 UE 위치는 x=-3..3m, y는 두 열, z=.8..3.05m이며 pitch=-8..6.4°, yaw=-18..18°, roll=-12..10.5°로 서로 다르다. 정확한 값·RGL Y 부호는 `sensors.csv`에 둔다.
- StreetCanyon/OpenField: sensor당1,224 rays(72 yaw -180..175°, 5° 간격 ×17 pitch -16..16°, 2° 간격), batch12,240. UE 위치 x=-70/-35/0/35/70m, y=-6.5/+6.5m의 두 열, z=2.5/4/5.5m. pitch=-4/0/4°, yaw=36×sensor°, roll=-9+2×sensor°로 서로 다르다. 같은 실제 장면을 세 조건이 공유한다.
- CPU 키: seeds104729/130363/155921, FGuid(A=0x10203040+S, B=0x50607080, C=0x90abcdef, D=0xfedcba09), frame sequence, 원래 local ray, sample0, angular-ray/H/V tag. Native seed는 public API로 제어하지 않으며 반복별 graph를 다시 만든다. CPU replay는 같은 snapshot/key의 별도 계산이고 통계 N에 더하지 않는다.
- Game Thread에서 값 pose·설정을 고정하고 동기 실행/readback 완료 뒤 graph를 해제한다. 새 Worker/UObject 접근이나 비동기 수명 변경은 없다.

### 비교 경계와 canonical snapshot

| 조건 | raytrace graphs | 월드 변환과 Noise |
| --- | --- | --- |
| 개별 native | 10 | local ray → native Y/X angular → sensor body transform |
| 개별 extension | 10 | local CPU angular → body → canonical float world ray snapshot → 센서별 분리 |
| 통합 extension | 1 | 같은 canonical world ray snapshot → 센서 순서7,2,9,0,5,1,8,3,6,4로 병합 |

CPU 두 조건은 float world snapshot을 **동일하게 복사**하고 graph partition만 다르게 한다. RGL world-matrix의 origin은 센서별 실제 위치이고 identity graph transform을 사용한다. 로컬 입력을 GPU에서 변환하는 경로와 double pose를 CPU에서 변환·float로 양자화하는 경로를 혼합하지 않는다. 이는 이 하네스의 명시적인 수치 경계이며 운영 adapter가 구현되었다는 뜻은 아니다.

`sidecar.csv`와 compact 후 RAY_IDX로 원래 sensor/local ray를 복원한다. FIRST 중복·범위·hit 집합·point count를 검사하고 `(frame,sensor,local ray)`로 XYZ·distance를 대응시킨다. 배열 위치나 최근접 XYZ로 짝짓지 않는다. zero 입력의 I-Z/U-Z도 센서10개에서 별도로 검사한다. Native/CPU는 서로 다른 난수 실현이므로 분포로 비교하며 native 점 하나와 CPU 점 하나의 일치를 요구하지 않는다. 이종 native 통합 공통 설정을 동등한 기준선으로 가장하지 않는다.

### 통계와 시각화

전체 compact 전 ray pose를 같은 실행에서 회수해 miss도 포함한다. Body rotation을 역변환한 local `Q=R_out*R_base^T=Rx(v)Ry(h)`에서 h=atan2(Q02,Q00), v=atan2(Q21,Q11)로 각도를 복원한다. CPU 주입각과의 오차1e-4°·sensor origin1mm를 검사한다. 최종 점의 구면각 산포를 sigma와 혼동하지 않는다.

3반복×반복당18 frames. 평면은 각 센서/축/반복당10,098개, 실제 씬은22,032개 고유 ray 입력이다. 조건(native/CPU)×10센서×2축×3반복=120 cells를 각각 평가한다. I-C 재생을 추가 독립 표본으로 더하지 않는다. Python이 원시 키 중복·표본 수·Welford mean/std·C++ summary·원점 거리·compact 대응을 독립 재집계한다.

PIE는 `UnrealEditor-Cmd -RenderOffscreen -d3d12`의 실제 SceneCapture960×640이다. 평면은 표시 sphere지름7cm, 최종 StreetCanyon은50cm다. sphere는 Scene 등록 이후 생성되어 native 교차에는 포함되지 않으며 beam divergence가 아니다. StreetCanyon은 위쪽 카메라에서 실제 씬과 점군 전용 표시를 각각 렌더링한다. GIF 본문은 점군 전용 실제 카메라 pass이고 작은 inset은 같은 시점의 실제 장면 pass다. 표시 가림만 바꾸며 원시 좌표는 바꾸지 않는다. 평면162 PNG, StreetCanyon324 PNG(두 pass), 각각54frames×3조건이다. 초기 재질 준비10frames를 GIF에서 제외해44frames를 사용한다. 성능 warmup은 아니다.

ROS는 프로젝트 `Enter-ROS2Environment-Inner.cmd`와 새 wrapper를 사용한다. Native/개별CPU20source topics와 통합CPU1source topic을 외부 relay가 수신한다. 원래 XYZ·map frame·실제 센서 원점 거리·field/byte·FIRST ray index를 검사하고30 sensor streams로 집계한다. RViz 표시 intensity에만 sensor ID0..9를 넣어 색을 구분하며 source의 물리 intensity는 바꾸지 않는다. 표시용 위치 이동은 없고 map→identity anchor TF만 제공한다. 표시 topic은 조건별 하나로 합치며 최신 센서 메시지를 집계하므로 동시 capture timestamp를 주장하지 않는다. 실제 세 창을 순차 활성화해 캡처하고 GlobalStatusOk를 확인했다.

## 트러블슈팅

1. 최초 C++ 빌드의 `auto*`가 `TObjectPtr<UWorld>`를 추론하지 못해 명시적 UWorld*로 수정했다. 빌드 실패 로그는 보존했다.
2. 초기 평면 카메라에서 일부 점이 잘리고 RViz에 TF 경고가 있어 시야를 넓히고 identity anchor를 추가했다. 설정/geometry/원시 데이터를 섞지 않고 새 실행 ID를 사용했다.
3. 초기 OpenField `openfield-10-20261025-01`은 개별CPU에 local float+GPU body transform, 통합CPU에 double body→float world ray를 사용했다. 기록한54frames의 최대 XYZ차이는약.905mm였으나 이후 녹화 대기 중 새 capture가1mm 기준을 넘겨 **automation failed**였다. 성공으로 승격하지 않으며 원시 실행을 보존한다. 두 경로의 서로 다른 양자화 경계를 없애기 위해 위 canonical world snapshot을 공유하도록 수정했다. 원래 local/GPU 경로가 모든 grazing 교차에서1mm를 보장한다고 주장하지 않는다.
4. StreetCanyon 첫 camera는 전면 건물에 가려 점군 비교가 어려웠다. 수치 시험은 통과한 `streetcanyon-10-20261025-01`을 보존하고 새02에서 위쪽 시점·점군 전용 pass를 추가했다.
5. 평면03의 RViz 녹화는 새 사용자 입력으로 중단되었다. 실제 캡처에서 완전한 세 창 묶음7frames만 채택하고 미완성 파일도 보존했다. metadata는 이 사실과 파일 기록 시각 사용을 명시한다. StreetCanyon02는 창별20frames를 정상 캡처했다. 평면03 PIE34/44frames는 두 CPU 이미지가 pixel exact이고 나머지는 최대3 RGB channel값(한 pixel)의 표시 차이가 있다. 물리 판정은 원래 ray별0m 대응을 기준으로 하며 raster 화면의 pixel exact를 필수 조건으로 추가하지 않는다.
6. 첫 ZIP의 중복 manifest 이름은 이후 패키지에서 gifs/ 하위 경로를 사용해 구분했다. 원시 데이터나 기존 ZIP을 덮어쓰지 않는다.

## 자동화 테스트 결과

| 실행 | scalar angles / cells | 최대 std 상대오차 | 최대 평균오차/σ | raw I-C/U-C 대응 hit 수 | XYZ / distance 최대차이 |
| --- | --- | --- | --- | --- | --- |
| posed-10-20261025-03 | 1,211,760 /120 | 2.47555% | .0315080 | 268,676 | 0m /0m |
| streetcanyon-10-20261025-02 | 2,643,840 /120 | 1.39390% | .0207025 | 626,336 | 0m /0m |
| openfield-10-20261025-02 (보조) | 2,643,840 /120 | 1.45945% | .0207025 | 315,947 | 0m /0m |

- 위 세 automation 각각 succeeded1·failed0·warnings0, 외부 receipt 각각30streams·passed다. 각 sensor/축/반복 mean≤.05σ·std 상대오차≤5%, sigma0 복원각 절대오차≤1e-4°를 충족한다. sigma0 raw의 약1e-7° 잔차는 pose float 복원 오차이며 추가 물리 노이즈로 해석하지 않는다.
- 각 실행 I-Z/U-Z 10개 sensor checks, hit 집합·metadata/count exact, 동일 키 replay exact. StreetCanyon의 최대 물리 원점 거리 일관성 오차1.72080e-5m, pose angle복원3.05086e-6°, origin오차0m다. native/CPU 양쪽의 원점을 world zero로 대신하지 않았다.
- `matched_points` C++값은 zero scan도 포함하고 Python `raw_matched_cpu_hits`는 기록한 noisy54frames만 포함하므로 수가 다르다. ROS 수신/재발행 반복은 통계 표본 수가 아니다.
- Editor Development final build passed: `Artifacts/NoisePosedVisuals/build-20261025/editor-build-final.log`. 변경 C++는 WITH_EDITOR 테스트 경계다. Game/runtime source와 기본값은 바꾸지 않았다.
- 최종 전체 NullRHI `RGL.*` 회귀 passed: `angular-ray-20261025-post-posed-scenes`, succeeded8·failed0·notRun0·exit0. 세 rendered visual 시험은 NonNullRHI 요구로 이 회귀에서 제외된다. FPS 포함 기능 회귀이며 성능 판정이 아니다.
- 각 최종 조건 GIF8개, 보조 OpenField8개. PIE44frames, RViz 평면7/StreetCanyon20/OpenField20frames. 전체 GIF 프레임 디코딩·변화·원본 크기, source snapshot hash·map hash·최종 preview를 검사한다. `gifs/manifest.json`, `final-qa.json`, `validation-summary.log` 참조.
- Noise progress validator, viewer unittest15개와 `git diff --check` 통과. 이는 문서·도구 확인이며 위 실제 물리 실행을 대신하지 않는다.

재현(프로젝트 root, 항상 새 RunId):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File Scripts/Run-RGLPosedNoiseVisual.ps1 -RunId <new-pose-run> -Scenario poses
powershell -NoProfile -ExecutionPolicy Bypass -File Scripts/Run-RGLPosedNoiseVisual.ps1 -RunId <new-scene-run> -Scenario testbed -Map /Game/RGLBenchmarks/Maps/LV_RGL_04_StreetCanyon
```

ready와54frames를 확인한 후 초기화한 sky client에서 `Capture-RGLPosedNoiseRViz.mjs`의 `capturePosedNoiseRViz(sky, '<absolute raw path>', 20)`를 실행한다. 종료 신호 `capture-complete.txt`를 생성한다(240초 자동 종료). 종료 후 분석→인코딩→QA 순서다.

```powershell
python -B Scripts/Analyze-RGLPosedNoiseVisual.py Artifacts/NoisePosedVisuals/<new-run>
python -B Scripts/Make-RGLPosedNoiseGifs.py Artifacts/NoisePosedVisuals/<new-run>
python -B Scripts/Export-RGLPosedNoiseReport.py Artifacts/NoisePosedVisuals/<new-run>
```

## 커밋 확정 근거

서로 다른 위치·자세의 센서10개와 실제 StreetCanyon geometry에서 Angular-ray 프로토타입의 센서별 분포·원점·zero/CPU I/U 재매핑·외부 ROS·실제 화면을 연결했다. 초기 수치 경계 실패와 수정 이유를 보존하고 성공한 canonical snapshot 범위만 검증으로 기록한다. N-AR-01의 보충 결과이며 운영 B 관리자·GUID 영속화·busy-drop sequence·CPU 경로 플래그·기존 U-native 원점 수정·후처리·두 World 조건·latency/drop 성능은 미완료다. N-01~N-06 전체를 완료로 승격하지 않고 이번에도 커밋하지 않았다.
