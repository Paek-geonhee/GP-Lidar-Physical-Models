# 동일 pose 4센서 발산각·FIRST/LAST 비교 — 2026-11-01

[검증: 한정된 기능 범위] 같은 pose·원 ray·Noise OFF에서 센서별 발산 전각에 따른 출력 차이를 실제 통합 비동기 모드에서 확인했다. 고정 링 CPU 모방은 개별 Native와 거리·hit 대응을 보존했다. 메쉬 참조 방식도 파라미터에 반응하지만 실제 후보 집합이 달라 가는 판 검출과 LAST 배경 선택에 차이가 남았다. 전체 모듈·물리 정확도 향상·성능·Sim-to-Real 완료 판정이 아니다.

## 조건과 판정

- 실제 StreetCanyon NullRHI PIE. 기존 맵·에셋을 저장하지 않고 transient Cube 표적만 추가했다.
- 센서 4개 모두 UE 위치(100000,100000,100000)cm·회전0. 동일11×11=121개 원 ray, H/V0.1° 간격·FOV1.01°, range0.01–30m.
- A/B/C/Off는 H=V 전각0.05°/0.15°/0.5°/비활성. Noise 전부 OFF. 나머지 모델 설정은 같은 기본값을 유지했다.
- 전경의 앞면10m, 배경 앞면20m. 경계판 가장자리는 중심선을 지나며 roll15°. 가는 판은 폭1cm·횡방향 중심2.5cm·roll15°다. 표적을 회전해 원 ray 격자가 모서리와 다양한 상대 간격을 갖게 했다.
- 각 표적×FIRST/LAST에서 개별 Native, 기존 공통 통합 Native(전각0.15°), 센서별 통합 CPU를 비교했다. CPU 1번 고정58 링 완료·자원 해제 뒤 2번 메쉬 참조를 실행했다.
- 운영 `URGLUnifiedLidarSubsystem`의 `Asynchronous`와 센서 등록·capture·원본 발행 경로를 사용했다. 매 요청 완료 후 다음 요청을 내는 제어 시험이며 자동10Hz 부하·busy-drop 성능 시험이 아니다.
- 조건별2capture 예열 후3반복×5capture. 정적 결정성 기능 재현이며 통계적으로 독립인15회 실험이라고 주장하지 않는다.
- 사전 거리1mm/XYZ성분2mm/intensity0.01의 Native-reference 허용치를 유지했다. 자기 실제 후보의 FIRST=min/LAST=max는 거리1mm, 동일 경로 Off FIRST/LAST와 정적 반복은 exact로 판정했다. 후보 provenance와 원 ray key를 직접 사용했다.

## 전경 10m를 선택한 원 ray 수

각 칸은 `1번 고정 링 / 2번 메쉬 참조`이며 분모는 센서당121개다. 나머지는20m 배경을 선택했다. 모든 센서가121개 유효 point를 출력해 전체 point count만으로는 차이를 볼 수 없다.

| 표적·리턴 | 0.05° | 0.15° | 0.5° | Off |
|---|---:|---:|---:|---:|
| 경계 FIRST | 64 / 61 | 69 / 62 | 89 / 80 | 61 / 61 |
| 경계 LAST | 58 / 58 | 52 / 56 | 32 / 37 | 61 / 61 |
| 가는 판 FIRST | 12 / 8 | 24 / 9 | 63 / 27 | 7 / 7 |
| 가는 판 LAST | 1 / 5 | 0 / 1 | 0 / 2 | 7 / 7 |

1번은 발산각이 커지며 경계 FIRST의 전경 선택이64→69→89개로 늘고 LAST는58→52→32개로 줄었다. 가는 판 FIRST는12→24→63개였으며 Off7개와 구분된다. LAST는0.15°/0.5°에서 모두 배경을 선택했다. 이것은 서로 다른 실제 보조 광선의 closest-hit 후보 중 리턴을 선택한 결과다. 단일 ray가 앞면을 관통했다는 뜻이 아니다.

2번도 설정 차이가 있으나 가는 판 FIRST0.5°에서27개로 1번63개보다 적었다. LAST 전경 잔류는5/1/2개로 단조 응답을 보장하지 않는다. 후보 집합·coverage 차이를 나타내며 Native를 실세계 물리 정답으로 둔 오차율이 아니다. 운영 모델을 변경해 결과를 맞추지 않았다.

기존 공통 Native는 네 센서의 결과가 exact 동일했다. 전경 수는 경계 FIRST69/LAST52, 가는 판 FIRST24/LAST0으로 모두 공통0.15°에 묶였다. Off 센서도 공통 효과를 받았다. 따라서 센서별 값 보존 여부를 확인하는 대조군으로 유효했다.

## 수치·수신·회귀 검증

- 고정 링 대 개별 Native: 2표적×2정책×4센서×121ray=1,936쌍. 거리차0m, intensity차0, XYZ성분 최대0.00049m(0.49mm)로 기존 사전 허용치 통과.
- 두 방식 각각1,936개 CPU 리턴의 선택 sample/capture/ray key가 실제 hit 후보에 존재했다. FIRST/LAST의 실제 후보 min/max 잔차0m.
- 두 방식 모두4센서 pose·원 ray exact, 동일 경로 Off FIRST/LAST exact, 정적15capture 반복 출력 exact. Off의 경로 간 XYZ는 1번에서최대0.49mm이며 native 중심축 재구성의 FP32 연산 순서 차이로 구분했다. 2번 Off 경로 간 차이는0이다.
- 방법별720개의 측정 sensor-capture행,5808개 route/sensor/ray/policy/geometry key의15capture 반복을 확인했다. 예열과 live 추가 frame은 이 집계에 포함하지 않았다.
- checker 준비 후 원본 PIE의 각 방법48topic, 합계96topic에서 최소5메시지 수신. map frame,121points,필수field/ray_idx,유한값,증가timestamp 검사 통과. 원본 ROS/CSV의 최대field 차이는 고정 링4.8243µm·메쉬5µm로9유효숫자 CSV 직렬화 허용범위10µm 내였다. relay/replay/원본 좌표 수정은 하지 않았다.
- Editor build `editor-03.log`, Game build `game-01.log` passed. 신규 실제 PIE 각1/1, 최종 main/Scene/Sensor 회귀6/6 passed.

## 시각 자료와 남은 한계

발표 그림은 최종 실행의 원본 `points.csv`를 원 ray별10m/20m 선택으로 분류한 분석 격자다. 주황10m/연파랑20m이며 좌우 원 ray 수평각·상하 수직각을 나타낸다. point의 XYZ나 field를 이동·변형하거나 재발행하지 않았다. RViz 캡처 이미지로 표시하지 않는다.

[경계판 그림](../../Artifacts/DivergenceRuntime/dvg-colocated-native4-20261101-03/analysis-02/edge-cpu-response.png), [가는 판 그림](../../Artifacts/DivergenceRuntime/dvg-colocated-native4-20261101-03/analysis-02/thin-cpu-response.png), [메쉬 경계판](../../Artifacts/DivergenceRuntime/dvg-colocated-mesh4-20261101-01/analysis-01/edge-cpu-response.png), [메쉬 가는 판](../../Artifacts/DivergenceRuntime/dvg-colocated-mesh4-20261101-01/analysis-01/thin-cpu-response.png).

별도 live 실행 `dvg-colocated-native4-live-20261101-02`는 개별/공통 Native 실제 RViz 전체 화면2장을 확인했다. 후속 RViz가 MainWindowHandle0 상태로 OpenGL 로그·창을 생성하지 못해 시험 소유 프로세스만 종료했다. 이 실행은 미완료로 보존했으며 전체 live·그룹별 PNG/GIF/MP4 gate 통과로 표시하지 않는다. 최종 수치·원본 수신 실행은 새 ID로 재수집했다.

10센서 확대는 사용자 요청대로 이번 범위에 포함하지 않았다. 지속 주기/성능, 다른 각도·거리·표적/샘플 수, Strongest/dual, 실센서 비교는 별도다. mesh coverage 차이와 live 미완료가 있어 stage는 `[구현]`·부분 검증으로 유지하고 커밋하지 않는다.

## 실행·재현 근거

- 고정 링 최종: `dvg-colocated-native4-20261101-03`, [분석](../../Artifacts/DivergenceRuntime/dvg-colocated-native4-20261101-03/analysis-02/analysis.json).
- 메쉬 최종: `dvg-colocated-mesh4-20261101-01`, [분석](../../Artifacts/DivergenceRuntime/dvg-colocated-mesh4-20261101-01/analysis-01/analysis.json).
- [최종 회귀](../../Artifacts/DivergenceRuntime/dvg-colocated-regression-20261101-01/runner-result.json), [빌드](../../Artifacts/DivergenceRuntime/dvg-colocated-build-20261101-01/).
- 최초`native4-01`은 edge 배치의 UE roll 부호를 수식으로 가정해 의도한 중심선보다 이동한 진단이다. UE `RotateVector`를 사용해 바로잡았고 원본을 덮어쓰지 않았다. 이때 분석기의 Off 경로 간 exact 요구가 사전 규칙의 동일 경로 FIRST/LAST exact와 혼동된 점도 분리했다. 사전 Native 허용치1mm/2mm/.01은 변경하지 않았다.
- 각 run에 소스·설정 snapshot/hash, Editor/native DLL/map hash, GPU/driver, 원본 자동화·ROS receipt·입력·출력·capture·실제 sample CSV를 보존했다. 두 최종 실행의 Editor module/native DLL/map hash가 동일하다. 기준 HEAD는5799fec, 실제 근거는 미커밋 working tree의 실행별 snapshot이다.
- 환경: UE5.8/RGL0.21 pinned d615cd52/CUDA12.8/OptiX7.2/RTX4070 Laptop driver596.36/ROS2 Jazzy/FastRTPS/domain42/NullRHI. 빌드와 기능 실행을 성능 측정으로 해석하지 않는다.

```powershell
./Scripts/Run-RGLDivergenceColocated.ps1 -RunId <새-ID-1> -Method 0
./Scripts/Run-RGLDivergenceColocated.ps1 -RunId <새-ID-2> -Method 1
python Scripts/Analyze-RGLDivergenceColocated.py --raw Artifacts/DivergenceRuntime/<새-ID-1> --out Artifacts/DivergenceRuntime/<새-ID-1>/analysis-new
```

분석은 numpy/matplotlib이 설치된 Python을 사용한다. 이번 실제 실행은 `C:/Users/user/AppData/Local/Programs/Python/Python311/python.exe`였다. 기능 검증은 실제 GPU/ROS 의존성이 필요하다. source/test·도구 검사만으로 이번 수치를 재생성했다고 주장하지 않는다.
