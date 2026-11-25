# DVG-MESH-KEY-01 원 광선 구조체 키

- 모듈 `divergence`, `main / C:/Users/user/Desktop/GP`, 2026-11-08. 상태 [측정].

## 핵심 개념과 설계

FGuid·uint64 capture sequence·local ray의 구조체 키와 한 번의 TSet Add로 문자열 생성·중복 조회를 대체했다. 관리 ID를 중복 회피 키에 추가하지 않는다. GUID 전체·64비트 경계·서로 다른 local ray와 잘못된 ID를 회귀 검사했다. [연구·계획](../01_divergence_research-plan.md)과 [계산 계약](../02_divergence_core-concepts.md), [공통 구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)을 따른다. 두 조건은 최적화 비트 하나만 다르다. 최초 비교 14→46, 다음 46→110, 마지막 110→238이다. 실제 교차·좌표·thread·Scene 수명 계약은 유지한다.

## 트러블슈팅

두 번의 초기 이동 실행은 mesh target proposal 입력 거부로 중단됐다. 진단에서 RGL 100 m 경계 hit의 double anchor가 상한보다 0.091 mm 큰 것을 재현했다. probe 검증에만 16×float epsilon×max(1 cm, range, origin/hit 성분 크기)의 변환 오차 예산을 적용했다. clipping/query range·출력 XYZ는 확장하거나 clamp하지 않는다. 세 경로에서 경계 허용·실제 범위 초과 거부·범위 밖 삼각형 제외·공선성 회귀를 통과했다. 최초 빌드의 FGuid 해시는 ADL 호출로 수정해 재빌드했다. 실패 원시는 삭제하지 않고 정식 성능 집계에서 제외했다.

## 자동화 테스트 결과

Editor 및 최종 Game Development 빌드, 관련 기능 25/25를 두 마스크에서 통과했다. fixture CSV 9개(교차·miss·후보 순서·메쉬 참조)가 byte exact 일치했다. 고정 pose 4센서 선택 리턴 4,637행과 원본 ROS PointCloud2 layout·payload SHA가 같았다. 움직이는 10센서에서는 양쪽 각 3회 World 재생성·원본 수신·capture 및 Worker 회계가 통과했고 busy-drop은 모두 0이었다. 상세 반복·환경·raw 링크는 통합 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md`)에 있다.

| 개선 / 조건 | 마스크 | 완료 배치 | 평균 ms | p95 ms | 최대 ms | ≥100 ms | 미발급 슬롯 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 원 광선 구조체 키 / A | 14 | 900 | 74.60 | 80.82 | 103.85 | 1 | 0 |
| 원 광선 구조체 키 / B | 46 | 899 | 64.06 | 68.73 | 82.36 | 0 | 1 |

대상 시계 `divergence_validate_ms` 평균 관측은 9.690 → 0.603 ms다. 같은 조건의 각 3회 결과다. GPU 서비스는 요청~field 회수 경과이며 순수 CUDA kernel 사용 시간이 아니다. 기본 마스크 0은 변경하지 않고 권장 실험 조합 110은 명시적 플래그로 재현한다. 238은 성능 비교 보류 후보로 남긴다.

실행 명령은 `Artifacts/DivergenceRuntime/frustum-followup-20261108-01/run.ps1 -Step keyrange -Baseline 14 -Candidate 46`이며 실제 실행 ID가 존재하면 raw 덮어쓰기를 거부한다. 재실행에는 새 Step 이름을 사용한다. 최초 기능 회귀의 Step은 `keyrange`다. 빌드 명령과 원시 로그는 같은 폴더의 build.ps1 및 *editor*.log, final-game.log에 있다.

## 커밋 확정 근거

이 단계의 출력 보존과 반복 계측 범위에 한해 근거를 확보했다. 커밋은 수행하지 않았다. 전체 모듈 완료·모든 리턴/장면/센서 조건·Native 대비 성능 또는 실세계 Sim-to-Real을 판정하지 않는다. 남은 coverage와 실시간성 범위는 통합 보고서에 명시한다.

공통 마스크 열거의 구조체 키 비트를 메쉬 기하 코드와 함께 보존한다. 원 광선의 구조체 키 검증 로직은 운영 런타임에 있다. 공통 소스 빌드·회귀 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/geometry-verification.json`)

2026-11-14 [검증] 공통 capture·Scene·통합 운영 소스에 연결했다. 분리한 소스에서 Editor·Game 빌드, RGL 기능 회귀 및 ROS 2 원본 수신을 검증했다. 운영 단계와 재검증 근거 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceRuntime_2026-11-14/README.md`)
