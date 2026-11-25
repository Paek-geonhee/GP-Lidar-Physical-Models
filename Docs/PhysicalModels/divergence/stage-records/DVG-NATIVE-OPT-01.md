# DVG-NATIVE-OPT-01 — 고정 링 불필요 인덱스 제거·각도 배치 재사용

- 상태: [측정·한정 검증]. 최적화·기능14/14와4센서 readiness 후, 사용자 GPU 작업 종료에 따라 두 World의 유효한1회 상세 측정을 완료했다. 원래 전체 모듈·반복 성능 gate와 구분한다.
- 범위: NativeReference 경로. Noise/Intensity·메쉬/간격 적응형 알고리즘·native DLL·ray/return 수·좌표·key·Scene/Worker 잠금은 변경하지 않는다.

## 핵심 개념과 설계

고정 링만 사용하는 capture는 결과 기반 refinement 루프와 SampleLookup 해시 맵 구성을 건너뛴다. 다른 방법이나 혼합 capture는 기존 공통 경로를 유지한다. Capture-local map이 정확히 같은 double H/V별로 raw float DX/DY/DZ의 58개 pattern을 한 번 생성해 재사용한다. per-ray에는 기존 float FMA 순서로 world basis를 적용하고 기존 pose/요청/메타데이터를 만든다. center sample은 원래 AxisZ를 직접 복사하며 zero/off는 여전히1개다. Pattern은 factory만 수정할 수 있고 worker capture 안에서만 보유하므로 센서/Scene 수명과 전역 캐시 무효화 계약을 추가하지 않는다.

입력은 immutable pose(m·RGL basis)·H/V전각(degree), 출력은 sample0~57과 원 ray의 provenance다. 외부 API의 기존 BuildSamples는 유지하고 재사용 overload를 추가한다. zero/native/CPU 비교 및 host/GPU 서비스 계측은 [DVG-SERVICE-TIMING](DVG-SERVICE-TIMING.md)을 그대로 따른다.

성능은 직전과 같은 StreetCanyon,10×1224ray,전각0.15°,FIRST,NoiseOFF,원본ROS ON,10Hz 계획·DropNewest depth1,PIE NullRHI,상세 계측ON,relaxed-v2다. U-Z/U-N/U-C를 World 유지/재생성 각각 예열10초+30초 **1회** 실행한다. 이전 1회와 다른 바이너리·세션의 관측 차이를 통계적 인과 speedup이나 정식3반복 gate 통과로 표현하지 않는다.

## 트러블슈팅

첫 keep `dvg1-native-opt-keep-20261101-01`은 Automation/계측 분할은 통과했지만 Native route1의10topic에서 nonincreasing ROS stamp가 검출되어 수신 실패·비교 제외했다. CPU 최적화가 적용되지 않는 Native 경로의 실패이며 원인은 아직 확정하지 않는다. 시작 평균CPU29.11%와 전체 raw를 보존한다. checker는 기존 판정 그대로 이전/현재 stamp·메시지 번호·수신 monotonic 시각만 추가 기록한다. keep02~05는 유휴 검사에서 중단했고, 사용자 GPU 작업 종료 후 keep06·recreate01에서 유효1회씩을 수집했다. 실패값을 성능 통과로 승격하지 않는다.

방향을 identity pose로 미리 world 변환하면 float 연산/부호가 달라질 수 있어 raw trig coefficient를 보존한다. 원점·basis 적용과 FMA 순서를 바꾸지 않는다. 각도 key를 임의 양자화하지 않는다. 캐시 범위는 단일 capture이며 센서별 pose는 재사용하지 않는다.

## 자동화 테스트 결과

[검증] Editor/Game 빌드 및 `dvg1-native-opt-contract-20261101-01`의14개 자동화·경고0, 독립 legacy4188sample bit 비교·Native7fixture×9정책·main/Scene/Sensor 회귀를 통과했다. `dvg1-native-opt-gate4-20261101-01`의4센서 readiness/원본ROS도 통과했다. 처음에는 외부GPU경합으로 두 World 측정이 blocked였으며, 이후 사용자 GPU 작업 종료 후 아래 최종 결과의 유효1회를 수집했다. 첫keep ROS실패 raw도 보존했다. 현황과 진단 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NATIVE_OPT_2026-11-01.md`).

## 커밋 확정 근거

요청한 기능·단일 반복 측정을 기록했으며 구현 커밋은 만들지 않는다. 성능/coverage 등 기존 미완료 stage를 유지하고, 이 단계 통과로 전체 모듈 완료를 선언하지 않는다.

## 최종 실행 결과

Editor/Game 빌드·자동화14/14(legacy4188sample bit exact·Native7x9·공통Scene/Sensor)·4센서readiness·두World10센서1회와원본ROS/회계/계측합계 검사를 통과했다. 두 실행의 source/Editor/native/map hash와 실행후 작업트리도 일치했다. 실제수치·한계·raw는 전체보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NATIVE_OPT_2026-11-01.md`)에 보존한다. 이전세션과의1회 관측차이로통계성능/전체모듈완료를주장하지않고커밋하지않았다.
