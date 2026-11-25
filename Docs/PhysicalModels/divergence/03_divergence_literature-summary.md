# Divergence 문헌 요약

2026-11-21 재조사에서는 Emre 등의 타원 원뿔–삼각형 교차와 Heckbert·Hanrahan의 투영 가시 영역 분할을 조합하는 근거를 검토했다. NVIDIA의 BVH 배치 순회와 OptiX 7 ray 입력 자료는 후보 계산과 최종 교차의 구현 경계를 판단하는 데 사용했다. 원문·식별자 및 적용 한계 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BEAM_VOLUME_SURFACE_SELECTION_2026-11-21.md`)

> 원문 보관: [Divergence 논문 목록](../../References/Papers/divergence/README.md). 공개 PDF 확보 여부와 서지 카드는 목록에서 구분한다. 2026-10-18 보관 작업은 아래 최초 조사일·열람 범위 및 `[계획]` 상태를 변경하지 않는다.

- 상태: **[계획]**
- 문서 성격: 실제 확인한 권위 자료를 설계 입력으로 요약한 문서다. 구현·측정 완료나 문헌에 의한 현재 코드 검증을 뜻하지 않는다.
- 상호참조: [`01_divergence_research-plan.md`](01_divergence_research-plan.md), [`02_divergence_core-concepts.md`](02_divergence_core-concepts.md)
- 접근일: §0은 2026-11-06, 기존 §1 자료는 2026-10-17에 확인했다 (Asia/Seoul).

## 2026-11-20 후속 최적화 자료 확인 [계획]

PBRT 4판 §7.3의 BVH 구축·배치·하위 트리 기각, Emre 등(2025, DOI `10.1111/cgf.70230`)의 빔 폭별 순회/정밀 교차 비용을 재확인했다. GP에는 entity BVH 구축·후보 탐색·가림/재조준을 분리해 측정하는 근거로 반영한다. [PBRT 저자 공개본](https://www.pbr-book.org/4ed/Primitives_and_Intersection_Acceleration/Bounding_Volume_Hierarchies) · [타원 원뿔 저자 원문](https://ssteinberg.xyz/2025elliptical_cones/2025_elliptical_cone_tracing.pdf)

NVIDIA Nsight Systems 공식 User Guide의 Focused Profiling, Marking and Labeling Regions 및 계측 오버헤드 권고를 확인했다. CPU/CUDA timeline 연결은 상세 진단 실행으로 준비하며 본측정의 지연과 별도로 다룬다. 설치 버전의 Windows 지원과 실제 옵션 확인은 실행 시점에 수행한다. 접근일은 세 자료 모두 2026-11-20이며, GP의 추가 성능 효과는 미측정이다. [공식 문서](https://docs.nvidia.com/nsight-systems/UserGuide/index.html) · 조건·적용 한계·실행 계획 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_NEXT_OPTIMIZATION_PLAN_2026-11-20.md`)

## 0. 2번안 후속 조사 — 빔 안의 표면과 조준점 선택

### 0.1 현재 구현에서 풀 문제

GP의 2번안은 중심 광선이 맞힌 entity의 캐시된 mesh-local BVH를 조회한다. 빔 전체를 감싼 AABB와 겹치는 leaf의 삼각형을 모아 인덱스 순으로 검사한다. 내접 16각형 빔과 앞뒤 거리 평면으로 자른 다각형의 **정점 평균**을 목표점으로 삼고, 보조 광선 한도에 도달하면 중단한다. 이후 RGL로 실제 교차를 확인하고 리턴을 선택한다. 중심 miss에는 표적을 만들지 않으며, 다른 entity를 의도적으로 조준하는 검색 경로는 없다. 같은 평면의 삼각형 분할이나 인덱스 순서가 바뀌면 한도 안에 드는 목표점도 달라질 수 있다. [표적 생성 소스](../../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLMeshGuided.cpp), [호출과 실제 교차](../../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp).

기존 10센서 Noise OFF 상세 실행은 capture당 평균 503,209건의 삼각형 검사를 기록했다. 그중 약 94.3%는 표적 생성으로 이어지지 않았다. 후보 생성 평균 285.16 ms 중 clipping 계측 구간이 238.42 ms였으며, 그 구간에는 좌표 변환과 버퍼 처리도 포함된다. 이는 **비싼 검사에 들어가는 삼각형 수를 줄일** 근거다. 개별 최적화의 효과는 아직 측정하지 않았다. 상세 실행과 조건 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_RETEST_12_2026-11-01.md`).

### 0.2 공개 1차 자료와 활용 범위

| 자료 및 확인 범위 | 원문에서 확인한 방법 | GP에서 가져올 부분과 적용 한계 |
| --- | --- | --- |
| **Emre, Kanak, Steinberg (2025)**, Computer Graphics Forum 44(7), DOI `10.1111/cgf.70230`, §3.1.3–3.1.4·§4. [논문](https://onlinelibrary.wiley.com/doi/full/10.1111/cgf.70230), [저자 페이지와 C++ 자료](https://www.shlomisteinberg.com/2025/08/28/elliptical_cone_tracing_ads/) | 타원 원뿔과 AABB·평면·모서리·삼각형의 교차를 직접 계산한다. 삼각형에서는 정점, 삼각형 내부에 드는 원뿔–평면 극점, 모서리 교차를 확인한다. BVH 노드에는 간소화한 보수적 Boolean 검사도 평가했다. | **가장 직접적인 조준점 생성 근거.** 16각형 clipping과 비교할 CPU 교차 후보로 삼는다. 논문의 가까움·멀어짐은 빔 축 깊이 `z` 기준이다. GP의 광선 방향 거리와 가림 확인은 별도로 필요하다. 저자 코드 배포 링크를 확인했으며 코드는 이 조사에서 열람·반입하지 않았다. |
| **Assarsson, Möller (2000)**, Journal of Graphics Tools 5(1), DOI `10.1080/10867651.2000.10487517`, §3.4. [저자 원문](https://www.cse.chalmers.se/~uffe/vfc_bbox.pdf) | 경계 상자와 시야체의 평면을 비교한다. 부모 상자가 완전히 들어간 평면은 자식에서 재검사할 필요가 없어 검사 대상 평면을 비트 마스크로 전달한다. | 기존 16각형 빔과 삼각형 대표점을 유지하는 성능 실험에 적합하다. 노드를 빠르게 탈락시키고 leaf에서 처리할 평면도 줄일 수 있다. 논문의 성능 수치는 GP에 적용할 수 없다. |
| **Eberly**, *Intersection of a Triangle and a Cone*, 2008-03-02 개정, §2–3. [기술서](https://www.geometrictools.com/Documentation/IntersectionTriangleCone.pdf) | 겹침 여부와 교차 영역 계산을 분리한다. 정점이 모두 밖이어도 모서리나 삼각형 내부를 원뿔이 통과할 수 있다. | 원형 빔의 교차 사례와 조기 종료 순서를 검증하는 데 쓴다. GP의 비대칭 H/V, 거리 범위와 가시성은 별도 조건이다. |
| **Heckbert, Hanrahan (1984)**, SIGGRAPH 18(3), pp. 119–127. [원문](https://my.eng.utah.edu/~cs6965/papers/p119-heckbert.pdf) | 투영 영역에서 다각형의 겹침과 가림을 계산해 빔을 분할한다. | 완전히 가려진 후면과 일부 드러난 후면을 구분하는 근거다. GP에서는 첫 단계로 실제 보조 ray를 통한 점 단위 검증을 사용하고, 완전한 가시 영역 분할은 비교용 고정 fixture에서만 고려한다. |
| **Burton, Schott, Brown (2002)**, *Elastic LADAR Modeling for Synthetic Imaging Applications*, §2–3.1. [RIT 저자 원문](https://dirsig.cis.rit.edu/docs/SPIE-Burton-2002.pdf), [DIRSIG 공식 시연 목록](https://dirsig.cis.rit.edu/docs/demos/index.html) | 초기 DIRSIG LADAR 연구는 중심 교차 물체가 빔·수신 시야의 겹침 전체를 채운다고 가정할 때의 문제를 논의한다. 시연 목록에는 AFRL 지원 UTEP 협력의 위성 접근 EO/LiDAR 사례가 있다. | **방산·우주 센서 시뮬레이션의 적용 근거.** 중심 교차만으로 빔 영역을 대표시키기 어려운 이유와 가림 검증 사례를 가져온다. 공개 자료에서 GP와 같은 단일 보조 광선 선택 규칙은 확인되지 않았다. |
| **Grönwall, Steinvall, Gustafsson, Chevalier (2007)**, 스웨덴 국방연구기관 FOI·Linköping University, Optical Engineering 46(10), DOI `10.1117/1.2789654`, §2–4. [대학 공개 원문](https://people.isy.liu.se/rt/fredrik/reports/07OptEngGronwall.pdf) | 평면·원뿔·구·포물면의 반사 응답을 모델링하고, 같은 응답에도 피크 검출·정비율 검출·정합 필터에 따라 거리 추정이 달라지는 사례를 비교한다. | 표면 기하와 센서의 에코 선택을 독립 단계로 두는 근거다. 논문은 단일 파형의 거리 추정에 집중하며 GP의 삼각형 선택이나 다중 리턴 정책은 검증하지 않는다. |
| **Heiden 외 (ICRA 2020)**, arXiv `1912.01652v2`, §III-A/B·Fig. 3/5. [저자 원문](https://arxiv.org/html/1912.01652v2) | 이동 로봇의 Hokuyo CW LiDAR에서 세 방향의 신호를 결합해, 얇은 전경과 배경을 함께 비출 때 중간 거리 응답이 나타나는 사례를 모델링했다. | **로봇 시뮬레이션의 경계 fixture 근거.** 두 깊이를 동시에 비추는 장면을 시험한다. CW 위상 합성으로 생긴 중간 거리는 GP의 펄스 기반 실제 교차점 선택 규칙에 옮기지 않는다. |
| **Winiwarter 외 (HELIOS++)**, DOI `10.1016/j.rse.2021.112772`, 저자 원문 §3.4·Fig. 6. [원문](https://arxiv.org/html/2101.09154v1) | 가우시안 빔의 하위 광선별 거리·기여를 모아 파형 피크를 에코로 검출한다. | 표면의 각도 공간 면적·빔 위치를 후속 제안 우선순위로 검토할 근거다. 겹친 면적만으로 Strongest를 확정할 수 없으며, 파형 생성은 후속 범위다. |
| **Gajmer, Haapala, Beck (2026)**, arXiv `2605.10457v1` 프리프린트, §3.1–3.2. [저자 원문](https://arxiv.org/html/2605.10457v1) | 방사체 기준으로 삼각형이 걸칠 스캔 채널·광선 구간을 먼저 좁히고 남은 쌍을 실제 ray–triangle 검사한다. | 센서별 광선이 규칙적인 경우의 후보 필터링 참고다. 발산 원뿔에서 하나의 조준점을 고르는 알고리즘과는 입력·목적이 다르므로, 현재 BVH를 대체할 근거로 사용하지 않는다. |

### 0.3 GP 적용 후보 [계획]

```text
센서별 빔과 거리 범위 → entity 및 삼각형 후보 검색
→ 각 후보에서 빔 안에 드는 실제 삼각형 위의 점 계산
→ 리턴 모드별 목표점 순위 → 최대 1개의 추가 광선을 통합 배치에 제출
→ RGL의 실제 closest hit 회수 → 중심 hit와 함께 최종 리턴 선택
```

1. **검색.** 우선 기존 mesh-local BVH에서 현재 16각형 빔의 평면을 사용해 노드를 기각한다. 완전히 들어간 평면은 마스크로 넘기고, 남은 평면만 leaf에서 검사한다. 빔 평면을 원 ray마다 한 번 만들고 clipping 버퍼를 재사용한다. 비교 기준은 기존 표적과 순서의 보존이다. 중심 miss와 다른 entity는 별도 실험에서 Scene snapshot의 entity bounds를 대상으로 빔 검색을 확대한다. 거리 범위 전체를 대상으로 하며, 중심 hit는 검색 순서의 힌트로만 쓴다. Scene 세대·공유 native 잠금과 worker의 불변 데이터 경계를 따른다.
2. **교차점 계산.** Emre 외의 타원 원뿔–삼각형 교차에서 나온 점을 현재 다각형 정점 평균과 비교한다. 저비용 비교 후보로는 빔 좌표 `(x,y,z)`의 점을 `(x/(z·tan(H/2)), y/(z·tan(V/2)))`로 투영하는 방법이 있다. `z > 0`으로 제한한 뒤 투영 삼각형 또는 앞쪽 평면으로 자른 다각형과 단위원을 검사한다. 원점이 다각형 내부면 중심 방향이 교차한다. 외부면 다각형 경계에서 원점에 가장 가까운 점으로 겹침 여부와 조준 방향을 구할 수 있다. 그 방향을 원래 삼각형 평면과 교차시켜 3D 점을 복원한다. 이 방식의 대표점은 **정규화 각도에서 중심에 가장 가까운 점**이다. FIRST/LAST의 거리 극점이 필요하면 원뿔 교차 후보의 거리나 별도 거리 최적화와 비교한다. 축 깊이 `z`와 실제 거리 `|P−O|`를 나눠 기록한다. 조준점 하나가 거리 제한을 벗어났다는 이유로 삼각형 전체를 기각하지 않는다. 공유 모서리·접선·퇴화 투영은 수치 허용오차와 보수적 재검사로 다룬다.
3. **표면 선택.** 조준점의 순위는 삼각형 인덱스보다 거리와 위치를 먼저 사용한다. FIRST는 가까운 거리의 표면점을 우선한다. LAST는 먼 위치 중 실제로 드러나 있을 만한 방향을 우선하고, 앞쪽 삼각형에 완전히 가려진 방향을 배제하는 실험을 따로 둔다. 같은 entity의 인접 공면 삼각형은 향후 표면 그룹으로 묶고, 정규화 각도 공간에서 겹치는 범위를 비교하면 삼각형 개수에 따른 편향을 줄일 수 있다. 영역 점수를 계산할 때 중복·가림을 무시한 면적 합을 가시 면적으로 쓰지 않는다. Strongest의 판정은 후보별 신호값 계약을 따르며, 면적·축 중심성은 조준 순위의 보조 정보에 한정한다.
4. **실제 교차와 최종 선택.** 원 ray마다 최대 1개의 보조 광선을 제출하는 조건을 1차 비교안으로 둔다. 예를 들어 중심이 20 m 배경에 맞고 빔 가장자리의 10 m 판이 원뿔과 겹치면 FIRST용 보조 ray는 그 판의 겹친 부분을 겨냥한다. 조준점에 다른 가림이 있으면 실제 RGL 결과의 entity·거리·XYZ를 사용한다. 조준과 실제 교차를 구분해 기록한다. 중심+보조 한 방향으로는 전체 빔의 가장 가까운·먼 가시 hit나 dual 조합을 보장할 수 없으므로, 같은 장면에서 오프라인 고밀도 ray를 별도 비교군으로 둬 누락을 센다. 고밀도 비교군도 유한 샘플이므로, 정답을 아는 간단한 기하 fixture와 함께 사용한다.

LAST의 부분 가림은 다음 조건으로 먼저 확인할 수 있다. 중심 ray가 10 m 앞판에 맞고 20 m 뒷판의 일부만 옆으로 드러난 장면을 만든다. 빔과 뒷판의 겹침 안에서 앞판의 투영 영역을 피하는 점을 조준점으로 고른다. 앞판·뒷판 투영이 겹치는 후보 방향은 그 방향에서의 두 삼각형 교차 거리를 비교해 앞판이 더 가까운지 확인한다. 전체 가시 다각형 분할이 비싸면 상위 소수 조준 방향에만 이 확인을 적용해 비용을 분리한다. CPU 비교를 통과한 방향도 RGL의 실제 교차로 확정한다. [다각형 가시 영역의 근거](https://publications.ri.cmu.edu/beam-tracing-polygonal-objects).

제안 입력은 capture의 센서별 H/V 전각, 원 ray의 pose, 거리 범위 및 같은 Scene 세대의 mesh/transform이다. 삼각형은 mesh-local, 조준점은 UE world cm, 회수한 거리는 RGL m의 기존 계약을 따른다. 중심의 sample index `0`과 보조 sample의 식별자를 유지하고, target의 mesh 세대·원 삼각형 인덱스·좌표를 실제 hit의 entity·좌표와 분리한다. Compact 이후에는 `RGL_FIELD_RAY_IDX_U32`와 capture sidecar로 귀속을 복원한다. [공통 구현 계약](../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md).

### 0.4 후속 검증 순서 [계획]

- **검색 비용 분리.** 기존 2번과 같은 16각형·대표점·예산으로 보수적 BVH 기각을 비교한다. node 방문 수, leaf 삼각형 수, clipping 진입 수, 표적 생성 시간과 표적 일치를 확인한다. 고정 링 1번은 과거 비교 자료로 보존한다.
- **조준점 품질 분리.** 동일 입력에서 기존 대표점, 타원 원뿔 교차점, 중심성 후보를 비교한다. 중심 miss의 가는 판, 가림이 없는 두 깊이, 후면 완전·부분 가림, 같은 표면의 다른 삼각분할 및 인덱스 순서, `H≠V`, 경사면·공유 모서리·거리 경계를 사용한다. 제안 성공률, 실제 교차율, 의도한 표면 적중률, 최종 FIRST/LAST 표면과 거리 오차를 구분한다.
- **통합 성능.** 통과한 후보만 4→10센서로 확대한다. 기존 2번, zero, 직접 RGL Native를 구분해 같은 조건에서 총 명시 ray 수, query 배치 수, 전체 지연·처리량·drop을 측정한다. 목표점 예산과 전환 판단 기준은 실행 전에 고정한다. 신규 구현·실행 ID·성능 판정은 이번 문헌 조사에서 생성하지 않았다. [실험 프로토콜](../../EXPERIMENT_PROTOCOL.md).

논문 기반 두 경로의 10센서 진단 이후에는 leaf 조기 기각, CPU 후보 구성 병렬화, 센서별 ROS 2 발행 대기를 우선 검토한다. 추가 최적화 조사 및 검증 순서 ([Git 보존](../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_MESH_OPTIMIZATION_RESEARCH_2026-11-06.md`).

## 1. 확인한 자료

### 1.1 Laser beam divergence 계측

- **저자:** Alexander N. Morozov
- **정확한 제목:** “Laser beam divergence meter for lidar systems based on integral optics elements”
- **형식·연도:** SPIE Proceedings 논문, 2006
- **DOI/URL:** https://doi.org/10.1117/12.723042
- **핵심 주장(출처 사실):** Crossref 레코드는 lidar 시스템의 laser beam divergence를 계측하는 장치와 논문 제목·저자·출판연도를 확인한다.
- **Divergence 설계 적용 [계획]:** divergence를 무차원 임의 폭이 아닌 각도 측정량으로 기록한다. CPU reference의 H/V 전각과 `tan(H/2), tan(V/2)` 계약은 2026-10-25 사용자 설계 결정이며, 이 문헌이 convention을 결정한 것은 아니다.
- **직접 일반화할 수 없는 한계:** 레코드가 이 프로젝트의 H/V 설정 의미, RGL beam-width 구현, 타원 footprint 분포를 규정하지 않는다. 따라서 전각 해석이나 API 동등성을 이 논문에서 결론내리지 않는다.

### 1.2 Footprint 안의 실제 구조

- **저자:** David J. Harding, Claudia C. Carabajal
- **정확한 제목:** “ICESat waveform measurements of within-footprint topographic relief and vegetation vertical structure”
- **형식·연도:** *Geophysical Research Letters* 32(21), 학술 논문, 2005
- **DOI/URL:** https://doi.org/10.1029/2005GL023471
- **핵심 주장(출처 사실):** 초록은 laser footprint 내부의 지형·식생 수직 구조가 수신 waveform에 나타나며, 고해상도 DEM에 transmit pulse 공간·시간 분포와 receiver field-of-view 감도를 포함한 instrument model을 적용해 waveform과 비교한다고 설명한다.
- **Divergence 설계 적용 [계획]:** 중심 ray 하나의 hit을 footprint 전체로 복제하지 않는다. range `r`에서 선택된 각도 convention에 따라 `A=r·tan(α_h)`, `B=r·tan(α_v)`인 타원 domain을 만들고, 각 sample을 실제 Scene query에 제출한다. 얇은 표적·가림을 footprint 구조 검증 장면으로 유지한다.
- **직접 일반화할 수 없는 한계:** 이 연구는 ICESat waveform/DEM instrument model이며, RGL의 discrete return API나 이 프로젝트의 UE 좌표·sidecar를 검증하지 않는다. 실제 optical beam profile·수신 감도·에너지 가중치를 현재 설계에 자동으로 부여할 수 없다.

### 1.3 Laser waveform의 다중 성분

- **저자:** M. A. Hofton, J. B. Minster, J. B. Blair
- **정확한 제목:** “Decomposition of laser altimeter waveforms”
- **형식·연도:** *IEEE Transactions on Geoscience and Remote Sensing* 38(4), 학술 논문, 2000
- **DOI/URL:** https://doi.org/10.1109/36.851780
- **핵심 주장(출처 사실):** Crossref 레코드는 laser altimeter waveform decomposition을 다루는 학술 논문의 저자·저널·연도·페이지를 확인한다.
- **Divergence 설계 적용 [계획]:** 하나의 원 ray key 안에서 얻은 실제 후보를 거리·entity·intensity와 함께 분석하고 return 정책을 그 후보 집합에 적용한다. 후보가 하나뿐이면 존재하지 않는 Second/Last를 만들지 않는다.
- **직접 일반화할 수 없는 한계:** waveform decomposition 결과를 기하 ray-trace hit 목록과 동일시할 수 없다. 이 논문은 RGL return enum, UE actor identity, supplemental sample metadata를 정의하지 않는다.

### 1.4 Ray-tracing 기반 LiDAR simulator와 multi-ray 비용

- **저자:** Yaotao Luo, Donghui Xie, Jianbo Qi 외
- **정확한 제목:** “LESS LiDAR: A Full-Waveform and Discrete-Return Multispectral LiDAR Simulator Based on Ray Tracing Algorithm”
- **형식·연도:** *Remote Sensing* 15, 4529, 학술 논문, 2023
- **DOI/URL:** https://doi.org/10.3390/rs15184529
- **핵심 주장(출처 사실):** 초록은 위치·방향·파장별 ray tracing, footprint, multiple scattering, waveform/discrete returns를 포함한 simulator를 설명하고 single-ray와 multi-ray 모드를 비교한다. 보고된 속도·결정계수는 해당 simulator와 장면의 결과다.
- **Divergence 설계 적용 [계획]:** center+supplemental 후보를 API-independent reference 경로로 두고 N별 정확도·coverage·비용을 비교한다. sample index와 seed를 보존해 single/multi-ray 결과를 원 ray에 재연결한다.
- **직접 일반화할 수 없는 한계:** LESS의 radiative-transfer·multispectral·waveform 모델과 수치 결과를 RGL/Unreal의 성능·정확도 목표로 복사할 수 없다. 이 프로젝트는 scattering, wavelength, waveform 수신을 새로 구현하지 않는다.

### 1.5 Monte Carlo/stratified sampling 원리

- **저자:** Matt Pharr, Wenzel Jakob, Greg Humphreys
- **정확한 제목:** *Physically Based Rendering: From Theory to Implementation*, 4th edition, “Improving Efficiency”
- **형식·연도:** 기술서(온라인 공개판), 2023
- **안정 URL:** https://www.pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency
- **핵심 주장(출처 사실):** 해당 장은 stratified sampling이 domain을 겹치지 않는 strata로 나누고 각 영역에서 sample을 뽑아 무작위 clumping을 줄이는 원리를 설명한다.
- **Divergence 설계 적용 [계획]:** 타원 domain에 deterministic stratified 또는 저분산 point를 배치하는 후보를 비교한다. center index 0은 항상 유지하고 supplemental의 coverage·방향 중복·miss율·분산을 측정한다.
- **직접 일반화할 수 없는 한계:** 기술서의 Monte Carlo estimator/렌더링 분산 논의를 LiDAR return 확률, center 고정 샘플의 unbiasedness, 최적 N으로 바로 일반화할 수 없다. domain 규칙·가중치는 [보류]다.

### 1.6 저장소의 공식 RGL API 주석

- **기관/문서:** RGL 저장소, `Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h:901-911, 932-942`
- **정확한 제목:** divergence 및 return-mode API 선언·주석(파일 내 문서)
- **형식·연도:** 공식 checkout API 헤더, 연도 미기재
- **안정 URL:** 저장소 상대 경로(외부 공식 웹 문서는 조회 시 404)
- **핵심 주장(출처 사실):** 주석은 divergence가 hit 거리에서 beam width 계산에 사용되고 radians 입력이며, 0이면 multi-return을 끄고 양수일 때 multi-return query에 필요하다고 설명한다.
- **Divergence 설계 적용 [계획]:** native 경로를 기준선으로 보존하고 radians 단위·zero-divergence identity를 확인한다. API-independent 경로의 후보 생성·grouping·provenance는 별도 계약으로 유지한다.
- **직접 일반화할 수 없는 한계:** 주석은 이 프로젝트가 선택할 full/half-angle convention, 타원 sampling, 센서별 unified 정책, sidecar 안정성을 규정하지 않는다. 온라인 URL/접근일을 확인하지 못했으므로 URL 문서의 추가 주장을 만들지 않는다.

## 2. 설계로의 연결 요약 [계획]

- **각도:** CPU reference는 전각으로 결정했으며, native API와의 수치 대응은 별도 확인·검증 대상이다. 어느 문헌도 그 대응을 보장하지 않는다.
- **Footprint:** `A(r), B(r)` 식과 실제 교차 후보 원칙은 Harding–Carabajal의 within-footprint 관측 사실에서 동기를 얻지만 API-independent 제안이다.
- **샘플:** Pharr–Jakob–Humphreys의 stratification 원리를 coverage 실험에만 적용한다. unbiased return을 보장한다고 쓰지 않는다.
- **Multi-return:** waveform/simulator 문헌은 여러 성분과 multi-ray 비용을 조사할 근거다. 한 hit에서 hidden return을 합성하지 않는 계약은 프로젝트 제약이다.
- **Metadata:** 어떤 외부 자료도 `SensorId`, `LocalRayIndex`, `CaptureSequence`, `DivergenceSampleIndex`를 제공하지 않으므로 이는 저장소 사실과 프로젝트 제안으로만 유지한다.
- **수용 지표:** 문헌 수치를 목표값으로 복사하지 않고 hit/miss, entity·거리 일치, return 개수, coverage 및 p50/p95/표준편차를 후속 측정으로 판정한다.

공통 기준 문서는 현재 worktree에 동기화되어 있다. 본 요약과 두 짝 문서는 모두 **[계획]** 상태이며, 코드·테스트·빌드·측정 결과를 대신하지 않는다.

## 구현 계획으로의 인용 추적

[논문→구현 계획 추적표](../../References/Papers/implementation-citation-map.md)와 각 논문 카드에 실제 사용한 출처 범위, 기존 `01/02`의 반영 절, `04` 단계 및 기존 시험 ID를 연결했다. PDF 확보본은 관련 쪽·절·식을 추가 확인하고, 미확보 자료는 서지·초록 범위를 넘어 알고리즘을 인용하지 않는다. 최초 조사일과 이번 추가 확인일, 문헌의 내용과 프로젝트의 설계 해석을 구분한다.
