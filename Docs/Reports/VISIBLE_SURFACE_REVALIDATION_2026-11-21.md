# VisibleSurface 재검증과 헤드리스 PIE·RViz2 기록

실험일: 2026-11-21(KST). 실행 ID: `isolated-revalidation-20261121-01`. 상태: 기능 `[검증]`, 반복 성능 `[측정]`, 방문 순서 기본 적용 `[보류]`.

방문 순서 ON은 세 쌍 모두 평균 지연을 줄였다. 합산 평균은 **188.06→179.19 ms(4.7% 감소)**, p95는 **208.83→200.96 ms**, 관측 최대는 **222.48→210.25 ms**였다. 다만 seed 130363의 p95가 2.21 ms 증가해 반복별 비악화 조건을 충족하지 못했다. `-RGLDvgVisibleNearFirst` 기본 OFF를 유지한다. 평균 60 ms·관측 최대 약 80 ms 목표도 미달이다.

새 World 성능 실행 12회에서 완료 2,210배치의 원본 10토픽 메시지 **22,100/22,100개**를 수신했다. 처리 실패·기대 stamp 누락은 0건이었다. 실제 기하·출력·오류·종료 및 4→10센서 RViz2 live 검사를 통과했다. 11월 20일의 경합 가능성이 있는 수치와 합산하지 않았다.

## 실행 조건과 근거

- UE 5.8.4, Win64 Development Editor, MSVC 19.44.35229, SDK 10.0.22621.0. AMD Ryzen 7 8845HS, RAM 32 GB, RTX 4070 Laptop GPU, 드라이버 596.36. 고정 RGL 0.21.0 계열 DLL·CUDA 12.8·ROS 2 Jazzy, `rmw_fastrtps_cpp`, domain 42, UDPv4.
- StreetCanyon, 센서당 1,224광선, 거리 0.01–100 m, 요청 10 Hz, LAST, H/V 빔 전각 각각 0.5°, 공통 마스크 238. CPU Angular-ray·Angular-hitpoint·Distance와 통합 발행 ON. 상주 워커·비동기 요청 H2D·Angular-ray 선계산 OFF.
- 운영 경로는 EllipticalCone all/보조 상한 57 대 VisibleSurface/상한 1이다. 방문 순서 비교는 같은 VisibleSurface/1에서 OFF/ON만 바꾼다. 센서별 입력·원래 토픽·로컬 frame·native intensity를 유지했다.
- 각 조건에서 새 Editor·새 World, 10초 예열 후 30초 계측. seed 104729/130363/155921을 같은 쌍 안에서 고정하고 A→B/B→A/A→B로 실행했다.
- 시작 유휴 `strict-v1`: 1초 수준 10표본의 CPU 최대 ≤15%, GPU 최대 ≤5%. 유휴 미달 12시도(4센서 2, 운영 7, 방문 순서 3)는 보존하고 성능 집계에서 제외했다.
- 실행 중 자원 표본마다 UE Editor 이름과 전체 명령 인자를 검사했다. 해당 raw 경로와 `-NullRHI`로 식별한 자체 프로세스만 관측됐고, 다른 UE Editor 관측은 0건이었다. 이는 주기적 표본이며 모든 백그라운드 작업이나 짧은 경합을 배제하는 연속 추적은 아니다.
- 런타임 소스는 이번 재개에서 변경하지 않았다. 모듈 소스 88파일·Editor/native DLL·맵·엔진/도구 체계가 이전 기능 게이트와 일치해 기존 Editor/Game 빌드를 사용했다. 새로운 빌드 통과로 표현하지 않는다.

[소스·바이너리 동일성](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/source-binary-identity.json) · [전체 검사 연결](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/final-validation.json) · [채택 판정](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/adoption-verdict.json)

최종 산출물은 사용자 후속 지시를 반영한 [마크다운·실제 RViz2 미디어 검사](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/delivery-validation.json)를 따른다. 브라우저 보고서 캡처는 산출물에서 제외했다.

CPU Noise는 4센서 A/B/C/Off를 10센서 3/3/3/1로 확대했다. Off는 Noise 비활성이고, 이번 비교의 Divergence는 모든 센서에서 활성이다.

| Noise 설정 | A | B | C | Off |
| --- | ---: | ---: | ---: | --- |
| Angular-ray H/V 표준편차 (°) | 0.1 | 3 | 10 | 비활성 |
| Hitpoint H/V 표준편차 (°) | 0.05 | 0.15 | 0.35 | 비활성 |
| Distance 기본 표준편차 (m) | 0.01 | 0.03 | 0.08 | 비활성 |

Angular-ray 평균 0°, Hitpoint 평균 0.01°, Distance 평균 0.005 m·거리당 표준편차 증가 0.002를 적용했다. Native intensity 기본값 100·ReflectivityAlpha 0.1을 유지했다. 전체 물리 모듈의 통계 검증 완료를 뜻하지 않는다.

## 실제 제출 구조

```mermaid
flowchart LR
 A["센서 pose·설정 snapshot<br>CPU Angular-ray"] --> B["전체 센서 중심 광선<br>공유 RGL query 1회"]
 B --> C["BVH·Frustum 후보<br>Cone 조준·가림·재조준"]
 C --> D["전체 센서 보조 광선<br>공유 RGL query 1회"]
 D --> E["리턴 선택<br>CPU Hitpoint·Distance<br>native intensity 유지"]
 E --> F["모든 센서 최종 점군 확보"]
 F --> G["ray index·불변 메타데이터로<br>센서별 분할·로컬 변환"]
 G --> H["공유 발행 그래프 1회<br>원래 센서별 10토픽"]
```

완료 배치 모두에서 중심·보조 query 합계 2회, 발행 제출 1회를 확인했다. 센서마다 Raytrace 그래프를 따로 실행하는 구조가 아니다. 이 회계는 RGL query/발행 제출이며 CUDA Graph나 실제 CUDA 커널 개수·시작 시각의 새 추적 결과로 해석하지 않는다.

## 기능·오류·종료 게이트

| 검사 | 새 실행 결과 |
| --- | --- |
| 실제 RGL 기하 | OFF/ON 각각 32조건 통과, 결과 CSV 32/32 일치 |
| 고정 4센서 원본 동등성 | 같은 capture sequence의 layout+payload 144개 일치, 네 토픽 공통 36개 sequence |
| 고정 4센서 계측 구간 수신 | Cone 120/120, Visible OFF 120/120, ON 112/112개 |
| CPU Noise 3종 | A/B/C 각각 주입·Hitpoint·Distance 변화 확인, Off identity |
| 발행 오류·수명 | OFF/ON 각각 오류 주입→같은 World 복구, 빈 배치, 단일 센서·재등록, pending PIE 종료·새 World 복구 통과 |
| 관련 RGL 회귀 | 28/28, 경고·실패 0 |

기능 실행의 busy-drop은 성능 판정에 사용하지 않았다. 독립 CPU 12그룹과 Editor/Game 빌드의 기존 성공 기록은 소스 동일성으로 연결했고, 실제 기하·PIE·ROS·오류·종료는 새로 실행했다.

[4센서 출력](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/four-output-comparison.json) · [기하 OFF](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/geometry-base/result.json) · [기하 ON](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/geometry-near/result.json) · [종료 ON](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/lifecycle-near/result.json) · [일반 회귀](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/regression-all/result.json)

## 10센서 운영 경로 3쌍

지연은 ms, 부하는 %다. CPU·GPU는 계측 구간의 시스템 평균/최대이며, 경로 자체의 작업량 차이도 포함한다. 각 행은 별도 새 World다.

| Seed | 경로 | 전체 평균 / p95 / p99 / 최대 | CPU 평균/최대 | GPU 평균/최대 | 완료 / busy-drop / 미발급 | 원본 수신 |
| --- | --- | --- | --- | --- | --- | --- |
| 104729 | Cone 57 | 81.94 / 89.99 / 96.09 / 100.65 | 25.5/39.5 | 29.8/35 | 298/2/0 | 2980/2980 |
| 104729 | Visible 1 | 185.00 / 191.11 / 195.51 / 199.70 | 61.4/68.1 | 7.0/13 | 150/150/0 | 1500/1500 |
| 130363 | Visible 1 | 185.87 / 194.09 / 196.32 / 203.29 | 62.0/70.9 | 5.9/12 | 150/150/0 | 1500/1500 |
| 130363 | Cone 57 | 80.38 / 87.82 / 94.13 / 96.36 | 24.4/34.8 | 28.8/42 | 299/1/0 | 2990/2990 |
| 155921 | Cone 57 | 80.16 / 87.73 / 90.36 / 98.49 | 23.6/39.1 | 33.4/42 | 300/0/0 | 3000/3000 |
| 155921 | Visible 1 | 187.39 / 209.08 / 220.71 / 259.84 | 61.0/74.1 | 5.5/12 | 145/144/11 | 1450/1450 |

합산 평균은 Cone 80.83 ms, Visible 186.07 ms였다. 완료는 897/445, busy-drop은 3/444, 미발급은 0/11이었다. 알고리즘과 운영 광선 예산의 결합 효과를 비교했으며, 같은 상한에서의 성능 차이는 분리하지 못한다.

[운영 6회 원시 집계](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/operating-summary.json)

## 방문 순서 OFF/ON 3쌍

| Seed | 순서·모드 | 전체 평균 / p95 / p99 / 최대 (ms) | CPU 평균/최대 (%) | GPU 평균/최대 (%) | 완료 / busy-drop / 미발급 | 원본 수신 |
| --- | --- | --- | --- | --- | --- | --- |
| 104729 | 1 OFF | 190.44 / 211.70 / 218.89 / 219.51 | 59.8/66.9 | 5.6/12 | 137/137/26 | 1370/1370 |
| 104729 | 2 ON | 180.40 / 202.65 / 205.18 / 207.77 | 61.5/72.4 | 6.1/10 | 147/147/6 | 1470/1470 |
| 130363 | 1 ON | 178.59 / 197.67 / 207.91 / 208.53 | 60.3/66.2 | 6.5/12 | 147/147/6 | 1470/1470 |
| 130363 | 2 OFF | 186.30 / 195.46 / 209.82 / 217.37 | 61.3/71.2 | 5.0/13 | 147/148/5 | 1470/1470 |
| 155921 | 1 OFF | 187.60 / 206.90 / 211.96 / 222.48 | 61.2/71.4 | 4.0/11 | 144/145/11 | 1440/1440 |
| 155921 | 2 ON | 178.57 / 199.55 / 209.82 / 210.25 | 60.0/79.1 | 6.7/16 | 146/147/7 | 1460/1460 |

쌍별 CPU 평균 차이(ON−OFF)는 +1.69/−1.01/−1.23%p, GPU는 +0.50/+1.54/+2.75%p였다. 첫 쌍은 특히 가까운 평균 부하에서 개선됐고, 마지막 쌍의 ON CPU 최대 79.1% 등 순간 부하 차이는 남았다. 자원이 완전히 동일했다고 판정하지 않는다.

예정 900슬롯에서 OFF는 완료 428·busy-drop 430·미발급 42, ON은 완료 440·441·19였다. busy-drop+미발급은 **472→460**이었다. 실제 발급 수가 858→881로 달라져 busy-drop 원시 건수와 예정 슬롯 대비 누락을 구분한다.

평균·p99·관측 최대와 누락 비악화는 세 쌍 모두 확인했다. p95는 두 쌍에서 감소했고 seed 130363에서 195.46→197.67 ms로 증가했다. 반복별 p95 비악화 기준 미충족으로 기본 적용은 보류한다.

[방문 순서 6회 집계](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/order-summary.json)

## 단계별 비용과 다음 병목

같은 경로 OFF/ON 완료 배치 합산 평균이다. 서비스 구간은 호스트 처리·대기·복사를 포함하며 순수 GPU 커널 시간이 아니다.

| 구간 | OFF (ms) | ON (ms) | 해석 |
| --- | ---: | ---: | --- |
| 전체 배치 | 188.063 | 179.191 | 요청부터 결과·발행 완료 |
| 후보 준비 | 148.105 | 138.787 | 약 6.3% 감소, ON 전체의 약 77.5% |
| entity BVH 구축 | 1.786 | 1.806 | 후보 준비 안에 포함 |
| 중심 교차 서비스 | 6.498 | 6.492 | 공통 중심 query |
| 보조 교차 서비스 | 5.055 | 5.124 | 공통 보조 query |
| CPU 노이즈 후처리 | 2.659 | 2.628 | CPU Hitpoint·Distance |
| 발행 준비 | 3.399 | 3.492 | 최종 분할·로컬 변환·입력 구성 등 |
| 첫 발행 제출→native 완료 | 7.688 | 7.855 | 외부 subscriber 수신과 별도 |
| 후보 탐색 누적 | 852.228 | 863.408 | 병렬 작업의 시간 합 |
| 가림·재조준 누적 | 832.213 | 711.304 | 약 14.5% 감소, 가림 검사와 재조준 포함 |
| 묶음 실행 누적 | 1698.991 | 1589.229 | 배치 벽시계에 더하지 않음 |
| 묶음 최대 실행 평균 | 12.611 | 11.904 | 배치마다 가장 긴 묶음 |
| dispatch→묶음 시작 최대의 평균 | 136.611 | 127.586 | 앞선 묶음 실행도 포함, 순수 OS queue wait 아님 |

후보는 전체 센서 배열을 64광선 단위로 나눈 병렬 묶음에서 처리한다. 센서마다 native Raytrace를 제출하는 방식과 구분한다. 누적 시간들은 병렬 중첩을 포함하며 위 표 전체를 합해 배치 지연을 계산할 수 없다.

운영 비교의 최대 259.84 ms 배치는 후보 준비 210.60 ms였다. 방문 순서 ON의 최대 210.25 ms 배치는 후보 165.18 ms·보조 서비스 5.47 ms였다. 11월 20일의 보조 서비스 약 97.57 ms 꼬리는 이번 ON 최대에서 재현되지 않았다. 실제 첫 CUDA 커널 시각은 이번에 새로 계측하지 않아 커널 원인이나 스케줄링 원인을 확정하지 않는다.

[꼬리 배치·인접 자원 표본](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/tail-batches.json)

## 헤드리스 PIE와 실제 RViz2 스크린샷

무렌더링 실제 PIE에서 생성한 원본 PointCloud2를 RViz2가 직접 구독했다. Checker 준비→모든 기대 토픽의 field·frame·stamp·유한값 검사→RViz2 실행→실제 창 캡처 순서다. TF만 정지 fixture의 실제 pose와 좌표 변환에서 만들었고 PointCloud2 replay·relay·XYZ/field 수정은 하지 않았다.

4센서 OFF/ON의 원본 수신·화면·미디어 QA를 통과한 뒤 10센서로 확대했다. 화면 모두 `Global Status: Ok`, 각 센서의 원본 display 활성과 점군 갱신을 확인했다. 캡처 중 모든 원본 토픽의 수신 수와 stamp가 증가했다.

| 센서·모드 | 승인 실행 ID | 원본 수신(예열 포함) | 별도 30초 구간 기대/수신 | PNG / GIF / MP4 |
| --- | --- | ---: | ---: | --- |
| 4 OFF | visual-4-base-a3 | 1488 | 1144/1144 | [PNG](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-4-base-a3/visual/visible-base-4/encoded-v1/000.png) · [GIF](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-4-base-a3/visual/visible-base-4/encoded-v1/live.gif) · [MP4](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-4-base-a3/visual/visible-base-4/encoded-v1/live.mp4) |
| 4 ON | visual-4-near-a1 | 1568 | 1192/1192 | [PNG](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-4-near-a1/visual/visible-near-4/encoded-v1/000.png) · [GIF](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-4-near-a1/visual/visible-near-4/encoded-v1/live.gif) · [MP4](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-4-near-a1/visual/visible-near-4/encoded-v1/live.mp4) |
| 10 OFF | visual-10-base-a1 | 1890 | 1440/1440 | [PNG](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-10-base-a1/visual/visible-base-10/encoded-v1/000.png) · [GIF](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-10-base-a1/visual/visible-base-10/encoded-v1/live.gif) · [MP4](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-10-base-a1/visual/visible-base-10/encoded-v1/live.mp4) |
| 10 ON | visual-10-near-a1 | 1960 | 1490/1490 | [PNG](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-10-near-a1/visual/visible-near-10/encoded-v1/000.png) · [GIF](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-10-near-a1/visual/visible-near-10/encoded-v1/live.gif) · [MP4](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-10-near-a1/visual/visible-near-10/encoded-v1/live.mp4) |

각 실행의 실제 창 8프레임·viewport 고유 프레임 8개·디코딩 영상 8프레임을 확인했다. 네 승인 실행 합계 32프레임이며 표시용 인코딩 재생률이나 RViz 화면의 fps를 센서 성능으로 보고하지 않는다. RViz 부하가 있는 이 실행들은 성능 12회와 분리했다.

### 4센서 ON 실제 화면

![4센서 ON 원본 RViz2 live 화면](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-4-near-a1/visual/visible-near-4/encoded-v1/000.png)

### 10센서 ON 실제 화면

![10센서 ON 원본 RViz2 live 화면](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01/visual-10-near-a1/visual/visible-near-10/encoded-v1/000.png)

4센서 OFF의 첫 두 시도는 PIE·원본 수신에는 통과했지만 창 준비/검토 확인 시점 문제로 시각 실행 완료에 실패했다. 원시 결과를 바꾸지 않고 a3에서 완료했다. a2의 캡처와 QA도 보존하되 승인 32프레임에는 포함하지 않았다.

사용자 후속 지시에 따라 결과 문서는 이 마크다운에 기록한다. 브라우저 결과 보고서의 스크린샷은 제공하지 않는다. `-NullRHI` PIE는 UE 3D 뷰포트를 렌더링하지 않으며, 위 PNG는 그 PIE 원본 출력을 구독한 실제 RViz2 창이다.

이번 시각 검사는 현재 통합 CPU 경로의 OFF/ON 범위다. 전체 개별 RGL·통합 native·통합 CPU 3경로, 모듈별 통계 정확도·같은 보조 상한·FIRST·동적 TF·실센서 비교를 완료한 것으로 표현하지 않는다.

## 다음 작업과 재현

다음 최적화 후보는 여전히 큰 후보 탐색·재조준의 중간 계산 재사용과 보수적 거리 경계 기각이다. 기능·원본 출력과 반복별 p95/p99/최대·예정 슬롯 누락을 같은 조건에서 확인한 뒤 채택한다. 동일 보조 상한 1 대 1과 FIRST 확대는 별도 비교로 유지한다. 이번 재개에서 두 번째 런타임 최적화를 추가하지 않았다.

실행기·분석기·checker·TF 출처·RViz 설정·캡처 해시는 [실행 폴더](C:/Users/user/Desktop/GP/Artifacts/DivergenceRuntime/isolated-revalidation-20261121-01)에 보존했다. 각 조건의 `manifest.json`, `captures.csv`, `boundaries.csv`, `receipt.json`, `resources.jsonl`, `gpu-telemetry.csv`, `ue-isolation.json`과 source snapshot을 확인할 수 있다. 시각 실행에는 `tf-provenance.json`, `semantic-live-ready.json`, `live-window-link.json`, `capture.json`, `media-qa.json`도 있다.
