# DVG-MESH-YIELD-01 FrustumMask 발행 완료와 Worker 세부 계측

- 작업공간 `main`, 2026-11-07 (Asia/Seoul). UE 5.8 Win64, Ryzen 7 8845HS, RTX 4070 Laptop GPU(596.36), 고정 RGL 0.21.0, ROS 2 Jazzy.

## 핵심 개념과 설계

기준 마스크 `14`는 ROS 2 발행 그래프의 마지막 Yield에서 XYZ 크기를 확인한다. 마스크 `30`은 동일한 FrustumMask 통합 CPU·센서별 배치 발행에서 완료용 Yield에 `RGL_FIELD_INTENSITY_F32`만 전달하고 해당 필드의 크기를 확인한다. 고정 RGL에서 `rgl_graph_get_result_size`는 노드 완료를 기다리고, `YieldPointsNode`는 XYZ가 요청되면 별도로 호스트 캐시를 채운다. 완료용 노드는 여전히 ROS 2 publisher 뒤에 있다. 발행 format과 메시지 필드, timestamp, 센서별 topic, Native 잠금과 그래프 정리는 두 조건이 공유한다. [고정 RGL 결과 API](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/api/apiCore.cpp), [Yield 구현](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/graph/YieldPointsNode.cpp).

두 조건에서 Worker 잔차를 Scene 시간 설정, 원 ray와 설정 검증, 중심 query 요청 생성, 중심 hit 인덱스 생성, 선택 리턴 배열 복사, 발행 전 Native 재잠금 대기로 분리한다. 분리 시계는 Worker 경과 시간의 부분집합이고 기존 발행·query·선택 시계와 겹치지 않는다. 소계 외에는 잔차로 보존한다. 기존 병목과 측정 경계 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_TAIL_LATENCY_2026-11-06.md`).

## 트러블슈팅

Editor 빌드는 `UBA_ROOT`를 해당 실행 폴더에 두고 동시 컴파일 수를 2개로 제한했다. [Editor 빌드 로그](../../../../Artifacts/DivergenceRuntime/frustum-yield-20261107-01/GPEditor.log).

첫 Game 빌드는 로컬 실행에서 UBT 시작 직후 종료됐다. 성능 계측과 겹치지 않게 별도 호스트 프로세스에서 Win64 Development Game 빌드를 재시도해 통과했다. [Game 재시도 로그](../../../../Artifacts/DivergenceRuntime/frustum-yield-20261107-01/GP-retry.log).

## 자동화 테스트 결과

고정 pose 4센서에서 선택 리턴 CSV와 직접 구독한 PointCloud2의 layout·payload를 비교한다. 이동 10센서 World 재생성에서 마스크 `30` 3회 종료 후 `14` 3회를 실행한다. 각 반복은 10초 예열과 30초 정상 계측이며, 조건과 판정 경계는 실험 프로토콜을 따른다. [실험 프로토콜](../../../EXPERIMENT_PROTOCOL.md).

관련 기능 회귀 **15/15**를 통과했다. 고정 pose 4센서에서 선택 리턴 CSV **4,637행**과 4개 원본 PointCloud2 topic의 layout·payload 해시가 조건 간 일치했다. 각 조건에서 수신한 공통 capture stamp는 `14` 35개, `30` 38개였다. [기능 회귀](../../../../Artifacts/DivergenceRuntime/dvg-yield-contract-20261107-01/runner-result.json), [출력 동일성](../../../../Artifacts/DivergenceRuntime/frustum-yield-20261107-01/parity-01.json).

StreetCanyon, 10센서×1,224 ray, FIRST, Noise OFF, H/V 전각 0.15°, 보조 한도 57, 실제 PIE NullRHI와 원본 ROS 2를 고정했다. 동일 Editor 바이너리·소스·map·Native DLL·GPU 드라이버에서 `30`을 먼저 실행했다. 조건마다 서로 다른 World 3개를 사용했고, 두 조건 모두 시작 GPU 평균 0%로 유휴 검사를 통과했다. 계측 중 시스템 GPU 평균은 반복별 1.79–2.04%였다. 두 조건 모두 10개 원본 topic의 수신·공통 capture stamp, Automation, capture·Worker 시간 회계를 통과했다. 움직이는 씬의 리턴 비교에는 실제 요청 시각이 개입하므로 exact 비교의 근거는 별도의 고정 pose 게이트다. [원시 A/B와 분리 시계](../../../../Artifacts/DivergenceRuntime/frustum-yield-20261107-01/recreate-ab-01.json).

| 조건 / 반복 | 완료 배치 | 평균 (ms) | p95 (ms) | 최대 (ms) | 100 ms 이상 |
| --- | ---: | ---: | ---: | ---: | ---: |
| XYZ 1 | 282 | 93.92 | 102.11 | 107.51 | 30 |
| XYZ 2 | 291 | 91.78 | 99.60 | 112.34 | 13 |
| XYZ 3 | 286 | 93.11 | 101.58 | 108.59 | 20 |
| **XYZ 전체** | **859** | **92.93** | **101.48** | **112.34** | **63 (7.33%)** |
| Intensity 1 | 289 | 91.97 | 100.40 | 104.48 | 17 |
| Intensity 2 | 281 | 94.29 | 104.27 | 129.67 | 39 |
| Intensity 3 | 278 | 95.55 | 108.16 | 116.67 | 61 |
| **Intensity 전체** | **848** | **93.91** | **104.48** | **129.67** | **117 (13.80%)** |

전체 행은 세 반복의 정상 구간에 발급돼 10센서가 모두 완료한 배치를 합쳐 직접 집계했다. 기준과 변경의 미발급 슬롯은 30 → 41개였고 busy-drop은 각 11개였다. Native 발행 서비스 평균은 22.52 → 22.80 ms, p95는 26.07 → 26.35 ms였다. 1회차는 개선됐고 2·3회차는 악화돼 이 A/B에서 Intensity의 성능 이득은 확인되지 않았다. Intensity의 최대 배치에서 같은 반복의 100 ms 미만 배치 평균 대비 후보 구성 +9.42 ms, 발행 서비스 +7.41 ms, 원 ray·설정 검증 +5.72 ms, 결과 매핑 +4.84 ms가 함께 늘었다. 발행용 Yield 하나에 전체 최대 차이를 귀속할 수 없다.

| Worker 구간 평균 | XYZ | Intensity |
| --- | ---: | ---: |
| 원 ray·설정 검증과 상한 확인 | 11.13 ms | 11.31 ms |
| 첫 Scene 시간 설정 | 4.66 ms | 4.35 ms |
| 중심 query 요청 구성 | 0.53 ms | 0.48 ms |
| 중심 hit 인덱스 | 0.10 ms | 0.09 ms |
| 선택 결과 배열 복사 | 0.13 ms | 0.13 ms |
| 발행 전 두 번째 Native 잠금 대기 | 0.008 ms | 0.006 ms |
| 분리 이후 잔차 | 1.06 ms | 1.06 ms |
| 이전 방식의 잔차 합계 | 17.62 ms | 17.43 ms |

원 ray·설정 검증 시계에는 문자열 키·중복 검사와 설정 검증이 포함된다. 첫 Scene 시간 설정 시계에는 고정 RGL의 전역 그래프 동기화도 포함된다. 두 구간은 기존 잔차의 대부분을 차지했고, 이 시험의 Worker 재잠금 대기는 작았다.

## 커밋 확정 근거

출력과 반복 측정의 회계를 검증했다. 후속 성능 비교의 기준은 XYZ `14`이며 Intensity `30`은 실험 마스크로 재현할 수 있다. 두 조건 모두 최대 100 ms 미만 목표에 미달했다. 다음 우선순위는 원 ray 검증과 첫 Scene 시간 설정의 내부 비용을 더 좁히는 것이다.

공통 마스크 열거의 완료용 Yield 비트를 메쉬 기하 코드와 함께 보존한다. 발행 graph와 Worker 계측은 운영 런타임의 별도 반영 범위다. 공통 소스 빌드·회귀 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/geometry-verification.json`)

2026-11-14 [검증] 공통 capture·Scene·통합 운영 소스에 연결했다. 분리한 소스에서 Editor·Game 빌드, RGL 기능 회귀 및 ROS 2 원본 수신을 검증했다. 운영 단계와 재검증 근거 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceRuntime_2026-11-14/README.md`)
