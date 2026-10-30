# N-AR-04 세 케이스 종합 비교와 PPT 재구성

현재 상태: [측정] 세 케이스의 수집·재집계·PPT 검토 완료. ②의 특성 보존 실패와 ③의 추가 drop도 결과로 기록한다. 전체 Noise 완료나 유효 U-native/CPU 동등성 gate 통과를 뜻하지 않는다.

## 핵심 개념과 설계

Noise01/02와 공통 구현 계약·실험 프로토콜의 dated 세 케이스 절을 따른다. 실제 운영 계산은 바꾸지 않고 Editor 테스트 하네스에 세 케이스 수집·World frame 계측·고정 offscreen scene capture를 추가한다. ①I-N, ②기존 ray 병합 뒤 공통 native Noise API U-N-legacy, ③U-C다. ②는 noise OFF가 아니며 원점·축 및 profile 손실을 정확도 평가 결과로 포함한다. 주 지표는 주기10센서 마지막 출력 준비시간, 평균FPS는 실제 World frame interval에서 계산한다. 센서 latency·native 실행비용·완료율/drop·분포/원점 정확도는 별도다. 모든 계측은 GT/값 경계를 유지하고 worker의 UObject 접근을 추가하지 않는다.

## 트러블슈팅

기존 NullRHI raw에 frame interval이 없어 FPS를 소급 생성할 수 없다. 새 렌더조건에서 latency/FPS를 함께 수집하고 기존 NullRHI 결과를 보조자료로 분리한다. 전체 Noise·실센서 검증 완료로 표현하지 않는다.

평균 FPS는 `1000*N/sum(frame_ms)`다. `mean(1000/frame_ms)`나 `1/latency`를 사용하지 않는다. 개별 실행은 센서별 async worker이지만 process-global native 잠금을 공유한다. 통합 native 비용은 같은 batch 값을 센서 수만큼 더하지 않고 한 번 센다. 누락 주기는 latency에서 제외하되 완료율/drop을 함께 공개한다. PPT 각주의 긴 렌더 설정은 두 줄로 수정했다. 최종 PPT는 PowerPoint 앱에서 직접 연 것이 아니라 artifact-tool 재수입·전체 페이지 렌더로 확인했다.

## 자동화 테스트 결과

- [검증] Editor 빌드 `Artifacts/NoiseRuntime/build-20261025/editor-three-case.log` Succeeded. `three-preflight-regression-20261025-01` 전체 `RGL.*` 9passed, 외부 subscriber passed. 변경은 Editor 계측이며 Game 운영 코드를 추가로 바꾸지 않았다. 이전 Game 빌드 `game-final.log`를 새 빌드로 재표현하지 않는다.
- [검증] `three-accuracy-20261025-01`: 실제 StreetCanyon 2,505 entity, 서로 다른 pose 10센서×1,224ray, 3반복×9capture, 180cells/1,982,880각, 외부20topic 수신. ①·③ 각각60/60 profile cell 통과, 원점0m, 최대 거리 정합 오차0.0319/0.0171mm. ②는6/60, 원점555.03mm·거리212.73mm로 특성 보존 실패. Native RNG와 CPU RNG의 draw가 달라 native/CPU hit 수를 점별 정합성으로 해석하지 않는다.
- [측정] `three-rendered-keep-20261025-01` / `three-rendered-recreate-20261025-01`: 각9조건, 10초 예열+30초 측정×3반복. World 유지1개·재생성9개. 총72,000요청 중 정상54,000요청. 각 실행 raw/sequence/20topic receipt 검사 passed. 시작10초 GPU 사용률0% gate 통과, 정상구간 관측 최대5%/6%, graphics clock1,605MHz. Clock은 관측값이며 고정하지 않았다. 1Hz telemetry와5초 compute-process 목록으로 graphics-only 부하 부재까지 증명하지 않는다.
- [측정] 6반복 통합 요약: ① 전체주기62.73ms / FPS27.96 / 완료1795/1800주기 / drop50/18000(0.28%), ②53.34ms /32.66 /1770/1800 /300/18000(1.67%), ③54.59ms /32.37 /1789/1800 /110/18000(0.61%). 세 조건의 failed·unfinished0. ③대① 평균 latency-12.97%, FPS+15.79%와 drop 증가를 함께 보고한다. ②대③ 차이는 profile·구조가 함께 바뀐 종합 비교이며 순수 CPU 오버헤드가 아니다.
- [검증] 독립 재집계는 `Analyze-RGLThreeCase.py`, 통합은 `Build-RGLThreeCaseSummary.py`로 수행했다. frame10/30ms의 FPS50, 개별 실행구간 합/통합 batch 단회 계수, drop 포함 주기의 제외·별도 계수에 대한 정의 검사도 통과했다.
- [검증] PPT16장, 편집 가능한 표8개·차트4개·실제 씬 이미지1개. 전체 렌더 검토 및 수정한3·4장 재검토, 구조·폰트·내장 차트 workbook·재수입 검사 passed. 최종 `output/pptx/GP_ThreeCase_Comparison_2026-10-25_v2.pptx`. QA와 요약/18조건/180cell CSV는 `Artifacts/Reports/ThreeCase-20261025`에 보존한다.
- [검증] 최종 progress 검사11단계 및 진행판 단위검사15개 passed. 최초 단위검사 실행은 sandbox TEMP 권한으로2개 오류가 발생했으며, 프로젝트 내부 전용 TEMP를 지정한 재실행에서15개 모두 통과했다. 이는 도구 검사이며 물리 판정을 대체하지 않는다. 통계/각도/실행·GPU 원시·소스 snapshot129개 파일은 `output/GP_ThreeCase_Data_2026-10-25.zip`에 해시 index와 함께 보관하고 ZIP CRC도 확인했다.

재실행 명령(새 RunId 사용):

```powershell
Scripts/Run-RGLNoiseRuntime.ps1 -RunId <new-accuracy-id> -Mode three-accuracy
Scripts/Run-RGLNoiseRuntime.ps1 -RunId <new-keep-id> -Mode three-keep -MonitorGpu
Scripts/Run-RGLNoiseRuntime.ps1 -RunId <new-recreate-id> -Mode three-recreate -MonitorGpu
python Scripts/Analyze-RGLThreeCase.py accuracy Artifacts/NoiseRuntime/<new-accuracy-id>
python Scripts/Analyze-RGLThreeCase.py performance Artifacts/NoiseRuntime/<new-keep-id>
python Scripts/Analyze-RGLThreeCase.py performance Artifacts/NoiseRuntime/<new-recreate-id>
```

환경: UE5.8 Win64, RGL0.21.0/Jazzy FastDDS domain42, RTX4070 Laptop GPU/driver596.36. 정확도 collection은 NullRHI, 성능은 D3D12 RenderOffscreen 고정1280×720 unlit orthographic SceneCapture의 World 업데이트율. 이전 NullRHI 성능과 합치지 않는다. 거리0.1~100m/10Hz/FIRST/Distance0/divergence0/native intensity100 alpha.1. H/V sigma0,.01,.03,.1,.25,.5,1,2,3,5°. Map/DLL/source hash와 CPU 식별자는 각 manifest를 따른다.

## 커밋 확정 근거

계측 구현·회귀·수집·통계·슬라이드 검사 근거를 progress에 연결했다. ②의 정확도 실패는 의도한 기존 경로의 평가 결과이며 숨기거나 동등성 통과로 바꾸지 않는다. ③의 drop 증가로 모든 성능 목표 달성을 주장하지 않는다. N-01~N-06 전체 gate는 유지한다. 기존 raw와 사용자 변경은 보존했고 커밋은 실행하지 않았다.
