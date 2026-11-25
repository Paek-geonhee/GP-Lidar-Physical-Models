# DVG-MESH-FIRST-01 FIRST 선택 간소화

- 모듈 `divergence`, `main / C:/Users/user/Desktop/GP`, 2026-11-08. 상태 [측정].

## 핵심 개념과 설계

비 Native 호환 FIRST에서 유효 hit의 최솟값만 추적하고 거리·강도 배열의 불필요한 정렬을 생략했다. sample index 정렬·중복/중심 검사와 모든 hit의 점수 검증, 거리 동률에서 작은 sample index 우선은 유지한다. 다른 정책과 Native 호환 경로는 기존 선택을 사용한다. [연구·계획](../01_divergence_research-plan.md)과 [계산 계약](../02_divergence_core-concepts.md), [공통 구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)을 따른다. 두 조건은 최적화 비트 하나만 다르다. 최초 비교 14→46, 다음 46→110, 마지막 110→238이다. 실제 교차·좌표·thread·Scene 수명 계약은 유지한다.

## 트러블슈팅

첫 이동 실행은 checker의 phase.json 읽기가 UE의 Windows 쓰기 잠금과 충돌해 준비 단계에서 중단됐다. 일시적인 PermissionError만 다음 poll에 재시도한다. 기존 UE 60초 준비 제한·원본 수신 검사·실패 처리는 유지한다. 같은 Editor 바이너리의 26/26 회귀는 재사용하고 변경 checker의 새 게이트·이동 A/B를 모두 다시 수집했다. 실패 원시는 삭제하지 않고 정식 성능 집계에서 제외했다.

## 자동화 테스트 결과

Editor 및 최종 Game Development 빌드, 관련 기능 26/26를 두 마스크에서 통과했다. fixture CSV 9개(교차·miss·후보 순서·메쉬 참조)가 byte exact 일치했다. 고정 pose 4센서 선택 리턴 4,637행과 원본 ROS PointCloud2 layout·payload SHA가 같았다. 움직이는 10센서에서는 양쪽 각 3회 World 재생성·원본 수신·capture 및 Worker 회계가 통과했고 busy-drop은 모두 0이었다. 상세 반복·환경·raw 링크는 통합 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md`)에 있다.

| 개선 / 조건 | 마스크 | 완료 배치 | 평균 ms | p95 ms | 최대 ms | ≥100 ms | 미발급 슬롯 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| FIRST 선택 간소화 / A | 46 | 900 | 65.27 | 70.60 | 86.70 | 0 | 0 |
| FIRST 선택 간소화 / B | 110 | 900 | 63.57 | 68.25 | 86.48 | 0 | 0 |

대상 시계 `divergence_select_ms` 평균 관측은 6.075 → 4.622 ms다. 같은 조건의 각 3회 결과다. GPU 서비스는 요청~field 회수 경과이며 순수 CUDA kernel 사용 시간이 아니다. 기본 마스크 0은 변경하지 않고 권장 실험 조합 110은 명시적 플래그로 재현한다. 238은 성능 비교 보류 후보로 남긴다.

실행 명령은 `Artifacts/DivergenceRuntime/frustum-followup-20261108-01/run.ps1 -Step firstipc -Baseline 46 -Candidate 110`이며 실제 실행 ID가 존재하면 raw 덮어쓰기를 거부한다. 재실행에는 새 Step 이름을 사용한다. 최초 기능 회귀의 Step은 `first`다. 빌드 명령과 원시 로그는 같은 폴더의 build.ps1 및 *editor*.log, final-game.log에 있다.

## 커밋 확정 근거

이 단계의 출력 보존과 반복 계측 범위에 한해 근거를 확보했다. 커밋은 수행하지 않았다. 전체 모듈 완료·모든 리턴/장면/센서 조건·Native 대비 성능 또는 실세계 Sim-to-Real을 판정하지 않는다. 남은 coverage와 실시간성 범위는 통합 보고서에 명시한다.

공통 마스크 열거의 FIRST 선택 비트를 메쉬 기하 코드와 함께 보존한다. 실제 리턴 선택 경로의 커밋 범위에는 운영 런타임이 필요하다. 공통 소스 빌드·회귀 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/geometry-verification.json`)

2026-11-14 [검증] 공통 capture·Scene·통합 운영 소스에 연결했다. 분리한 소스에서 Editor·Game 빌드, RGL 기능 회귀 및 ROS 2 원본 수신을 검증했다. 운영 단계와 재검증 근거 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceRuntime_2026-11-14/README.md`)
