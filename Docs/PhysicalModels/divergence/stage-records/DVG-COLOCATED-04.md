# DVG-COLOCATED-04 동일 pose 4센서 발산·FIRST/LAST 비교

- 모듈: divergence / main
- 상태: [구현·부분 검증]. 실제 통합 비동기 FIRST/LAST 기능·원본 ROS 검증 완료. 전체 live gate·모듈·성능 완료가 아니다.
- 기준일: 2026-11-01

## 핵심 개념과 설계

[01 연구 계획](../01_divergence_research-plan.md), [02 핵심 개념](../02_divergence_core-concepts.md), [공통 구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md), [실험 프로토콜](../../../EXPERIMENT_PROTOCOL.md) §3.3·3.5를 따른다. 사용자 요청에 따라 이번 비교는 4센서에 한정하며 10센서 확대나 성능 판정은 포함하지 않는다.

실행 전 고정 조건: StreetCanyon 실제 NullRHI PIE 안에만 transient Cube 표적을 추가한다. 기존 Content/assets/native DLL/운영 모델은 변경하지 않는다. 센서 네 개는 UE (100000,100000,100000)cm, 동일 회전 0, 동일 11×11 원 ray, H/V 간격0.1°, FOV1.01°, range0.01–30m다. 센서별 H=V 전각은0.05°/0.15°/0.5°/Off이며 Noise는 전부 OFF다. 전경 전면10m, 배경 전면20m. 경계판의 가장자리는 중심을 지나고 roll15°다. 가는 판은 폭1cm, 중심 횡방향2.5cm, roll15°다. 회전한 모서리가 격자에 대한 여러 상대 간격을 제공한다. 원 ray 패턴의 기존 최소 해상도0.1°를 변경하지 않는다.

각 표적×FIRST/LAST에서 개별 native, 기존 공통 native(전각0.15°), 센서별 통합 CPU 경로를 실행한다. CPU는 고정58 링과 현재 mesh-guided를 별도 세션에서 순차 실행한다. 통합은 실제 Asynchronous worker와 운영 sensor/subsystem 경로를 사용한다. 매 capture 완료 뒤 다음 요청을 내므로 지속10Hz/DropNewest 성능을 검증하지 않는다. 최초2capture를 예열로 구분하고,3반복×5capture를 보존한다. 이는 결정적인 정적 기능 재현 검사이며 확률 통계의 독립 표본15회로 해석하지 않는다.

사전 판정: 입력 pose·원 ray·출력 key는 exact, 유한 field, 센서/sequence/topic/frame 분리, 원 ray당1리턴, 최초 실제 capture에 원 ray당121점. Native-reference 대 개별 native는 기존 거리1mm/XYZ성분2mm/intensity0.01 허용치를 유지한다. CPU FIRST/LAST가 자기 실제 후보의 min/max를 선택하는지 거리1mm로 검사한다. Off FIRST/LAST 및 반복 결과는 exact 일치를 검사한다. 공통 native의 센서별 차이 소실, mesh의 다른 entity/중심 miss 손실은 진단으로 보존하며 parity를 요구하지 않는다. near/far 분류는 각각9.9–10.1m/19.9–20.1m이며 그 밖의 값은 geometry 검토 대상으로 실패 처리한다. 각도별 검출 수의 단조 증가를 유한 고정58 pattern에 무조건 요구하지 않는다.

## 트러블슈팅

- 최초 `dvg-colocated-native4-20261101-01`은 edge 중심 이동에 UE roll 부호를 수식으로 가정했다. 의도한 중심 경계와 달라 `FRotator::RotateVector`를 사용했고 새 실행으로 재검증했다. 기존 결과는 보존했다.
- 최초 분석의 Off 경로 간 exact 요구는 사전 규칙인 동일 경로 FIRST/LAST·반복 exact와 혼동한 것이다. 검사를 분리했고 기존 Native 허용치1mm/2mm/.01은 바꾸지 않았다. Off 경로 간 XYZ최대0.49mm는 기존 허용치 내이며 각 경로 FIRST/LAST·반복은 exact다.
- 번들 Python에 matplotlib이 없어 기존 설치 Python311로 분석했다. 원본 raw나 native DLL을 바꾸지 않았다.
- live `dvg-colocated-native4-live-20261101-02`는 개별/공통 RViz 실제 화면2장을 확인했으나 후속 RViz 창 생성이 실패해 중단했다. `live-incomplete.json`으로 보존하고 전체 시각 gate를 승격하지 않는다. 최종 결과는 별도 CLI 실행·원본 수신과 CSV 분석 그림이다.
- 최신 사용자 PPT12장을 보존하고 결과4장을 삽입했다. 기존 차트 cache의 긴 소수점 표기만 같은 원본 workbook 값에 맞췄다. 기존12장의 본문·차트 pixel을 비교해 보존을 확인한다.

## 자동화 테스트 결과

- Editor/Game build: passed. `Artifacts/DivergenceRuntime/dvg-colocated-build-20261101-01/editor-03.log`, `game-01.log`. 최초 sandbox ProgramData 접근 실패도 보존했다.
- `RGL.Divergence.Colocated.NativeReference`: passed1/1, `dvg-colocated-native4-20261101-03`. `RGL.Divergence.Colocated.MeshGuided`: passed1/1, `dvg-colocated-mesh4-20261101-01`.
- 원본 ROS 각48topic·합계96topic, 각 최소5메시지·field/frame/timestamp/ray_idx/CSV 대응: passed. 각 최종 run의 `receipt.json`과 분석을 따른다.
- pose·원 ray exact, Noise OFF, 실제 Asynchronous, 방식별720개 sensor-capture행·5808개 출력key의15capture 반복: passed.
- Native-reference1936쌍 거리차0/intensity차0/XYZ성분최대0.49mm: passed. 메쉬 Native parity는 적용 대상이 아니며 실제 후보·표면 차이를 진단했다.
- 각 방식1936개 리턴의 실제sample provenance·FIRST최소/LAST최대 선택잔차0m, 동일경로 Off FIRST/LAST exact: passed.
- main3개·Scene1개·Sensor2개 회귀: passed6/6, `dvg-colocated-regression-20261101-01`.
- 전체 RViz live·그룹별 PNG/GIF/MP4: blocked. 후속 창 생성 실패. 분석 그림을 RViz live로 표시하지 않는다.
- 전체 결과·명령·사용 Python·한계는 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_COLOCATED_4_2026-11-01.md`)를 따른다.

## 커밋 확정 근거

미확정. 기능·원본 수신 범위는 검증했으나 live gate가 blocked이며 전체 단계 완료가 아니다. 이번 작업은 커밋하지 않는다. 기존 작업 트리와 raw를 보존하며 물리 정확도/성능/Sim-to-Real 완료와 구분한다.
