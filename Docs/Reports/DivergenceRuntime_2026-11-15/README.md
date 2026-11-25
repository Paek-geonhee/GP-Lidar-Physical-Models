# 발산 운영 런타임 10센서 재검증

2026-11-15 · StreetCanyon · UE 5.8 Win64 Development · RGL 0.21.0 · RTX 4070 Laptop GPU 596.36 · ROS 2 Jazzy · Fast DDS UDPv4 · domain 42 · NullRHI

## 4cea7f2 Noise OFF 교차 시험

커밋에서 추출한 소스와 Content를 별도 폴더에 복원해 Editor를 새로 빌드했다. 실행마다 Editor와 PIE World를 재생성했다. 이동 10센서×1,224 ray, FIRST, 수평·수직 전각 0.15°, 메쉬 보조 광선 상한 57, 요청 10 Hz, 예열 10초·측정 30초를 고정했다. Native는 통합 비동기 RGL의 내장 발산이다.

1. Native → FrustumMask → EllipticalCone
2. FrustumMask → EllipticalCone → Native
3. EllipticalCone → Native → FrustumMask

Native 실행에서 기존 하네스가 별도 World에 zero·Native·CPU 세 구간을 실행한다. 이 보고서는 Native 구간만 집계한다. 각 Noise OFF Native의 fixture seed는 104729이며 두 CPU 경로는 회차별 104729/130363/155921를 사용했다. 이 조건은 Noise가 비활성이다.

| 순서 | 경로 | p95 (ms) | 최대 (ms) | ≥100 ms | busy-drop / 실제 요청 | 미발급 | ROS 2 토픽 | 측정 중 CPU / GPU 평균 |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | Native RGL | 61.69 | 80.85 | 0 | 0 / 300 | 0 | 10/10 | 22.29% / 1.18% |
| 2 | FrustumMask 238 | 79.19 | 151.83 | 2 | 0 / 300 | 0 | 10/10 | 27.77% / 2.54% |
| 3 | EllipticalCone all | 68.20 | 76.94 | 0 | 0 / 300 | 0 | 10/10 | 20.36% / 2.00% |
| 4 | FrustumMask 238 | 70.68 | 78.78 | 0 | 0 / 300 | 0 | 10/10 | 23.11% / 2.04% |
| 5 | EllipticalCone all | 64.46 | 77.22 | 0 | 0 / 300 | 0 | 10/10 | 22.54% / 2.00% |
| 6 | Native RGL | 53.63 | 143.80 | 1 | 0 / 300 | 0 | 10/10 | 16.11% / 1.17% |
| 7 | EllipticalCone all | 69.12 | 74.06 | 0 | 0 / 300 | 0 | 10/10 | 21.29% / 2.00% |
| 8 | Native RGL | 54.39 | 133.76 | 1 | 0 / 300 | 0 | 10/10 | 16.96% / 1.00% |
| 9 | FrustumMask 238 | 72.43 | 77.33 | 0 | 0 / 300 | 0 | 10/10 | 24.12% / 2.00% |

| 경로 | 반복 | 완료 | 평균 (ms) | p95 (ms) | 최대 (ms) | ≥100 ms | busy-drop / 실제 요청 | 미발급 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Native RGL | 3 | 900 | 49.01 | 54.72 | 143.80 | 2 | 0 / 900 | 0 |
| FrustumMask 238 | 3 | 900 | 64.48 | 75.67 | 151.83 | 2 | 0 / 900 | 0 |
| EllipticalCone all | 3 | 900 | 59.18 | 68.32 | 77.22 | 0 | 0 / 900 | 0 |

p95는 전체 완료 배치를 정렬한 최근접 순위, 최대·100 ms 이상은 완료 배치의 관측치다. 지연은 최초 capture 요청부터 10센서 마지막 Native 발행 완료까지이며, 외부 구독은 별도 점검했다. busy-drop은 발급된 유효 배치 요청 중 사용 중으로 거절된 횟수다. Game Thread가 발급하지 못한 10 Hz 슬롯은 미발급에 집계했다.

메쉬 경로 중 EllipticalCone all의 합산 p95가 낮았다. EllipticalCone의 p95는 Native보다 24.9% 높았다. 이 결과는 동일 장면의 Noise OFF 운용 비교다.


## 동일 자세 FIRST 리턴

고정 4센서 기능 시험에서 동일 자세·빔 설정의 원본 PointCloud2를 센서와 ray_idx로 비교했다. Native payload는 두 실행에서 반복 일치했다. 메쉬별 내부 sample·리턴 기록은 두 경로 간 불일치가 있었다. ROS 2 payload에는 Native의 실제 target entity ID가 없다.

| 비교 | 좌/우 리턴 수 | 공통 ray | 왼쪽만 / 오른쪽만 | 거리·XYZ·intensity 값 일치 | 허용치 3개 모두 충족 | 완전 일치 payload |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Native RGL / FrustumMask 238 | 4,643 / 4,637 | 4,637 | 6 / 0 | 0 | 18 | 0 / 4 |
| Native RGL / EllipticalCone all | 4,643 / 4,637 | 4,637 | 6 / 0 | 0 | 16 | 0 / 4 |
| FrustumMask 238 / EllipticalCone all | 4,637 / 4,637 | 4,637 | 0 / 0 | 2 | 21 | 0 / 4 |

진단 허용치는 거리 1 mm, XYZ 축별 2 mm, intensity 0.01이다. Native 발산이 내보내는 XYZ와 메쉬 경로의 실제 표적 위치를 함께 비교하므로, 이 표는 출력 일치 판단에 사용한다. 물리적으로 올바른 지점을 평가하려면 가려진 표면과 중심 miss의 실제 교차를 별도로 대조해야 한다. 이동 시험에서는 서로 다른 World에서 실제 시각에 위치를 갱신하므로 원본 수신과 배치 회계만 확인했다.

## 실행 환경과 근거

기본 Fast DDS 전송의 선행 시험이 첫 요청 직후 두 번 멈췄다. 스택에서는 Game Thread의 Scene 잠금 대기와 Fast DDS 내부 대기가 관찰됐다. 두 시험 프로세스의 로그를 보존하고 종료했다. 발행·구독의 전송을 함께 UDPv4로 지정한 세션에서 선행 시험이 통과했다. 모든 성능 비교 조건에 같은 전송을 적용했다.

- [4cea7f2 원시 실행 목록, 바이너리 해시, 통계와 출력 비교](noise-off.json)
- [이전 마스크 110/238 교차 측정](../DivergenceStorage_2026-11-14/README.md)
- [이전 비대칭 빔·부분 가림 리턴 비교](../DivergenceComparison_2026-11-14/README.md)

## CPU Noise 결합 시험

4cea7f2의 장면·발산에 기존 작업 트리의 CPU Noise 런타임을 더한 별도 빌드를 사용했다. 실험 전용 하네스에서 FIRST/LAST를 지정하고 4센서 기능 시험에서 선택 리턴 종류 및 각 Noise 처리 단계의 실제 출력을 확인했다. 당시 렌더·씬·Native RGL DLL과 전송 설정을 동일하게 유지했다.

CPU Angular-ray, CPU Angular-hitpoint, CPU Distance 모두 활성. 기존 센서 그룹 A/B/C(각 3대)와 Noise OFF 1대, 빔 전각 0.5°, 예산 57, 마스크 238, 원뿔 all, World 및 Editor 재생성, 10초 예열과 30초 측정, 10 Hz를 적용했다. RGL은 실제 교차·intensity·ROS 2 발행을 담당했다. Angle prefetch는 OFF다. 빔 폭과 바이너리가 다른 위 Noise OFF 비교와의 차이를 Noise 단독 비용으로 해석할 수 없다.

| Noise 프로파일 | Angular-ray H/V σ | Angular-hitpoint H/V σ | Distance σ 기준값 |
| --- | ---: | ---: | ---: |
| A (3대) | 0.1° | 0.05° | 0.01 m |
| B (3대) | 3° | 0.15° | 0.03 m |
| C (3대) | 10° | 0.35° | 0.08 m |
| Off (1대) | 비활성 | 비활성 | 비활성 |

활성 센서에 Angular-ray 평균 0°, Angular-hitpoint 평균 0.01°, Distance 평균 0.005 m 및 σ 증가율 0.002 m/m를 적용했다. CPU 난수 seed는 각 반복에서 104729, 130363, 155921로 고정했다. CPU Noise의 계산 최적화 모드는 CachedHashAndGeometry다.

| 경로 | 리턴 | 반복 | 완료 | 평균 (ms) | p95 (ms) | 최대 (ms) | ≥100 ms | busy-drop / 실제 요청 | 미발급 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| FrustumMask 238 | FIRST | 3 | 897 | 77.58 | 87.06 | 101.67 | 2 | 3 / 900 | 0 |
| EllipticalCone all | FIRST | 3 | 900 | 72.71 | 81.50 | 105.37 | 1 | 0 / 900 | 0 |
| FrustumMask 238 | LAST | 3 | 896 | 79.23 | 90.42 | 115.46 | 4 | 4 / 900 | 0 |
| EllipticalCone all | LAST | 3 | 898 | 72.97 | 85.78 | 101.86 | 1 | 2 / 900 | 0 |

| 순서 | 조건 | p95 (ms) | 최대 (ms) | ≥100 ms | busy-drop / 실제 요청 | 미발급 | ROS 토픽 | 측정 중 CPU / GPU 평균 |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | FrustumMask 238 FIRST | 82.95 | 89.66 | 0 | 0 / 300 | 0 | 10/10 | 25.00% / 3.79% |
| 2 | EllipticalCone all FIRST | 80.17 | 105.37 | 1 | 0 / 300 | 0 | 10/10 | 23.78% / 3.93% |
| 3 | FrustumMask 238 LAST | 84.63 | 91.84 | 0 | 0 / 300 | 0 | 10/10 | 24.24% / 3.54% |
| 4 | EllipticalCone all LAST | 80.37 | 86.79 | 0 | 0 / 300 | 0 | 10/10 | 21.24% / 3.72% |
| 5 | EllipticalCone all LAST | 79.99 | 85.79 | 0 | 0 / 300 | 0 | 10/10 | 23.58% / 3.86% |
| 6 | FrustumMask 238 LAST | 95.64 | 115.46 | 4 | 4 / 300 | 0 | 10/10 | 28.53% / 3.86% |
| 7 | EllipticalCone all FIRST | 81.30 | 90.76 | 0 | 0 / 300 | 0 | 10/10 | 24.26% / 4.00% |
| 8 | FrustumMask 238 FIRST | 87.49 | 101.52 | 1 | 1 / 300 | 0 | 10/10 | 26.41% / 3.71% |
| 9 | EllipticalCone all FIRST | 82.85 | 91.00 | 0 | 0 / 300 | 0 | 10/10 | 24.27% / 3.93% |
| 10 | FrustumMask 238 FIRST | 87.80 | 101.67 | 1 | 2 / 300 | 0 | 10/10 | 27.83% / 3.79% |
| 11 | EllipticalCone all LAST | 89.46 | 101.86 | 1 | 2 / 300 | 0 | 10/10 | 25.39% / 3.86% |
| 12 | FrustumMask 238 LAST | 86.44 | 93.75 | 0 | 0 / 300 | 0 | 10/10 | 26.86% / 3.79% |

| 4센서 선행 조건 | 실제 선택 리턴 | 원본 토픽 | 공통 ROS 2 타임스탬프 |
| --- | ---: | ---: | ---: |
| FrustumMask 238 FIRST | 4,637 | 4/4 | 38 |
| EllipticalCone all FIRST | 4,637 | 4/4 | 38 |
| FrustumMask 238 LAST | 4,638 | 4/4 | 38 |
| EllipticalCone all LAST | 4,636 | 4/4 | 38 |

각 게이트는 원래 ray에 대해 하나의 리턴과 지정한 FIRST/LAST 타입을 확인했다. 그룹 A/B/C에서는 세 CPU Noise 단계에 각각 변화가 관찰됐고 Off 그룹은 세 단계 모두 입력을 보존했다.

[CPU Noise 결합 바이너리·소스, 선택 리턴 및 원시 성능 근거](cpu-noise.json)

`dvg-cpu-noise-261115-s6-r2-frustum-last-a1`은 원본 수신에 성공했으나 요청 로그와 캡처 수가 일치하지 않아 성능 집계에서 제외했다. 원본은 보존했고 같은 순서·seed·조건으로 새 실행 ID를 사용했다.

### CPU Noise 결합 판정

- FIRST 합산 p95는 EllipticalCone all가 낮았다. FrustumMask 87.06 ms, EllipticalCone 81.50 ms다. 반복별 p95는 EllipticalCone이 3/3회 낮았다.
- LAST 합산 p95는 EllipticalCone all가 낮았다. FrustumMask 90.42 ms, EllipticalCone 85.78 ms다. 반복별 p95는 EllipticalCone이 2/3회 낮았다.

FIRST는 조건을 만족할 때 단일 최솟값 선택 최적화를 사용한다. LAST는 거리 정렬 경로를 사용하며 EllipticalCone은 먼 표면 쪽 조준점을 찾는다. 정책 차이는 후보 구성, 실제 교차량과 선택 비용을 함께 바꿀 수 있다.

## 판정 범위

같은 commit의 교차 성능과 동일 자세에서의 리턴 차이, CPU Noise와의 결합 동작을 평가했다. 실제 수신 오류·실험 시작 유휴 초과·시스템 부하가 오른 구간은 실행별 근거에 남겼다. 전체 물리 검증과 실센서 검증은 별도 단계다.

두 메쉬 방식 중 **EllipticalCone all을 센서별 발산의 우선 후보로 평가한다.** Noise OFF에서 p95가 세 회차 모두 FrustumMask보다 낮았고, 900배치에서 100 ms 이상 지연이 한 건도 없었다. CPU Noise 결합에서는 FIRST와 LAST 모두 합산 p95가 낮았으나, LAST 세 번째 회차에서 FrustumMask의 p95가 낮았고 FIRST 관측 최대값은 EllipticalCone이 더 컸다. Native의 Noise OFF p95와 고정 자세에서 관찰된 리턴 차이는 남아 있다. 경로 채택 전에는 중심 miss·부분 가림에서의 후보 누락과 CPU Noise 결합 시 최대 지연을 개선하고 다시 평가해야 한다.
