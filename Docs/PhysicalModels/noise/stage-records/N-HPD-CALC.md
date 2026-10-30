# N-HPD-CALC 구현 기록

- 모듈: `noise`; main / `C:/Users/user/Desktop/GP`
- 기준 commit: `06aa9e851ca52fbe47170f008ae4aaacd029aa6f` (dirty tree; source-final snapshot/hash 보존)
- 기록일: 2026-10-30; 실행 ID: `hpd-calculation-20261030-01`
- 범위: N-02를 지원하는 순수 hitpoint/distance 계산 검증. N-01/N-02 전체 승인과 운영 연결은 별도다.

## 핵심 개념과 설계

근거는 [01 연구 계획](../01_noise_research-plan.md), [02 핵심 개념](../02_noise_core-concepts.md), [04 구현 계획](../04_noise_integrated-implementation-plan.md) §3.2–3.3 및 N-02, [공통 실험 규약](../../../EXPERIMENT_PROTOCOL.md) §7.2–7.6이다.

- 비활성/all-zero → miss → 입력 distance=0의 exact bypass → 활성 입력 검사 순서다. 기존 helper가 0 입력을 false로 반환하던 부분을 수정했다. 출력 0/음수에는 clamp/drop/abs를 추가하지 않았다.
- 현재 helper는 positive hit의 위치 offset 길이(m)를 계산 거리로 사용한다. 위치/원점은 외부 UE cm, 내부 m이며 방향은 angular-hitpoint 이후 radial 방향이다. 서로 불일치하는 native XYZ/distance를 운영 adapter에서 어떻게 판정할지는 이 시험으로 확정하지 않는다.
- key serializer v1: uint32 version, uint64 ExperimentSeed, GUID A/B/C/D 각 uint32, uint64 sequence, local ray/sample/return 각 uint32, uint32 model tag, uint32 axis를 명시적 little-endian byte로 FNV-1a 64 hash한다. SplitMix64 두 draw와 open (0,1) 52-bit Box-Muller를 사용한다. 모델 tag는 hitpoint 0x41485054, distance 0x44495354다.
- 고정 key seed=104729, GUID=102030405060708090abcdeffedcba09, capture=17, ray=23, sample/slot=0의 표준정규 vector는 H=-1.6663543367717792, V=0.24101542152407138, distance=0.44721495300697117이다. Python 정수 hash/난수 reference로 산출하고 UE helper에서 검사했다. native RNG 또는 다른 플랫폼 수학 라이브러리와 bitwise 동일하다는 주장은 없다.
- 4개 합성 센서 × 2개 거리(.02/50 m) × 3개 고정 seed(104729/130363/155921) × 고유 ray 10,000개를 사전 고정했다. angular H/V와 distance 두 return 슬롯을 각각 평가한다. 같은 원래 ray의 slot 0/sample 0과 slot 1/sample 1을 짝지어 Pearson을 검사한다. 이는 합성 ReturnKey 계산 시험이며 실제 multi-return 후보 선택 시험이 아니다.
- 평균/표준편차는 정규화 잔차로 검사한다. N-1 표본 표준편차, abs(mean)<=.05, abs(std-1)<=.05, abs(pair r)<=.05를 사용한다. float distance 저장 경계의 순수 기하 허용치는 시험 전 1e-5 m로 고정했다. disabled/zero identity는 exact다.

## 트러블슈팅

- 기존 helper는 입력 거리 0에서 false를 반환했으며, 규약의 exact bypass와 달랐다. miss 처리 바로 다음에서 0 입력을 보존하도록 수정했다. invalid key에서도 이미 계산을 생략하는 경로는 입력을 바꾸지 않는다.
- sandbox 안의 Unreal 실행이 exit 0이면서 보고서를 생성하지 않았다. 이를 통과로 판정하지 않았고 외부 실행 승인을 거친 같은 automation에서 실제 보고서를 확보했다. 최초 quoting 오류와 실행 로그도 raw에 보존했다.
- CIM 하드웨어 조회가 sandbox에서 거부됐다. 환경 변수·nvidia-smi 및 UE automation devices의 CPU/OS 정보를 보존했다. NullRHI 보고서의 표시 GPU와 nvidia-smi 장치를 GPU 성능 측정 결과로 해석하지 않는다.
- 단축/mean-only 190도 회전 검사를 추가한 뒤 Editor를 재빌드하고 최종 계약만 다시 실행한다. 분포 구현·설정은 변경하지 않았으며 원시 분포 자료를 덮어쓰지 않는다.

## 자동화 테스트 결과

원시 폴더: [hpd-calculation-20261030-01](../../../../Artifacts/NoisePrototype/hpd-calculation-20261030-01/). 명령은 `run-tests.cmd`, `regression/run-tests.cmd`, `final-contract/run-tests.cmd`에 완전한 경로·옵션으로 보존한다. 공통 UE 옵션은 `-NullRHI -unattended -NoLiveCoding -TestExit="Automation Test Queue Empty"`다.

- GPEditor / GP Win64 Development 빌드: `Build.bat <target> Win64 Development -Project=C:/Users/user/Desktop/GP/GP.uproject -NoHotReloadFromIDE -NoUBA -UBARootDir=C:/Users/user/Desktop/GP/Artifacts/NoiseVisuals/.uba-cache`; build 로그 보존.
- 신규 `RGL.Noise.HitCalculation.Contract` 및 `Distribution`: 2/2 passed, warning 0. raw `automation/index.json`.
- 기존 AngularRay Contract/Distribution, HitpointDistance HitpointContract/DistanceContract: 4/4 passed, warning 0. raw `regression/automation/index.json`.
- 최종 단축/mean-only 계약: 1/1 passed, warning 0; `final-contract/automation/index.json`.
- 독립 Python raw 재계산: `python Artifacts/NoisePrototype/hpd-calculation-20261030-01/analyze.py`; passed. 24개 조건 × 4개 평가축 = 96 cells, 각 N=10,000. 고유 angular key 240,000개, distance 출력 480,000개, 음수 출력 93,629개를 포함했다. 중복/invalid 0.
- 최대 abs(정규화 평균)=0.025745584, 최대 std 상대오차=2.000112%, 최대 abs(pair r)=0.021682963. 최대 XYZ/signed-distance 기하 오차=1.907347e-6 m. `independent-analysis.json`에 조건별 통계와 raw SHA256을 보존했다.

UE 5.8.3 Win64 / Ryzen 7 8845HS / RAM 32 GB / Windows 11 25H2. RGL DLL hash·GPU/driver·정확한 source hash는 manifest에 보존한다. warm-up은 순수 keyed 계산의 통계 시험에는 해당 없으며 처리시간을 판정하지 않는다.

## 커밋 확정 근거

이번 pure 계산 범위의 시험 결과는 progress.json의 N-HPD-CALC와 연결한다. 운영 GT/Worker 전달, native/CPU 상호 배제, 실제 compact/ReturnKey 재매핑, GUID 저장/재등록 수명, 10센서 실제 씬, native A/B, 성능, RViz export는 이 단계가 검증하지 않는다. N-01/N-02 전체 및 N-HPD-PROTOTYPE의 RViz blocked 상태를 승격하지 않는다. 기존 광범위한 미커밋 변경과 미완료 선행 단계가 있어 커밋은 하지 않는다.
