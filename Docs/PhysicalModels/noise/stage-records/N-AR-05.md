# N-AR-05 StreetCanyon 3/3/3/1 그룹 시각화

상태: [검증] 그룹별 실제 라인 배치의 분포·정합성·시각자료 검증 완료. 운영 비동기 성능/전체Noise/실측 검증은 포함하지 않는다.

## 핵심 개념과 설계

사용자 후속 요청으로 최종 조건은 `SensorLayout=separated-lines`다. 실제 센서 라인은 UE x=-82.5/-7.5/67.5/127.5m(A/B/C/Off), 각3센서는 y=-6/0/+6m, z=2.5m이고 Off는y0m다. 모든 센서는 pitch0/yaw90/roll0로 기존 반복 건물 전면을 바라본다. 다른 그룹 점군의 중첩을 줄이고 noise footprint를 드러내기 위해 진단용 기본 pattern을 H/V각-.1..+.1°(72×17ray)로 고정한다. 노이즈 적용 후 FOV clamp는 없다. 이전360° 성능/정확도와 같은 사양으로 해석하지 않는다. 그룹별 실제 PIE 카메라는 모두 가로40m로 확대하고 표시구 지름5cm를 쓴다. 전체 장면 pass와 원시XYZ도 함께 보존한다. 위치/각도/거리와 source manifest로 실제 배치를 검증한다.

Noise01/02의 그룹 시각화 절과 공통 구현·실험 계약을 따른다. A=S0–2 σH/V .1°, B=S3–5 3°, C=S6–8 10°, Off=S9 CPU disabled/native angular node 없음. 평균0이며 sigma는 최대각이 아니다. 기존 pose·1224ray/sensor·range .01..100m·FIRST·distance/hitpoint/divergence0·native intensity100 alpha.1과 세 seed를 유지한다. native10graphs, CPU10graphs, CPU1graph가 같은 실제 StreetCanyon을 사용한다. I-C/U-C는 동일 전처리 snapshot을 공유하고 compact ray index로 대응한다. 그룹별 실제 camera pass·ROS display topic은 표시만 분리한다. 운영 비동기 성능·전체Noise·실측 비교는 비범위다.

## 트러블슈팅

`streetcanyon-grouped-20261025-01`은 기존 pose의 그룹 시험 중 사용자가 라인 분리로 조건을 수정하여 정상 종료 신호를 보내 raw를 보존했다. 새로운 배치 실행을 별도 ID로 수행하고 최초 실행을 최종 시각 자료로 재사용하지 않는다. 첫 Editor 빌드 및 `grouped-preflight-regression-20261025-01`의 RGL.*9개는 통과했으나 최종 라인 변경 후 빌드·회귀는 별도로 확인한다.

검증 과정의 문제와 실패 실행을 보존하고 이곳에 추가한다. 이전 raw·GIF와 Content/native DLL은 덮어쓰지 않는다.

## 자동화 테스트 결과

- 최종 Editor 빌드 `Artifacts/NoisePosedVisuals/build-20261025-grouped/editor-lines.log` Succeeded. 최종 `grouped-lines-regression-20261025-01`의 전체RGL.*9passed/failed0/warnings0와 외부subscriber passed. 변경은 Editor-only 시험이며 Game/운영수식을 추가로 바꾸지 않았다.
- `streetcanyon-grouped-lines-20261025-01` automation1passed/warnings0/failed0, 실제StreetCanyon2505entities/2meshes/failed0. 3repeats×18captures×1224ray×10sensor×2axis×2paths=2,643,840각/120cells. 최소22032표본/축/반복, native/CPU 각각60cells. 최대std상대오차1.140183%, 평균오차 .0207018σ로 std5%/mean.05σ 이내다. Off 복원각std H≈2.87e-9°/V≈3.16e-12°로 수치복원잔차만 있다.
- 실제 같은 CPU snapshot의 I-C/U-C noisy660,960hit의 ray귀속·hit집합·count exact, 최대XYZ/distance0m. Zero10sensor checks와 같은키replayexact. 최대원점오차0m·원점기준거리정합5.30501e-6m·주입각복원3.46617e-6°. Native RNG는 publicseed통제없으므로 native/CPU를 점별일치로 판정하지 않는다.
- S9는 CPUdisabled의 local ray exact identity와 nativeangular node미연결을 코드/manifest/sensors.csv/automation으로 확인했다. 세 경로 각각54capture에서1개고유PCD집합/1224points로 반복불변이다. sensor sigma0만넣고API를남긴것과구분한다.
- 외부source30sensor streams와 추가12display groups가 모두수신/발행되고 receipt passed. 원래XYZ불변·frame map·ray_idx/거리/bytes/FIRST finite 확인. RViz display만 group별flatcolor이며, capture는 실제3창×20frames 순차캡처다. GlobalStatusOk를 실제창과최종PNG에서확인했다.
- 원시점군의 그룹X범위는 세경로모두분리됐으며 전체최소gap53.9100797m. 통합CPU의 그룹별센서평균 PCD std Z는 A .0425603947m/B .9278880634m/C2.630684308m/Off .0199385753m. 원시XYZ공간표준편차로각도σ와동일량이아니며 기하·raypattern·거리의영향도포함한다. 각그룹sensor별계산후평균해센서간원점간격을퍼짐으로합산하지않았다.
- `output/StreetCanyon_Grouped_Lines_2026-10-25`: GIF7개/MP4 7개/미리보기7개, 추가원시PCD 동일축척PNG. GIF는실제PIE44frames/RViz20frames,5fps표시용·counter/진행막대·loop0/disposal2. 전체frame RGB복원/개수/재생간격 및 MP4 H264/yuv420p전체frame decode·고유frame검사를통과했다. 40m group view는확대카메라이므로시야밖점이있을수있다. 통계는확대시야와독립적으로모든원시점을사용하고, 추가PCD도표는전체Z범위를표시한다.
- `grouped-analysis.json`, `group-statistics.csv`, `pcd-footprints.csv`, `grouped-media-qa.json`을 raw안에보존했다. 실제PIE/RViz스크린샷이아닌추가과학도표는통합CPU원시점군의X-Z정사영이며각sensor line X를뺀상대좌표임을축에명시한다. 원시54capture에서ray index5개당1개만그림에표시하고통계는전체표본을사용한다.

실행(새RunId 사용, 기존자산생성스크립트실행없음):

```powershell
Scripts/Run-RGLPosedNoiseVisual.ps1 -RunId <new-id> -Scenario testbed -Map /Game/RGLBenchmarks/Maps/LV_RGL_04_StreetCanyon -NoiseProfile grouped331 -SensorLayout separated-lines
# ready/54frames 확인 후 프로젝트 Capture-RGLPosedNoiseRViz.mjs로 실제3창×20frames 캡처, capture-complete.txt 신호
python Scripts/Analyze-RGLGroupedNoiseVisual.py Artifacts/NoisePosedVisuals/<new-id>
python Scripts/Make-RGLGroupedNoiseMedia.py Artifacts/NoisePosedVisuals/<new-id> --output output/<new-media>
python Scripts/Plot-RGLGroupedNoisePCD.py Artifacts/NoisePosedVisuals/<new-id> output/<new-media>/PCD_distribution_same_scale.png
```

환경은실행manifest의UE5.8/D3D12offscreenPIE/RGL0.21.0/RTX4070Laptop596.36/JazzyFastDDSdomain42 및 source/map/nativeDLL해시로고정한다. PIE구동은헤드리스이고ROS는기존Enter-ROS2Environment-Inner.cmd를호출한다. NativeDll/umap/hash와기존출력을보존한다.

## 커밋 확정 근거

Editor빌드·최종회귀·실제PCD/각도통계·Off·외부수신·미디어QA 근거를progress에연결한다. 물리모델의선택축Gaussian수식과운영기본값은바꾸지않았으며생성파일은원시실행별보존했다. 성능목표·전체Noise·Sim-to-Real완료로승격하지않고 커밋은실행하지않았다.
