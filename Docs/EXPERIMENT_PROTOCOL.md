# 실험 및 판정 프로토콜

## 2026-11-24 전체 빔 선행 중심 교차 생략

같은 Editor 바이너리에서 마스크 17·전용 발행 워커·전체 빔 안정화 프리셋을 양쪽에 적용하고 `-RGLBeamSkipCenter`만 전환한다. 4센서 고정·변형 장면에서는 FIRST/LAST의 정답 엔티티와 거리 1 mm, 기존 1 μm 빔 경계 여유, 실제 RGL XYZ와 센서별 원 ray 귀속을 확인한다. 변형 장면에서도 중심축 정답, 발산 OFF·영각·보조 예산 0, 일부 또는 전체 무리턴의 실제 제출 수를 확인한다. Native 각도 노이즈는 별도로 실제 중심 pose 회수와 후속 공유 교차를 확인한다. StreetCanyon 고정 4센서에서 CPU Noise 3종·LAST와 원본 4토픽을 확인하고, 발행 실패·복구와 pending World 종료를 회귀 시험한다.

StreetCanyon 10센서 각 1,224광선, 보조 예산 57, 공통 마스크 238, CPU Noise 3종, LAST, 10 Hz, UDPv4, 상주 그래프 워커·비동기 H2D·Angular-ray 선계산 OFF로 새 World별 10초 예열·30초 측정이다. seed 104729는 기존→생략, 130363은 생략→기존, 155921은 기존→생략 순서로 실행한다. 다른 PIE가 종료될 때까지 기다리고 strict-v1(CPU 최대 15%, GPU 최대 5%, 연속 10표본)을 통과한 실행만 사용한다. 실행 중 다른 Editor 감시를 계속한다.

각 실행에서 실제 RGL 제출, 원본 토픽별 stamp·point count·field 오류, 예정 슬롯 기준 완료율·busy-drop·미발급·실패, 완료 배치의 전체 평균·p95·최대와 100 ms 이상 건수를 기록한다. 고정·변형 장면 및 수명 게이트를 통과하고, 세 seed 중 둘 이상에서 p95가 개선되며 합산 완료율과 100 ms 이상 비율이 악화되지 않을 때 채택 후보로 본다. 최대·미발급·원본 누락도 함께 검토한다. 11월 22일 비교 기준 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_100MS_STABILITY_2026-11-22.md`) · 발행 워커 기준 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/PUBLICATION_WORKER_HANDOFF_2026-11-22.md`)

교차 결과 복원 A/B는 빠른 LAST·마스크 17·전용 발행 워커를 양쪽에 두고 요청 경로의 복사/이동만 전환한다. ray별 시계가 들어가는 비용 분해 실행은 성능 집계에서 분리한다. 원본 토픽 및 메시 경로·sample·실제 XYZ의 회귀와 함께 복원 지연, 요청→ready, 예정 슬롯 대비 완료·≥100 ms·busy-drop·미발급을 seed별로 판정한다. [조건과 원시 자료](PhysicalModels/divergence/stage-records/DVG-QUERY-PATH-MOVE.md)

비동기 통합 발행에서는 요청 판정, 수확 완료, busy 해제·인계, 발행 워커 시작, 발행 native 잠금 획득, 발행 종료, worker ready, Game Thread 결과 회수를 같은 단조 시계로 기록한다. 새 측정의 완료 배치마다 시각 순서와 계산/발행 스레드 ID를 검증한다. 이전 배치 발행 중 수락된 다음 요청은 busy 해제 이후인지 확인한다. busy-drop·미발급은 예정 슬롯 기준, 전체 지연은 완료 배치 기준으로 판정한다. 필드·검증 조건 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/PUBLICATION_WORKER_HANDOFF_2026-11-22.md`)

버퍼 재사용 효과는 같은 빌드에서 스냅샷·교차 CPU 배열·후보 면·선택 그룹·발행 포장·교차 그래프를 한 번에 하나씩 켜고, 여섯 가지를 함께 켠 조건도 측정한다. 세 seed에서 단독 조건은 같은 seed의 두 기준 평균, 전체 조합은 순서를 바꾼 인접 기준과 대조한다. 원본 4토픽은 장면 시각을 캡처 번호로 역매핑해 동일 번호의 레이아웃·payload 해시를 확인한다. 비교 행렬 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/BUFFER_REUSE_CROSS_2026-11-22.md`)

CPU 발산·native 후처리 회귀는 4센서에서 각도/거리/둘 다/Off 프로필에 결정적 편향을 주고 같은 장면 시각의 원본 PointCloud2를 대조한다. 10센서는 표준편차를 활성화해 3/3/3/1로 실행한다. 매 capture에서 실제 `rgl_graph_run`의 단계·센서·sequence·점 수를 검사한다. 유효 native 입력이 있으면 후처리 1회, 없으면 0회다. 중복·추가 제출과 누락을 실패 처리한다. 예열 포함 제출 횟수와 측정 창의 요청→전체 ready 지연·외부 원본 수신을 각각 기록한다. 실행 조건 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_POST_NOISE_BATCH_2026-11-22.md`)

통합 발산 성능 실행에서는 예열부터 종료까지 완료·busy-drop를 검사한다. 10센서 StreetCanyon에서 실제 그래프 제출의 장면 시각, 단계, 센서 ID·capture sequence·입력 광선 수를 원시 캡처와 대조한다. 중심은 참여 광선 전체 1회, 보조는 후보가 있으면 공유 1회, 통합 발행은 유효 결과가 있으면 1회다. Off 또는 후보 없는 센서는 보조 제출의 입력에 없을 수 있다. 센서별 추가 연산·발행과 중복 단계는 오류로 기록하여 성능 채택에서 제외한다. 과거 집계값만 있는 실행과 실제 호출 위치를 기록한 실행을 구분한다. [제출 검사](../Scripts/Check-RGLUnifiedGraphSubmissions.py)

2026-11-22 전체 빔 CPU 안정화 실험. 60 ms 평균·약 80 ms 최대는 이상 목표다. 이번 실험에서 100 ms 미만 안정화는 세 seed 각각의 전체 배치 p95 < 100 ms를 기준으로 판정하며, 100 ms 이상 건수·비율, p99·최대, 예정 900슬롯의 완료/busy-drop/미발급과 원본 수신을 함께 공개한다. 모든 관측 배치가 100 ms 미만인지도 별도로 판정한다. 정확성·제출·토픽 회귀를 통과한 안 중 지연 초과율이 낮고 처리량을 보존한 안을 비교한다. 첫 seed 선별 뒤 동일 빌드·새 World로 세 쌍 교차하고 계측 실행은 분리한다.

**활성 EllipticalCone의 표면 판정.** Noise OFF에서 실제 센서 원점과 각 반환 XYZ를 잇는 선분을 유한 표면과 독립적으로 교차시킨다. 가장 가까운 불투명 교차의 앞면·깊이·엔티티·반환 거리 일치와 선택 샘플의 실제 XYZ 보존을 요구한다. 뒷면, 완전 가림, 빈 장면도 검사한다. 반환점의 유효성, 올바른 무리턴, FIRST/LAST 최적 표면 검출을 각각 집계한다. 직접 Native의 정책 정답은 선택 엔티티와 거리로 비교한다. 고정 배치와 조준 보정 후 최초 평가한 보류 배치의 분모를 분리한다. 시험 조건·허용오차·원시 기록 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/ELLIPTICAL_CONE_PHYSICAL_SURFACE_2026-11-21.md`)

- 상태: [계획]
- 목적: 독립·통합 LiDAR 실행의 정확도, 특성 보존과 처리비용을 같은 조건에서 비교한다.
- 현재 결과: 이 문서는 측정값을 포함하지 않는다. 실행 ID와 원시 데이터가 없는 수치는 결과로 기록하지 않는다.

## 1. 고정 조건

2026-11-06 메쉬 발산 최적화 순차 A/B의 1차 진단은 동일 소스·Editor 바이너리·map·Native DLL에서 최적화 비트만 바꾼다. StreetCanyon, 실제 PIE NullRHI, FIRST, Noise OFF, H/V 전각 0.15°, 보조 ray 한도 57, 원본 ROS 2를 고정한다. 수준별 4센서 원본 수신·회계 통과 후 10센서에서 10초 예열과 30초 측정의 단일 반복으로 국소 비용과 전체 지연·누락을 점검한다. 유휴 기준을 넘은 4센서 실행은 기능만 판정한다. [순차 A/B 설계](PhysicalModels/divergence/04_divergence_integrated-implementation-plan.md#dvg-mesh-opt-01--메쉬-발산-순차-ab).

후보 조합과 원래 메쉬 경로의 반복 A/B는 통합 CPU만 실행하며, 각 조건에서 10초 예열·30초 계측을 3회 수행한다. World 유지 실행은 조건 내 반복 간 동일 World를, 재생성 실행은 반복마다 새 World를 검증한다. A/B 조건 사이에는 Editor를 재시작한다. 조건 순서는 유지에서 A→B, 재생성에서 B→A다. 이 비교로 최적화 효과를 판정한다. Native와 CPU 간 전환, 전체 물리 정확도, §7의 모듈 합격 판정은 별도다.

2026-11-07 FrustumMask 발행 완료 A/B는 기준 마스크 `14`와 Intensity 완료용 Yield를 더한 `30`을 동일 계측 바이너리에서 비교한다. 두 마스크의 고정 pose 4센서 기능 게이트에서 선택 리턴 CSV와 실제 ROS 2 메시지의 layout·payload를 비교한다. 메시지의 capture stamp는 수신 순서와 topic 공통성으로 별도 검사한다. 이어 이동 10센서 World 재생성에서 `30` 3회 종료 뒤 `14` 3회를 실행한다. 완료 배치의 최대·p95·100 ms 이상 배치 수와 미발급·busy-drop을 보존하고 Worker 세부 구간을 동일 방식으로 집계한다.

각 비교군은 다음을 동일하게 유지한다.

- Unreal level과 RGL Scene entity 구성
- 센서 pose와 ray pattern
- ray 수, range, scan rate, ring ID
- Return mode
- Noise/Divergence/Intensity profile
- 비교 대상 이외 특성의 전처리기 선택 플래그·실제 적용 경로와 RGL API 설정
- ROS 2 publish on/off
- RHI, 그래픽 설정, 전원·clock 상태
- Unreal, RGL, CUDA, OptiX, GPU, 드라이버와 ROS 2 식별자

센서별 topic/frame을 구분할 때에도 geometry와 입력 ray 조건은 유지한다. 장면·설정 변경은 별도 실행 ID를 발급한다.

## 2. 비교 조건

### 2.1 실행 구조

- `I`: 센서별 독립 graph
- `U`: 교차 단계마다 참여 센서의 광선을 하나의 통합 graph로 제출한다. 중심·보조처럼 결과 의존성이 있는 교차 단계는 순차 실행할 수 있다. 발행 그래프 제출은 교차 제출과 구분해 집계한다.
- `Z`: zero/noise identity 기준선
- `N`: 공통 RGL native 특성 기준선
- `C`: 센서별 CPU 특성 후보
- `P0`: ROS 2 publish off
- `P1`: ROS 2 publish on

최소 검증 조건은 `I-Z`, `I-N`, `I-C`, `U-Z`, `U-N`, `U-C`이며 필수 비교는 §2.5의 네 쌍이다. `U-N`은 센서 원점 의미를 검증한 기준선이어야 한다. `I-N` 대 `U-C`는 추가 종합 비교다. `C`만으로 모든 특성이 CPU라는 뜻을 부여하지 않으며, §2.3의 특성별 경로·플래그 조합을 함께 기록한다. 구현되지 않은 조건은 결과 표에 `미구현`으로 기록하고 성공률 계산에서 제외한다.

### 2.2 센서 수와 반복

- 센서 수: 1, 2, 4, 8, 16; frame budget이 허용될 때 32까지 확장
- warm-up: 10초; World 유지·재생성 및 전환 구간의 적용 규칙은 §2.4 참조
- 측정 구간: 30–60초
- 반복: 조건당 최소 3회
- [계획: 2026-10-24 표본 수 확정, 미측정] Noise의 sigma>0 분포 시험은 각 반복에서 센서·하위 모델·평가 축·거리 구간별 유효 표본 최소 10,000개 (§7.4)
- 통계: min, max, mean, median, p95, p99, 표준편차

위 값은 로드맵에 정의된 계획이며 실제 실행 결과가 아니다. 실행 환경이 이를 충족하지 못하면 사유와 실제 조건을 기록한다.

### 2.3 특성별 API/전처리기 전환 비교 [계획]

목표 특성 하나를 CPU 전처리기로 구현하는 동안 다른 물리 특성은 기존 RGL API로 적용한다. 각 전처리기의 선택 플래그는 [구현 계획 §5.1](SENSOR_MODEL_IMPLEMENTATION_PLAN.md#51-특성별-전처리기-선택-플래그-계획)을 따른다. 다음 표의 `N,D,I`는 각각 Noise·Divergence·Intensity의 전처리기 선택 플래그이며, 세 특성 자체는 활성 상태로 고정한다. `0`은 API, `1`은 CPU 전처리기 선택을 뜻한다.

| 조건 | N/D/I 플래그 | Noise | Divergence/return | Intensity | 비교 목적 |
|---|---|---|---|---|---|
| API 기준 | 0/0/0 | RGL API | RGL API | RGL API | 공통 기준선 |
| Noise만 전처리기 | 1/0/0 | CPU 전·후처리 | RGL API 유지 | RGL API 유지 | Noise API 대 전처리기 |
| Divergence만 전처리기 | 0/1/0 | RGL API 유지 | CPU sample·후보/return | RGL API 유지 | Divergence API 대 전처리기 |
| Intensity만 전처리기 | 0/0/1 | RGL API 유지 | RGL API 유지 | CPU 평가 | Intensity API 대 전처리기 |

- **한 번에 한 선택 플래그만 변경한다.** API 기준과 각 단일 전처리기 조건을 동일 실행 구조에서 쌍으로 비교한다. Noise는 angular-ray·angular-hitpoint·distance를 각각 단독 활성화한 대응 비교를 포함하고, 다른 특성의 API 설정은 그대로 둔다. 전체 zero 및 목표 특성만 zero인 identity 시험은 성능 전환 비교와 별도 조건이다.
- **기능·입력 조건을 맞춘다.** Scene, pose, 원래 ray pattern/range, 센서 수, 물리 파라미터, return 정책, capture schedule, publish 조건을 고정한다. Divergence로 늘어나는 emitted ray 수·실제 후보 수·출력 return 수는 고정할 입력으로 취급하지 않고 결과와 비용으로 기록한다. native/CPU sample 수를 맞출 수 없으면 차이를 명시하고 순수 실행 오버헤드만의 비교로 해석하지 않는다.
- **독립/통합 효과를 분리한다.** 지원되는 조건은 `I`와 `U`에서 각각 API 대 전처리기를 비교한다. 같은 전처리기·입력의 `I-C` 대 `U-C`를 추가해 실행 구조의 영향을 분리한다. `I-N` 대 `U-C`는 모델과 구조가 동시에 바뀌는 종합 비교로만 해석한다.
- **개별 비교 후 조합을 추가한다.** 지원되는 두 전처리기 조합 `1/1/0`, `1/0/1`, `0/1/1`과 전체 전처리기 `1/1/1`을 별도 실행 ID로 측정한다. 조합 결과로 단일 전처리기 비용 측정을 대신하지 않는다.
- **지원 여부를 먼저 확인한다.** 단일 native graph가 센서별 설정을 표현할 수 없는 경우에는 공통 프로파일로 대응 비교하고 센서별 이종 프로파일 실험은 분리한다. native Noise의 sensor origin·supplemental ray 적용 의미, native return과 CPU 후보 선택, Strongest intensity 입력의 호환성이 미확정이면 해당 조합을 `미구현`/`blocked`와 사유로 기록한다. 다른 특성을 조용히 끄거나 CPU로 바꾸지 않는다. 현재 미연결 native angular-hitpoint나 대응 API가 없는 감쇠 확장도 가상의 기준선으로 채우지 않는다.
- **중복 적용과 출력 정합성을 검사한다.** 같은 특성에는 API 또는 전처리기 중 하나만 효과를 적용한다. 다른 특성은 API 유지 여부를 확인하고, 분포·후보·field 정합성을 각 모듈 기준으로 판정한다. native/CPU의 난수 표본을 bitwise 같다고 가정하지 않는다.
- **실제 완료 비용을 비교한다.** 동일 GPU에서 조건별로 순차 실행하며 §2.2의 warm-up·반복과 §4의 snapshot/전처리, queue, GPU 완료/yield, readback, CPU 후처리, publish, 전체 latency를 분리한다. 처리량, dropped/completed scan, 추가 ray 배수 및 정확도 차이를 함께 보고한다. 비교 허용차는 실행 전에 고정한다.

각 실행의 `conditions.json`에는 특성 자체의 활성값, 세 선택 플래그, 실제 특성별 `FeaturePath`, native/CPU 파라미터, Noise 하위 모델, return 정책, 조합 지원 여부·제외 이유를 보존한다. 설정 의도와 실제 경로가 다르면 해당 비교를 성공으로 판정하지 않는다. 위 행렬은 계획이며 현재 실행·측정 결과가 아니다.

### 2.4 World 유지/재생성과 예열/전환 비교 [계획]

2026-10-24 사용자 결정: 같은 초기 조건에서 물리 처리 방식을 비교하되 **동일 World의 실행 중 API/전처리기 전환**과 **매 조건 World 재생성 후 예열**을 모두 시험한다. 두 방식의 초기화·전환 비용과 예열 후 성능이 다를 수 있다는 가설을 검증하며, 차이가 이미 측정되었다고 표현하지 않는다.

| World 조건 | 실행 흐름 | 분리할 기록 |
|---|---|---|
| 유지·연속 전환 | World/센서 준비 → 최초 10초 예열 → 한 경로 측정 → 안전한 경계에서 다른 경로로 전환 → 전환 직후부터 기록하며 반복 | pending drain, graph/설정 전환, capture 재개, 직후 지연·drop, 전환 후 안정 구간 |
| 재생성·매번 예열 | 이전 World 정리 → 같은 장면·센서 구성의 새 World 생성 → 지정 경로 준비 → 매번 10초 예열 → 30–60초 측정 | World 정리/생성, 센서 등록·graph 준비, 예열 10초, 예열 후 측정 |

- **전환 효과와 예열 효과를 구분한다.** 유지 조건에서 전환 직후 자료를 버리지 않고 별도 구간으로 보존한다. 예열 후 정상 성능을 재생성 조건과 비교할 때는 전환 완료 후 같은 10초 경과 구간을 별도로 나누고, 그 뒤 동일 길이의 30–60초 측정 구간을 확보한다. 최초 10초 전환 자료와 이후 자료를 섞어 하나의 정상 성능 평균으로 보고하지 않는다. 예열·초기화 비용도 별도 지표로 보고하며 정상 구간 통계에서는 제외한다.
- **조건별로 반복한다.** 지원되는 API/전처리기·독립/통합 조합을 두 World 조건에서 각각 최소 3회 측정한다. API→전처리기와 역방향 전환의 순서·직전 경로를 기록하고 방향별 결과를 구분한다. 전체 실행 순서·정적/이동 장면의 재생 절차는 실행 전에 고정한다.
- **입력 상태를 맞춘다.** 재생성은 같은 초기 장면·센서 pose/profile로 시작한다. 유지·연속 전환은 고정 표적 또는 대응 가능한 pose/장면 재생 구간을 사용한다. 이동 상태가 다르면 해당 차이를 경로 전환만의 효과로 해석하지 않는다. 두 조건의 World 식별자·센서 초기화·장면 복원·직전 경로와 native graph/Scene 재사용 범위를 남긴다. World 재생성을 GPU/드라이버/프로세스 전체의 cold start로 간주하지 않는다.
- **수명과 측정 경계를 지킨다.** 전환 전에 pending capture/native 실행을 안전하게 정리하고 실행 중 graph는 수정하지 않는다. 전환 요청·drain 완료·새 경로 준비·첫 capture 재개·첫 완료 시각을 기록한다. DropNewest와 계획된 capture 중단 구간을 구분해 완료/누락과 지연을 보고한다.
- **요청 번호를 보존한다(A 방식 우선 채택).** `CaptureSequence`는 센서별 유효 요청마다 증가하고 busy-drop도 번호를 소비한다. 같은 World의 동일 등록 센서는 경로 전환·반복 측정·예열의 경계에서도 번호를 초기화하지 않고, 새 World에서 새 관리자·센서를 준비할 때 새 번호 체계를 시작한다. 예열과 정상 측정의 시작/끝 sequence, drop 번호·사유·시각을 World/실행/전환 구간과 함께 보존한다. 초기 숫자·오버플로·센서 제거/재등록 시 연결은 후속 확정한다. 동일 노이즈 재생은 저장된 키·sequence·입력을 사용하는 별도 검사이며 실운영 카운터를 되감지 않는다.

`conditions.json`에 World 유지/재생성 방식, 반복·전환 구간 식별자, 전환 방향/직전 경로, 실제 예열 시간, 구간 경계, 장면 상태 복원, 번호 초기화 정책을 보존한다. 지원되지 않는 전환은 사유와 함께 미구현/blocked로 남긴다.

### 2.5 기준선 원점 검증과 개별·통합 교차 검증 [계획: 설계 결정 확정, 미실행]

**[추가·수정 — 2026-10-25 사용자 결정]** 기존 통합 native 결과를 진단용으로 보존하고, API 기준선의 센서 원점·축·거리 의미를 확인·정리한 뒤 CPU 경로와 비교한다. 전처리기는 개별 연산과 통합 연산 모두에서 검증하며, 동일 CPU 모델의 두 경로 대응 검증도 필수다. `I-N` 대 `U-C`만으로 전처리기와 통합 구조를 각각 검증했다고 판정하지 않는다.

| 비교 | 고정하는 조건 | 판정할 내용 |
|---|---|---|
| `I-Z` ↔ `U-Z` | 물리 효과 zero, 같은 입력·좌표·논리적 ray/return 귀속 | 연산 구조 자체의 좌표·재매핑·출력 정합성 |
| `I-N` ↔ `I-C` | 개별 실행, 공통 대응 프로파일, 나머지 특성 API 고정 | 개별 경로에서 API 대비 전처리기의 물리 정확도·완료 비용 |
| 원점 검증된 `U-N` ↔ `U-C` | 통합 실행, 공통 대응 프로파일, 나머지 특성 API 고정 | 통합 경로에서 API 대비 전처리기의 물리 정확도·완료 비용 |
| `I-C` ↔ `U-C` | 같은 CPU 모델·설정·snapshot·ExperimentSeed·논리적 키 | 통합해도 센서별 물리 특성이 보존되는지와 통합 비용/효과 |

검증 순서는 다음과 같다.

1. **API 기준선 원점 확인:** 동일 local ray·센서 pose로 원점, 비영 월드 위치, 회전된 센서, 여러 센서의 서로 다른 pose를 검사한다. Angular-ray의 발사 원점/방향과 hitpoint·Distance의 보정 원점을 구분한다. zero 및 시험용 sigma=0·비영 mean 단축/복합 회전 reference로 축·순서·회전 중심을 확인하고, 현재 DLL에서 재현한다. 현재 U-native의 world-space 입력 차이는 소스 근거에 따른 위험이며 실행 실패가 확인된 것으로 쓰지 않는다.
2. **순수 CPU 모델 검증:** 세 Noise 하위 모델의 zero identity·축 회전·signed 거리·return 키·통계를 각각 검사한다. 이 순수 계산 시험은 API 원점 조사와 독립적으로 진행할 수 있다. 기준선 문제가 순수 계산 시험을 막는 선행 조건은 아니지만 최종 대응 A/B에는 기준선 검증이 필요하다.
3. **개별·통합 adapter 검증:** 같은 CPU helper와 계약을 두 경로에 연결하고 각 경로에서 단독 기능·통계·센서별 귀속·메타데이터/출력·native 중복 적용 방지를 검증한다. `I-C` 통과를 `U-C` 통과로 대신하지 않으며 반대도 같다. Noise의 Angular-ray·Angular-hitpoint·Distance를 분리해 수행한 뒤 지원되는 조합을 검증한다.
4. **경로 간 대응:** `I-Z/U-Z`와 같은 CPU 입력·seed·키를 맞춘 `I-C/U-C`를 §7.7에 따라 비교한다. 점별 XYZ와 signed distance 차이는 각각 1 mm 이하, 논리적 센서/ray/sample/return 슬롯·hit 집합·point count는 정확히 대응해야 한다. 대응 replay용 입력/번호를 보관하며 실제 World의 CaptureSequence를 되감지 않는다. 같은 seed여도 입력/키가 다르면 점별 동일성 시험으로 사용하지 않는다.
5. **정확도 후 성능 판정:** 물리적으로 대응하는 `I-N/I-C`, `U-N/U-C`를 각각 §7.1·7.8의 latency median/p95 증가 10% 이하·추가 busy-drop 없음으로 판정한다. `I-C/U-C`의 통합 효과는 별도로 보고하며 그 변화율에 API/CPU용 10% 기준을 자동 적용하지 않는다. 동일 World 전환과 매 조건 World 재생성·예열은 §2.4대로 모두 수행한다.

**기준선 보존·완료 게이트:** 기존 U-native의 설정·소스/DLL 식별자·입력·결과·실행 ID를 보존하고, 원점 차이가 재현되면 별도 진단 조건으로 표시한다. 정리한 기준선은 변경 내용·버전·설정과 원점 회귀 근거를 별도 기록하며 기존 raw를 덮어쓰지 않는다. 현재 통합 native를 이름만 바꿔 검증된 `U-N`으로 쓰지 않는다. 동등한 native 기준선이나 Angular-hitpoint API 연결이 준비되지 않으면 해당 셀은 `blocked/미구현`으로 남기고 필요한 구현·근거를 기록한다. 가능한 pure/I-C/U-C 검증 결과는 개별 범위로 보존하되 전체 API/CPU A/B 완료로 승격하지 않는다.

native/CPU의 서로 다른 난수 실현은 §7.2–7.6의 통계로 비교하며 bitwise 일치를 요구하지 않는다. 공통 native가 표현하지 못하는 센서별 이종 파라미터 시험은 공통 프로파일 대응 비교와 분리한다. 조건별 raw에는 경로·기준선 revision·Noise 하위 모델·입력/키·단위/frame·단계별 오차·완료/실패/drop·출력 귀속과 환경 식별자를 남긴다. 현재 구현 변경·실행 ID·측정 데이터는 없다.

## 3. 기능·정확도 측정

### 2026-10-25 사용자 요청: 3/3/3/1 그룹 시각화

후속 사용자 요청의 최종 가시성 조건은 `separated-lines`로 별도 실행한다. 그룹라인 실제UE x=-82.5/-7.5/67.5/127.5m, 그룹내y=-6/0/+6m,z2.5m,yaw90°(Off는y0). 반복건물전면을보는기본H/V±.1° focused pattern72×17개를고정한다. std의 PCD퍼짐을보기위한진단조건이며이전360°사양과분리한다. 노이즈후FOVclamp나표시용XYZ이동없음. 그룹카메라가로40m동일축척과실제전체씬pass를보존하고,원시점군의그룹별X범위/중첩및센서별PCD공간std를추가집계한다.

기존 StreetCanyon 비영 pose·10센서·1224rays/sensor의 native개별/CPU개별/CPU통합을 유지하고 sigmaH/V A(S0–2)=.1°, B(S3–5)=3°, C(S6–8)=10°, S9는 Noise 자체 비활성으로 둔다. 이는 Gaussian std이며 최대각 제한은 추가하지 않는다. 평균0·거리/hitpoint/divergence0·FIRST·range.01..100m·native intensity100/alpha.1을 고정한다. 3고정CPUseed×18captures, 센서/축/반복당22032표본, 총120cells를 miss 포함 실제 full ray pose에서 검사한다. mean.05sigma/std5%/zero1e-4degree/geometry1mm/replayexact 기준을 유지한다. 센서별 zero/native/CPU 실제 선택과 설정을 기록하며 Off는 native angular node 미연결·CPUdisabled를 확인한다. 표시색과 그룹별 camera/show-only/topic은 원래 XYZ·RGL교차 장면을 바꾸지 않는다. 초기10렌더frames를 제외한44frames는 화면 준비용 구간 제외이며 성능 예열이 아니다. ROS30sensor streams와12group display 발행을 확인한다. GIF/MP4 재생률은 표시용이고 성능 측정으로 사용하지 않는다. 새 실행 ID별 원시 데이터와 그룹·센서별 통계 및 실제 화면을 보존한다.

### 2026-10-25 사용자 요청: 360° 사양의 3/3/3/1 전체 배치

streetcanyon-grouped-grid360-20261025-01은 앞선 focused separated-lines 진단과 별도 조건이다. 광선 pattern은 기존 수평72개(-180°..175°, 5° 간격)×수직17개(-16°..16°, 2° 간격), 센서당1224 ray, range0.01–100m를 그대로 유지하고 clamp/필터를 더하지 않는다. 위에서 볼 때 A 노랑(σ=.1°)·B 빨강(σ=3°)·C 파랑(σ=10°) 세 열에 각 3개를 두고, Noise 비활성 S9 검정 표식은 별도 위치에 둔다. 원래 scene XYZ·충돌 결과를 이동하지 않으며 camera만 ortho520×390m로 맞춘다. 회색 기준점은 별도 zero-noise 입력 표시이며 noisy PCD 통계에는 제외한다.

3 seed×18 capture에서 native/CPU H·V 120cells와 2,643,840각을 확인한다. 같은 ray의 zero baseline 대비 XYZ 이동은 noisy hit가 baseline에서도 hit인 슬롯에 한해 집계한다. 이는 실제 scene에서 ray perturbation이 일으킨 위치 변화이지 각도 σ 자체가 아니다. 경로별 Off 점군은 54회 모두 417점/capture로 동일하다. 개별CPU/통합CPU는 matched hit XYZ/distance 476,043개가 정확히 같다. 외부 ROS는 sensor 30stream 및 group 12display를 확인한다. PIE 카메라의 실제 54frame 중 44frame을 5fps 표시 GIF/MP4로 구성했다. RViz2 window는 복원해 캡처했지만 replay 중 viewport가 빈 화면이라 비교용 RViz 시각 자료로 검증하지 않았다. 실행 조건·원시 데이터·남은 한계는 [N-AR-06](PhysicalModels/noise/stage-records/N-AR-06.md)에 기록한다.

### 2026-10-25 사용자 요청: 세 실행 케이스의 종합 비교

StreetCanyon10센서의 비교 케이스 명칭은 다음 세 가지로 고정한다. 실행 기록·토픽·RViz 표시·발표자료에서 같은 이름과 의미를 사용하며, 기존 `native / individual / extension` 같은 모호한 라벨로 바꾸지 않는다.

| 고정 이름 | 연산 경로 | Angular-ray 설정 | 예상 발행 |
|---|---|---|---|
| **개별 RGL** (`individual-rgl`, I-RGL) | 센서별 native RGL graph 10개 | 센서별 σ=.1°/3°/10°/Noise OFF | 센서별 10개 PointCloud2 topic |
| **통합 RGL** (`unified-rgl`, U-RGL) | ray를 합친 native RGL graph 1개 | 기존 통합 RGL Noise API의 공통 σ=.1°를 전체 광선에 적용. Noise OFF 센서에도 공통 설정이 적용되는 현재 경로를 그대로 기록 | 통합 PointCloud2 topic 1개 |
| **통합 전처리** (`unified-preprocess`, U-Pre) | 센서별 CPU angular-ray 전처리 후 raytrace graph 1개 | 센서별 σ=.1°/3°/10°/Noise OFF, 해당 graph의 native angular Noise는 비활성 | 통합 PointCloud2 topic 1개 |

U-RGL의 공통 σ 경로는 센서별 특성 보존 기준선이 아니다. I-RGL·U-RGL·U-Pre 결과를 혼동하지 않으며, RGL과 CPU의 유효 정확도 동등성 주장은 §2.5 기준선·원점 gate를 별도로 통과해야 한다.

### 실시간 PIE → ROS 2 → RViz2 시각 검증 순서 [고정]

PIE/RViz 시각 검증은 매 실행에서 아래 순서를 지킨다. 이는 저장된 PCD를 재생하는 절차가 아니며, PIE가 현재 발행하는 ROS 2 원본 topic을 확인하고 같은 원본 topic을 RViz2가 직접 구독하는 절차다.

1. 프로젝트 ROS 2 환경 스크립트로 subscriber/checker를 시작하고 모든 기대 원본 topic의 subscription 준비 신호를 확인한다.
2. 지정된 실제 맵을 headless PIE로 실행해 현재 PCD를 발행한다. 이전 실행의 CSV/PCD/recorded bag/이미지에서 메시지를 복원하거나 publish하지 않는다.
3. ROS 2 checker가 기대 topic 모두에서 메시지를 수신해 `sensor_msgs/msg/PointCloud2` 타입, 양수 point count, frame, timestamp, 필수 field/type, point/row step과 data byte 수, finite XYZ를 확인한다. checker는 구독·검증만 하며 topic을 중계·병합하거나 point field/XYZ/ray index를 수정하지 않는다.
4. 검증이 통과한 뒤에만 RViz2를 실행한다. RViz2는 PIE 원본 topic을 직접 구독한다. relay/replay, zero snapshot 재발행, 센서 ID를 위한 intensity 덮어쓰기, TF 이동, PCD 좌표·field 수정은 허용하지 않는다.
5. 기대 topic 하나라도 누락되거나 메시지 검증이 실패하면 RViz2를 실행 결과로 제시하지 않고 해당 실행을 `blocked/failed`로 기록한다. 유효한 RViz frame은 live PIE가 송신 중인 동안 캡처한다.

검증 설정·수신 결과·RViz config·실행 ID를 같은 raw directory에 연결하고, 비교 창 제목을 **개별 RGL**, **통합 RGL**, **통합 전처리**로 표시한다. 시각화 전용 크기·배경 변경은 manifest에 기록하되 물리 입력이나 원본 PointCloud 메시지를 변경하지 않는다.

이번 시각 자료의 5px PointCloud 표시와 어두운 RViz 배경 RGB(18,24,36)는 표시 설정에 한정한다. 기본 Noise 비교·정확도 판정은 이에 의존하지 않는다.

세 케이스를 같은 조건에서 비교할 때 I-RGL은 센서별 경로, U-RGL은 기존 공통 native API 경로, U-Pre는 센서별 CPU 전처리 경로를 반드시 분리한다. ②는 noise OFF가 아니며 공통 설정 σ=.1°를 전체 광선에 적용하는 기존 통합 RGL 구현을 실행한다. U-RGL의 profile·원점·축 불일치는 정확도 결과로 기록하고 실행 비용 행에서 숨기지 않는다. 유효 API/CPU 동등 기준선으로 승격하지 않으며 기존 §2.5 gate는 유지한다. 이번 세 케이스는 모델·구조의 종합 비교다.

주 지표는 공통 capture dispatch 실제 시작부터 해당 주기10센서 마지막 출력 준비까지의 `max(ready_i)-dispatch_start`다. native publisher 처리·readback 완료를 포함하며 외부 수신 시각과 구분한다. 센서별 latency와 개별 native 실행구간10개의 합/통합배치1개의 비용을 보조 지표로 둔다. latency 합으로 주기 전체 시간을 대신하지 않는다. 10개가 모두 완료된 주기의 분포와 완전완료/부분완료/drop/실패 비율을 함께 보고하며, 누락 주기를 제거해 개선으로 판단하지 않는다.

FPS는 같은 새 실행의 D3D12 RenderOffscreen 헤드리스 PIE에서 고정1280×720 scene capture, 같은 카메라·렌더 설정으로 World tick 경계의 실제 wall-clock interval을 기록한다. 정상 구간에 완전히 들어간 프레임의 `frame_count/sum(frame_interval_seconds)`를 평균FPS로 쓰며 `mean(1/frame_ms)`나 `1/capture_latency`로 대신하지 않는다. 이는 해당 offscreen 렌더 조건의 UE World 업데이트 FPS이며 화면 표시·순수 GPU kernel FPS와 다르다. 기존 NullRHI 결과와 합쳐 동일 환경 수치로 표현하지 않는다.10초 예열·30초 측정·3반복·두 World 조건·10Hz 요청과 GPU idle/telemetry 규칙을 유지한다.

정확도는 같은 pose·ray 조건에서 케이스별 센서/축/반복당10,000이상 표본의 희망profile 일치율, 평균·std오차, ray origin·XYZ/distance 관계·ray_idx·외부schema를 수집한다. ②의 알려진 특성 상실은 자동화 수집 실패와 구분하며 숨기지 않는다. 시각 자료와 통계를 새 실행 ID로 연결하고 소스·설정·환경/프레임 raw를 보존한다.

### 3.1 공통 기록

각 capture에 다음을 기록한다.

- 실행 ID, 조건 ID, timestamp
- World 관리용 `SensorId`, 최초 구성 때 자동 생성·저장한 전체 GUID `StableSensorId`(계획: FGuid 128비트), 센서 표시 이름, capture sequence, topic, frame ID
- [계획] capture별 ReturnMode·슬롯 역할 표, point별 ReturnType·ReturnOccurrence와 원래 RayKey. 슬롯은 정책 역할로 복원하고 누락 슬롯을 당기거나 거리/배열 순서로 재번호하지 않는다.
- 입력 ray 수, 출력 point 수, 유효 hit 수
- non-finite point 수
- XYZ bounding box, 거리 min/max/mean
- intensity min/max/mean
- dropped scan 수와 latency
- 유효 요청마다 부여한 sequence, 요청/수락/완료/busy-drop 구분, drop 사유·요청 시각 및 World/반복/전환 구간
- [계획] B 구조의 관리자 발급 요청 정보와 개별/통합 요청 주체, 센서별 완료/실패/zero-hit, 통합 batch 식별자·batch drop 및 센서별 drop의 대응. 모드 전환 전후 같은 센서의 ID·실험 키·sequence 연속성을 확인한다.
- 기준 표적의 선택 ray 거리·좌표 오차

### 3.2 Noise

- zero-noise에서 입력 ray/hit identity와 좌표 변환을 확인한다.
- [계획] CPU Noise 내부 위치·원점·거리는 m, 외부 UE/snapshot 위치는 cm·거리 필드는 m로 확인한다. cm↔m 왕복·Y 부호·nonzero sensor origin·native adapter의 이중 스케일 방지를 검사하며 zero/disabled는 불필요한 변환으로 입력을 바꾸지 않는다. 단위 계약은 [공통 구현 계획 §2.1](SENSOR_MODEL_IMPLEMENTATION_PLAN.md#21-cpu-noise-내부-길이-단위--a-방식-계획-설계-결정-확정-구현-전)을 따른다.
- 평면 표적을 5 m, 20 m, 50 m에 배치해 거리 bias·표준편차·outlier 비율을 계산한다.
- angular-ray, angular-hitpoint, distance를 각각 단독 활성화한 조건을 유지한다.
- 고정 seed와 동일한 `StableSensorId + CaptureSequence + LocalRayIndex + DivergenceSampleIndex + 모델`에서 반복 결과가 일치하는지 확인한다. **[계획: 거리 표본 A 방식] Distance는 ReturnOccurrence도 key에 포함하고 return별 독립 표본을 사용한다.** 같은 입력·ReturnKey로 compact 재정렬과 독립/통합 CPU 경로의 재현성을 검사한다. `StableSensorId`는 센서 설정에 저장한 고정 실험 키이며 관리자가 자동 발급한 `SensorId`와 구분한다.
- [계획] Distance는 angular-hitpoint 이후 방향을 보정축으로 XYZ/signed distance 동기화를 확인한다. sigma>0 유효 입력에서 음수 출력도 포함한 표준화 잔차 `(d_out-d_in-mean)/sigma(d_in)`로 return 간 상관이 0과 부합하는지 검사하고, 표본 수·허용치는 실행 전에 N-01에서 고정한다. native/CPU는 평균·표준편차·분위수·상관으로 비교하며 표본별 bitwise 일치를 요구하지 않는다. 수식·남은 ReturnOccurrence/입력 경계 계약·근거 한계는 [Noise 구현 계획 §3.1](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#31-거리-노이즈의-return별-독립-표본--a-방식-계획-설계-결정-확정-구현-전)을 따른다. 현재 시험은 미실행이다.
- **[계획: 2026-10-24 사용자 결정, 구현 전] 음수 보정 거리는 RGL처럼 그대로 저장한다.** 음수/0/양수 출력에서 signed 거리·XYZ 관계와 point count·IS_HIT·metadata 보존을 검사한다. 내부 m 기준 `dot(P_out-O,u_before_distance)=d_out`, `norm(P_out-O)=abs(d_out)`를 사용하며 외부 cm 위치에는 `*0.01`을 적용한다. 음수 발생 건수·비율·최솟값을 실행 ID별 원시 signed 거리와 함께 보존하고, 전체 분포에서 음수 표본을 제거하거나 clamp/abs 처리하지 않는다. 음수 결과 자체는 실패가 아니며 예기치 않은 필터링·부호 소실·비유한 값·관계식 불일치가 실패다. 근거·예제·회귀는 [Noise 구현 계획 §3.2](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#32-음수-보정-거리의-native-방식-보존-계획-설계-결정-확정-구현-전)를 따른다. d=0 입력은 API 우선·잔여 예외 bypass로 결정했으며 NaN/inf 처리는 별도 결정 항목이다.

- **[계획: 2026-10-24 API 우선·0거리 입력 bypass, 구현 전]** native range/IS_HIT/compact와 CPU 모델의 병용을 검사한다. non-hit 표시값 0의 제외, 잔여 유효 0거리 입력의 exact bypass·생략 사유/건수, 정상 입력의 보정 결과 0/음수 보존을 별도 조건으로 둔다. 최소거리 기본값 0.1 m/0 설정 및 지원되는 모듈별 API/CPU 조합에서 ray/sample range·metadata·진입 상태 보존과 native/CPU Noise 중복 0건을 확인한다. hit count 0인 capture도 정상 완료/sequence 소비를 기록한다. 임의 epsilon이나 새 범위 clipping은 추가하지 않는다. bypass 입력은 Gaussian 분포 표본과 분리하고 입력·판정·수량을 보존한다. [Noise 구현 계획 §3.3](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#33-유효성-판정의-rgl-api-유지와-0거리-입력-계산-생략-계획-설계-결정-확정-구현-전)의 검증 계획이며 실제 혼합 경로 시험은 미실행이다.

- **[계획: 2026-10-24 정책 출력 슬롯 A 방식, 구현 전]** ReturnOccurrence는 capture 정책 슬롯으로 고정한다. 동일 ray index의 FIRST/LAST 등 다른 역할, compact 재정렬·누락 슬롯·동일 후보의 다른 역할, UNKNOWN/type 불일치와 정책별 single/dual 대응을 시험한다. 정상적으로 식별된 슬롯은 별도 Distance stream과 ReturnKey별 재현성을 보존해야 하며 모호한 출력을 배열 순서로 구제하지 않는다. raw 기록에는 ReturnMode·ReturnType·슬롯·원래 ray/sample과 field 수집 조건을 포함한다. [Noise 구현 계획 §3.4](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#34-returnoccurrence의-정책-출력-슬롯--a-방식-계획-설계-결정-확정-구현-전)의 검증 계획이며 현재 미실행이다.

- **[계획: 2026-10-24 자동 생성 GUID A 방식, 구현 전]** 최초 구성→저장→재로딩과 World/PIE 재생성·등록 순서 변경·반복·API/CPU 전환에서 같은 실험 센서의 GUID 유지 및 관리 ID 대응을 검사한다. 로그·원시 기록과 seed vector에는 전체 GUID를 보존한다. GUID 생성/저장 hook·복제/동적 생성·오류 정책·직렬화는 별도 확정/구현 과제다. [Noise 구현 계획 §3.5](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#35-stablesensorid의-자동-생성-guid--a-방식-계획-설계-결정-확정-구현-전)의 미실행 검증 계획이며 기존 asset을 수정하거나 시험 상태를 승격하지 않는다.

### 3.3 Divergence와 return

- 가는 기둥과 표면 경계를 사용해 보조 sample 수, 후보 수, 후보 공간 분포를 기록한다.
- 하나의 hit 후처리로 숨겨진 표면을 생성하지 않는다.
- dual return에서는 같은 ray index가 여러 번 나올 수 있으므로 point index가 아니라 `RGL_FIELD_RAY_IDX_U32`와 capture metadata로 센서·ray를 복원한다.
- zero divergence와 활성 divergence의 point count·candidate 분포를 비교한다.

### 3.4 Intensity

- native/default intensity와 CPU intensity를 분리한다.
- reflectivity 입력과 기본값 조건별 `intensity` field를 기록한다.
- PointCloud 결과와 ROS 2 PointCloud2의 field 값이 동일한지 확인한다.

### 3.5 공통 시각화 검증: 4센서에서 10센서로 확대 [계획: 규약 확정, 실행별 검증 필요]

**2026-10-27 사용자 결정.** Noise·Divergence·Intensity의 신규 시각화와 재검증은 **렌더링 없는 실제 PIE의 3개 케이스×서로 다른 설정의 센서 4개 → 유효성 확인 → 실제 테스트 씬의 같은 3개 케이스×센서 10개** 순서로 진행한다. 이 규약은 앞으로 수행할 절차이며 과거 실행을 소급해 통과시키지 않는다. 기존 물리 연산·정확도/성능 기준은 유지한다.

#### 세 케이스와 센서 profile

| 고정 명칭 | 실행 경로 | 4센서 → 10센서 |
|---|---|---|
| **개별 RGL** (individual-rgl) | 센서별 비동기 native graph, 센서별 설정 적용 | 4개 → 10개 센서 각각 실행 |
| **통합 RGL** (unified-rgl) | ray 병합 뒤 기존 단일 비동기 graph의 공통 native API 적용 | 4개 → 10개 센서 ray를 각각 병합 |
| **통합 전처리** (unified-preprocess) | 센서별 목표 특성의 CPU 전·후처리와 통합 비동기 raytrace | 4개 → 10개 센서의 특성별 처리 |

통합 RGL을 Noise OFF·개별 CPU·수정된 동등 API 기준선으로 바꿔 부르지 않는다. 목표 특성만 CPU로 전환하고 다른 특성은 API로 유지하며 실제 활성값·FeaturePath·graph 수를 기록한다. 기존 경로에 해당 모듈/하위 모델의 연결이 없으면 미구현/blocked로 기록하고 다른 케이스로 대체하지 않는다.

4개는 서로 다른 설정의 실제 센서 4개(A/B/C/Off)이며 하위 노이즈 모델 4종을 뜻하지 않는다. 목표 특성의 서로 다른 비영 설정 3개와 비활성 대조 1개를 배치하고, 개별 RGL·통합 전처리에 같은 센서별 profile을 전달한다. 통합 RGL에는 실제 기존 공통값을 전달하며 Off 센서에도 공통 효과가 적용되는지 관측한다. 10센서에서는 같은 A/B/C를 각 3개, Off를 1개로 확대한다(3/3/3/1).

Angular-ray의 참조 profile은 최신 그룹 시험의 A:sigmaH/V=0.1°, B:3°, C:10°, Off:noiseEnabled=false다. 평균은 0°이며 sigma는 최대 허용각이 아니다. 통합 RGL의 기존 공통 sigma=0.1°는 센서별 값과 구분한다. 다른 모듈에 도 단위 수치를 복사하지 않고, 해당 01/02와 구현 단계에서 정한 파라미터·단위를 manifest에 명시해 4→10 단계에서 유지한다. 초기 4센서 기록의 sigma=0/0.01/1/5°는 별도 과거 조건이며 새 profile로 재해석하지 않는다.

#### 무렌더링 PIE와 live 수신 순서

- UE는 실제 PIE World와 실제 RGL CUDA raytrace를 **-NullRHI**로 실행한다. headless와 렌더링 비활성은 구분하며 -RenderOffscreen/SceneCapture 자료는 새 규약의 무렌더링 조건으로 세지 않는다. CUDA/native/ROS 2 의존성은 여전히 필요하다.
- UE 렌더링이 없으므로 **PIE 원본 PointCloud2를 RViz2가 직접 구독한 화면**을 주 시각 증거로 사용한다. RViz2 표시 GPU 사용은 UE 렌더링 재활성화를 뜻하지 않는다. raw로 만든 정적 분석 그림은 보조 자료로 표시하고 live 화면이라고 부르지 않는다.
- 프로젝트 ROS 2 환경 스크립트 → checker의 모든 기대 topic 구독 준비 → PIE 실행/원본 발행 → 모든 topic 수신 검사 통과 → RViz2 직접 구독 → PIE 송신 중 캡처 → 안전한 drain/종료 순서를 지킨다. 앞의 실시간 PIE→ROS 2→RViz2 절차를 그대로 적용한다.
- 기대 topic마다 최소 5개 live 메시지의 타입·양수 point count·frame·timestamp·필수 field/type·point/row step·data byte 수·finite XYZ를 검사한다. 센서별/통합 topic 구성은 사전에 고정하고 4/10개 센서가 모두 포함되는지 귀속 자료로 대조한다. 빈 hit의 정상 완료 기능 시험은 유지하되 점군을 보여줄 fixture의 빈 결과는 시각 검증 성공으로 세지 않는다.
- replay/bag/저장 PCD 재발행, relay/중계 topic으로의 대체, zero snapshot 반복 발행, 색을 위한 intensity 덮어쓰기, 사후 TF 이동, 원본 XYZ/field 수정은 금지한다. raw 저장·사후 통계·영상 인코딩은 허용하되 새 live 실행처럼 재발행하지 않는다.

#### 4센서 유효성 게이트와 10센서 확대

1. **4센서 수집:** 센서별 설정·pose·ray pattern/range·scene·seed 정책·return/publish 조건을 고정하고 세 케이스를 동일 조건으로 순차 실행한다. 설정 차이가 보이도록 실제 센서 배치와 표적을 준비한다. 비교 중 케이스마다 센서를 옮기거나 FOV/거리/해상도를 좁혀 차이를 만들어내지 않는다.
2. **기능·수신 검증:** 실제 실행 경로·설정·센서 귀속·live 수신·frame/단위를 확인한다. 개별 RGL/통합 전처리는 각 모듈의 설정 보존·비활성 identity·분포/field 기준을 적용한다. 통합 RGL의 공통값 적용·센서별 특성 손실·원점/축 차이는 진단 결과로 보존한다. 세 케이스가 같은 결과여야 한다는 뜻은 아니며 예상과 다른 관측도 숨기지 않는다.
3. **시각 유효성:** 동일 축척·시점·표시 기준으로 전체 배치와 센서/profile별 점군을 PNG 및 GIF/MP4로 확보한다. 센서 이름·값/단위·Off·케이스 이름을 읽을 수 있게 표시하고 센서별 raw 수치와 연결한다. 노이즈 입력 분포와 장면 XYZ 산포를 구분한다. 차이가 안 보이면 raw·시점을 점검하고 가시성/표본 부족을 기록하며 이미지 강조를 정확도 통과로 대신하지 않는다.
4. **확대 허용:** 위 기능·수신·시각 유효성을 기록한 뒤에만 새 10센서 실행을 시작한다. 누락 topic·오귀속·빈 RViz 화면·미확인 경로는 failed/blocked로 남긴다. 기존 통합 RGL의 재현 가능한 특성 손실을 진단으로 확보한 것은 시각 비교 확대가 가능하지만 물리 동등성 실패를 통과로 바꾸지는 않는다. §2.5 및 §7의 완료 gate는 유지한다.
5. **실제 테스트 씬:** 지정한 실제 맵에서 같은 세 케이스·profile·ray 사양·range·비교/표시 기준으로 10센서 시험을 수행한다. 센서 수·배치/scene 차이는 단계별 manifest에 명시하고 4센서 run ID를 선행 근거로 연결한다. 기존 Content/Blueprint 저장 없이 임시 배치하고 map hash 전후를 기록한다. 전체 10센서 배치·그룹별 확대·세 케이스 비교 시각 자료를 모두 확보한다.

Angular-ray의 실제 씬 참조는 StreetCanyon의 원래 360° 사양(72 yaw×17 pitch=1,224 ray/센서, range 0.01–100m)과 3/3/3/1 profile 기록이다. 이는 테스트 profile이며 현재 component 기본값을 뜻하지 않는다. 신규 실행은 실제 HFOV/HRES/VFOV/VRES·ray 수·pose를 다시 기록한다. 가시성을 이유로 테스트 사양을 조용히 바꾸지 않는다.

#### 산출물·갱신 확인·판정

각 단계는 새 run ID의 Artifacts 하위 모듈별 시각화 폴더에 보존한다. 실제 raw 경로와 관련 stage 기록을 연결하며 기존 raw·이미지를 덮어쓰지 않는다. 필수 산출물은 다음과 같다.

- 실제 명령, module/submodel·case·stage(4/10)·profile·활성값/FeaturePath·센서 ID/GUID/pose·ray/range·좌표/원점·seed/sequence·map/DLL/source/설정 hash·환경·topic/frame manifest
- PIE 로그·자동화 결과, 수정 없는 ray/hit/PCD/field 자료와 센서별 수치/정확도 통계, 모든 기대 topic의 live 수신 검사
- RViz 설정, PIE 송신 중 원본 캡처 frame, 전체/그룹 PNG, 세 케이스 비교 GIF와 MP4, 패널별 원본 run ID·capture 시각 대응
- 4센서 게이트 결과, 연결된 10센서 결과, 실패/blocked·기존 통합 경로의 물리 한계·검증 범위를 명시한 stage 기록

topic timestamp/sequence·payload hash·캡처 시각·원본 frame 수·서로 다른 이미지 수로 데이터와 표시 갱신을 확인한다. Off/정적 입력은 점군이 같을 수 있으므로 활성 노이즈의 갱신과 구분한다. 프레임 번호/진행 막대만 움직이는 것을 점군 변화 증거로 쓰지 않는다. 변화가 기대되는데 고정 화면이면 수신·RViz 갱신·캡처 타이밍을 재확인하고 미확인 상태로 남긴다.

GIF/MP4는 디코딩 frame 수·순서·실제 재생·GIF loop/duration·MP4 duration을 확인한다. 5fps 등 인코딩 속도는 표시용이며 센서 FPS/처리 성능이 아니다. -NullRHI에서 UE 렌더링 FPS를 주장하지 않는다. 점 크기(참조 5px)·배경(참조 RGB18/24/36)·색·카메라 차이는 표시 설정으로 기록하며 원본 필드나 정확도 판정을 바꾸지 않는다.

#### 근거와 현재 적용 한계

- 참고 채팅: **Noise 구현(Angular Ray)**, thread ID 01a170c9-7a7a-79c1-8466-784062e45ab0, 2026-10-27 열람. 세 케이스 이름 통일·원본 live 수신 우선·replay 금지·그룹 배치·360° 유지·프레임 갱신/재생 검사를 반영했다.
- 과거 조건/절차: [4센서 시각화](PhysicalModels/noise/stage-records/N-AR-01-unified-visual.md), [실제 씬 배치](PhysicalModels/noise/stage-records/N-AR-01-posed-scenes.md), [360° 그룹 시각화](PhysicalModels/noise/stage-records/N-AR-06.md). 당시 기록은 새 4→10 무렌더링 게이트의 완료 근거가 아니다.
- 현재 Scripts/Run-RGLPosedNoiseVisual.ps1 및 -Inner.cmd는 sensorCount=10과 -RenderOffscreen -d3d12를 사용하고 Scripts/Check-RGLPosedNoiseLive.py도 개별 10topic을 고정한다. 4센서 선택·무렌더링 PIE·가변 기대 topic/manifest·live 캡처/게이트 연결은 main의 후속 하네스 구현/검증 과제다. 아직 없는 SensorCount/NullRHI 옵션을 현재 실행 가능한 것으로 제시하지 않는다.
- 이번 변경은 문서 규약 추가이며 새 4/10센서 실행·시각 자료 생성·물리/성능 검증을 수행했다는 뜻이 아니다. 시각화 gate는 모듈 전체 통계·A/B·성능·외부 수신·실센서 검증 완료를 대신하지 않는다.

## 4. 성능 측정

2026-11-01 사용자 요청의 `DVG-SERVICE-TIMING`은 기존 발산 Noise OFF 조건에서 두 World·3경로 각각 예열10초+30초를1회만 진단 측정한다. GPU 서비스 시간은 `rgl_graph_run` 직전부터 마지막 결과 field 회수 완료까지이며 host API 처리·대기·복사를 포함한다. CPU 분할은 이 구간 밖 경과 시간이며 OS thread CPU 시간이 아니다. 발행 요청→native completion은 ROS/native CPU도 포함하므로 별도 발행 서비스로 명시한다. 상세 계측 ON·새 바이너리·새 실행 ID를 보존하고 이전 coarse3반복과 합치거나1회로 통계 성능 판정을 대체하지 않는다.

다음 시간을 분리한다.

- Game Thread snapshot 및 ray preparation
- [계획] 관리자 요청 번호 발급·메타데이터/로그 처리 시간; 비교군의 로그 설정을 고정하고 ray 처리/GPU 실행과 분리
- worker queue 대기
- graph 실행 호출
- 실제 GPU 완료 또는 terminal yield 대기
- 결과 readback
- CPU 후처리
- ROS 2 format/publish
- 전체 capture latency
- World 정리/생성·센서 등록·graph 준비·예열 시간과 경로 전환/drain/capture 중단·재개 시간 (§2.4의 정상 측정 구간과 분리)

`rgl_graph_run()` 호출 시간만 GPU 완료 시간으로 사용하지 않는다. Unreal Insights trace와 ROS 2 수신 기록은 동일 실행 ID로 연결한다.

기록할 결과 표:

| 센서 수 | 조건 | 총 ray/scan | Game Thread median/p95 | GPU/yield median/p95 | CPU 후처리 | publish | scan rate | 누락률 | 정합성 |
|---:|---|---:|---:|---:|---:|---:|---:|---:|---|
| TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |

## 5. 실행 명령

프로젝트 스크립트가 요구하는 환경을 사용한다.

```bat
Scripts\Run-RGLSceneTests.cmd
Scripts\Run-RGLFpsBenchmark.cmd
```

`Run-RGLSceneTests.cmd`는 현재 이름과 달리 `RGL.*` 전체 자동화 테스트와 FPS 시험을 포함하므로 실제 `-Inner.cmd`의 `Automation RunTests` 범위를 함께 보존한다. 문서 전용 변경에서는 이 명령을 자동으로 실행하지 않는다.

ROS 2 기능 확인은 다음 스크립트와 환경 문서를 따른다.

```bat
Scripts\Run-RGLLidarDemo.cmd
Scripts\Check-RGLLidarTopic.cmd
Scripts\Run-RGLLidarRViz.cmd
```

## 6. 원시 데이터 보존

실행마다 다음 구조를 사용한다.

```text
<raw-root>/<run-id>/
  manifest.json
  conditions.json
  unreal.log
  insights.utrace
  ros2/
  pointcloud/
  summary.csv
```

- run ID는 조건, 센서 수, 실행 시각을 식별하되 Actor runtime name이나 등록 순서만으로 재현성을 정의하지 않는다.
- 기존 원시 기록은 덮어쓰지 않는다.
- `manifest.json`에는 commit 또는 작업 트리 식별자, 설정 파일 해시, 하드웨어·소프트웨어 버전을 기록한다.
- 실행별 조건 기록에 World/실행 맥락, 관리용 `SensorId`와 고정 실험 키 `StableSensorId`의 대응을 보존한다. 비교 조건 사이에 관리용 ID가 달라져도 같은 실험 센서의 키를 유지한다. World 유지 전환과 재생성 후 예열을 모두 시험하며, 같은 World의 동일 등록 센서는 번호를 유지하고 새 World에서 새 체계를 시작한다. 초기 숫자·센서 재등록 연결의 후속 결정과 §7.5의 반복 seed 목록·실제 초기화 절차를 기록한다.
- 측정값이 없으면 표의 값을 `TBD`로 유지한다.

## 7. 판정 기준

- topic/frame 혼선: 0건
- 손상되거나 non-finite인 point: 0건
- busy-drop: 동일 구조 API/CPU 대응 비교에서 CPU의 센서별 비율이 API보다 증가하지 않음 (§7.8). 처리 실패·빈 hit 완료·ROS 2 수신 누락과 구분
- 고정 표적 좌표·거리 오차: 조건별 tolerance 이내
- 반복 실행 point count 변화: noise 및 return 조건으로 설명 가능
- 통합 경로: 독립 경로 대비 센서·ray 재분배 오류 0건
- 성능 결론: median만이 아니라 p95/p99와 반복 편차를 포함. 특성별 API/CPU 비교의 capture latency 허용 한계는 §7.1의 signed 변화율 +10% 이하
- API/전처리기 전환 비교: 목표 특성의 플래그만 바뀌고 다른 특성의 RGL API 적용이 유지되며, 특성별 경로와 중복 적용 검사·정확도·성능 결과가 같은 실행 ID로 연결됨

위 기준을 충족하지 못하면 해당 조건은 [측정] 또는 [검증] 완료로 승격하지 않는다. 빌드 성공만으로 정확도·통계·성능 완료를 판정하지 않는다.

### 7.1 API 대비 CPU 처리시간 변화율 +10% [계획: 판정 기준 확정, 미측정]

2026-10-24 사용자 결정: **같은 실행 구조의 API 경로와 목표 특성만 CPU로 전환한 경로를 비교할 때, capture latency의 median과 p95 변화율을 각각 +10% 이하로 정한다.** CPU가 더 빠르면 변화율은 음수이며 그대로 개선 결과로 기록한다. 이는 사전 연구 목표이며 실제 성능을 측정하거나 달성했다는 뜻이 아니다.

```text
Delta_median_percent = 100 * (Median_CPU - Median_API) / Median_API
Delta_p95_percent    = 100 * (P95_CPU - P95_API) / P95_API

latency 목표 충족: Delta_median_percent <= +10 AND Delta_p95_percent <= +10
동등 표현: Median_CPU <= 1.10*Median_API AND P95_CPU <= 1.10*P95_API
```

분모의 API 측정 시간이 유효한 양수인 비교에만 적용한다. 절댓값을 취하거나 음수 결과를 0으로 바꾸지 않는다. 예를 들어 API 10 ms·CPU 8 ms는 -20%로 개선, API 10 ms·CPU 11 ms는 +10%로 허용 경계, API 10 ms·CPU 12 ms는 +20%로 목표 미달이다. 두 통계량 중 하나라도 +10%를 초과하면 해당 비교의 성능 목표 미달로 기록한다.

적용 조건:

- §2.3의 API 0/0/0 대비 단일 전처리기 1/0/0·0/1/0·0/0/1 비교를 우선 대상으로 한다. I/U 실행 구조를 각각 고정하고 다른 특성의 API 적용·센서 수·원래 ray/pose/range·물리 파라미터·capture schedule·publish·환경을 맞춘다. 단일 native graph로 대응 가능한 공통 프로파일 비교와 센서별 이종 파라미터 실험을 구분한다.
- capture latency는 수락되어 완료한 capture의 유효 요청 시각부터 GPU 완료·readback·CPU 후처리를 거쳐 출력 준비까지의 시간으로 정의한다. publish on 조건이면 설정된 publisher의 완료까지 포함하고 off 조건이면 출력 준비까지 측정한다. 비교군의 경계를 동일하게 두며 외부 subscriber 수신 시간은 별도 기록한다. graph 제출 호출 시간만으로 대신하지 않는다.
- §2.2–2.4의 예열·반복과 정상 구간 규칙을 유지한다. World 유지/재생성 조건과 반복별 API/CPU 원시 시간·median·p95·signed 변화율을 보존하고, 전환 직후·초기화·예열 비용은 별도 보고한다. 여러 조건을 합쳐 특정 구간의 +10% 초과를 숨기지 않는다.
- 정확도·센서별 특성 보존·재매핑 기준을 먼저 충족해야 한다. 완료 scan 수·요청 수·busy-drop·scan rate도 함께 확인하며 더 많은 요청을 버려 얻은 짧은 latency를 성능 개선 근거로 사용하지 않는다. busy-drop은 §7.8의 센서별 API 대비 증가 없음과 함께 판정한다. 나머지 모델/수치 허용치는 본 측정 전에 고정한다.
- I-N 대 U-C의 모델/구조 동시 변경, I-C 대 U-C의 통합 구조 효과, 여러 CPU 모듈의 조합 결과는 별도 비교로 보고한다. 이 단일 특성 전환 기준을 서로 다른 비교에 자동으로 적용하지 않는다. API/CPU 입력·sample 조건을 대응시키지 못하는 경우 제한을 명시하고 동등 조건의 목표 달성으로 판정하지 않는다.

성능 목표를 넘은 실행도 원시 데이터를 보존하고 정확도·성능 절충의 연구 결과로 보고한다. 목표 미달을 원시 결과 삭제나 연구 자체의 무효로 해석하지 않으며, 해당 성능 조건을 [검증]/[측정] 통과로 표시하지 않는다. 현재 실행 ID·측정값·raw 데이터는 없다.

### 7.2 Noise 표준편차 상대오차 5% [계획: 판정 기준 확정, 미측정]

2026-10-24 사용자 결정: **Noise의 관측 표준편차는 해당 설정 표준편차 대비 상대오차 5% 이하로 판정한다.** Angular-ray·Angular-hitpoint·Distance를 분리하고 센서별, 각도 축별, 거리 조건별로 평가한다. 서로 다른 센서나 하위 모델을 합쳐 특정 조건의 오차를 숨기지 않는다. 이는 사전 허용치이며 현재 표본·측정값·실행 ID는 없다.

설정 표준편차가 양의 상수인 시험의 판정식:

```text
StdDevRelativeError = abs(sigma_observed - sigma_configured) / sigma_configured
통과: StdDevRelativeError <= 0.05
동등 표현: 0.95*sigma_configured <= sigma_observed <= 1.05*sigma_configured
```

**[추가·수정 — 2026-10-25 각도 A 방식, 미실행]** Angular-ray/Angular-hitpoint의 각도 평가값은 RGL Y→X 선택 축 회전에 실제 적용한 `e_h`, `e_v`다. 축별 mean/stddev를 같은 단위로 대조한다. 회전 결과의 Δazimuth/Δelevation이나 raw XYZ 산포를 설정 sigma로 직접 판정하지 않는다. H/V를 동시에 적용한 최종 점 하나에서 두 회전각을 항상 유일하게 복원할 수 있다고 가정하지 않으며, CPU 주입각 기록과 native 단축 시험·식별 가능한 stage별 잔차 수집을 설계한다. native 잔차를 수집/복원하지 못하면 해당 분포 검증은 보류한다. 현재 U-native는 이미 world-space인 ray 배열에 angular noise를 적용하므로 센서-local CPU와의 회전 중심 동등성이 미검증이다. 비영 센서 위치·자세에서 원점/축 동등성을 먼저 확인하고 차이가 있으면 기존 U-native 결과는 진단 조건으로 구분한다. frame 차이를 CPU 물리 오차나 최적화 성능으로 혼동하지 않으며 동등한 기준선이 준비되기 전 해당 A/B 완료를 보류한다. 기존 평균·분산·표본 수·seed 기준은 유지하며 Angular-ray는 Divergence 자손/return의 공유 오차로 표본 수를 늘리지 않는다. 축·좌표·키 계약은 [Noise 구현 계획 §3.6](PhysicalModels/noise/04_noise_integrated-implementation-plan.md#36-각도-노이즈의-rgl-축-회전-재현--a-방식-계획-설계-결정-확정-구현-전)을 따른다.

여기서 관측 대상은 해당 stage의 노이즈 오차/잔차이며 장면의 raw XYZ 좌표나 여러 거리의 점 분포 자체가 아니다. 각도는 같은 단위(degree 또는 radian)로 맞추고 거리 오차는 m로 평가한다. 표준편차는 평균을 제거한 표본 표준편차(N-1 분모)로 계산한다. 평균 편향은 별도 지표이며 표준편차 통과로 평균 정확도까지 통과했다고 간주하지 않는다.

Distance의 sigma가 각 입력 거리마다 달라지는 경우에는 보정 전 거리로 정규화한다:

```text
epsilon_i = distance_after_i - distance_before_i
sigma_i = base + rise*distance_before_i
z_i = (epsilon_i - mean_configured_i) / sigma_i   // sigma_i > 0
s_z = sample_stddev(z_i)                        // 평균 제거, N-1 분모
통과: abs(s_z - 1) <= 0.05
```

- 센서·사전 정의 거리 bin별로 정규화 잔차를 평가한다. bin 안의 sigma가 서로 다른 점을 단순히 모아 하나의 설정 sigma와 비교하지 않는다. 평균·표준편차·분위수·표본 수 및 bin 정의를 함께 기록한다.
- 거리 보정 결과가 0/음수인 표본도 그대로 포함한다. non-hit와 진입 시 0거리 bypass는 이미 정한 입력 판정으로 구분하고 사유·건수를 보존한다. 결과값을 보고 통계 표본을 임의로 제거하지 않는다.
- Angular-ray의 오차 표본은 hit/miss 선택에 따른 편향이 없도록 raytrace 전의 유효 ray를 기준으로 수집한다. Angular-hitpoint·Distance는 각 stage의 유효 입력과 전후 값을 대응시킨다. 경계/가는 표적의 hit 선택·표면 오차 시험은 별도로 유지한다. 단계별 잔차 수집·복원 adapter는 구현 과제다.
- sigma=0에는 상대오차 식을 적용하지 않는다. 해당 평가 축/모델에서 mean도 0이거나 disabled이면 그 오차 성분의 identity를 검사한다. mean이 0이 아니면 결정론적 편향을 적용하는 결과를 검사하며 identity로 취급하지 않는다. ray/hit 전체의 identity는 활성 오차 성분의 mean/sigma가 모두 0인 조건으로 검사한다. 이는 앞선 zero-sigma 설명의 적용 조건을 명확히 한 것이다. 수치 연산의 절대 허용치는 별도 동결한다.
- API/CPU에서 대응 가능한 설정·입력 조건을 고정하고 각 경로의 설정값 대비 결과와 native/CPU 관측 차이를 함께 보고한다. API에서 같은 잔차를 복원하지 못한 조건은 미검증 범위로 명시하며 CPU 설정값 기준 5% 통과만으로 native 등가성을 선언하지 않는다.
- 평균 편향은 §7.3의 설정 sigma 5% 기준, 표본 수는 §7.4의 각 평가 단위/반복 최소 10,000개로 별도 판정한다. seed/반복은 §7.5의 고정 목록·상이한 CPU seed와 별도 재생 검사로 구성한다. 상관·좌표 오차 허용치는 본 시험 전에 별도 고정한다. 표본 부족은 통과로 해석하지 않고 보류한다. 이번 표준편차 5%를 Intensity·Divergence 오차나 모든 출력 필드의 포괄적 허용치로 확대하지 않는다.

정확도 목표를 넘은 실행도 원시 자료와 조건을 보존하고 해당 시험의 목표 미달로 기록한다. §7.1의 성능 +10% 목표와 별도 판정하며 표준편차 5% 확정만으로 전체 정확도·모듈·N-01 상태를 승격하지 않는다.

### 7.3 Noise 평균 편향 오차는 설정 표준편차의 5% [계획: 판정 기준 확정, 미측정]

2026-10-24 사용자 결정: **관측 평균과 설정 평균의 차이는 설정 표준편차의 5% 이하로 판정한다.** 설정 평균 자체에 대한 상대오차가 아니므로 mean=0에도 적용할 수 있다. 표준편차의 5% 상대오차(§7.2)와 평균 편향 오차(본 절)를 각각 통과해야 한다.

설정 sigma가 양의 상수인 시험의 판정식:

```text
MeanBiasError = abs(mean_observed - mean_configured)
통과: MeanBiasError <= 0.05*sigma_configured
동등 표현: abs((mean_observed - mean_configured)/sigma_configured) <= 0.05
```

예를 들어 설정 sigma=0.03 m이면 mean 오차 허용치는 0.0015 m(1.5 mm)다. 각도도 같은 단위로 맞춰 센서·모델·수평/수직 축별로 검사한다. 장면의 raw XYZ 평균과 비교하지 않고 해당 stage에서 적용된 오차/잔차의 평균을 사용한다.

Distance처럼 sigma_i가 입력에 따라 달라지는 경우에는 §7.2와 같은 표본을 사용한다:

```text
z_i = (epsilon_i - mean_configured_i) / sigma_configured_i  // sigma_i > 0
통과: abs(sample_mean(z_i)) <= 0.05
```

센서·모델·축·사전 정의 거리 bin을 구분하고 raw 잔차 평균(각도 단위/m), 설정 mean·sigma와 정규화 평균·표본 수를 함께 기록한다. 정규화에는 관측 표준편차를 사용하지 않는다. native/CPU 각 경로의 설정값 기준 결과와 경로 간 관측 차이를 별도로 보존하며, 잔차를 복원하지 못하는 native 조건의 검증 완료를 추정하지 않는다.

sigma=0은 비율을 적용하지 않고 해당 성분의 결정론적 편향 epsilon=mean 결과를 검사한다. mean도 0인 성분은 identity이며 모든 활성 오차가 0일 때 ray/hit 전체 identity를 검사한다. 이 경우의 부동소수점 절대 허용치는 별도 고정한다. 유효한 양수 입력에서 발생한 signed 0/음수 출력도 표본에 포함하며, non-hit·진입 시 0거리 bypass와 invalid 입력은 기존 사전 정의 규칙·사유 기록으로 구분한다.

표본 수는 §7.4의 평가 단위/반복별 최소 10,000개로 정한다. CPU 반복 seed와 재현성 검사는 §7.5로 구성한다. 좌표/상관·결정론적 절대 허용치는 본 시험 전에 고정한다. 이번 결정은 평균 편향과 sigma의 검증 목표이며 실제 실행·물리 정확도·모듈 완료를 뜻하지 않는다. 실행 ID·표본·측정값은 아직 없다.

### 7.4 Noise 분포 시험의 유효 표본 최소 10,000개 [계획: 판정 기준 확정, 미측정]

2026-10-24 사용자 결정: **sigma>0인 Noise 분포 시험은 각 반복에서 센서·하위 모델·평가 축·거리 구간별 유효 표본을 최소 10,000개 수집한다.** 조건당 최소 3회 반복은 유지한다. 10,000개는 전체 센서나 모든 구간을 합친 총수가 아니며, 3회 자료를 합쳐 한 반복의 부족을 채우지 않는다.

```text
각 평가 단위 = (실행 경로/조건, 반복, 센서, Noise 하위 모델, 평가 축, 거리 구간)
N_valid_unique >= 10,000
평가: §7.2 표준편차 상대오차<=5% AND §7.3 정규화 평균 절댓값<=0.05
```

Angular-ray/Angular-hitpoint는 활성 수평·수직 축을 각각 평가하며 Distance에는 해당 radial 오차 축을 적용한다. 거리 구간은 해당 시험에 사전 정의한 구간으로 고정하고, 여러 센서·모델·축·구간을 섞어 N을 채우지 않는다. sigma=0 identity/결정론적 편향 검사는 본 Gaussian 분포 표본 수 규칙과 분리한다.

- 유효 표본은 해당 stage의 유효 입력에서 생성한 노이즈 오차/잔차다. 입력 ray 수·출력 point 수를 곧바로 N으로 사용하지 않는다. Angular-ray는 raytrace 전의 원래 ray별 오차를 기준으로 하며 그 오차를 공유한 Divergence sample/여러 return으로 N을 늘리지 않는다.
- 모델의 실제 난수 키·sample counter·축과 capture별 불변 메타데이터로 표본의 정체성을 기록한다. 동일 키·입력·설정의 재생은 재현성 검사이며 새 독립 표본으로 중복 집계하지 않는다. 다른 return이라도 같은 난수 표본을 공유했다면 반복 계수하지 않는다. 값이나 XYZ가 우연히 같은 서로 다른 표본을 값 비교로 제거하지도 않는다.
- 반복별 N을 따로 보고한다. 다른 실행 ID/World라는 이유만으로 같은 키·같은 난수 실현을 새로운 독립 반복이라고 주장하지 않는다. §7.5의 ExperimentSeed를 전체 난수 키에 포함하고 반복별 고정 목록과 대응을 저장한다. 관리자의 실운영 CaptureSequence를 되감지 않는다.
- §7.2–7.3의 signed 0/음수 보정 결과는 포함한다. non-hit·진입 시 0거리 bypass·invalid 입력은 사전 정의한 판정과 제외 사유/건수를 기록한다. 통과할 때까지 결과값을 골라 버리거나 재추출하지 않는다.
- 구간별 N·키 범위·조건·정규화 전후 잔차·통계량과 원시 데이터를 실행 ID에 연결한다. 평균과 표준편차는 같은 유효 표본 집합으로 계산한다. 평균·표준편차·상관 검증에서 중복 표본으로 표본 수를 부풀리지 않는다.
- N이 부족하면 해당 평가 단위는 판정 보류다. 사전 지정한 조건으로 추가 통계 수집을 수행하고 기존 원시 기록을 보존한다. 통계 수집을 연장하거나 별도 run으로 수행했다면 성능의 30–60초 정상 측정 창과 구분해 기록한다. +10% 성능 판정을 위해 서로 다른 길이/경계의 측정 창을 임의 비교하지 않는다.

10,000개 충족은 검증 통과의 충분조건이 아니다. 독립성·평균/표준편차·기하/재매핑·동일 입력 조건을 함께 검사한다. 표본 수·수집 경로·원시 데이터가 아직 없으므로 단계/시험 상태는 승격하지 않는다.

### 7.5 반복별 고정 CPU seed와 별도 재현성 검사 [계획: 설계 결정 확정, 미실행]

2026-10-24 사용자 결정: **CPU 분포 시험은 반복마다 서로 다른, 사전에 고정한 seed를 사용하고 동일 seed·입력·키의 재생 검사는 별도로 유지한다.** 조건당 최소 3회 반복과 각 평가 단위/반복 최소 10,000개를 유지한다. 다른 seed라는 사실만으로 독립성 검증을 완료했다고 주장하지 않으며 stream/키·상관 시험과 원시 기록으로 확인한다.

CPU Noise에는 반복별 실험 난수 seed `ExperimentSeed`를 별도 값으로 전달하는 계약을 추가한다. 이 이름은 제안 필드이며 현재 runtime에 구현되었다는 뜻은 아니다.

```text
공통 식별: CaptureKey/RayKey/ReturnKey는 기존 정의 유지
일반 CPU Noise 난수 키 = Hash(ExperimentSeed, RayKey, ModelTag)
Distance 난수 키       = Hash(ExperimentSeed, ReturnKey, "distance")
```

- 본 시험 전에 반복별 seed 목록과 순서를 고정하고 버전·조건·반복 index를 함께 기록한다. 구체 숫자는 실행 구성에서 정하며 결과를 보고 통과하는 seed로 교체하지 않는다. 같은 비교 묶음의 대응 CPU 조건(I/U·World 유지/재생성 등)은 같은 반복 index에 같은 ExperimentSeed를 배정한다.
- ExperimentSeed·전체 GUID·sequence·ray/sample·return 슬롯·모델 구분과 설정을 capture에 고정해 Worker에는 값으로 전달한다. seed 변경을 이유로 GUID를 재발급하거나 같은 World의 CaptureSequence를 초기화하지 않는다. 동일 seed라도 capture sequence나 입력이 다르면 같은 표본을 기대하지 않는다.
- 분포 시험은 서로 다른 seed의 반복별 통계·표본 수를 따로 보고한다. 재현성 검사는 저장된 seed·완전한 입력 snapshot·키·파라미터로 재생한다. 독립/통합 CPU 결과의 ReturnKey별 일치도 완전히 대응한 입력·seed에서 검사하며 실운영 카운터를 되감지 않는다.
- conditions/manifest와 raw 잔차에는 seed 목록·반복별 값·입력/설정 hash·키 범위·수집/재생 구분을 보존한다. 같은 seed/입력/키의 재생 자료를 새 독립 표본으로 합산하지 않는다. 값이 우연히 같은 서로 다른 표본을 값 비교로 제거하지 않는다.
- native RGL seed를 CPU와 동일하게 제어할 수 있다고 가정하지 않는다. pinned API의 seed 제어 지원 여부·실제 제어 범위와 graph 재사용/재생성 맥락을 기록하고, 제어할 수 없는 경우 native RNG seed는 uncontrolled로 명시한다. CPU seed를 native에도 적용했다고 표시하지 않으며 API/CPU는 대응 가능한 설정의 분포로 비교한다. native와 CPU의 표본별 bitwise 일치는 요구하지 않는다.

필수 검증 [계획]: 같은 seed/입력/키의 재현성, ExperimentSeed 변경이 반영되는 기준 vector·stream 구분, 모듈별 키 분리와 전체 GUID 보존, Worker snapshot의 seed 불변성, 반복/World 전환 시 GUID·sequence 규칙과 seed 기록의 일치, 재생 자료 중복 집계 방지. seed 자료형·직렬화/hash·실제 전달 필드는 공통 adapter와 Noise 구현에서 명시하고 동결한다. source 연결·시험·측정 결과는 아직 없다.

### 7.6 Distance return 간 Pearson 상관계수 절댓값 0.05 이하 [계획: 판정 기준 확정, 미측정]

2026-10-24 사용자 결정: **같은 원래 광선에서 나온 서로 다른 정책 슬롯의 정규화 거리 노이즈 사이에서 관측 Pearson 상관계수의 절댓값을 0.05 이하로 판정한다.** 적용 대상은 Distance의 return별 오차이며 XYZ 좌표의 상관, 한 return 안의 각도/거리 공분산, 다른 모델의 상관 허용치까지 확정한 것이 아니다.

```text
z_a_i = (epsilon_a_i - mean_a_i) / sigma_a_i
z_b_i = (epsilon_b_i - mean_b_i) / sigma_b_i
epsilon = signed_distance_after - distance_before
sigma   = base + rise*distance_before                // 각 return의 설정값
r = sum((z_a-mean(z_a))*(z_b-mean(z_b)))
    / sqrt(sum((z_a-mean(z_a))^2)*sum((z_b-mean(z_b))^2))
통과: abs(r) <= 0.05
```

동일 실행 조건/반복 안에서 ExperimentSeed·StableSensorId·CaptureSequence·원래 LocalRayIndex로 광선을 대응시키고 사전에 지정한 서로 다른 정책 슬롯 a/b를 짝짓는다. 각 return의 원래 DivergenceSampleIndex·ReturnKey·ReturnType도 보존한다. 선택된 sample이 서로 다를 수 있으므로 sample index가 같아야 한다고 제한하지 않으며, compact 배열에서 이웃한 점을 짝으로 추측하지 않는다.

- 센서·반복·리턴 정책/슬롯 쌍·사전 정의 거리 조건을 나누어 평가한다. §7.4의 표본 수 규칙에 따라 각 상관 평가 단위/반복에 유효한 고유 짝 최소 10,000개가 필요하며 한 쌍을 두 개의 독립 관측으로 세지 않는다. 평균/표준편차의 개별 return N과 pair N을 따로 기록한다.
- 두 return 모두 해당 stage의 유효 입력이고 sigma>0이며 paired 잔차가 유한한 경우에 계산한다. non-hit·누락 슬롯·진입 시 0거리 bypass·invalid는 사전 판정과 사유/건수를 기록한다. Noise 보정 결과의 signed 0/음수는 그대로 포함한다. 짝이 부족하면 보류하며 다른 센서/반복/슬롯 쌍을 합쳐 부족을 숨기지 않는다. single-return 조건은 적용 대상 아님으로 기록하고 지원되는 dual/multi-return 조건의 검사를 대신하지 않는다.
- 설정 sigma=0인 성분은 §7.2–7.3의 결정론적 검사 대상으로 분리하고 상관계수를 0으로 대입해 통과시키지 않는다. 설정 sigma>0인데 관측 분산이 0이면 Pearson 값은 정의되지 않으며 분포/난수 생성 이상으로 조사한다. §7.2의 표준편차 검사와 함께 판정하고 상관 통과로 표시하지 않는다.
- 반복별 r·짝 수·seed·키 범위·슬롯/거리 조건·짝짓기/제외 사유와 원시 paired z를 보존한다. 같은 키 재생이나 같은 오차 복사로 pair 수를 늘리지 않고, 결과에 맞춰 짝을 재배열·제거하거나 seed를 바꾸지 않는다.
- native/CPU에서 대응 가능한 residual 수집 조건은 같은 규칙으로 보고하되 native 표본을 CPU 표본에 일대일 대응시키거나 같은 seed를 적용했다고 가정하지 않는다. 잔차/역할 정보를 복원하지 못한 조건은 미검증으로 명시한다.

이 기준은 유한 표본의 선형 상관을 검사하는 지표이며 Pearson만으로 모든 형태의 통계적 독립성을 증명하지 않는다. return별 난수 키/stream 분리·재현성·평균/표준편차 검사와 함께 사용한다. 허용치를 초과한 결과도 원시 기록을 보존하고 해당 목표 미달로 보고한다. 현재 paired 표본·실행 ID·측정 결과는 없으며 stage/test 상태를 승격하지 않는다.

### 7.7 독립/통합 경로의 XYZ·거리 차이 1 mm 이하 [계획: 판정 기준 확정, 미측정]

2026-10-24 사용자 결정: **zero-noise 조건 또는 같은 CPU 입력·ExperimentSeed·키·파라미터를 맞춘 독립/통합 비교에서, 대응 점의 XYZ 유클리드 차이와 signed distance 차이를 각각 1 mm 이하로 판정한다.** 센서·원래 ray·return 슬롯과 point count의 정확한 대응이 전제다.

```text
E_xyz = norm(P_independent - P_unified)           // 동일 좌표계, m
E_d   = abs(d_independent - d_unified)            // signed 거리, m
통과: E_xyz <= 0.001 AND E_d <= 0.001             // 대응하는 각 점마다
```

- 비교 전에 두 결과를 같은 센서-local frame·축·단위로 맞춘다. UE cm 위치는 m로 변환하고 RGL/UE 좌표 변환은 기존 converter/adapter 계약을 따른다. sensor origin·capture pose·Scene 상태를 맞추며 raw world/local 또는 cm/m 값을 혼용하지 않는다.
- 같은 입력·키가 확정된 값 재생 검사 또는 정합한 zero-noise I-Z/U-Z, 동일 CPU I-C/U-C 조건에 적용한다. 저장된 capture 입력 재생은 실운영 manager sequence를 되감는 절차와 구분한다. 움직이는 장면의 상태를 대응시키지 못한 조건을 같은 입력이라고 가정하지 않는다.
- StableSensorId와 capture·원래 LocalRayIndex·DivergenceSampleIndex·정책 슬롯/ReturnKey로 대응시킨다. native 전역 RAY_IDX의 통합 offset이나 World별 관리 ID 숫자가 같아야 한다고 요구하지 않고 sidecar의 원래 센서/광선 귀속과 ID 대응을 검증한다. 배열 위치·거리순·최근접 XYZ로 짝을 추측하지 않는다.
- 센서 정체성·원래 ray/sample·정책 역할/슬롯·유효 hit 집합과 point count는 정확히 일치해야 한다. 누락·중복·오귀속은 1 mm 허용치로 용인하지 않는다. 빈 결과는 별도 zero-hit 정상 완료 검사로 확인하며 좌표 표본이 없는 것을 1 mm 정확도 검증 완료로 대체하지 않는다.
- 각 대응 점의 E_xyz/E_d와 키·pose·변환 조건·원시 XYZ/signed distance를 보존하고 max·mean·분위수·허용치 초과 건수를 보고한다. 평균만 낮다는 이유로 1 mm 초과 점을 통과시키거나 제거하지 않는다. signed 거리의 부호를 norm/abs로 지운 뒤 비교하지 않는다.
- pure helper의 disabled/all-zero identity는 기존 입력 보존 계약 그대로 검사한다. 이 1 mm를 identity나 모든 결정론적/단위 변환 시험의 포괄적 수치 허용치로 사용하지 않는다. sigma=0 결정론적 편향·각도/방향 등 나머지 수치 절대 허용치는 시험 구현에서 별도 명시한다.
- native와 CPU의 서로 다른 난수 실현은 점별 1 mm로 비교하지 않고 §7.2–7.6의 대응 가능한 분포/잔차로 비교한다. Intensity나 모든 물리 모델 정확도에 1 mm 기준을 확대하지 않는다. metadata/잔차를 복원하지 못한 조건은 미검증 범위를 명시한다.

허용치를 넘은 점·실행도 원시 기록을 보존하고 해당 대응 시험의 목표 미달로 보고한다. 이는 설정한 연구 목표이며 현재 대응 표본·실행 ID·실제 오차 측정은 없다. 단계/시험 상태는 승격하지 않는다.

### 7.8 CPU 경로의 센서별 추가 busy-drop 없음 [계획: 판정 기준 확정, 미측정]

2026-10-25 사용자 결정: **같은 실행 구조·요청 계획·작업 조건에서 CPU 경로의 센서별 관측 busy-drop 비율이 API 경로보다 증가하지 않아야 한다.** §7.1의 capture latency median·p95 변화율 각각 +10% 이하와 함께 만족해야 한다. 절대 drop 0을 모든 부하에 요구하는 것이 아니라 API 대비 추가 busy-drop을 허용하지 않는 연구 목표다.

```text
p_API = busy_dropped_valid_requests_API / valid_requests_API
p_CPU = busy_dropped_valid_requests_CPU / valid_requests_CPU
Delta_drop_percentage_points = 100 * (p_CPU - p_API)
통과: p_CPU <= p_API   // 동등 표현: Delta_drop_percentage_points <= 0
```

API 5%이면 CPU 5% 이하, API 0%이면 CPU 0%를 목표로 한다. 낮아진 CPU 비율은 음수 변화량으로 보존하며 abs를 취하지 않는다. 요청 수가 다른 경우 raw drop 개수만으로 비교하지 않는다. 분모가 0인 조건은 비율을 0으로 대입해 통과시키지 않고 비교 불가/보류로 기록한다.

- busy-drop은 depth 1·DropNewest에서 이전 capture가 처리 중이라 새 유효 capture 요청을 수락하지 않은 경우다. capture 하나에는 여러 광선이 포함되며 ray miss/out-of-range·point count·return 수와 구분한다. hit가 0개여도 정상 처리한 capture는 완료로 집계한다. native 실행/처리 실패·ROS 2 외부 subscriber 수신 누락을 busy-drop으로 섞지 않는다.
- 관리자/로그는 센서별 유효 요청·수락·완료·실패·busy-drop·미완료를 별도로 기록한다. 동일 World의 요청 번호 소비 규칙은 유지한다. 통합 batch drop 1회와 센서별 요청 drop을 구분하며 분모/분자는 모두 같은 센서의 capture 요청 단위로 집계한다.
- 센서 수·원래 ray pattern/range·scan rate·물리 profile·다른 특성의 API 적용·publish·Scene/환경·정상 측정 기간을 고정한다. 실제 요청 수·요청률·완료 수·완료 scan rate도 보고해, 요청을 덜 생성하거나 선별한 조건을 동등한 성능 비교로 처리하지 않는다.
- 정상 구간에 요청 시각이 속한 capture를 같은 방식으로 집계한다. 구간 종료 후 수락된 작업은 안전하게 정리해 완료/실패/미완료를 확인하고 해당 요청의 실제 완료 latency를 보존한다. 진행 중 작업을 drop 또는 완료로 임의 분류하거나 끝난 시점에서 latency를 잘라내지 않는다.
- 센서·실행 조건·반복·World 유지/재생성의 각 대응 비교를 따로 보고한다. 다른 센서나 반복의 개선으로 증가한 조건을 숨기지 않는다. 계획된 경로 전환/capture 중단·초기화·예열의 요청 공백과 비용은 §2.4대로 별도 기록한다.
- 정확도·메타데이터·처리 성공과 동등 입력 조건을 확인한 뒤 §7.1과 함께 판정한다. 일부 capture가 실패하거나 관측/입력 조건이 불명확한 실행을 낮은 drop 비율만으로 통과시키지 않는다. 기준선 자체의 drop·목표 scan rate 미달도 원시 결과로 보고한다.

각 raw 실행은 센서/World/조건·repeat/seed·요청 sequence 범위, 요청/수락/완료/실패/drop count·사유·시각, p_API/p_CPU·변화량, 처리시간 통계를 연결한다. 실패/부족/추가 busy-drop이 있는 결과도 보존하며 해당 성능 목표 미달/보류로 기록한다. 이 기준은 관측 비율에 대한 연구 목표이며 현재 실행 ID·counts·측정값은 없다. 실제 drop/latency 통과나 stage 완료로 승격하지 않는다.

## 8. 근거와 현재 한계

근거 파일:

- `AGENTS.md`
- `Docs/PROJECT_ROADMAP.md`
- `Docs/INITIAL_STAGE_REPORT_DRAFT.md`
- `Docs/RGL_LIDAR_SENSOR_COMPONENT.md`
- `Scripts/Run-RGLSceneTests-Inner.cmd`
- `Scripts/Run-RGLFpsBenchmark-Inner.cmd`

현재 확인된 한계:

- [미측정] 이 프로토콜에 연결된 실행 ID와 원시 데이터가 없다.
- [미검증] 통합 경로에서 센서별 CPU 물리 특성 보존
- [보류] 실제 센서 rosbag 또는 실측 데이터 calibration

## 2026-10-30 사용자 요청: 통합 비동기 Hitpoint/Distance 4조건 증분 비용

이 실험은 native API와 CPU의 물리 동등성 비교와 구분되는 사용자 지정 CPU 후처리 ablation이다. off / hitpoint / distance / both를 실제 URGLUnifiedLidarSubsystem의 async worker에서 실행한다. OFF는 두 목표 후처리 효과가 없고, hitpoint/distance는 각각 해당 CPU 모델만 활성, both는 Angular-hitpoint→Distance다. target 효과의 OFF와 CPU 선택을 conditions/manifest에 기록한다.

- StreetCanyon 원본 asset, 10센서(3/3/3/1 A/B/C/Off), 센서당 1224 ray(72×17, 360°/34°, range 0.1–100 m), 10 Hz 요청, 같은 pose와 원본 센서별 10개 ROS topic을 고정한다.
- H/V hitpoint sigma .05/.15/.35 degree, mean .01 degree; Distance base .01/.03/.08 m, mean .005 m, rise .002 m/m. Off 센서는 bEnableNoise=false다. 물리 calibration 값이 아닌 측정용 합성 profile이다.
- Angular-ray는 CPU zero 경로로 네 조건에서 동일하게 유지한다. native divergence0, FIRST, intensity100/alpha.1, native Distance 효과0도 동일하다. 비영 native angular-ray의 원점 문제를 이 비교에 섞지 않는다. 다른 물리 특성을 CPU로 변경하지 않는다.
- 조건별 10초 예열+30초 정상 측정, 3회, 같은 World 연속 전환과 조건별 PIE World 재생성을 각각 수행한다. 반복별 순서는 off→hitpoint→distance→both / both→distance→hitpoint→off / off→hitpoint→distance→both로 사전 고정한다. seed는 104729/130363/155921이다. 같은 World에서 sequence를 되감지 않는다.
- 실제 요청 timestamp로 정상 구간을 고르고, nominal tick·실제 dispatch·예열·지연 요청·전환/drain 비용도 보존한다. worker-ready 전체 latency, GT snapshot, queue, native 잠금 대기, GPU 완료 포함 readback, CPU 후처리, native 발행 완료를 기록한다. 완료/실패/drop/미완료와 센서별 횟수를 함께 집계한다.
- 하나의 unified batch timing이 센서별 raw에 중복되므로 batch 통계는 한 번만 집계하고, sensor latency는 따로 계산한다. 각 조건·반복·World별 min/max/mean/median/p95/p99/std와 OFF 대비 signed 변화를 보고한다. 서로 다른 반복의 결과로 실패를 숨기지 않는다.
- 이 비교의 OFF 대비 변화에 native/CPU용 latency +10% gate를 자동 적용하지 않는다. full API/CPU·개별/통합 gate와 신규 물리모델의 RViz 시각 게이트도 대체하지 않는다. NullRHI 조건에서 rendering FPS를 보고하지 않는다.
- checker 준비→PIE 원본 발행→기대 topic의 frame/field/count/timestamp/유한값/signed 기하 검사 순서를 지킨다. replay/relay·XYZ 수정 없이 직접 구독하며 native publisher 완료와 외부 수신을 구분한다. 모든 원시 자료·source snapshot·환경/DLL/map hash·GPU telemetry는 새 실행 ID에 저장한다.

## 2026-10-30 사용자 요청: API 재현성과 Angular-ray 결합 분석

API 재현성을 (1) 정상 입력의 결정론적 기하/필드, (2) 확률 분포, (3) 경계 입력 정책으로 구분한다. pinned DLL 직접 호출을 근거로 하고 local RGL kernel source는 설계 설명으로만 사용한다. CPU와 native RNG bitwise 일치를 요구하지 않는다. 정상 기하 기준은 기존1mm, 분포 기준은 센서/profile·축·거리·return-slot별 N>=10000·3반복·평균.05sigma/std5%, Distance slot pair abs(r)<=.05다. KS/Wasserstein/두 경험분포 차이는 진단 수치이며 사후 합격 기준으로 만들지 않는다.

- Direct API: point-array origin frame/rigid pose에서 Angular-hitpoint Y→X와 Distance, mean-only/양수·음수 출력, .02/50m와 3개 profile/3반복을 비교한다. 합성 두 slot은 실제 multi-return 후보 생성 검증과 구분한다. zero/음수 입력·XYZ/distance 불일치는 정상 hit parity에서 분리한다.
- Native geometry: 실제 StreetCanyon 10센서에서 sensor-local ray → native angular-ray → sensor transform → raytrace/compact → native hitpoint → distance의 올바른 기준선을 CPU 통합과 비교한다. ray mean .5deg / hitpoint mean .25deg / distance mean .02m, sigma0 controls와 목표 OFF를 사용한다. 실제 기존 unified native 경로(월드 ray 병합 뒤 공통 AR/Distance, hitpoint 미연결)는 진단으로 보존한다.
- Combined accuracy: 4→10센서, ray OFF/ON×post4조건. 같은 capture key·canonical world ray를 독립 RGL graph로 trace한 뒤 CPU reference를 적용해 실제 unified worker 출력과 비교한다. 이것을 운영 independent CPU adapter 완료로 부르지 않는다. zero 대비 XYZ 변위·hit 추가/손실·entity 변화는 의도된 물리 모델 효과이며 API 재현 오차와 분리한다. 원래 precompact ray 각도/키를 raw로 저장하고 반복/센서/축별 N>=10000을 확인한다.
- 성능: 기존 4조건과 ray OFF/ON을 교차한8조건. StreetCanyon10센서, 원래360°×34°/72×17=1224rays/sensor, range .1–100m, 10Hz, native divergence0/FIRST/intensity100 alpha.1, 원본 센서별10topic을 고정한다. post profile은 직전 실험과 같다. AR ON sigma H/V A=.1deg/B=3deg/C=10deg/Off0, mean0. 3/3/3/1 합성 진단 profile이며 실센서 calibration 값이 아니다.
- 각 World 방식별8조건×3회, 조건마다10초 예열/전환 직후+30초 정상 측정. 순서는 ray0_off/H/D/both→ray1_off/H/D/both, 둘째 반복 역순8, 셋째 정순8. seed104729/130363/155921, 같은 World sequence 유지, 재생성 World 새 번호를 유지한다. 새8조건의 ray0 대조군도 재측정해 과거 실행과 하드웨어 상태가 다른 자료를 임의로 짝짓지 않는다.
- AR는 교차를 다시 계산하므로 출력 hit 수가 변할 수 있다. AR ON/OFF의 point count exact를 합격 기준으로 두지 않는다. 같은 key·AR 입력을 대응시킨 조건의 post 처리 전후 hit 집합 보존은 별도 검사한다. CPU ray 처리 비용은 현재 GT Prepare에, hitpoint/distance 비용은 worker Postprocess에 들어간다. latency·queue·readback·publish·drop·point 수를 함께 기록한다.
- 같은 AR 상태에서 post 효과 차이와, 같은 post 상태에서 AR 추가 차이를 각각 paired repeat/World별로 계산한다. normal request timestamp window, warmup/drop/late, 원본 source/DLL/map hash와 GPU telemetry를 보존한다. 이8 CPU ablation은 native API 대비 성능 동등성 gate나 전체 Noise/Sim-to-Real 완료를 대신하지 않는다.

## 2026-10-30 CPU Noise 최적화 순차 A/B [계획, 실행 전 등록]

A=기존 scalar 경로, B=공통 FNV-1a prefix 캐싱, C=B+중복 기하 계산 제거. 같은 바이너리에서 A/B, B/C를 비교하며 RNG/표본 매핑을 바꾸지 않는다. 고정 기존 소스를 독립 reference로 보존한다. B는 난수·XYZ·distance·direction bit 동일, C는 난수·XYZ·signed distance bit 동일 및 direction 차이<=1e-12를 목표로 한다. zero/invalid/negative-output/센서 원점/키 불일치와 sample/slot을 별도 확인한다.

실제 StreetCanyon10센서×1224rays×10Hz, A/B/C/Off3/3/3/1, 세 Noise 모두 CPU, 기존 profile/원본10topic/FIRST/native 설정을 고정한다. 각 variant10초예열+30초정상×3회, 순서는 A-B-C/C-B-A/A-B-C이며 World 유지1개/재생성9개다. 같은 World sequence는 유지하고 다른 variant의 임의 동일 sequence 강제 재사용을 하지 않는다. 과거 실행을 대조군으로 대신하지 않는다. GT prepare/postprocess/latency median·p95·drop·point count·publish/readback과 source/map/DLL/CPU/GPU 환경을 보존한다.

별도 순수 계산 benchmark는 같은 key/input 배치를 세 경로로 처리하고10초예열+30초×3회/variant를 측정한다. 반복 key는 timing용이며 신규 분포 표본으로 집계하지 않는다. 기준선 함수의 checksum으로 계산 제거를 방지한다. 실제 출력의 동일 key/reference 대응과 직접 원본 ROS 수신은 별도 기능 시험으로 확인한다. 병렬화·버퍼 캐싱·RNG 변경은 이번 비교에서 제외한다.

개선 효과는 반복을 독립 단위로 paired log(time_optimized/time_reference)의 평균과95% Student-t 구간(df2, t=4.302653)을 보고한다. time 감소율의95% 구간 하한>0일 때 이 부하의 절감 근거로 판단하며, 그렇지 않으면 효과 미확정으로 기록한다. batch 표본 수를 독립 실험 반복 수로 대신하지 않는다. Noise 계산 개선과 전체 지연 개선을 분리하며 native API 대비 성능 gate로 해석하지 않는다.

최적화 성능 실행 전10초 GPU 최대5%, 전체 CPU 최대15%를 준비 게이트로 확인한다. 준비 실패는 측정 미실행으로 보존하며, 실행 도중 CPU/GPU telemetry도 기록한다. 이 기준은 이번 최적화 A/B의 환경 준비 조건이다.

최적화 runtime accuracy의 최초3발행/phase 실행은 동일 key 점군 bit 일치를 통과했지만 일부 best-effort 구독 수신이3개 미만으로 실패했다. 실패 raw를 보존하고 새 실행에서는 A/B/C 모두 동일하게6capture/phase로 늘려 수신 여유를 확보한다. checker의 최소3메시지 기준은 유지한다. 성능 측정의 요청 계획·예열·정상 구간·반복 수는 변경하지 않는다.

위 수신 재검증은 기능 fixture의 연속 frame burst를 피하기 위해 capture 완료 후 최소0.1초 간격을 둔다. 실제 성능 하네스의 고정10Hz 요청 스케줄은 그대로다. 수신 기준과 source timestamp별 phase 분류는 변경하지 않는다.

최적화 accuracy 재검증에서 각 variant마다 Configure가 publisher graph를 재생성해 DDS 발견 구간이 섞인 것을 확인했다. 이후 같은 profile의 B/C 전환에는 Configure를 반복하지 않는다. A에서 profile graph를 만들 때 실제 원본 구독자가 topic마다3메시지를 받은 acknowledgement를 확인하는 discovery warmup phase를 명시하고, 이후6capture의 비교 phase를 시작한다. warmup48개/비교144개 모두 기존 checker의 topic별>=3 수신 기준을 그대로 적용한다. ACK는 수신 관측만 기록하며 재발행·payload 변경은 하지 않는다. fixture는 진입 전 CDO를 snapshot하고 종료 시 복원해 후속 회귀 시험의 설정을 오염시키지 않는다. 실제 성능 하네스의10초예열/30초정상9조건은 변경하지 않는다.

실질적인 통합 경로 개선은 정확도 통과, 시간 감소율95% 구간 하한>0, paired 반복의 관측 busy-drop율 증가 없음이 함께 확인될 때 주장한다. 순수 계산 개선은 GPU/native 발행·전체 지연 개선과 별도로 판단한다.

최적화 성능 준비 검사 -01/-02는 monitor 시작 직후 CPU20.8/22.0% 뒤5–11%로 안정된 표본 때문에 UE를 시작하지 못했다. 이후 모든 A/B/C 성능 실행은 monitor 시작 대기12초를 별도 기록하고 다음 신선한10초 구간(CPU2초×5, GPU1초×10)의 동일한 최대15%/5% 기준을 적용한다. 시작 표본을 삭제하지 않고 telemetry에 보존하며 기준을 완화하지 않는다.

## 2026-10-31 Noise CPU와 native 발산·신호 처리 호환성 [계획: 사용자 요구, 실행 전]

Noise CPU 레이어는 다른 물리 기능의 native API를 유지한 상태에서도 검증해야 한다. 기존 Noise 단독·FIRST·발산 0 실험을 아래 결합 조건의 통과로 소급하지 않는다. 구현 경계는 SENSOR_MODEL_IMPLEMENTATION_PLAN과 Noise 01·02·04의 같은 날짜 절을 따른다.

| 고정·전환 항목 | 사전 고정할 비교 |
|---|---|
| Noise | angular-ray/hitpoint/distance 각각의 zero/native/CPU와 지원 조합. CPU 활성 하위 모델의 동일 native 효과만 중립화한다. 단일 하위 모델 전환 시 다른 Noise의 선택도 기록·유지한다. |
| native 발산 | H/V 0 대 비영 조건을 분리하고 API 값·ray 입력·실제 후보/선택 결과를 기록한다. Noise 시험을 위해 비영 발산을 임의로 0으로 바꾸지 않는다. |
| native return | FIRST 후 LAST/SECOND/STRONGEST 및 실제 지원할 dual 정책을 개별 검증한다. 중복 ray index·누락 역할·같은 후보의 복수 슬롯을 포함한다. 미지원 정책은 거부/보류로 남긴다. |
| native 신호 | 실제 사용하는 default intensity·reflectivity alpha 및 지원되는 기존 신호 설정을 고정하고 native 산출값의 보존을 확인한다. 별도 역제곱 거리 모델을 native 감쇠 API로 간주하지 않는다. |
| 실행 구조 | 독립/통합, 같은 World 전환/재생성·예열, 원점·좌표·range·topic·field·drop 조건을 기존 규약대로 대응한다. 공통 native 설정의 센서별 특성 손실은 별도 진단으로 보존한다. |

정확도 검사는 동일 capture의 native 선택 결과를 CPU 후처리 직전 보존해 대응한다. valid hit에 대해 Noise zero는 XYZ·distance의 exact identity, 비영 후처리는 기존 각도·signed 거리 식과 metadata 귀속을 확인한다. return 역할·count·기존 native intensity 등 Noise가 바꾸지 않는 field는 전후 일치해야 한다. Angular-ray ON은 실제 교차·입사각·신호가 달라질 수 있으므로 OFF와 hit 집합/intensity exact를 요구하지 않는다. native RNG/발산의 재현성이 미확정이면 별도 capture의 bitwise 동일을 가정하지 않고 동일 원본 hit 및 선언한 통계 단위로 비교한다.

Noise 전 물리 거리는 native Distance node까지 포함한 hit Noise 적용 전에 보존해야 하며, 필요한 입사각·return type·식별 정보도 readback/sidecar 경계를 검증한다. native 내부 sample ID가 노출되지 않는 경우를 기록하고 sample index를 만들어 채우지 않는다. native 신호를 Noise 후 측정 거리로 재감쇠하거나 Strongest를 재선택하는 동작은 이 호환성 경로에 넣지 않는다.

통계 표본·반복·분포·거리 return 상관·XYZ 허용치는 기존 §7의 해당 기준을 유지한다. native 신호의 원본 보존 검사는 동일 buffer/field identity 검사이며 새 감쇠식의 수치 검증이 아니다. 실제 미지원 조합, 추가 기하/신호 수치 모델의 tolerance와 fixture는 실행 전에 기록하고 결과에서 지원 범위를 좁혀 숨기지 않는다.

성능은 각 결합 조건의 정확도 통과 후 같은 native 설정·입력·출력 경계를 유지해 GT 준비/완료 대기/readback/CPU 후처리/publish/전체 latency·완료/drop을 측정한다. Noise 단독 CPU 시간 절감을 native 기능 결합 또는 +10% API/CPU gate 통과로 대신하지 않는다. 기능·원본 수신 후 §3.5의 실제 PIE 3케이스×4센서→10센서 live RViz 시각 gate를 별도로 수행한다. 새 run ID/raw/manifest가 생기기 전까지 이 절은 미실행 계획이다.

### FIRST 결합 시험 사전 고정 조건 (2026-10-31)

실행 전 조건은 `Artifacts/NoiseRuntime/native-compat-20261031-plan-01/preregistered-conditions.json`에 보존한다. N10은 센서별 native Noise 10graph 비동기 참조, C10은 동일 구조에서 Noise 3종을 CPU로 전환한 참조, U1은 운영 통합 비동기 CPU 1graph다. N10/C10은 Noise 경로 비교이며 N10/U1은 병합 효과까지 포함한다. 두 비교를 같은 구조의 +10% gate로 혼동하지 않는다. 각 경로는 native H/V 발산 0.5°, FIRST, intensity100, alpha0.1을 유지한다.

4센서 A/B/C/Off 후10센서3/3/3/1, zero/mean-only/stochastic를 검사한다. mean-only는 AR0.5°/HP0.25°/D0.02m, 모든 sigma0이다. stochastic는 AR sigma0.1/3/10°, HP mean0.01° sigma0.05/0.15/0.35°, D mean0.005m base0.01/0.03/0.08m rise0.002/m이다. seed104729/130363/155921의 405개 분포 cell마다 고유 key10000개, |정규화 평균|≤0.05, |표준편차−1|≤0.05를 적용한다. HP 각도 역복원의 안정성 조건은 range≥2m 및 |Z|>0.5sqrt(X²+Z²)다. AR은 compact 전 전체 pose로 역복원한다. Native 난수열의 bitwise 동등성은 요구하지 않는다. KS 비교는 설명용이며 사후 pass threshold를 만들지 않는다.

U1의 정확도는 동일 제출 world rays를 native 발산·신호로 재교차한 뒤 scalar CPU 참조와 대조한다(XYZ/distance≤1mm, intensity exact). mean-only Native/CPU 기하≤1mm와 hit key 집합 동일을 별도 검사한다. CPU zero는 보정 함수 bypass를, native zero node의 정규화 float 오차는 별도 1mm 수치 대조를 기록한다. native intensity=100cos(incident)의 절대오차≤0.001, reflectivity=alpha×intensity×보정 전 distance²의 상대오차≤1e-4를 확인한다. 이 식을 별도 intensity 거리 감쇠 모델로 확대하지 않는다.

추가 native 의도성 대조는 발산0°→0.5°에서 선택 hit 변화>0, intensity100→50에서 동일 기하와 intensity0.5배(오차≤0.001), alpha0.1→0.2에서 reflectivity2배(상대오차≤1e-5)다. FIRST_LAST는 native 실행과 반복 ray index를 확인하고 CPU 경로의 명시적 거부를 검사한다. 이 음성 검사는 dual 호환성 통과가 아니다.

성능은 같은 최종 Editor DLL로10센서×1224rays×10Hz, 예열10초+정상30초, 3반복 N/C/U→C/U/N→U/N/C를 World 유지/매조건 재생성에서 각각 실행한다. 신선한 유휴10초 CPU최대15%/GPU최대5% gate를 유지한다. 정상 구간은 tag가 아니라 실제 request timestamp로 분류하고 전후 경계 요청을 별도 보존한다. 센서 latency와10센서 batch latency, GT prepare, readback(완료 대기 포함), CPU postprocess, publish 완료, complete/drop을 기록한다. reference submit_ms는 미계측이며0을 측정값으로 해석하지 않는다. reference queue는 worker 진입 대기, mutex 대기는 execute에 포함하므로 U1의 구간과 단순 합산 비교하지 않는다. 추론 단위는3반복이며 paired log-ratio의95% t구간(df2)을 함께 보고한다.

live 비교는 개별 native/N10, 기존 통합 공통 native, 통합 CPU/U1의3케이스를4→10센서로 실행한다. 기존 통합 native에 HP stage가 없는 사실과 공통 파라미터 손실은 진단으로 유지한다. 원본 수신 ACK 이후 RViz를 열고 phase별 캡처 handshake로 다음 조건에 진행한다. 화면 갱신 QA와 원본 수신은 성능 측정과 분리한다.
# 2026-11-01 Divergence 공통 기능 fixture 추가 [계획·검증 진행]

native-reference/FIRST/Noise=0의 센서별 native 대 CPU 비교 허용오차는 실행 전에 거리 0.001m, XYZ 각 성분 0.002m, native intensity 0.01로 고정한다. hit/원 ray/슬롯 대응은 exact이며 실제 owner 궤적은 cm 값의 경로 간 일치를 확인한다. `Scripts/Analyze-RGLDivergence.py`가 동일한 명령 frame의 첫 구간을 대조한다. 이 허용오차는 mesh/spacing의 정확도 향상 기준이나 Strongest 판정 기준이 아니다.

별도 후처리 원점 진단은 FIRST/실제 sample XYZ/native Distance/Angular-hitpoint off에서 실제 제출 원점 기준의 거리 변위 식을 검사한다. `Scripts/Audit-RGLDivergencePostOrigin.py`의 첫 CPU frame exact key 대응, 잔차 norm≤50µm를 수정 후 실행 전에 고정했다. 이는 FP32 좌표·거리 왕복의 기능 불변식이며 위 native parity 허용치나 물리 정확도 기준을 대체하지 않는다. 수정 전 실패와 수정 후 실행은 별도 run ID/새 파일로 보존한다.

실행 도구 `Scripts/Run-RGLDivergence.ps1`은 방안 1→2→3 직렬 잠금과 run ID별 no-overwrite 기록을 사용한다. 최초 기능 조건은 StreetCanyon 실제 PIE(-NullRHI), 4센서 A/B/C/Off, 전각 H=V=0.05/0.15/0.5/0도, FIRST, Noise native off의 identity 대조다. `-NativeNoise` 조건에서는 다른 특성을 native로 유지한 결합 검증을 별도로 한다. 실제 owner에 동일 world-X 왕복 변위를 적용하며 초기 Noise 배치·자세를 보존한다. 명령 궤적 step과 World/wall 시간을 구분하고 이 fixture의 완료 대기 기반 frame 시간은 처리량/10Hz 성능 근거로 사용하지 않는다. cap·참조 거리·target 범위와 시각 게이트 제한은 [DVG-MAIN-01](PhysicalModels/divergence/stage-records/DVG-MAIN-01.md)을 따른다. 4센서 기능→원본 ROS 수신→RViz 직접 live 캡처·QA 및 자원 해제 후 10센서를 실행한다. 기존 warm-up/반복·정확도·성능 판정 조건을 면제하지 않는다.

## 2026-11-01 사용자 요청: Divergence 재시험 유휴 기준 완화

방안1·2의 `DVG-RETEST-12` 후속 실행은 `relaxed-v2`를 기본으로 한다. 약1초 간격으로 수집한 10개 표본의 **평균 CPU≤30%, 평균 GPU≤10%**를 시작 조건으로 사용한다. 순간 최대값으로 차단하지 않으며 모든 표본·평균·최대값을 보존한다. 표본 누락·NaN/무한대·0–100% 범위 밖 값은 통과시키지 않는다.

이것은 사용자 요청에 따른 신규 환경 조건이다. 기존 `strict-v1`(10개 표본의 최대CPU≤15%/GPU≤5%) 원시 실패·성능 결과는 그대로 유지하고 소급해 성공 처리하지 않는다. 새 Native 기준선과 CPU 후보는 같은 유휴 정책에서 다시 수집한다. manifest·analysis의 `idlePolicy`와 `comparisonCohort`로 구분하며 서로 다른 정책의 표본을 같은 반복군으로 합치지 않는다. 예열10초·정상30초 이상·3반복·직렬 실행·수치 정확도·drop/지연 판정은 유지한다. 이전 Noise 최적화/호환성 실행의 고정 조건을 변경하는 것은 아니다.

후속 사용자 범위 변경(2026-11-01, DVG-RETEST-12 한정): Noise 결합 시험을 생략하고2번 Noise OFF 비교를 우선한다. 1번의 진행 중 Noise run은 사용자 중단으로 보존·제외하며 이후 Noise 조건을 실행하지 않는다. Noise OFF/H=V전각0.15°/FIRST의 두World×3반복·예열/측정·latency/drop/cadence 기준은 유지한다. 상세 profiling은 별도 진단이며 정식 반복에 합치지 않는다. 변경 이력은 stage 기록 및 `Artifacts/DivergenceRuntime/retest-12-20261101-01/user-scope-amendment-no-noise.json`을 따른다. 기존 Noise 모듈의 실험 조건은 바꾸지 않는다.


## 2026-11-08 FrustumMask 순차 개선 [계획]

문자열 원 ray 키를 GUID·uint64 capture·local ray 구조체 키로 대체(비트 32), FIRST 선택의 불필요한 정렬 생략, query 배열 예약·결과 이동 순으로 하나씩 구현·검증한다. 각 단계는 직전 채택 마스크와 같은 바이너리로 고정 pose 4센서의 선택 리턴 및 원본 ROS 2 payload exact 비교를 먼저 통과해야 한다. 이어 후보 B 3회 종료 후 기준 A 3회, 매회 World 재생성·10초 예열·30초 측정, Noise OFF·FIRST·10센서×1,224ray·H/V 전각 0.15°·보조 한도 57·FrustumMask·NullRHI PIE를 유지한다. 처음 기준은 XYZ 발행 마스크 14다. 각 단계 최대·p95·100 ms 이상 배치, 완료·누락·Worker 세부 시계를 기록한 후 다음 변경에 착수한다. Sample 식별자·중복/유효성 검사·동률 우선순위·실제 교차·좌표·native 동기화 계약은 유지한다. 원시 자료는 Artifacts/DivergenceRuntime/frustum-followup-20261108-01 및 고유 실행 ID에 보존하며 실센서·모듈 전체 완료를 판정하지 않는다.


## 2026-11-08 순차 비교의 종료 경계 [일부 보류]

FrustumMask 키·FIRST·저장 공간 최적화는 각 단계의 같은 바이너리에서 직전 조합과 비교한다. 시작 유휴 통과만으로 계측 중 자원 부하 차이를 통제했다고 간주하지 않는다. 저장 공간 비교의 기준 마지막 반복에서 GPU 부하가 혼입돼 반복별 자료를 보존하고 정식 효과 판정을 보류했다. 유휴 재시도 실패 후 사용자가 현재 확보한 결과까지만 정리하도록 지시해 추가 성능 계측은 종료했다. 정상 일부 반복·변경군만의 결과는 부분 진단으로 표시하고 유효한 양쪽3회 A/B로 승격하지 않는다. 출력·원본 수신·회계 검증과 성능 채택은 별도로 기록한다. 실행과 판정 경계 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md`).


## N-AR-PREFETCH-01 — 발행과 다음 Angular-ray 준비 중첩 [계획·구현 중]

사용자 요청(2026-11-08)에 따라 현재 capture 발행 시작 시 다음 sequence용 sensor-local noisy pose를 값 전용 Worker에서 준비한다. 이 추측은 관리자의 Request/Accept/Drop/Finish를 호출하거나 번호를 예약하지 않는다. 다음 실제 요청은 기존 DropNewest depth1 판정 뒤 GUID·World·관리ID·sequence·seed·Angular 설정·패턴·최적화 수준이 모두 일치하는 완료 캐시만 소비하고 현재 Body transform으로 월드 pose를 만든다. 준비 미완료·키 불일치는 대기 없이 원래 Build로 fallback한다. 요청 횟수와 sequence 공백은 유지한다. 모드·센서 수명 변경 및 World 종료는 capture drain 후 native lock 밖에서 준비 task를 정리한다. 캐시는 기본 OFF, SetAngularNoisePrefetch 또는 RGLAngularNoisePrefetch=0/1로 선택한다. 기존 계산·난수 키·native 경로는 유지한다.

기능 검증은 scalar bit exact(최적화3종·zero/off·변경pose), 키/설정/패턴/World 불일치, busy-drop 번호 소모 및 관리자 요청 수, 실제 async PIE와 teardown을 먼저 수행한다. 이후 동일 바이너리에서 기존 FrustumMask110·Noise ON·FIRST·보조예산57을 고정하고 cache OFF/ON의4센서 원본ROS 게이트 후10센서 World 재생성 각3회(예열10초·측정30초), ON종료 후OFF 순으로 비교한다. relaxed-v2 유휴(10초 평균CPU≤30%,GPU≤10%)를 통과해야 성능 측정을 시작하며 중간GPU부하 차이는 성능 판정에서 구분한다. 준비/lookup/hit/miss와 실제 발행·준비 task 중첩, request→ready·p95·최대·100ms 이상·busy-drop·미발급을 기록한다. 원시는 고유 run ID에 보존한다.


### N-AR-PREFETCH-01 판정 경계 [구현·측정 규칙]

준비 캐시는 같은Noise ON profile·FrustumMask110·같은계측바이너리에서0/1만 바꿔 비교한다. 각세트ON3회→OFF3회·새World·10초예열/30초측정과 시작유휴를 유지하고4센서원본게이트를 먼저 통과한다. 서로다른capture의Noise payload 동일성을 요구하지 않고 동일입력bit일치와 원본수신유효성을 별도로검사한다. cachehit/miss는활성센서만집계하고미발급과busy-drop은구분한다. 발행구간과완료한준비task의동일monotonic시각교집합으로실제중첩을계산한다. CPU계산이없어졌다고표현하지않는다. 계측중시스템GPU부하차이가큰경우전체지연차이를모두cache효과로귀속하지않고과정·차이·후속조건을기록한다. 두세트의실행과제한 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/ANGULAR_NOISE_PREFETCH_2026-11-08.md`).


### 2026-11-08 Angular cache 교차 실행 재측정 [계획]

사용자 요청에 따라 같은 Noise ON·FrustumMask110·10센서×1224ray·FIRST·보조57·전각0.5° 조건에서 ON→OFF / OFF→ON / ON→OFF로 총6조건을 직렬 실행한다. 각 조건마다 Editor 재시작과 새World·10초예열·30초계측을 적용하고 반복별 seed104729/130363/155921을 쌍 안에서 동일하게 사용한다. 단일 반복 index를 하네스의 명시적 옵션으로 전달하되 센서계산코드·DropNewest·capture키는 바꾸지 않는다. 기존 cache ON/OFF4센서원본 게이트를 새 측정 바이너리로 다시 통과한 뒤 진행한다. 매 조건 시작10초 평균CPU≤30%·GPU≤10%를 요구하며 유휴 미달은 계측하지 않는다. 계측중 시스템GPU·clock·전력·Windows프로세스별GPU엔진을 원본기록하고 자원불균형을 숨기지 않는다. 전체 latency·p95·최대·≥100ms batch·busy-drop·미발급·완료율과GT준비/캐시적중/발행중첩을 반복별로 비교한다. 원시자료는 새실행ID별 보존하고 기존 세트와 합치지 않는다.


2026-11-08 교차실행 사용자 조건 변경: "일단 GPU 이슈는 무시하고 진행해줘"에 따라 현6조건은 GPU부하를 기록하되 유휴 미달을 실행차단 사유로 삼지 않는 진단 실행을 허용한다. 실패한 유휴검사는 그대로 보존하고 성공으로 변경하지 않는다. 실제로 유휴에 통과한 조건과 부하진단 조건을 manifest로 구분하며 GPU통제환경의 효과 판정으로 승격하지 않는다. 변경 근거는 Artifacts/NoiseRuntime/angular-prefetch-cross-20261108-01/gpu-policy-amendment.json이다.


### 2026-11-08 Unreal Insights 스레드 계측 [계획]

사용자 요청으로 CPU/task/frame/bookmark/contextswitch trace와 RGL 준비·Worker·mesh chunk·선계산·query·발행 구간을 계측한다. Noise ON·FrustumMask110·10센서·같은seed104729의cacheOFF/ON을각1회새Editor/World·10초예열/30초진단으로직렬수집한다. 이미허용된GPU부하진단을유지하고원본ROS와회계도검사한다. .utrace와Unreal Insights의threads/timers/events CSV를보존한다. trace구간의관측스레드·최대중첩과OS실제동시실행·GPU커널스레드를구분하고,trace오버헤드가있는결과를기존성능A/B에합치지않는다. DLL내부가UE trace를발행하지않거나contextswitch권한이없으면그범위는미확인으로남긴다.


2026-11-08 Insights 실행 완료 범위: [N-AR-INSIGHTS-01](PhysicalModels/noise/stage-records/N-AR-INSIGHTS-01.md)은 별도 RGL_Measure region과 CPU scope에 한정한다. ContextSwitch 권한 부족과 기본 Session/MemAlloc/RHI·끝 transport 경고는 원본 보존하며 OS on-CPU·메모리·GPU 분석 통과로 표시하지 않는다. 모든 capture·192 chunk 계수와 원본 ROS/회계는 검산했으며 반복1회 추적 수치는 정식 A/B와 분리한다. 원본·해석 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/RGL_THREAD_INSIGHTS_2026-11-08.md`).

## EllipticalCone 전용 최적화 모드 비교 [계획]

동일 바이너리·공통 마스크 110에서 기존 교차 계산 `baseline`과 원뿔 전용 단일 모드 및 조합을 비교한다. 실행마다 manifest와 Editor가 기록한 실제 모드가 일치해야 한다. Noise OFF·FIRST·보조 한도 57을 고정하고, 고정 4센서의 선택 리턴·원본 ROS payload와 원뿔 경계 fixture를 대조한 뒤 이동 10센서 World 재생성을 조건별 3회 순차 수행한다. 매회 10초 예열과 30초 계측을 적용한다. 전체 평균·p95·최대·완료율·누락, 후보 구성 경과 시간과 `FindTarget` 호출 수를 보존한다. [모드와 실행 명령](PhysicalModels/divergence/stage-records/DVG-MESH-CONE-MODES-01.md)

## EllipticalCone all / FrustumMask 110 순서 교차 및 리턴 품질

양쪽 공통 마스크 110, 동일 Editor·native DLL·StreetCanyon, 이동 10센서×1,224 ray, Noise OFF, FIRST, H/V 전각 0.15°, 보조 한도 57 조건을 적용한다. 쌍마다 seed 104729/130363/155921를 공유한다. EllipticalCone→FrustumMask / FrustumMask→EllipticalCone / EllipticalCone→FrustumMask 순서로 직렬 실행하며 각 실행은 새 Editor와 새 World를 사용한다. 10초 예열·30초 계측, 시작 유휴 relaxed-v2, 완료 배치 지연 및 미발급·busy-drop·시스템 부하를 기록한다.

품질 시험은 실제 RGL 레이캐스트에서 경사면, 동일 entity의 부분 가림, 서로 다른 entity의 부분 가림을 확인한다. H/V 전각 0.60°/0.20°와 역방향, 보조 한도 1·8·57, FIRST/LAST를 양쪽에 동일 적용한다. 실제 제출 수와 최종 물체·표면 깊이·거리를 보존한다. 가시 표면 기준은 동일한 타원 영역을 조밀하게 샘플링한 광선의 첫 교차 중 실제 거리 최솟값·최댓값이다. Native API의 발산 리턴도 비교에 포함한다. 실제 리턴 누락·표면 오류와 올바른 표면 위의 거리 오차를 구분한다.

## query 저장 공간 110/238 교차 재검증

같은 Editor 바이너리에서 공통 마스크 110과 여기에 저장 공간 비트 128을 켠 238을 비교한다. EllipticalCone은 양쪽 원뿔 비트 7, FrustumMask는 동일 기하 경로를 사용한다. 각 마스크의 실제 RGL fixture와 각 경로·마스크별 고정 4센서 선택 리턴 및 원본 ROS 2 payload의 바이트 동일성을 먼저 확인한다.

성능은 StreetCanyon 이동 10센서, Noise OFF·FIRST·H/V 전각 0.15°·보조 한도 57, 새 Editor와 World, 예열 10초·측정 30초, 동일 seed의 세 쌍으로 수행한다. EllipticalCone의 마스크 순서는 110→238 / 238→110 / 110→238, FrustumMask는 238→110 / 110→238 / 238→110이다. 경로 실행 순서도 타원→마스크 / 마스크→타원 / 타원→마스크로 교대한다. 모든 실행은 relaxed-v2 유휴가 필요하다. 결과 매핑·query CPU·요청부터 Native 발행 완료까지의 배치 평균과 p95·최대, 실제 제출 수, 누락·busy-drop과 측정 중 시스템 CPU/GPU 부하를 함께 보존한다.

## 2026-11-16 센서별 발행 그래프 교차 측정 [계획]

- **비교군.** A는 기존 센서별 범위 순회, 센서별 발행 그래프 제출 및 XYZ Yield 완료 확인이다. B는 최종 점군 한 번 분할, 공통 발행 그래프 제출 및 완료 확인이다. 같은 검증용 Editor 바이너리와 배포 RGL DLL에서 `GP_LEGACY_SENSOR_PUBLISH=1/0`으로 전환한다. 고정 4센서 원본 토픽 비교와 오류·종료 회귀 기록으로 해당 바이너리를 확인한다. [기능 검증 기록](PROJECT_STATUS.md#2026-11-16-통합-결과의-센서별-배치-발행-검증)
- **고정 조건.** StreetCanyon 이동 10센서, 1,224 원 광선/센서, 10 Hz, NullRHI, A/B/C/Off 3/3/3/1, CPU Angular-ray·Angular-hitpoint·Distance, EllipticalCone all, 공통 마스크 238, LAST 단일 순회, H/V 전각 0.5°, 보조 상한 57을 고정한다. 양쪽 모두 센서별 원본 10토픽과 로컬 frame을 사용하고 상주 워커·비동기 요청 컨텍스트 H2D·Angular-ray 선계산은 OFF로 둔다.
- **실행 순서.** 새 Editor와 새 World마다 10초 예열한 뒤 30초를 측정한다. Seed 104729는 A→B, 130363은 B→A, 155921은 A→B로 실행하며 각 쌍은 동일 seed를 공유한다. 실행 전 `strict-v1`의 1초 간격 10개 표본에서 시스템 CPU 최대 15%, GPU 최대 5% 이하를 확인한다. 유휴 미달의 실행 ID와 원시 표본은 보존하고 같은 슬롯을 다시 시도한다. 기존 자원 모니터로 CPU·GPU 부하를 기록하고, `nvidia-smi --query-gpu=timestamp,utilization.gpu,clocks.sm,temperature.gpu,power.draw --format=csv --loop-ms=1000` 출력을 회차별로 저장한다.
- **지표와 판정.** 배치당 교차 query와 발행 그래프 제출 수, 결과 분할·입력 준비 포함 발행 CPU 경과, 첫 발행 제출부터 Native 완료까지의 경과, 최초 요청부터 완료까지의 전체 지연을 기록한다. 10센서가 모두 점을 가진 완료 배치에서 교차 2회와 발행 A 10회/B 1회를 확인한다. 각 회의 평균·중앙값·p95·최대, 100 ms 초과 수, 완료·미발급·busy-drop·실패와 원본 10토픽 수신을 나란히 보고하고 쌍별 차이를 비교한다. Native 완료와 외부 수신 시점을 구분한다. 고정 4센서 결과는 기능 판정에 사용하며, 10센서의 지연 변화와 부하 편차는 각 회차의 새 실행 ID에 보존한다.

## 2026-11-17 VisibleSurface와 EllipticalCone 교차 측정 [계획]

- **기능 게이트.** 실제 RGL 기하 fixture에서 중심 miss의 보조 hit와 다른 엔티티에 있는 가시 표면을 확인한다. 고정 4센서에서 각 측정 경로와 같은 `LAST`·CPU Noise 3종·통합 발행 조건으로 센서별 원본 토픽의 frame·필드·stamp·회계를 확인한다. VisibleSurface에서 발행 오류 주입 후 같은 World 복구, 빈 배치, 센서 재등록, pending 상태의 PIE 종료와 새 World 복구를 검사한다.
- **교차 조건.** 위 10센서 StreetCanyon 새 World 조건을 유지하고 양쪽 모두 통합 발행을 켠다. A는 기존 EllipticalCone all·보조 한도 57·LAST 단일 순회, B는 VisibleSurface·보조 한도 1·공통 LAST 선택이다. 양쪽 모두 공통 마스크 238, CPU Angular-ray·Angular-hitpoint·Distance, 상주 워커·비동기 H2D·Angular-ray 선계산 OFF다. 세 seed를 A→B, B→A, A→B로 실행한다. 각 회 시작에 `strict-v1` 유휴 검사를 적용하고 10초 예열 후 30초를 측정한다. 각 경로의 운영 예산을 비교하며 알고리즘과 광선 수의 개별 영향은 이 결과로 분리할 수 없다.
- **판정.** 중심 광선의 공통 그래프 1회와 보조 광선이 있을 때 공통 그래프 1회를 소스 및 배치별 query·광선 수로 확인한다. 보조 광선 수와 후보 준비·Raytrace 회수·발행 준비·발행 완료·전체 배치 지연, busy-drop·미발급·실패, 시스템 CPU·GPU 부하, 원본 ROS 2 10토픽 수신을 동일 정의로 집계한다. 기하 fixture의 표면 판정을 이동 장면의 토픽 일치나 전체 정확도로 확장하지 않는다.

### 2026-11-20 후속 최적화의 사전 분석 기준 [계획]

운영 경로의 57 대 1 비교를 완료한 뒤 동일 한도 1 대 1과 FIRST를 별도 실행 ID로 비교한다. 같은 기하 경로의 출력 보존 최적화는 한 변경씩 기존/변경 3쌍을 비교한다. 각 조건의 평균·중앙값·p95·p99·관측 최대·100 ms 초과 수, 예정/발급/완료/busy-drop/미발급/실패, 토픽별 기대 stamp·수신 stamp·누락과 공통 완료 배치 수를 기록한다. 성공 판정에는 기대 원본 메시지 누락 0과 처리 실패 0을 포함한다. query/발행 회계 통과와 수신 통과를 각각 확인한다.

계측을 보강할 때는 내부 가림 profile의 capture CSV 연결, entity BVH 구축과 병렬 묶음 대기·벽시계를 추가한다. 본측정은 양쪽 같은 계측·로그 옵션을 고정하고, 실제 CUDA launch·첫 커널 확인용 상세 trace는 별도 진단 실행으로 둔다. trace 수집 옵션은 설치 버전과 Windows 지원을 먼저 확인한다. 기존에 끝난 4센서 기능 게이트의 유휴 미달·busy-drop을 정식 성능 근거로 승격하지 않는다. 중단된 10센서 측정은 완료 0/6회를 유지하며, 후속 실험은 사용자 지시 시점에 새 run ID로 실행한다. 비용 재집계·자료·실험 행렬 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NEXT_OPTIMIZATION_PLAN_2026-11-20.md`)

### DVG-MESH-VISIBILITY-ORDER-01 가림 BVH 방문 순서 [계획]

사용자의 작업 시작 지시에 따라 계측 연결과 새 환경의 운영 경로 비교를 진행한다. 초기 VisibleSurface 계측에서 탐색과 가림의 누적 작업 시간이 비슷하고 BVH 구축은 작은 비중이었다. 운영 경로 3쌍을 확보한 뒤, 가림 검사에 한정해 가까운 경계 진입 거리의 자식 노드를 먼저 방문하는 단일 변경을 비교한다. 실제 삼각형 교차·가장 가까운 blocker·거리 동률의 entity/triangle 순위·불확실 판정·보조 광선 예산과 sample 순서를 보존한다.

비교는 같은 바이너리에서 기본 OFF인 방문 순서 플래그만 전환한다. 양쪽 VisibleSurface 1/LAST·CPU Noise 3종·공통 마스크 238·통합 발행, 상주 워커·비동기 H2D·Angular-ray 선계산 OFF다. 실제 기하와 고정 4센서 원본 출력·오류·종료를 통과한 뒤, seed 104729의 OFF→ON, 130363의 ON→OFF, 155921의 OFF→ON을 새 World에서 실행한다. 각 회 strict-v1 유휴·10초 예열·30초 계측을 적용하고 가림/탐색·전체 지연·완료·drop·미발급·원본 수신을 판정한다. 변경 후 전체 지연·누락의 개선이 확인되지 않으면 채택을 보류한다.

첫 seed 104729의 OFF 회차에서 측정 중 GPU 최대 44%와 미발급 20건을 관측했다. 최초 3쌍을 보존하고 같은 바이너리·seed의 ON→OFF 역순 1쌍을 추가한다. 시작 유휴·warm-up·계측 시간은 동일하며 추가 자료를 최초 3쌍의 합산에 섞지 않는다.

### 2026-11-21 중단 후 독립 재측정 [계획]

사용자 재개 지시에 따라 11월 20일의 잠정 성능 자료를 새 실행으로 확인한다. 소스 88파일·Editor DLL·native DLL·맵과 기존 기능 게이트의 일치를 확인한 같은 바이너리를 사용한다. 물리 모델·CPU Noise 3종·통합 발행·상주 워커 OFF·비동기 H2D OFF·Angular-ray 선계산 OFF 조건을 유지한다.

시작 strict-v1의 1초 간격 10표본(CPU 최대 15%·GPU 최대 5%)과 함께, UE Editor 프로세스도 자원 표본마다 확인한다. 해당 raw 경로와 NullRHI 인자로 식별한 자체 시험 프로세스만 허용한다. 다른 UE Editor나 식별할 수 없는 UE Editor가 시작 전 또는 실행 중 관측되면 해당 회차를 성능 집계에서 제외하고 기록을 보존한다. 1초 수준의 표본은 연속 추적이 아니며, Editor 이름을 사용하지 않는 별도 패키지 실행은 CPU·GPU 부하 기록과 함께 해석한다.

새 고정 4센서 원본 게이트에서 Cone·VisibleSurface OFF/ON과 프로세스 식별 기록을 확인한 뒤 운영 경로 6회, 방문 순서 OFF/ON 6회를 각각 새 World에서 수행한다. 각 반복은 seed 104729/130363/155921, A→B/B→A/A→B, 예열 10초·계측 30초다. 관측 중 자원 경합이 생긴 경우를 시작 유휴 통과만으로 독립 성능 근거로 승격하지 않는다. 11월 20일 기록과 합산하지 않으며 같은 분석 지표·query/발행·원본 수신 회계와 p95/p99·관측 최대의 채택 조건을 따른다.

### 2026-11-21 현재 최적화 경로의 PIE·RViz2 캡처 [계획]

추가 사용자 지시에 따라 성능 측정을 마친 뒤, 같은 바이너리의 VisibleSurface 방문 순서 OFF/ON을 정지 4센서에서 확인하고 10센서로 확대한다. 실제 `-NullRHI` PIE와 CPU Noise 3종·LAST·통합 발행·상주 워커/비동기 H2D/선계산 OFF를 유지한다. 원래 Retest fixture의 초기 pose와 `-RGLDvgStaticGate`를 사용하며 이동 성능 기록과 합산하지 않는다.

Checker 준비 → 원본 각 토픽 5개 이상의 field·frame·timestamp·유한값 검사 통과 → RViz2의 해당 원본 토픽 직접 구독 → 실제 창 8프레임 캡처 순서로 진행한다. 센서 로컬 점군을 보이기 위한 TF만 fixture의 실제 정지 pose와 `FRGLCoordinateConverter`의 `C R C`, cm→m 계약에서 만든다. 원본 PointCloud2의 재발행·replay·XYZ/field 변경은 하지 않는다. PNG·GIF·MP4와 viewport 변화·디코딩 프레임 QA, 캡처 중 모든 원본 토픽의 수신 증가를 raw와 연결한다.

사용자 후속 지시에 따라 결과 문서는 마크다운으로 작성하고 실제 RViz2 PNG·GIF·MP4를 연결한다. 브라우저 보고서의 스크린샷은 최종 산출물에 포함하지 않는다. 무렌더링 PIE의 검사 결과와 실제 RViz2 점군 화면을 구분한다. 이번 범위는 현재 통합 CPU 경로의 출력 보존 최적화 점검이며, §3.5의 전체 개별 RGL·통합 native RGL·통합 전처리 3경로 및 모든 물리 모듈의 시각 정확도 검증으로 승격하지 않는다.

### VisibleSurface 후보 준비 분해와 선별

기존 후보 쌓기와 `visibility_ms`에 가림·재조준 내부 구간을 추가로 계측한다. 후보 준비 벽시계에는 entity BVH와 병렬 dispatch→join·조립을 기록한다. 탐색·블로커·재조준은 묶음별 경과 합이며 배치 경과에 더하지 않는다. 상세 타이머를 켠 회차는 진단으로 분리한다.

독립 선별은 기존 10센서 새 World의 seed 104729, LAST, 보조 한도 1, CPU Noise 3종과 통합 발행 ON으로 각 1회 실시한다. 가까운 노드 우선과 추가 세부 타이머는 선별 조건 전체에서 OFF다. 시작 strict-v1과 실행 중 UE 프로세스 감시를 적용한다. 평균 5% 이상 감소와 p95·관측 최대·예정 슬롯 대비 누락 비악화를 선별 기준으로 둔다. 후속 3쌍에서는 p99·기능·원본 수신·단계별 통합 제출도 함께 확인한다. 구체 행렬과 검증 계획 ([Git 보존](MATERIAL_ARCHIVE.md) · `Docs/Reports/VISIBLE_SURFACE_CANDIDATE_PLAN.md`)
