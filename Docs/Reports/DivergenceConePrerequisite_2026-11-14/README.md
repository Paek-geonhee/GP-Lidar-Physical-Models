# EllipticalCone 0↔14 선행 교차 검증

StreetCanyon 이동 10센서×1,224 ray, FIRST, Noise OFF, 전각 H/V 0.15°, 보조 광선 최대 57. 동일한 UE 5.8 Win64 Development Editor 바이너리·RGL 0.21.0·ROS 2 Jazzy·NullRHI. Ryzen 7 8845HS, RTX 4070 Laptop GPU 드라이버 596.36. 타원 전용 최적화는 두 조건 모두 마스크 0이다. 공통 마스크 14는 기하 분류·메쉬 후보 병렬화·발행 완료 회수 분리를 활성화한다.

각 쌍의 순서는 0→14 / 14→0 / 0→14다. 104729/130363/155921의 seed를 각 쌍에서 공유하고 실행마다 Editor 및 World를 재생성했다. 예열 10초, 측정 30초, 목표 10 Hz. 여섯 실행의 시작 GPU 평균은 0%였고 기준 및 변경의 실제 계측 중 시스템 GPU 평균은 각각 0.93–1.28%, 2.00–2.31%였다. 시작 유휴 기준은 10초 평균 CPU ≤30%·GPU ≤10%였다.

| 공통 마스크 | 전체 평균 / p95 / 최대 (ms) | 후보 구성 (ms) | 원본 발행 서비스 (ms) | 완료 배치 | ≥100 ms / busy-drop / 미발급 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0 | 184.85 / 208.00 / 226.52 | 91.62 | 39.83 | 460 | 460 / 20 / 420 |
| 14 | 81.93 / 91.99 / 105.58 | 11.07 | 20.33 | 897 | 10 / 1 / 2 |

평균 지연은 55.7% 감소했다. 세 쌍 모두 전체 평균과 p95가 줄었다. 마스크 14는 세 번째 반복에서만 최대 100 ms를 넘었다. RGL 요청~회수는 10.09→9.50 ms였고 제출 ray는 배치 평균 40,522→40,518개였다. 최적화의 주효과는 CPU 후보 구성과 발행 서비스였다. [반복별 수치·실행 ID·해시](performance.json)

두 마스크의 기능 회귀 각각 26/26과 실제 RGL query/sample CSV 네 개의 바이트 일치를 확인했다. 고정 4센서의 리턴 4,637행 및 원본 ROS 2 네 토픽의 PointCloud2 layout·payload 해시가 일치했다. 기준 마스크의 고정 기능 검증은 시작 CPU 평균 31.34%에서 진행했고 성능 집계는 별도의 유휴 통과 6회만 사용했다. [출력 비교](output-parity.json)

원시 데이터는 `Artifacts/DivergenceRuntime/dvg-cone-prerequisite-cross-20261114-01-*`에 보존했다. Orchestration 및 재집계는 `Artifacts/DivergenceRuntime/cone-prerequisite-cross-20261114-01/run.ps1`과 `analyze.py`다. [선행 단계 기록](../../PhysicalModels/divergence/stage-records/DVG-MESH-OPT-01.md)
