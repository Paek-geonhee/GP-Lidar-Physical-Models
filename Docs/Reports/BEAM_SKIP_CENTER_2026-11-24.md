# 전체 빔 CPU 경로의 선행 중심 교차 생략

**판정 [구현].** 사용자 요청에 따라 10센서 성능 교차와 기본 적용 판단은 후속 작업으로 보류했다. 현재는 실행 옵션으로 선택하며 기존 전체 빔 경로를 기본 비교 기준으로 사용한다.

전체 빔 CPU 경로를 선택한 UE 실행에 `-CmdLineFile=Config/RGLBeamReferenceStable.txt -RGLBeamSkipCenter`를 전달하면 안정화 프리셋과 함께 사용할 수 있다. Retest 스크립트에서는 `-MeshPath beam-reference -SkipBeamCenter`로 지정한다. [프리셋](../../Config/RGLBeamReferenceStable.txt) · [Retest 실행기](../../Scripts/Run-RGLDivergenceRetest.ps1)

## 구현

`-RGLBeamSkipCenter`는 CPU 각도 노이즈 처리 후 확정된 캡처 자세에서 전체 빔 가시 표면을 찾는다. FIRST는 가장 가까운, LAST는 빔의 각 방향에서 첫 번째로 보이는 표면 중 가장 먼 가시 지점을 조준한다. 정책 극점이 중심축에 있고 실제로 보이면 원래 자세와 중심 샘플 키를 사용한다. 축 밖에서는 선택한 확인 방향을 사용한다. 발산 OFF·영각·보조 예산 0은 원래 광선을 그대로 넣고, 가시 후보가 없는 활성 빔은 입력을 만들지 않는다. [공통 구현 계약](../SENSOR_MODEL_IMPLEMENTATION_PLAN.md) · [발산 개념](../PhysicalModels/divergence/02_divergence_core-concepts.md)

배치의 확인 광선과 원래 광선을 배열 하나에 모아 공유 RGL FIRST 그래프에 한 번 제출한다. 빈 배열은 제출 자체를 생략한다. RGL 응답 인덱스로 원래 센서·광선·캡처·샘플을 복원하고 실제 첫 교차의 XYZ를 기존 후처리와 원본 토픽으로 전달한다. Native 각도 노이즈가 적용된 배치는 기존 첫 교차에서 실제 발사 자세를 얻고 이어서 보조 교차를 수행한다. 비교는 같은 모듈에서 이 옵션만 바꾼다. [가시성 기준 경로](BEAM_DIVERGENCE_CHECKPOINT_2026-11-22.md) · [실험 조건](../EXPERIMENT_PROTOCOL.md#2026-11-24-전체-빔-선행-중심-교차-생략)

## 4센서 기하와 수명

고정 장면과 깊이·좌우 배치·판 높이를 바꾼 변형 장면의 정답은 가림 그림자의 투영과 31,417방향 격자 교차로 교차 확인한다. 정책 정답은 엔티티와 거리 1 mm를 함께 판정하며, 빔 반경과 실제 RGL XYZ는 별도로 검사한다. 장면은 중심 miss·별도 엔티티·부분 가림·완전 가림·불투명 뒷면·빈 장면·중심축 최적점·발산 OFF/영각/예산 0 혼합이다. [독립 채점 코드](../../Scripts/Analyze-RGLBeamVisibilityFour.py) · [기존 비교와 장면 정의](BEAM_VISIBILITY_FOUR_SENSOR_COMPARISON_2026-11-21.md)

| 최종 생략 경로 | FIRST 정답 | LAST 정답 | 실제 가시 앞면 | 정상 무리턴 | 공유 확인 제출 |
|---|---:|---:|---:|---:|---:|
| 고정 4센서 | 32/32 | 32/32 | 48 | 16 | 12회 |
| 변형 4센서 | 32/32 | 32/32 | 48 | 16 | 12회 |

두 장면에서 가시 후보가 있는 12배치는 각각 한 번 교차했다. 뒷면·빈 장면의 4배치는 교차 없이 무리턴으로 끝났다. 혼합 배치에서는 활성 프로필과 발산 OFF·영각·보조 예산 0의 원래 방향 세 개를 동일 배열에 넣었다. Native 각도 노이즈 대조는 실제로 회전한 네 자세를 중심 교차 1회에서 회수한 뒤 확인 교차 1회를 수행했다. [고정 채점](../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/fixed-on-a3/surface-and-beam.csv) · [변형 채점](../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/holdout-on-a3/surface-and-beam.csv) · [Native 자세 및 제출 로그](../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/fixed-on-a3/unreal.log)

두 경로에 공통인 여섯 장면에서 각 48건의 명중 여부와 엔티티가 동일했다. 반환 32점의 실제 XYZ와 샘플 키도 동일했다. 공통 장면의 교차 제출은 장면 세트마다 기존 `중심 12 + 보조 8`회에서 `공유 확인 8`회로 줄었다. 추가한 중심축·혼합 사례는 생략 경로의 정답 판정에 포함했다. [기존 고정 제출 원장](../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/fixed-off-a3/stages.csv) · [생략 고정 제출 원장](../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/fixed-on-a3/stages.csv) · [기존 변형 제출 원장](../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/holdout-off-a3/stages.csv) · [생략 변형 제출 원장](../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/holdout-on-a3/stages.csv)

Editor·Game 빌드, 관련 RGL 회귀 33건, 별도 프로세스의 5센서 모드 전환 1건, 제출 원장 검사 6건을 통과했다. 발행 오류 주입 후 동일 World의 복구, 빈 배치, 센서 재등록, pending 상태의 PIE 종료와 새 World에서의 정상 발행을 확인했다. [빌드 및 실행 폴더](../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01) · [회귀 원본](../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/regression-a3/automation/index.json) · [모드 전환 원본](../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/modes-a3/automation/index.json)

최초 StreetCanyon 4센서 구독 시험은 시작 전 부하 확인 중 보류했다. 후속 헤드리스 실행에서 원본 구독을 확인했다. [최초 기능 비교 원장](../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01/functional-comparison.json) · [최초 대기 기록](../../Artifacts/DivergenceRuntime/beam-skip-center-20261124-01-four-on-a1)

## 기존 StreetCanyon 테스트베드의 헤드리스 출력 비교

같은 Editor 바이너리와 StreetCanyon 맵에서 4센서의 자세를 고정하고 seed 104729, CPU Noise 3종, 마스크 17, 전체 빔 안정화 프리셋을 사용했다. FIRST와 LAST 각각 중심 생략 옵션을 OFF/ON으로 전환해 새 `-NullRHI` PIE를 실행했다. ROS 2 원본 4토픽의 PointCloud2를 직접 저장하고 센서·캡처 번호·원본 `ray_idx`로 비교했다. XYZ 차이는 유클리드 거리이며 거리 필드는 별도로 뺐다. [초기 해시 비교](../../Artifacts/DivergenceRuntime/beam-headless-parity-20261124-01/comparison.json) · [광선별 원본 집계](../../Artifacts/DivergenceRuntime/beam-headless-parity-20261124-01/payload-comparison.json)

| 정책 | 공통 메시지 | 공통 반환점 | XYZ·거리 모두 1 mm 이내 | 최대 XYZ 차이 | XYZ 차이 1 m 초과 | 기존에만 반환 |
|---|---:|---:|---:|---:|---:|---:|
| FIRST | 144 | 167,545 | 167,170 (99.78%) | 4.60 m | 3 | 0 |
| LAST | 148 | 171,630 | 170,243 (99.19%) | 49.42 m | 532 | 303 |

FIRST의 공통 메시지는 반환 광선 집합이 모두 같았다. LAST는 메시지당 반환점 수가 최대 6개 줄었고 생략 경로에서만 반환된 광선은 없었다. LAST 최대 차이 사례는 센서 2의 캡처 2, 광선 706에서 거리 79.53→30.11 m였다. 노이즈 OFF 센서는 고정 자세의 센서별 점군이 실행 내 모든 수신 캡처에서 동일했다. 이 센서의 LAST 엔티티는 공통 광선 1,172개 중 1,167개가 일치했고, 다른 엔티티를 반환한 다섯 광선은 모두 기존 중심 샘플 0에서 확인 샘플 1로 바뀌었다. 기존에만 반환된 광선 1168도 중심 샘플 0이었다. StreetCanyon에서 어떤 표면이 물리 정답인지는 이 A/B의 판정 범위 밖이다. [엔티티·샘플 대조와 최대 차이 좌표](../../Artifacts/DivergenceRuntime/beam-headless-parity-20261124-01/payload-comparison.json)

원본 네 토픽의 프레임·필드·stamp 검사가 통과했다. 직접 저장 실행에서는 첫 1–2 캡처가 네 토픽 모두에서 관측되지 않았고 그 이후 예상 메시지는 모두 수신했다. FIRST 기존/생략은 148/156과 144/152건, LAST는 152/156과 152/160건이었다. 공통 수신 메시지끼리 위 표를 집계했다. 앞선 실행의 실제 그래프 원장은 기존 배치의 중심·보조 각 1회와 생략 배치의 확인 1회를 확인했다. 출력은 대부분 일치했지만 두 정책 모두 광선별 출력 동등성에는 미달했다. 코드와 기본 실행 설정은 그대로 두었다. [원본 바이너리·토픽·실행 ID](../../Artifacts/DivergenceRuntime/beam-headless-parity-20261124-01) · [기존 제출 원장](../../Artifacts/DivergenceRuntime/beam-headless-parity-20261124-01-last-off/graph-submissions.json) · [생략 제출 원장](../../Artifacts/DivergenceRuntime/beam-headless-parity-20261124-01-last-on/graph-submissions.json)

## CPU 조준점·RGL 실제 교차·후처리 분리

같은 StreetCanyon 고정 4센서·seed 104729의 FIRST/LAST A/B에서 `-RGLDvgAuditSamples`로 CPU 조준 엔티티·거리와 RGL 교차 엔티티·거리, 선택 샘플을 저장했다. 같은 센서·캡처·광선의 원본 PointCloud2를 연결했다. 실행은 NullRHI 기능 진단이며 각 캡처를 회수한 뒤 다음 캡처로 진행했다. 이전 바이너리의 소스 스냅샷과 비교해 변경이 있는 모듈 번역 단위는 테스트의 진단 내보내기뿐이었다. [실행 조건·원본 CSV·분석 코드](../../Artifacts/DivergenceRuntime/beam-difference-audit-20261124-01)

- **조준점과 실제 교차의 차이.** LAST에서 기존의 유효 중심 거리보다 1 mm 넘게 짧게 반환하거나 리턴을 잃은 1,108건 모두 CPU가 중심 거리 이상을 목표로 선택했다(1 mm 허용). 실제 확인은 다른 엔티티 적중 835건, 무교차 263건, 같은 엔티티에 맞았으나 앞면 판정을 통과하지 못한 10건이었다. 무교차 중 160건은 CPU 조준점이 100 m 상한에서 1 mm 이내였다. 상한에 걸린 사례와 표면 가장자리의 정밀도 영향은 추가 대조가 필요하다. [LAST 확인 교차 분해](../../Artifacts/DivergenceRuntime/beam-difference-audit-20261124-01/last-confirmation-breakdown.json)
- **조준 불일치는 기존 확인 패스에서도 발생.** LAST 센서 2·캡처 2·광선 706의 두 경로 모두 엔티티 202의 80.70 m를 조준했고, 실제로 엔티티 2406에 30.10 m에서 맞았다. 기존 경로는 79.39 m의 중심 교차를 반환했고 생략 경로는 30.10 m의 확인 결과를 반환했다. FIRST 센서 2·캡처 33·광선 270도 두 경로 모두 71.73 m를 조준한 뒤 76.28 m의 다른 엔티티를 맞혔다. 기존 중심은 71.98 m였다. 비교한 동일 확인 방향의 실제 교차는 LAST 167,145건·FIRST 176,438건에서 일치했다. [대표 광선과 실제 표적](../../Artifacts/DivergenceRuntime/beam-difference-audit-20261124-01/audit-verified.json)
- **조준점 변경과 후처리 노이즈.** 중심 생략 옵션을 켜면 정확한 중심축 조준을 유지하는 분기도 활성화된다. LAST 센서 3·광선 891은 같은 엔티티에서 조준점이 달라져 27.29 m의 보조 적중에서 27.11 m의 중심축 적중으로 바뀌었다. 또한 LAST 공통 수신점에서 노이즈 적용 전 XYZ·거리까지 정확히 같은데 샘플 키가 바뀐 474건 중 299건은 발행 뒤 XYZ 또는 거리가 1 mm 넘게 달라졌다. XYZ가 1 m를 넘게 달라진 사례는 같은 수신 집합에서 후처리 전 491건, 후처리 후 502건이었다. [조준·노이즈별 원장](../../Artifacts/DivergenceRuntime/beam-difference-audit-20261124-01/audit-verified.json)

## StreetCanyon 성능 비교 조건 [보류]

10센서 각 1,224광선, LAST, 발산 전각 0.5°, CPU Noise 3종, 발행 전용 워커, 마스크 17과 전체 빔 안정화 프리셋을 사용한다. 새 World에서 10 Hz로 10초 예열 후 30초를 측정한다. 104729·130363·155921의 순서는 기존→생략, 생략→기존, 기존→생략이다. 다른 Editor 실행 중에는 대기하고, 각 시작 전 1초 간격 10표본의 CPU 최대 15%·GPU 최대 5%를 적용한다. 전체 지연은 배치의 최초 요청에서 마지막 발행 완료까지이며 원본 ROS 2 수신 여부는 실제 구독기로 확인한다. [기준 프리셋과 측정 정의](BEAM_100MS_STABILITY_2026-11-22.md)
