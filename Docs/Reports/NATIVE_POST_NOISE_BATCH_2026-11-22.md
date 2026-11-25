# CPU 발산과 native 후처리 노이즈의 통합 제출

2026-11-22 · [검증] 고정 4센서 출력·오류·종료 · [측정] StreetCanyon 새 World 3회

**채택 판단.** CPU 발산의 최종 리턴에 센서별 native 노이즈를 적용할 때도 후처리 그래프를 배치당 한 번만 제출한다. 실제 10센서 실행의 1,190개 완료 배치에서 예외가 없었다. 전체 배치 p95는 세 seed 모두 100ms 미만이었다. 최댓값은 세 실행 모두 100ms를 넘었다. 같은 센서 설정의 구 구현을 번갈아 측정한 실험은 없으므로 속도 개선량은 미측정이다. [측정 집계](../../Artifacts/DivergenceRuntime/native-post-batch-20261122-01/summary.json)

## 구현과 물리적 순서

1. Game Thread가 각 센서의 활성값·각도·거리 계수와 pose를 캡처한다. Worker는 최종 리턴의 원래 센서·광선 인덱스를 통해 해당 광선의 원점을 복원한다.
2. 각 리턴의 원점 상대 XYZ와 signed 거리(m)를 모은다. native에서 사용할 활성 계수가 같은 센서들은 그래프 안의 한 입력을 공유한다. 각 입력은 자기 설정의 각도 회전(Y→X), 거리 보정을 수행한다. Off 센서와 유효 보정이 없는 점은 우회한다.
3. 모든 입력을 하나의 연결된 RGL 그래프에서 실행한다. 병합 출력의 임시 행 키로 원래 리턴 슬롯을 찾는다. 동일 광선에 여러 리턴이 있어도 구분할 수 있다. 반환 개수·키 중복·범위·유한성을 확인한 뒤 결과를 반영한다. 실패하면 임시 그래프를 정리한다.
4. native 각도와 CPU 거리를 조합하면 각도를 먼저 실행하고, CPU 각도와 native 거리를 조합하면 CPU 각도를 적용한 뒤 native 그래프를 제출한다. 중심 교차, 보조 교차, 후처리, 완성된 결과의 통합 발행에는 각각 별도 제출 경계가 있다. 여기서 한 번은 실제 `rgl_graph_run` 호출 수이며, RGL 내부 CUDA 커널 수는 측정 범위 밖이다. [통합 실행 코드](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp) · [후처리 그래프](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLNativePostNoiseBatch.cpp)

## 고정 4센서

CPU Angular-ray와 CPU 빔 발산을 켰다. 후처리 표준편차를 0으로 두고 A는 각도 +0.25°, B는 거리 +0.125m, C는 각도 −0.50°와 거리 −0.25m, 네 번째 센서는 Noise Off로 설정했다. 선택된 LAST 리턴으로 기대 sensor-local XYZ·거리·intensity·ray index를 재구성해 같은 sequence와 장면 시각의 원본 ROS 2 PointCloud2를 점별 대조했다. 허용 오차는 XYZ·거리 1mm, intensity 0.0001이다. 각 조건에서 실제 제출도 예열 포함 완료 39건 전체를 검사했다.

| 각도 / 거리 후처리 | 대조한 원본 포인트 | 최대 XYZ 오차 | 최대 거리 오차 | 원본 증거 |
|---|---:|---:|---:|---|
| native / native | 4,648 | 0.030mm | 0.023mm | [4토픽 대조](../../Artifacts/DivergenceRuntime/native-post-20261122-four-payload-off-a2-r1/native-post-payload.json) |
| CPU / native | 4,650 | 0.036mm | 0.015mm | [4토픽 대조](../../Artifacts/DivergenceRuntime/native-post-20261122-four-hitpoint-a2-r1/native-post-payload.json) |
| native / CPU | 4,650 | 0.044mm | 0.030mm | [4토픽 대조](../../Artifacts/DivergenceRuntime/native-post-20261122-four-distance-a2-r1/native-post-payload.json) |

Editor·Game 빌드와 관련 Automation 3/3을 통과했다. 개별 native 프로필을 기준으로 signed 거리·빈 입력·순서가 다른 리턴을 대조했다. 뒤쪽 센서 입력에 NaN을 넣으면 앞쪽 결과에 부분 갱신이 없었고, 잘못된 표준편차로 native 그래프 구성을 실패시킨 뒤 다음 정상 캡처가 성공했다. 발행 오류·복구·종료는 별도 수명 회귀로 확인했다. [자동화 결과](../../Artifacts/DivergenceRuntime/native-post-batch-20261122-01/contracts-a2/automation/index.json) · [4센서 테스트 코드](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLDivergence/RGLNativePostNoiseBatchTests.cpp)

## 10센서 측정

UE 5.8 Win64, Ryzen 7 8845HS, RTX 4070 Laptop GPU(596.36), 고정 RGL 0.21.0, ROS 2 Jazzy·Fast DDS·domain 42. 새 StreetCanyon World에서 A/B/C/Off를 3/3/3/1로 배치했다. 1,224 rays/sensor, 빔 0.5°×0.5°, LAST, CPU Angular-ray와 CPU 빔 표면 탐색, native 각도·거리 후처리, 통합 발행을 사용했다. 비영 표준편차는 A/C 각도 0.05°/0.35°, B/C 거리 기준 0.03/0.08m 및 거리당 0.002였다. 상주 워커·비동기 H2D·각도 prefetch는 OFF였다. seed는 CPU 입력을 고정하며, native 난수 출력의 비트 단위 반복 일치는 판정하지 않았다. [실행 조건 및 해시](../../Artifacts/DivergenceRuntime/native-post-20261122-ten-104729-a2-r1/manifest.json)

시작 유휴 기준은 CPU 최대 15%, GPU 최대 5%였다. 세 실행에서 유휴 CPU 최대는 각각 13.1/10.2/11.6%, GPU는 모두 0%였다. 외부 UE 프로세스가 관측되지 않았다. 10Hz에서 10초 예열 후 30초 동안 각각 300개 예정 슬롯을 조사했다. 전체 지연은 같은 캡처의 최초 요청에서 마지막 센서 ready까지의 경과 시간이며, 외부 토픽 수신은 같은 장면 시각으로 별도 확인했다. p95는 완료 배치들을 정렬해 nearest-rank로 구했다.

| seed | 완료 | 전체 평균 / p95 / 최대(ms) | native 후처리 평균(ms) | 100ms 이상 | busy-drop / 미발급 | 원본 수신 | 측정 중 CPU / GPU 평균 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 104729 | 294 | 92.44 / 99.58 / 179.43 | 10.57 | 13 | 4 / 2 | 2,940/2,940 | 42.9% / 10.5% |
| 130363 | 300 | 81.69 / 87.78 / 114.24 | 8.65 | 1 | 0 / 0 | 3,000/3,000 | 37.1% / 9.9% |
| 155921 | 300 | 81.29 / 86.71 / 105.46 | 8.72 | 2 | 0 / 0 | 3,000/3,000 | 37.4% / 10.3% |
| 전체 | **894** | **85.09 / 96.01 / 179.43** | **9.31** | **16** | **4 / 2** | **8,940/8,940** | |

후처리의 호스트 경과 시간은 p95 12.56ms, 최대 15.28ms였다. 후보 준비는 평균 36.70ms, p95 40.42ms, 최대 114.98ms였다. 100ms 이상 16건 중 첫 seed에 13건이 모였고 busy-drop·미발급도 모두 그 실행에서 발생했다. 측정 구간에서 실행 실패는 0건이었다. 세 seed의 측정은 이 혼합 경로의 지연 분포를 보여주며 이전 CPU Noise 3종 실행과는 노이즈 실행 조건이 다르다. [측정 원시 자료 집계 및 실행 ID](../../Artifacts/DivergenceRuntime/native-post-batch-20261122-01/summary.json)

## 제출 감사와 시각 확인

World·장면 시각별 실제 native 호출에 센서 ID·sequence·참여량을 대조했다. 예열 포함 392 + 399 + 399 = 1,190개 완료 배치에 중심 1회, 보조 1회, 후처리 1회, 통합 발행 1회로 총 4,760회였다. 센서별 추가 호출은 0회였다. 후처리는 활성 9센서의 총 12,436,796점을 처리했다. 같은 그래프 안에서 세 프로필을 유지했으며 Off 센서는 그대로 발행했다. 측정 구간만 집계하면 각 단계 894회다. 실행 시 소스 스냅샷의 직접 호출 위치까지 검사해 관찰점을 우회하는 호출과 예상하지 않은 단계를 회귀로 취급한다. [104729 제출](../../Artifacts/DivergenceRuntime/native-post-20261122-ten-104729-a2-r1/graph-submissions.json) · [130363 제출](../../Artifacts/DivergenceRuntime/native-post-20261122-ten-130363-a2-r1/graph-submissions.json) · [155921 제출](../../Artifacts/DivergenceRuntime/native-post-20261122-ten-155921-a2-r1/graph-submissions.json)

별도 정적 PIE에서 RViz2가 원본 토픽을 직접 구독했다. 4센서와 10센서 모두 화면과 인코딩 결과의 8/8 프레임이 갱신됐다. 촬영 동안 4센서 각 토픽은 67–68회, 10센서는 각 69회 새 메시지를 수신했다. [4센서 화면](../../Artifacts/DivergenceRuntime/native-post-batch-20261122-01/visual-4-beam-a1/visual/beam-reference-4/000.jpg) · [10센서 화면](../../Artifacts/DivergenceRuntime/native-post-batch-20261122-01/visual-10-beam-a1/visual/beam-reference-10/000.jpg)

## 실행 이력과 재검사

첫 고정 실행은 CPU 전용으로 작성된 기존 후처리 시간 단언에서 실패했다. Unreal이 자동화 로그를 재출력할 때 이를 두 번째 GPU 제출로 잘못 읽던 문제도 확인했다. 경로별 단언과 실제 호출 로그 판독을 수정하고 양쪽 빌드와 회귀를 재실행했다. 최종 성능 실행은 원본 토픽 바이트 대조가 완료된 고정 4센서 결과에 연결했다. [최초 실패 기록](../../Artifacts/DivergenceRuntime/native-post-20261122-four-off-a1-r1/runner-result.json) · [실행 순서](../../Artifacts/DivergenceRuntime/native-post-batch-20261122-01/Finish.ps1)

수집 뒤 오프라인 검사기도 점검했다. 3개 고정 조건의 원본 복사본에서 XYZ·거리·intensity 비교가 유한한지 명시적으로 검사해 저장된 결과와 일치함을 확인했다. 각 복사본에 NaN을 주입하면 검사가 실패했다. 제출 검사기 회귀는 잘못 포함된 Off 센서, 후처리 누락, 중복 제출도 검출한다.

기존 raw 재검사는 프로젝트 루트에서 다음과 같이 실행한다.

```powershell
python Scripts/Check-RGLNativePostFour.py Artifacts/DivergenceRuntime/native-post-20261122-four-payload-off-a2-r1
python Scripts/Check-RGLUnifiedGraphSubmissions.py Artifacts/DivergenceRuntime/native-post-20261122-ten-104729-a2-r1
python Artifacts/DivergenceRuntime/native-post-batch-20261122-01/Summary.py --final
```
