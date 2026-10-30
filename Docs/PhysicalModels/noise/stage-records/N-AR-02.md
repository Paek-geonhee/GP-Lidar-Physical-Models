# N-AR-02 운영 Angular-ray adapter

현재 상태: [검증] Angular-ray 전용 운영 adapter의 기능·정확도 검증. 전체 Noise 및 성능 목표 달성을 뜻하지 않는다.

## 핵심 개념과 설계

Noise01/02, 공통 구현계약 §1.4–1.6/§4.1 및 실험 프로토콜 §2.3–2.5/§7을 따른다. Angular-ray만 CPU로 선택하고 거리/hitpoint CPU 구현이나 다른 물리 모듈은 추가하지 않는다. `RGLSensorManagerSubsystem`은 World별 약한 센서 등록·단조 관리ID·저장 FGuid·uint64 sequence·seed를 관리한다. 요청은 busy 판단 전에 번호를 소비하고 Stop/Start는 같은 등록을 유지한다. native 기본값을 유지한다. CPU 입력은 local UE pose(cm)에 noise를 적용한 뒤 body를 적용해 RGL float world pose(m)로 한 번 변환하며 개별/통합이 같은 builder를 사용한다. 공개 설정/pose는 GT snapshot으로 고정하고 worker는 native graph 상태와 복사된 값만 사용한다. native 실행·Scene 갱신·해제는 process-global mutex를 공유한다. Scene 종료 때 drain은 lock 밖에서 수행한다.

비영 native Distance는 RGL의 getLookAtOriginTransform에 의존한다. canonical world-ray CPU 경로와 병용할 원점 adapter는 아직 없으므로 이 조합을 거부한다. 거리 효과를 조용히 끄지 않으며 이번 Angular-ray 단독 시험에서 양쪽 Distance0을 명시한다. legacy U-native의 센서 원점 문제는 별도 진단한다.

## 트러블슈팅

첫 빌드에서 TObjectPtr의 auto* 추론과 멤버 이름을 가린 snapshot local 변수로 오류가 나 명시적 pointer와 Config member 접근으로 수정했다. 첫 전체 회귀는7passed/1failed였으며 실패는 통합 frame을 lidar로 강제하던 기대값이었다. 실제 동작을 센서 설정 frame 보존으로 수정하고 회귀도 해당 계약을 확인하도록 갱신했다. 실패 raw `runtime-regression-20261025-01`을 보존한다.

## 자동화 테스트 결과

실행 `runtime-accuracy-regression-20261025-07`, 원시 경로 `Artifacts/NoiseRuntime/runtime-accuracy-regression-20261025-07`. Editor `build-20261025/editor-benchmark-final2.log`, Game `build-20261025/game-final.log` 모두 Succeeded. 전체 `RGL.*` 9개 passed, 경고 0. 외부 ROS 2 subscriber 10 topic의 frame·timestamp·point count·24-byte schema·ray index·센서-local 거리/XYZ를 검사해 passed.

실제 StreetCanyon 2,505 entity, 서로 다른 위치·pitch/yaw/roll의 실제 센서 컴포넌트 10개, 센서당 1,224 ray, H/V sigma=0/.01/.03/.1/.25/.5/1/2/3/5°, mean0, Distance0, divergence0, FIRST, native intensity100/alpha.1. I-N/I-C/U-C ×3반복×10센서×2축=180cells, 각 11,016개의 고유 capture/ray 표본, 총 1,982,880 scalar angles. compact 전 miss 포함 전체 pose에서 양축을 복원했다. 최대 std 상대오차1.94864%(기준5%), 평균오차.0262289σ(기준.05σ), 복원각3.00236e-6°(기준1e-4°). I-Z/U-Z 대응 및 같은 키 I-C/U-C의 hit/index/count exact, 대응324,523 hits의 XYZ와 distance 최대차0m(기준1mm). 원점차0m, range 최대오차3.17029e-5m.

GUID 직렬화 왕복·일반 복제 시 신규GUID·PIE 복제 보존·중복GUID 거부, Stop/Start 및 경로 전환의 관리ID/sequence 보존, busy-drop 번호 소비와 다음 sequence 공백, 실제 비동기 drain/World 종료, 비영 native Distance 조합 명시적 거부, 통합 전체 noise 비활성 gate를 검사했다. 재생 검사는 저장 키를 사용하며 관리자 번호를 되감지 않는다. 기본 CPU 선택 false, 기존 native 효과는 유지한다.

legacy U-native 결정론적 2° 회전 진단은 원점 최대2.67426670274m, 방향5.64838028649°로 실패했다. `native-origin-diagnostic.json`에 별도 기록하며 정상 U-N 기준선으로 사용하지 않는다. Native RNG를 seed로 제어했다고 주장하지 않는다. 성능은 N-AR-03에서 별도 판정한다.

추가 트러블슈팅: 진단 yield의 필드 목록에 downstream의 IS_HIT/INTENSITY가 빠져 첫 실행이 실패해 6필드를 보존했다. 비동기 legacy 진단의 회수 전 drain 누락으로 초기02/03의 진단 값은 폐기 범위로 명시하고04/07에서 다시 측정했다. 전체 회귀05는 테스트가 남긴 Editor StreetCanyon World의 설정 오염 때문에 후속 FPS 시험이 실패했다. EndPIE 뒤 새 빈 Editor map을 만들어 격리한07에서9개 모두 통과했다. 실패 원시 자료를 삭제하지 않았다.

## 커밋 확정 근거

최종 `runtime-accuracy-regression-20261025-10`에서 새 World-aware 외부 checker와 전체9회귀/경고0·외부10topic을 통과했다. 180cells/1,982,880각, std오차최대2.355342%(native RNG의 새 표본 포함), 평균.0225862σ, range3.38842e-5m, 동일키324,523hit XYZ/distance0m. GUID 검증은 객체 직렬화 왕복과 복제 규칙이며 기존 Content asset을 자동 저장하거나 변경하지 않았다. 실행 간 같은 실험 키의 재현에는 저장된 GUID 설정을 사용해야 한다.

후속 하네스 수정 뒤 `runtime-accuracy-regression-20261025-08`에서 전체9개/경고0·외부10topic을 다시 통과했다. CPU 계산·운영 source는 바꾸지 않고 PIE 종료 완료 장벽만 Editor 테스트에 추가했다. 최종180cells/1,982,880각의 최대std오차1.94864%, 평균오차.0225862σ, range3.28611e-5m, 대응324,523hit XYZ/distance0m다. Editor `editor-pie-barrier.log` Succeeded; Game 영향 없는 Editor 전용 변경이며 앞의 Game 빌드 근거는 유지한다.

Editor/Game 빌드와 실제 운영 경로의 전체 기능·물리 회귀가 통과한 Angular-ray adapter 부분에 한정해 완료 근거를 확보했다. 성능 미달/blocked 기준선을 성공으로 바꾸지 않으며 전체 N-01~N-06을 승격하지 않는다. 커밋은 하지 않았고 기존 사용자 변경을 일괄 stage하지 않았다. 실제 명령은 `Scripts/Run-RGLNoiseRuntime.ps1 -RunId runtime-accuracy-regression-20261025-07 -Mode accuracy -Filter RGL.` 및 `python Scripts/Analyze-RGLNoiseRuntime.py accuracy Artifacts/NoiseRuntime/runtime-accuracy-regression-20261025-07`이다. 실행 ID별 manifest에 source/map/native DLL hash와 환경을 보존한다.
