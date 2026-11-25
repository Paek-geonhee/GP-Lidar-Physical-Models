# DVG-SERVICE-TIMING — CPU와 GPU 요청·회수 구간 재계측

- 상태: [측정·한정 검증]. 사용자 요청의 1회 반복 진단이며 전체 모듈 완료·정식 3반복 성능 판정을 대체하지 않는다.
- 목적/비범위: 1·2번 발산의 기존 구간별 비용을 CPU 경과 시간과 GPU 서비스 구간으로 분할한다. 알고리즘·표본·Noise·리턴·native DLL은 변경하지 않는다.

## 핵심 개념과 설계

`query_gpu_span_ms`는 각 `rgl_graph_run` 진입 직전부터 마지막 결과 field 복사 완료까지의 합이다. 제출 API 내부 host 처리, 완료 대기, host 배열 확보, 전송을 포함하며 순수 GPU kernel/점유율·OS CPU 실행 시간과 다르다. `query_cpu_ms`는 query 전체 시간에서 이 구간을 뺀 값으로 입력·graph 구성과 metadata 매핑을 포함한다. graph 파괴는 별도 기록한다. 2번의 중심/보조 query GPU 서비스 구간도 분리한다.

발행도 graph 실행 직전부터 completion yield 확인까지 `publish_gpu_span_ms`로 보존하지만, ROS 직렬화·native CPU 작업을 포함하는 **발행 native 서비스 구간**이다. GPU raytrace 시간과 섞지 않는다. 나머지 발행 준비·센서별 분리·좌표 변환은 `publish_cpu_ms`다. 후보 생성·선택은 CPU 경과 시간이다. 모든 값은 ms, host monotonic clock, capture 불변 키로 연결한다. Worker/Scene 잠금·좌표·난수·선택 결과는 바꾸지 않는다.

비교는 zero/common-native/sensor-cpu 3경로, StreetCanyon 10센서×1,224ray, 전각 H/V0.15°, FIRST, Noise OFF, ROS ON, 10Hz 계획·DropNewest depth1, 실제 PIE NullRHI다. World 유지/재생성 각각 예열10초+정상30초 **1회**이며 1번 두 World 종료·해제 후 2번 순서다. 상세 계측 ON을 모든 새 실행에 적용하고 이전 coarse 3반복과 합치지 않는다. 4센서 readiness·공통 회귀는 성능 반복과 별도 기능 확인이다. computer-use/RViz는 사용하지 않는다.

## 트러블슈팅

GPU 서비스 구간에는 host 처리가 포함되므로 GPU 사용률이나 CUDA event 시간으로 표기하지 않는다. 1회 결과로 신뢰구간·속도 개선·정식 gate 통과를 주장하지 않는다. 다른 사용자의 수정과 원시 실행 기록을 보존한다.

## 자동화 테스트 결과

[검증] Editor/Game 빌드, 공통 Scene/Sensor/Divergence 회귀, 실제 capture의 query·발행 분할 합계와 유한·비음수·중심/보조 합계 검사, 원본 ROS 수신, 요청/완료/drop 회계 검사를 통과했다. 실행 ID와 수치는 아래 최종 실행 결과 및 연결 보고서에 보존한다.

## 커밋 확정 근거

요청한1회 진단 측정을 기록했으며 구현 커밋은 만들지 않는다. 기존 coverage·성능 실패 및 다른 stage 미완료 상태를 유지한다.

## 최종 실행 결과

Editor/Game 빌드, 공통 회귀6/6, 1·2번4센서 readiness, 두 방안 두 World의3경로 각1회 측정이 모두 종료했다. 원본 ROS·raw 회계·CPU/GPU 분할 비음수·합계(0.001ms) 검사도 통과했다. 상세 계측을 켠 새 source/Editor/native/map hash는 네 실행과 실행 후 작업 트리에서 일치했다. computer-use/RViz 및 Noise 결합은 실행하지 않았다.

전체 표·정의·실행 ID·hash·남은 한계 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_SERVICE_TIMING_2026-11-01.md`)를 따른다. GPU 정의는 kernel time이 아니며 발행 native 구간의 CPU 처리를 숨기지 않는다. 1회 측정은 이전3반복 성능 판정 또는 모듈 완료로 승격하지 않는다. 구현 커밋은 만들지 않았다.
