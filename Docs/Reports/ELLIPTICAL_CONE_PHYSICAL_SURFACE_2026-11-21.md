# EllipticalCone의 가시 표면과 FIRST/LAST 정확도

2026-11-21 · 실행 ID `cone-physical-20261121-01` · [구현·검증·측정]

**앞면만 리턴하는 불투명 메시에서, 수정한 EC는 기하 시험에서 센서가 실제로 볼 수 있는 교차점만 반환했다.** 중심 광선이 같은 메시를 잡은 경우 2 mm 표적의 정책 정답은 기존 EC 6/12에서 12/12로 증가했다. 직접 Native는 2/12였다. 중심 miss·다른 엔티티에서 유실되는 표적과 좁은 빔의 부분 가림은 여전히 정확도 한계다.

## 반환 좌표의 물리적 의미

센서에서 한 방향으로 광선을 쏘면 첫 불투명 표면이 그 뒤를 가린다. 샘플별 실제 RGL FIRST 교차에서 기하 법선이 센서를 향한 경우에만 FIRST/LAST 등의 선택에 참여시켰다. 음의 스케일로 반전된 인스턴스는 변환 행렬식 부호로 원본 메시의 앞면을 복원한다. 첫 교차가 뒷면인 방향에서는 그 샘플을 버리므로, 뒷면을 통과해 더 먼 표면을 반환하는 일도 피한다. 다른 방향에서 틈 너머로 실제 보이는 표면은 LAST의 후보가 될 수 있다. 이 정의는 메시의 앞뒤를 구별하는 불투명 모델에 적용한다. 양면 반사·투과 재질에는 별도의 물리 계약이 필요하다. [실제 RGL 교차와 선택 코드](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp)

활성 EC의 출력 좌표는 선택한 보조 광선이나 중심 광선이 **실제로 맞힌 world XYZ**다. 중심축 호환 출력을 요청해도 활성 EC에는 이 원칙을 적용한다. Native 비교에서는 표본 선택의 정확도를 엔티티와 거리로 평가한다. Native는 선택 거리에서 원 빔 중심축 좌표를 보고하기 때문이다. CPU Angular-ray는 실제 발사 방향을 바꾸고, 선택 후 Angular-hitpoint와 Distance는 기하 교차에서 출발해 측정 오차를 더한다. Noise ON에서 최종 ROS XYZ는 이 오차만큼 표면에서 벗어날 수 있다. [Native의 표본과 좌표 규약](ELLIPTICAL_CONE_NATIVE_RETURN_ACCURACY_2026-11-21.md)

삼각형의 꼭짓점이나 변을 정확히 겨냥하면 CPU가 계산한 조준점은 유효해도 float 광선이 변 바깥을 지나 배경에 맞거나 빗나갈 수 있었다. 원뿔 안에 있는 삼각형 무게중심을 확인할 수 있을 때만 경계 조준점을 그쪽으로 2%, 최대 0.2 mm 옮긴다. 바뀐 조준점도 빔과 거리 범위 안에 있어야 한다. 실제 RGL 재교차가 맞힌 점만 선택하며, 추가 교차 단계는 생성하지 않는다. [조준 보정 코드](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLEllipticalConeIntersection.cpp) · [수정 전 표적·실제 교차 추적](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/before/raw/gap-samples.csv)

## 물리적으로 유효한 출력과 올바른 무리턴

Noise OFF, 위치와 자세를 바꾼 센서 4개, 장면 8개로 검사했다. 각 배치에 FIRST·LAST와 중심축 호환 플래그의 양쪽 값을 포함했다. 센서에서 반환 XYZ로 향하는 직선과 유한 사각형을 독립적으로 교차시켜 가장 먼저 만나는 엔티티·앞뒷면·깊이·거리를 대조했다. 위치와 거리는 0.1 mm 이내, 선택 샘플의 실제 XYZ와 출력 XYZ는 성분별 동일해야 한다.

| 장면 | 수정 전 | 수정 후 |
| --- | --- | --- |
| 빈 공간 | 무리턴 4건 | 무리턴 4건 |
| 뒷면 단독, 먼 앞면을 막는 뒷면, 반전 인스턴스의 뒷면 | 뒷면 12점 반환 | 무리턴 12건 |
| 앞면, 불투명 덮개, 일부 노출된 표적, 반전 인스턴스의 앞면 | 반환 16점 중 8점이 실제 교차 XYZ와 불일치 | 반환 16점 전부 가시 앞면·실제 XYZ 일치 |

수정 전 XYZ 불일치 8건은 중심축 투영에서 발생했다. 그 8점 전부가 메시 밖이었다는 뜻은 아니다. 수정 후에는 빈 장면에서 중심 단계 1회, 나머지 장면에서 중심·보조 각 1회의 공유 그래프로 처리했다. [수정 전](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/before/raw/physical.csv) · [수정 후](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/after/raw/physical.csv) · [기하 정답 시험](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLDivergence/MeshGuided/RGLEllipticalConeSurfaceTests.inl)

## 정책에 맞는 표적 검출

각 방식에 같은 원점·기하와 0.5°/1.0° 전각을 사용했다. 거리 판정은 해석적으로 보이는 표적의 최근점(FIRST) 또는 최원점(LAST)에서 1 mm 이내이고 올바른 엔티티를 맞혀야 한다. 빔당 31,417방향의 독립 교차로 해석 정답을 대조했다. Native는 중심 1+보조 57방향, EC는 보조 상한 57이다. 첫 30조건은 기존 시험의 2 mm 표적과 10/12 m 깊이를 재사용했다. 보류 30조건은 런타임 수정 후 별도로 정한 전경 거리 8/16/24 m, 표적 폭 2.4/4.4/6.4 mm, 서로 다른 빔 내 반경과 방위를 조합했다. 두께·거리·위상이 함께 바뀐 세 배치로 각 변수의 독립 효과를 추정할 수는 없다.

| 정답 표적 배치 | 조건 수 | Native | EC 수정 전 | EC 수정 후 | 보류 Native | 보류 EC |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 중심이 맞힌 메시 안, FIRST | 6 | 1 | 4 | **6** | 0 | **6** |
| 중심이 맞힌 메시 안, LAST | 6 | 1 | 2 | **6** | 0 | **6** |
| 다른 엔티티, FIRST/LAST | 12 | 2 | 0 | 0 | 0 | 0 |
| 중심이 놓친 단독 표적, FIRST | 6 | 1 | 0 | 0 | 0 | 0 |

기존 30조건에서 수정 후 EC만 맞힌 경우는 10개, Native만 맞힌 경우는 3개, 둘 다 맞힌 경우는 2개다. 기존·보류 30조건에서 각각 EC가 반환한 24점 전부는 그 방향에서 실제 보이는 첫 표면 위에 있었다. 그중 12점씩은 정책상 더 적합한 표적 대신 다른 가시 표면을 골랐다. 나머지 6조건씩에서는 실제 표적이 있는데도 무리턴이었다. 별도의 경사면·부분 가림 12조건에서는 기존·수정 EC 모두 10/12, Native는 12/12였다. 좁은 수평 빔의 LAST 두 조건에서 EC가 고른 10 m 전경은 유효한 가시 표면이지만, 빔의 다른 방향에 보이는 12 m 표면이 정책 정답이었다. [기존 배치](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/after/raw/gap.csv) · [보류 배치](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/held-out/raw/held-out.csv) · [경사면·가림](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/after/raw/quality.csv) · [독립 좌표 검사](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/Analyze.py)

## 운영 경로 회귀

UE 5.8.4 Win64, RTX 4070 Laptop, 고정 RGL 0.21.0에서 Editor·Game 빌드, 관련 자동화 30개, 발행 오류·종료 회귀 1개를 통과했다. 보류 조건 추가 후 정확도 자동화 4개를 다시 통과했다. [빌드](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/game/build.log) · [회귀](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/regression/automation/index.json) · [오류·종료](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/lifecycle/automation/index.json) · [최종 정확도 검사](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/held-out/automation/index.json)

고정 4센서와 10센서 새 World에서 CPU Noise 3종, EC, LAST, 통합 발행을 켜고 상주 워커·비동기 H2D를 껐다. 4센서 정상 구간에서 원본 4토픽의 120/120개 메시지를 캡처 시각으로 대조했다. 10센서는 StreetCanyon, seed 104729, 10초 예열 후 30초 1회 측정했다. 300배치 발급, 299완료, busy-drop 1, 미발급 0, 완료 배치의 원본 10토픽은 2,990/2,990개였다. 완료 배치마다 Raytrace 2회(단계별 1회) 및 통합 발행 제출 1회를 확인했다. 배치 평균/p95/최대는 76.87/83.72/88.64 ms였다. 시작 유휴 CPU/GPU 최대는 14.4/0.0%, 측정 중 평균은 26.4/21.5%였다. 단일 시드 운영 확인이며, 기하 정답은 정지 장면의 Noise OFF 자료에서 판정했다. [4센서 수신](../../Artifacts/DivergenceRuntime/cone-physical-four-20261121-01/receipt.json) · [10센서 실행 명세](../../Artifacts/DivergenceRuntime/cone-physical-ten-20261121-01/manifest.json) · [배치·수신·부하 대조](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/ten-audit.json)

## 다음 정확도 판정

### 세 기준에 따른 Native 대체 판정

**판정은 공통 Native 유지, EC는 중심 광선이 맞힌 엔티티 안에서 얇은 표적을 정밀하게 조준하는 선택 경로로 한정한다.** 아래 수치는 위 실행의 원시 결과를 재집계한 것이다. 고정 배치와 거리·크기·방위를 바꾼 보류 배치를 구분하며, 이 인위적 배치의 평균을 실제 장면의 검출 확률로 해석하지 않는다.

| 기준 | 판정 방법 | 개선 EC의 판정 |
| --- | --- | --- |
| 1. 이론상 정답 표면 확보 | 빔 안 각 방향에서 보이는 첫 불투명 표면들의 집합에서 FIRST는 최소 거리, LAST는 최대 거리를 취한다. 얇은 표적은 정답 엔티티 및 해석 거리 1 mm 이내 일치로 채점한다. | **조건부 우위.** 같은 메시의 얇은 표적은 고정·보류 각각 EC 12/12·12/12, Native 2/12·0/12다. 다른 엔티티의 표적에서는 각각 EC 0/12·0/12, Native 2/12·0/12다. 경사면·부분 가림에서 정답 표면 일치는 EC 10/12, Native 12/12다. |
| 2. 물리적으로 검출 가능한 표적 | 반환한 후보가 빔 안의 가시 앞면인지, 실제 보이는 목표 표면이 후보 집합에 들어왔는지를 따로 확인한다. | **반환점의 기하 타당성은 검증 범위에서 통과, 목표 표면의 포함은 부분 충족.** 8장면에서 16점 모두 가시 앞면이었고 빈 공간·뒷면·완전 차폐로 무리턴을 기대한 16건이 일치했다. 두 얇은 표적 시험에서 EC가 실제로 맞힌 샘플 96개씩은 모두 해당 방향의 가장 가까운 표면 위에 있었다. 그러나 별도 엔티티 조건에서는 두 시험 모두 12조건에 보조 광선 24개씩을 보냈어도 목표 표면에 맞힌 샘플은 0개였다. |
| 3. 중심 miss에서 후보 확보 | 독립 기하로 빔 안에 노출된 단독 표적을 확인한 뒤, 중심 miss 빔별로 보조 광선 제출 수와 목표 표면 교차 수를 센다. | **미충족.** 고정 6조건과 보류 6조건 모두 EC는 중심 1개만 제출했다. 보조 광선 0개, 표적 후보 0개다. Native는 같은 조건에서 각각 1/6·0/6이었다. EC 구현은 중심 miss에서 후보 생성을 끝낸다. VisibleSurface는 별도 경로다. |

두 표적 시험의 샘플 대조에는 기록된 RGL XYZ를 센서 좌표로 변환하고 동일 방향과 유한 사각형의 교차를 깊이순으로 정렬했다. 빔 내부 여부, 가장 가까운 표면의 엔티티와 깊이(0.1 mm 허용)를 확인했다. 이 결과는 Noise OFF의 단면 불투명 기하에 한정한다. 실센서의 수신 에너지·검출 문턱, STRONGEST·복수 리턴에 대한 대체 적합성은 미검증이다. [고정 샘플](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/held-out/raw/gap-samples.csv) · [보류 샘플](../../Artifacts/DivergenceRuntime/cone-physical-20261121-01/held-out/raw/held-out-samples.csv) · [중심 miss 처리 코드](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp)

### 재판정 조건

기존 EC를 레거시로 보존하고 이 조건을 만족할 새 경로를 별도로 개발하는 방향을 선정했다. [빔 표면 탐색 기술 비교와 구현 순서](BEAM_VOLUME_SURFACE_SELECTION_2026-11-21.md)

다음 비교의 대상은 **중심이 맞힌 메시 밖에도 실제 보이는 표적이 있는 빔**이다. 현재 EC는 중심이 알려 준 엔티티에서만 조준 후보를 찾는다. 빔 범위 내 다른 엔티티까지 후보를 넓히는 변경은 뒷면·가림·실제 XYZ 위반 0건을 먼저 통과해야 한다. 그 다음 같은 정답표에서 FIRST/LAST의 추가 검출과 기존 정답 손실을 함께 센다. 이번 결과가 지지하는 정확도 우위는 같은 메시의 얇은 표적에 한정된다. STRONGEST·복수 리턴 및 실센서 정확도는 별도 정답이 필요하다.
