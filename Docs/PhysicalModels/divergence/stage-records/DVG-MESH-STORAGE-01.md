# DVG-MESH-STORAGE-01 query 배열 예약과 결과 이동

- 모듈 `divergence`, `main / C:/Users/user/Desktop/GP`. 2026-11-08 최초 진단, 2026-11-14 [측정] 교차 재검증.

## 핵심 개념과 설계

query 입력 pose·range·ring, 중심 pose·중심 요청, raw 후보 배열의 용량을 미리 예약했다. 임시 hit와 최종 return은 MoveTemp로 전달해 중복 문자열 복사를 줄였다. 실제 hit·miss와 mesh/sample 식별자, 중심축 투영·리턴 슬롯은 보존한다. [연구·계획](../01_divergence_research-plan.md)과 [계산 계약](../02_divergence_core-concepts.md), [공통 구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)을 따른다. 두 조건은 최적화 비트 하나만 다르다. 최초 비교 14→46, 다음 46→110, 마지막 110→238이다. 실제 교차·좌표·thread·Scene 수명 계약은 유지한다.

## 트러블슈팅

출력 검증은 통과했으나 기준110의 3회차 시스템 GPU 평균이 26.45%로 상승했다. 최대235.31ms·69개 초과 배치가 섞인 전체 A/B는 성능 효과 판정에 쓰지 않는다. 재시도 storagequiet의 유휴 GPU 평균도 96.7/96.1/37.1%로 실패했다. 사용자가 현재 결과까지만 정리하도록 지시해 추가 측정을 종료했다. 배열을 이동한 뒤의 지역 객체를 다시 읽지 않으며, raw 후보와 선택 리턴이 각각 데이터를 소유한다. 실패 원시는 삭제하지 않고 정식 성능 집계에서 제외했다.

## 자동화 테스트 결과

Editor 및 최종 Game Development 빌드, 관련 기능 26/26를 두 마스크에서 통과했다. fixture CSV 9개(교차·miss·후보 순서·메쉬 참조)가 byte exact 일치했다. 고정 pose 4센서 선택 리턴 4,637행과 원본 ROS PointCloud2 layout·payload SHA가 같았다. 변경238은 새 World 3회·원본 수신·회계를 통과했다. 기준110은 3회를 수집했으나 3회차 GPU 부하 혼입으로 정식 성능 비교가 보류됐다. 출력 게이트 통과와 성능 판정을 구분한다. 상세 반복·환경·raw 링크는 로컬 보고서 `Docs/Reports/DIVERGENCE_FRUSTUM_FOLLOWUP_2026-11-08.md`에 있다.

| 개선 / 조건 | 마스크 | 완료 배치 | 평균 ms | p95 ms | 최대 ms | ≥100 ms | 미발급 슬롯 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| query 배열 예약과 결과 이동 / A (부하 혼입) | 110 | 869 | 73.62 | 105.01 | 235.31 | 69 | 10 |
| query 배열 예약과 결과 이동 / B | 238 | 900 | 58.13 | 63.29 | 77.92 | 0 | 0 |

최초 진단의 `query_map_ms` 평균은 9.959 → 3.579 ms였다. 기준 부하가 혼입된 진단값이며 현재 판단은 아래 교차 결과를 따른다. GPU 서비스는 요청~field 회수 경과이며 대기와 복사를 포함한다. 110과 238은 명시적 실험 마스크다.

실행 명령은 `Artifacts/DivergenceRuntime/frustum-followup-20261108-01/run.ps1 -Step storage -Baseline 110 -Candidate 238`이며 실제 실행 ID가 존재하면 raw 덮어쓰기를 거부한다. 재실행에는 새 Step 이름을 사용한다. 최초 기능 회귀의 Step은 `storage`다. 빌드 명령과 원시 로그는 같은 폴더의 build.ps1 및 *editor*.log, final-game.log에 있다.

### 2026-11-14 두 경로 교차 재검증

같은 Editor 바이너리에서 110과 비트 128을 추가한 238을 비교했다. EllipticalCone은 두 마스크에서 원뿔 비트 7을 사용했다. 각 마스크의 Unreal 회귀 27/27이 통과했다. 실제 FrustumMask·EllipticalCone의 조준점과 교차 정보가 들어 있는 query/sample CSV 4개와 비대칭 및 부분 가림 FIRST/LAST의 품질 CSV가 바이트 단위로 일치했다. 두 경로 각각에서 고정 4센서의 선택 리턴 4,637행과 원본 ROS 2 네 토픽의 포인트 레이아웃·payload 해시가 110과 238 사이에 일치했다. 출력 검산 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceStorage_2026-11-14/output-parity.json`)

최초의 넓은 회귀 필터는 서로 다른 출력 경로를 요구하는 별도 PIE 시험까지 선택해 출력 경로 오류가 발생했다. 해당 실행은 `dvg-storage-cross-20261114-01-quality-110`에 보존했다. 후속 실행은 기존 보존 비교에서 사용한 26개 회귀 범위에 FIRST/LAST fixture를 추가한 27개를 대상으로 양쪽 모두 새 실행 ID를 사용했다. 고정 게이트는 유휴 미달 시 출력 검증에만 사용했다.

성능은 StreetCanyon 이동 10센서, Noise OFF, FIRST, H/V 전각 0.15°, 보조 한도 57, 새 Editor·World, 예열 10초·계측 30초로 측정했다. 같은 반복 seed에서 EllipticalCone은 110→238 / 238→110 / 110→238, FrustumMask는 238→110 / 110→238 / 238→110으로 교차했다. 최초 12회 모두 시작 유휴, 원본 ROS 2 수신 및 배치 회계를 통과했다.

EllipticalCone의 최초 세 번째 쌍에서 시스템 CPU 평균은 110의 19.69%에서 238의 47.65%로 올라갔다. 이 쌍에서도 query CPU는 4.63 ms 줄었지만 전체 평균 5.40 ms, p95 26.66 ms가 증가했다. 최초 세 쌍을 합치면 평균 61.63→60.60 ms, p95 68.54→82.79 ms였다. 원래 결과를 보존하고 부하 차이를 확인하기 위해 같은 seed와 110→238 순서로 두 조건을 모두 추가 실행했다. 재측정 쌍의 CPU는 21.10%/19.80%, GPU는 2.11%/2.03%이며 평균은 62.74→56.63 ms였다. 최초 집계 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceStorage_2026-11-14/performance-original.json`), 재검증 집계 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceStorage_2026-11-14/performance-rechecked.json`)

| 경로 | 마스크 | 전체 평균 / p95 / 최대 (ms) | query CPU / 결과 매핑 (ms) | 완료 배치 | ≥100 ms / busy-drop / 미발급 |
| --- | ---: | ---: | ---: | ---: | ---: |
| EllipticalCone all | 110 | 62.65 / 69.47 / 88.89 | 10.47 / 8.75 | 900 | 0 / 0 / 0 |
| EllipticalCone all | 238 | 57.79 / 65.86 / 79.02 | 5.09 / 3.71 | 900 | 0 / 0 / 0 |
| FrustumMask | 110 | 70.81 / 84.37 / 129.15 | 10.96 / 9.11 | 898 | 8 / 1 / 1 |
| FrustumMask | 238 | 62.88 / 70.29 / 89.48 | 5.15 / 3.73 | 900 | 0 / 0 / 0 |

표는 재측정 쌍을 반영했다. 전체 평균은 EllipticalCone 약 4.86 ms(7.8%), FrustumMask 약 7.94 ms(11.2%) 줄었다. 순서가 바뀐 쌍에서도 query CPU가 줄었으며, 최초 부하가 높았던 쌍까지 포함해 결과 매핑은 모든 쌍에서 감소했다. 전체 평균·p95의 개선 폭은 CPU 부하와 실행별 변동의 영향도 받는다. 기준과 변경의 RGL 요청~회수는 EllipticalCone 9.37→9.51 ms, FrustumMask 9.71→9.73 ms였다. 개선은 CPU 입력·결과 처리에서 확인됐다.

재현은 로컬 `Artifacts/DivergenceRuntime/storage-cross-20261114-01/run.ps1`의 `-Phase quality -Mask 110`, `-Phase quality -Mask 238`, `-Phase performance` 순서다. `-Phase repeat-cone-pair3`는 세 번째 타원 쌍의 추가 검증이며, 기존 실행에는 같은 ID를 덮어쓰지 않는다. 보존 근거 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceStorage_2026-11-14/README.md`)

## 커밋 확정 근거

이 단계의 출력 보존 및 교차 재검증을 [측정]으로 기록했다. 공통 238은 시험한 FIRST·Noise OFF·StreetCanyon 조건에서 양쪽의 우선 실험 설정으로 사용할 근거가 있다. 같은 런타임 경로에 연결된 선행 단계의 전체 검증 및 선행 공통 코드의 커밋 경계가 해소되어야 구현 소스를 커밋할 수 있다. 원시 입력과 비교 근거를 로컬 및 저장소 요약에 보존했다.

공통 마스크 열거의 QueryStorage 비트가 독립 메쉬 커밋에 포함된다. 배열 예약과 결과 이동은 운영 query 런타임의 별도 반영 범위다. 공통 소스 빌드·회귀 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceConePrerequisite_2026-11-14/geometry-verification.json`)

2026-11-14 [검증] 공통 capture·Scene·통합 운영 소스에 연결했다. 분리한 소스에서 Editor·Game 빌드, RGL 기능 회귀 및 ROS 2 원본 수신을 검증했다. 운영 단계와 재검증 근거 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/DivergenceRuntime_2026-11-14/README.md`)
