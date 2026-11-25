# 고정 4센서에서 빔 전체 CPU 참조와 Native·레거시 EC의 검출 비교

2026-11-21 · 실행 ID `beam-four-20261121-01` · [검증] Noise OFF, 고정 평면 장면, FIRST/LAST

**중심 miss·다른 엔티티·부분 가림에서 CPU 참조는 정답 표면과 거리를 24/24건 맞혔다.** 직접 Native는 16/24건, 레거시 EllipticalCone(EC)은 8/24건이다. CPU 참조가 전체 시험에서 반환한 32점 모두 센서에서 보이는 첫 앞면 위에 있었다. 별도 빔 경계 검사에서는 두 점이 허용 여유 1 μm를 초과했다. 이 결과는 작은 장면의 가시 표면 탐색을 지지하며, Native의 전면 대체 판정은 보류한다. [센서별 채점 원장](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/surface-and-beam.csv)

## 장면과 정답

한 PIE World에 실제 센서 컴포넌트 4개를 고정했다. 센서 간 횡간격은 1 m, 높이는 5 m이며 모두 +X를 향한다. 각 센서는 원본 광선 하나, 수평·수직 전각 0.5°, 거리 범위 0.01–30 m를 사용한다. 각 장면의 같은 기하에서 FIRST와 LAST 각각 Native → 레거시 EC → CPU 참조 순으로 수동 캡처했다. Native는 RGL 자체 발산, 레거시 EC는 경로 2, CPU 참조는 경로 4다. 두 CPU 경로의 보조 예산은 빔당 57이다. 세 Noise 모델 OFF, 센서별 원본 토픽 발행 ON, 상주 워커·비동기 H2D OFF다. 6장면 × 2정책 × 3경로 × 4센서로 총 144건이다. 조건별 1캡처이며 예열·seed 반복·처리시간 측정은 수행하지 않았다. [PIE 장면 코드](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLDivergence/RGLBeamVisibilityFourSensorTests.cpp) · [등록된 평면 치수와 엔티티](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/raw/geometry.csv)

| 장면 | 센서에서 실제로 보이는 기하 | FIRST 정답 | LAST 정답 |
|---|---|---|---|
| 중심 miss | 중심선 밖 10 m에 폭·높이 2 mm 표적 하나. 센서 1·3과 2·4의 횡방향 오프셋 크기는 각각 14.5445 mm, 21.8168 mm | 얇은 표적 | 같은 표적 |
| 다른 엔티티 | 위 얇은 표적 뒤에 별도 엔티티인 12 m 평면. 중심 광선은 배경에 명중 | 얇은 전경 | 노출된 배경 |
| 부분 가림 | 10 m 전경이 12 m 후경의 일부만 가림. 후경에서 가리지 않은 횡방향 폭은 센서 쌍에 따라 9.4 mm 또는 5.9 mm | 전경 | 노출된 후경 |
| 완전 가림 | 넓은 10 m 앞면이 12 m 면을 모두 가림 | 전경 | 전경 |
| 뒷면 차폐 | 10 m의 불투명 뒷면이 12 m 앞면을 모두 가림. 뒷면 자체는 허용 리턴에서 제외 | 무리턴 | 무리턴 |
| 빈 장면 | 빔 안에 평면 없음 | 무리턴 | 무리턴 |

정답 계산은 런타임의 삼각형 탐색 코드를 호출하지 않는다. 각 유한 사각형에 전경의 그림자를 투영해 가시 영역을 구하고, 빔 원판과 겹치는 부분에서 방사 거리의 하한(FIRST)·상한(LAST)을 계산했다. 같은 장면에 독립적인 격자 31,417방향을 쏴 가장 가까운 불투명 교차를 찾은 결과도 정답 엔티티와 거리 1 mm 이내에서 일치했다. 정책 채점에는 **정답 엔티티와 거리 오차 1 mm 이내**를 함께 요구했다. Native의 선택 엔티티는 compact 전 native yield에서 직접 읽었다. [독립 채점 코드](../../Scripts/Analyze-RGLBeamVisibilityFour.py) · [실행 로그](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/unreal.log)

## FIRST/LAST 결과

각 칸은 센서 4개 중 정답 수이며 순서는 **FIRST / LAST**다. 정상 무리턴은 아래 두 대조 장면에서만 정답으로 센다.

| 장면 | 직접 Native | 레거시 EC | CPU 참조 |
|---|---:|---:|---:|
| 중심 miss | 2 / 2 | 0 / 0 | **4 / 4** |
| 다른 엔티티 | 2 / 4 | 0 / 4 | **4 / 4** |
| 부분 가림 | 4 / 2 | 4 / 0 | **4 / 4** |
| 완전 가림 | 4 / 4 | 4 / 4 | 4 / 4 |
| 뒷면 차폐 | 0 / 0 | 4 / 4 | 4 / 4 |
| 빈 장면 | 4 / 4 | 4 / 4 | 4 / 4 |
| 전체 정답 / 48건 | 32 | 32 | **48** |

중심 miss에서는 레거시 EC의 보조 제출이 두 정책 모두 0회였다. CPU 참조는 중심 광선 4개가 모두 빗나간 상태에서 보조 방향 4개를 한 번에 제출해 네 표적을 모두 잡았다. 다른 엔티티에서는 레거시 EC가 배경을 잡아 LAST는 맞혔지만 얇은 전경을 FIRST로 선택한 센서는 없었다. 부분 가림에서 CPU 참조는 폭 5.9 mm만 드러난 후경까지 LAST로 반환했고, 완전 가림에서는 후경 리턴이 0건이었다. [중심·보조 실교차 샘플](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/raw/samples.csv)

## 반환점의 물리적 타당성

각 반환 XYZ를 RGL 월드 m에서 센서 기준 UE cm로 되돌려 그 방향의 첫 유한 사각형, 앞뒷면, 엔티티, 깊이와 거리 일관성을 검사했다. 깊이와 거리 허용 오차는 0.1 mm다. 두 CPU 경로는 최종 XYZ와 선택한 RGL 샘플의 실제 XYZ가 세 성분 모두 동일했다. 정책 정답과 좌표 판정의 분모는 각각 전체 판정 건수와 실제 반환점 수다. [캡처별 XYZ와 거리](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/raw/points.csv) · [점별 정답·앞면·빔 여유](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/surface-and-beam.csv)

| 결과 | 직접 Native | 레거시 EC | CPU 참조 |
|---|---:|---:|---:|
| 실제 반환점 | 36 | 24 | 32 |
| 반환점이 선택 엔티티의 가시 첫 앞면 위 | 16/36 | 24/24 | **32/32** |
| 표적이 있는데 무리턴 | 4 | 8 | 0 |
| 무리턴이 정답인데 반환 | 8 | 0 | 0 |

Native의 앞면 불일치 20점 중 4점은 출력 방향에 표면이 없었고, 8점은 출력 방향의 첫 교차가 선택 표면과 달랐으며, 8점은 불투명 뒷면이었다. 예를 들어 중심 miss에서 센서 1·3은 10 m 얇은 표적을 양 정책 모두 선택했지만 출력 XYZ는 표적을 지나지 않는 중심선 위에 놓였다. 레거시 EC는 반환점 24개를 모두 가시 앞면에 놓았으나 후보 누락으로 정답 표면을 놓쳤다.

**빔 경계에는 작은 오차가 남았다.** 출력 위치에서 횡방향 거리와 `전방 깊이 × tan(0.25°)`의 차이를 따로 계산했다. CPU 참조의 32점 중 7점이 수학적 반경을 소폭 넘었고, 그중 5점은 1 μm 이내였다. 1 μm를 넘은 두 점은 다른 엔티티 장면의 LAST, 센서 1과 2에서 각각 **1.797 μm, 1.971 μm**였다. 모두 12 m 배경의 실제 가시 앞면이고, 정답 거리 오차는 각각 약 0.00021 mm였다. 1 μm는 이번 정밀 진단의 표시 기준이다. 원시 좌표가 float인 조건에서 원뿔 내부를 엄격히 보장하려면 경계 조준과 좌표 변환 오차를 별도로 확인해야 한다.

## 단계별 통합 Raytrace

성공한 실제 `rgl_graph_run` 직후 입력 센서 ID를 기록하고, 각 캡처 원본과 반환된 보조 샘플의 센서별 개수까지 대조했다. 모든 제출에 센서 1·2·3·4가 들어갔다. 센서별 분할 제출과 한 캡처의 같은 단계 중복 제출은 각각 0건이었다. 아래 광선 수는 RGL 그래프에 전달한 입력 수다. Native 내부 발산 샘플이나 CUDA 커널은 이 회계에 포함하지 않는다. [52회 제출 원장](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/stages.csv)

| 경로 | 원본 단계 | 보조 단계 | 보조 단계를 생략한 장면 |
|---|---:|---:|---|
| 직접 Native | 12회 × 4광선 | native 그래프 내부 발산 | 별도 단계 없음 |
| 레거시 EC | 12회 × 4광선 | 8회 × 8광선 | 중심 miss, 빈 장면 |
| CPU 참조 | 12회 × 4광선 | 8회 × 4광선 | 뒷면 차폐, 빈 장면 |

## 재현과 판정 범위

UE 5.8.4-58902052 Win64 Development, `-NullRHI`, RGL 0.21.0. 설치 시스템은 Ryzen 7 8845HS, RTX 4070 Laptop GPU, NVIDIA 드라이버 596.36이다. 실제 로드된 DLL의 SHA-256은 `2C2FB41E68381740747B5BB6AA37F6A8575998D881941CC0551C1679A9F69312`이다. Editor·Game 빌드 통과, PIE Automation 1/1 성공, 테스트 경고·오류 0건, 프로세스 종료 코드 0이다. Automation은 캡처와 원시 기록의 성공을 검사하며 위 정확도는 별도 채점했다. 동일 입력 재채점 명령은 아래와 같다. [실행 명령](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/run.cmd) · [Editor 빌드](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/build.log) · [Game 빌드](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/Game.log) · [자동화 결과](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/automation/index.json)

```powershell
python Scripts/Analyze-RGLBeamVisibilityFour.py Artifacts/DivergenceRuntime/beam-four-20261121-01
```

이번 판정은 고정된 평면·원형 단면·Noise OFF 조건의 기하 정확도와 단계별 통합 제출에 적용한다. 네 센서는 두 종류의 표적 배치를 두 위치에서 관측하므로 24건을 독립적인 무작위 표본으로 해석할 수 없다. 보류 장면, 경사면·비대칭 발산각, 외부 ROS 2 수신·RViz2, 처리시간과 실센서 정확도는 이번 채점 범위 밖이다.

## 후속 분석 · LAST 빔 경계 오차의 원인

12 m의 평평한 배경에서 LAST의 해석적 최원점은 빔 원주에 있다. 이때 단면 반경은 52.36021 mm다. CPU 참조의 안쪽 조준은 가시 삼각형의 변에서 점을 옮기므로, 넓은 면에서는 최원점이 여전히 빔 원주에 올 수 있다. 구현은 선정한 단위 방향과 원점을 float 행렬로 RGL에 넘긴다. 고정 RGL 소스의 광선 발사와 출력 XYZ 계산은 이 행렬로 로컬 전방 1 m 지점과 원점을 월드 좌표로 각각 구한 뒤 뺀다. 높이 5 m 등의 원점에 작은 횡방향 성분을 더할 때 반올림이 발생하며, 원점을 다시 빼도 잃은 자릿수는 복구되지 않는다. [CPU 조준](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLBeamVisibilityReference.cpp) · [float pose 제출](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp) · [RGL 광선 발사](C:/Users/user/Dev/RobotecGPULidar/src/gpu/optixPrograms.cu) · [출력 XYZ 계산](C:/Users/user/Dev/RobotecGPULidar/src/gpu/nodeKernels.cu)

기존 원시 좌표로 이 설명을 수치 대조했다. 센서 1은 횡방향 월드 원점이 0이므로 이 센서의 출력 Y/X 기울기와 전각 0.5° 원주 조건으로 공통 조준 방향을 역산했다. RGL 좌표의 단위 방향은 약 (0.9999904807, −0.0030890500, −0.0030815967)이다. 이 방향을 float로만 바꾸면 12 m 반경 초과는 약 0.002 μm다. 같은 방향으로 각 센서의 실제 원점을 더하고 빼는 float 연산을 적용한 뒤, 기록된 거리로 XYZ를 복원하면 아래 값을 얻는다. CPU 원래 조준 좌표와 GPU 내부 방향은 이 실행에 저장되지 않아 이 대조는 수치 재구성이다. [원시 좌표와 거리](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/raw/points.csv)

| 다른 엔티티 · LAST | 방향 복원 직후 12 m에서 예측한 초과 | 출력 XYZ 복원 후 예측 | 실제 출력 |
|---|---:|---:|---:|
| 센서 1 | 1.713 μm | 1.797 μm | 1.797 μm |
| 센서 2 | 1.885 μm | 1.971 μm | 1.971 μm |
| 센서 3 | 0.872 μm | 0.874 μm | 0.874 μm |
| 센서 4 | 0.872 μm | 0.874 μm | 0.874 μm |

두 초과 사례의 크기와 센서 간 차이는 **월드 원점에서 float 방향을 복원하는 과정**으로 설명된다. 표면과 가림 판정은 두 점 모두 정답이다. 1 μm는 이상치를 살펴보기 위한 진단 기준으로 유지한다. 이 사례만으로 다른 월드 위치·거리에도 적용할 절대 허용치를 정하지 않는다.

## 후속 분석 · 기존 실행에 남은 시간

Automation 전체는 **7.156초**다. PIE 시작·종료, 장면 교체, 센서 재등록, 36캡처 및 진단을 포함한다. 밀리초 해상도의 호스트 로그에는 실제 그래프 제출 직후 마커도 남았다. 예를 들어 위 두 점이 나온 CPU 참조 캡처는 UTC 09:26:40.351에 캡처 시작 마커, .368에 중심 제출 반환, .397에 보조 제출 반환이 찍혔다. 따라서 시작 마커→중심 제출 반환은 17 ms, 중심→보조 제출 반환은 29 ms다. 후자는 중심 결과 회수·CPU 후보 계산·다음 그래프 준비와 제출을 포함한다. 보조 제출이 있었던 각 경로 8캡처의 중심→보조 마커 간격은 레거시 EC 21–33 ms(중앙값 29 ms), CPU 참조 27–35 ms(중앙값 32 ms)였다. 두 경로에서 보조 제출이 발생한 장면 구성이 다르고 예열·교차 반복도 없다. [UTC 마커](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/unreal.log) · [Automation 기록](../../Artifacts/DivergenceRuntime/beam-four-20261121-01/automation/index.json)

이 실행의 원시 자료에는 캡처별 완료 시각, CPU 후보 준비 단독 시간, CUDA 이벤트가 없어 세 경로의 전체 배치 평균·p95와 GPU 실행시간을 산출할 수 없다. 별도로 기록된 10센서 StreetCanyon의 레거시 EC는 물리 표면 수정 후 단일 seed에서 전체 배치 평균/p95/최대 76.87/83.72/88.64 ms였다. 이전 복원 빌드의 세 seed 합산은 72.60/80.04/90.92 ms였다. 두 기록은 CPU Noise가 켜진 운영 조건이다. 이후 같은 StreetCanyon에서 새 CPU 참조와 레거시 EC의 3쌍 교차 측정을 완료했다. [10센서 직접 비교](BEAM_REFERENCE_STREETCANYON_CROSS_2026-11-21.md) [단일 seed 운영 확인](ELLIPTICAL_CONE_PHYSICAL_SURFACE_2026-11-21.md) · [세 seed 복원 기록](ELLIPTICAL_CONE_ROLLBACK_REPRO_2026-11-21.md)
