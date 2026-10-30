# N-AR-01 시각 자료 보충 기록

- 모듈/단계: Noise Angular-ray / N-AR-01
- 기록일: 2026-10-25 (Asia/Seoul), main 순차 작업
- 실행 ID: `angular-visual-20261025-04`
- 원시 위치: [시각화 실행](../../../../Artifacts/NoiseVisuals/angular-visual-20261025-04/)
- 기존 구현 근거: [N-AR-01](N-AR-01.md), [Noise 01](../01_noise_research-plan.md), [Noise 02](../02_noise_core-concepts.md)

## 핵심 개념과 설계

사용자가 요청한 native/extension의 실제 PIE 및 RViz2 모습을 GIF로 보존했다. Extension은 앞서 구현한 `FRGLNoisePreprocessor::ApplyAngularRay` CPU 프로토타입이다. 운영 sensor adapter를 구현한 것으로 확대하지 않는다.

두 경로는 같은 plane(x=20m, y/z=-10..10m), 같은 원점과 561개 원래 ray(yaw -4..4°, pitch24..28°, 간격.25°), angular mean0°·sigmaH/V .10°, native FIRST·zero divergence·native intensity100/alpha.1을 사용한다. Angular-hitpoint/Distance는 zero effect다. Native는 RGL Y→X Gaussian angular node, Extension은 동일 순수 helper로 ray pose를 교란한 뒤 native angular node 없이 raytrace한다. CPU seed104729·고정 GUID·frame별 sequence를 사용하며 native 공개 seed 제어는 없다. 색과 확률 표본 차이를 물리 오차/성능 차이로 판정하지 않는다.

PIE는 `UnrealEditor-Cmd -RenderOffscreen -d3d12`의 transient 빈 World에서 실제 실행한다. `USceneCaptureComponent2D`의 960×540 렌더 타깃을 PNG로 내보낸다. UE Plane은 native target과 같은 위치/크기이고, GPU readback hit를 원래 좌표 변환으로 배치한 지름4cm의 표시용 sphere로 그린다. 주황색(native)/청록색(extension)은 임시 unlit 표시 재질이다. 표적·표시용 sphere는 native Scene에 추가로 등록하지 않으며, sphere 크기는 발산/교차 후보가 아니다. Content/material/level asset을 저장하지 않는다.

같은 GPU 출력이 `/rgl/noise_prototype/sensor_100/points`(native)와 `sensor_101/points`(extension), frame `map`으로 발행된다. RViz2 두 창은 프로젝트 `Enter-ROS2Environment-Inner.cmd` 기반 새 시각화 스크립트로 실행했다. 원점 TF 역시 프로젝트 스크립트로 발행했고 양쪽 `Global Status: Ok`를 실제 화면에서 확인했다. 실제 창을 활성화한 뒤 Computer Use `@oai/sky`로 캡처했다. 다른 앱 화면을 GIF에 사용하지 않았다.

`Scripts/Make-RGLAngularRayGifs.py`는 원본 이미지의 좌표를 바꾸지 않고 크기 조정·설명 띠·GIF 인코딩을 한다. 각 경로의 초기 shader/instance 준비10프레임은 최종 GIF에서 제외하고 원시 PNG는 모두 보존한다. PIE는 경로별50프레임(8fps 인코딩), RViz는 경로별24프레임(실제 캡처 시각 간격)을 사용한다. RViz 두 창은 순차 캡처이며 정확한 동시 프레임이나 성능 타이밍 자료가 아니다.

## 트러블슈팅

- 첫 시각화 실행은 plane 방향과 낮은 sphere 대비로 판독성이 부족했다. plane normal을 카메라 방향으로 고치고 표시용 unlit 재질을 만들었다.
- PIE에서는 `SetMaterialUsage`가 usage flag를 자동 설정하지 않아 default 재질로 대체되었다. UE5.8 로컬 API를 확인해 `SetUsageByFlag(MATUSAGE_InstancedStaticMeshes,true)`를 명시한 뒤 shader compile을 완료했다.
- 실제 SceneCapture 전에 instance render state·end-of-frame update·render command drain을 수행해 두 경로의 업데이트가 각 PNG에 반영되도록 했다.
- 실행 중 DLL 재링크가 잠긴 시도는 해당 캡처용 PIE 프로세스만 종료한 뒤 다시 빌드했다. 실패/저대비 시도01~03의 raw와 빌드 로그는 보존했다.
- 최종 `capture-complete.txt` 신호로 녹화가 끝난 이후에만 fixture를 정상 종료했다. graph는 동기 readback을 완료하고 해제하며, 완료 후 이 작업이 생성한 RViz/TF 프로세스만 정리했다.

## 자동화 테스트 결과

- Editor Development 빌드: passed, `Artifacts/NoiseVisuals/20261025-01/editor-build-v5.log`.
- `RGL.Noise.AngularRay.VisualCapture`: passed, 최종 visual `automation/index.json`의 succeeded1·failed0·warnings0. 실제 D3D12 RHI, transient PIE, native/CPU 각60 PNG와 `visual-points.csv` 보존.
- GIF QA: 개별4개·비교2개의 프레임 수·변화·첫/중간/마지막 디코딩, post-warmup 색상 픽셀·plane x좌표·프레임별 hit raw를 검사했다. `visual-qa.json`, `gifs/manifest.json`에 보존한다.
- 시각화 추가 후 전체 NullRHI `RGL.*`: passed, 실행 ID `angular-ray-20261025-post-visual-regression`, succeeded8·failed0·notRun0·exit0. 새 VisualCapture는 `NonNullRHI` 요구를 선언해 NullRHI 기능 회귀에서 제외된다.
- 렌더링 화면은 기존 CPU/native 분포 검증이나 latency/drop 성능 결과를 대신하지 않는다.

재현(프로젝트 root, 항상 새 RunId):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File Scripts/Run-RGLAngularRayVisual.ps1 -RunId angular-visual-20261025-04
```

PIE의 `ready.txt`와 60프레임 생성을 확인한 뒤 node_repl에서 초기화한 sky client로 다음 함수를 호출한다.

```javascript
const capture = await import('file:///C:/Users/user/Desktop/GP/Scripts/Capture-RGLAngularRayRViz.mjs');
await capture.captureAngularRayRViz(sky, 'C:/Users/user/Desktop/GP/Artifacts/NoiseVisuals/angular-visual-20261025-04', 24);
```

녹화 완료 후 raw 폴더에 `capture-complete.txt`를 새로 만들면 정상 종료하며, 신호가 없어도120초 후 종료한다. 종료 후 GIF를 생성한다(이미 존재하는 output 폴더는 덮어쓰지 않는다).

```powershell
python -B Scripts/Make-RGLAngularRayGifs.py Artifacts/NoiseVisuals/angular-visual-20261025-04
```

위 ID는 이미 사용했으므로 재실행에는 새 ID를 지정한다. PIE glyph material의 초기 준비는 시각 warmup이며 공통 프로토콜의 성능 측정 warmup으로 보고하지 않는다.

## 커밋 확정 근거

요청한 실제 화면 기반 GIF6개를 생성하고 원본·조건·실행·검증을 연결했다. 알고리즘/운영 adapter/기본값/기존 Content/native 바이너리는 변경하지 않았다. 기존 N-AR-01의 검증 범위에 시각화 하네스와 관련 실행 근거를 추가하며, N-01~N-06의 운영 연결/물리 통합/성능 완료 조건을 승격하지 않는다. 이번에도 커밋하지 않았다.
