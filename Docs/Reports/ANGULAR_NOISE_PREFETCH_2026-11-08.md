# Angular Ray Noise 선계산 캐시 구현과 A/B

2026-11-08, main. 구현과 기능 검증을 완료한 뒤 GPU 유휴 검사에 통과한 Noise ON A/B를 두 세트 수집했다. 캐시가 local 계산을 발행에 겹치고 같은 키의 광선을 보존하는 것은 확인했다. 전체 지연 차이에는 두 세트 모두 시스템 GPU 사용률 차이가 포함돼 순수한 캐시 효과의 크기는 확정하지 않는다. 기본값은 OFF다.

## 구현

현재 capture의 발행 시작에서 다음 sequence용 local noisy pose를 값 전용 ThreadPool 작업으로 준비한다. 준비는 manager의 Request/Accept/Drop/Finish를 호출하거나 번호를 선점하지 않는다. 다음 실제 요청은 기존 busy 판정을 통과한 뒤 완료 캐시를 조회한다. WorldId·관리ID·GUID·64비트 sequence/seed·Angular 설정·원래 local 패턴·최적화 수준이 모두 같아야 한 번만 소비한다. 미완료·불일치는 future를 기다리지 않고 원래 Build를 실행한다. 조회용 짧은 mutex는 사용한다.

월드 pose는 준비 시 고정하지 않고 실제 요청의 현재 Body transform을 적용한다. 센서-local rigid pose의 원점·회전과 원래 난수 키/연산 순서는 유지한다. Off/zero, Native Angular 경로와 replay는 기존 계산을 유지한다. 동시 준비는 하나의 batch로 제한하며 capture depth1과 DropNewest는 유지한다. 모드·센서·World 수명 변경은 capture future를 drain한 뒤 Native 잠금 밖에서 준비 작업을 정리한다. Worker가 UObject나 RGL graph에 접근하지 않는다.

사용 방법은 `-RGLAngularNoisePrefetch=1` 또는 `SetAngularNoisePrefetch(true)`다. 비교 경로는0/false다. 기본 C++ 값은 false이며 INI·native DLL·기존 Noise 분포를 변경하지 않았다. 선택적인 `-RGLAngularPrefetchAudit=<path>`는 준비 시간·hit/miss와 발행/준비 task의 시각을 기록한다.

## 기능 검증

관련 Automation 26/26을 통과했다. 새 시험은 RGL.Noise.AngularPrefetch.Contract / Invalidation / Runtime이다. 최적화3종×noise/disabled/zero×1,224개로 11,016개의 world ray pose와 주입 각도를 현재 pose의 기존 Build와 bit exact 비교했다. 별도 값 변경은 sequence·seed·GUID·World·관리ID·설정·패턴·최적화 수준의 잘못된 재사용과 caller 출력 변경을 거부했다.

실제 비동기 PIE에서는 발행 뒤 준비된 값의 적중, 센서 이동 후 현재 pose 적용, native worker를 잠금으로 지연시킨 확정 busy-drop, sequence+2 공백·정확한 요청 횟수·drop횟수, 설정 변경과 cache toggle·정리를 검증했다. 기존 Angular 분포·hitpoint/distance·Scene/Sensor·발산 공통 회귀도 포함한다. Editor/Game Development 빌드를 통과했다. 이것은 모든 센서·모든 정책·실센서 검증 완료가 아니다.

ON/OFF 각4센서 게이트에서 기존 3 route의 원본 ROS 수신·field·stamp·회계를 통과했다. 성능 실행의10센서 원본도 모두 통과했다. Noise ON 메시지는 capture마다 바뀌므로 서로 다른 capture의 payload가 같다고 주장하지 않는다. 동일 입력의 bit 일치는 별도 계산/PIE ray pose 검사에 근거한다.

## A/B 조건

UE5.8 Win64 Development·고정 RGL0.21.0·ROS2 Jazzy·RTX4070 Laptop GPU. StreetCanyon actual PIE NullRHI, 이동 owner 도로 왕복, 10센서×1,224ray·10Hz·FIRST·FrustumMask110·보조예산57·H/V전각0.5°를 고정했다. Noise ON 기준 빔0.5°이므로 과거 Noise OFF0.15° 성능과 직접 비교하지 않는다.

A/B/C/Noise Off는3/3/3/1이다. Angular-ray σ는0.1/3/10/0°다. Hitpoint는 mean0.01°·σ0.05/0.15/0.35/0°, Distance는 bias0.005m·기본σ0.01/0.03/0.08/0m·거리계수0.002/m이며 Off 센서는 세 Noise가 비활성이다. 반복 seed104729/130363/155921, intensity100/alpha0.1을 유지했다.

같은 Editor 바이너리에서 ON3회 종료 후 OFF3회, 매번 새 World·10초 예열·30초 측정을 수행했다. 시작 유휴는10초 평균CPU≤30%·GPU≤10%이며 모든 측정 시작에서 통과했다. 정상 구간에 요청되고10센서가 모두 완료한 batch의 nearest-rank p95다. raw 미발급·busy-drop과 완료 batch는 따로 집계한다. 01의 자원 차이를 확인한 후 코드 변경 없이02를 재수집했다.

| 세트 / 조건 | 완료 배치 | 평균 ms | p95 ms | 최대 ms | ≥100 ms | busy-drop 배치 | 미발급 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 01 / OFF | 866 | 88.34 | 98.76 | 144.99 | 30 | 34 | 0 |
| 01 / ON | 890 | 85.16 | 94.05 | 105.63 | 4 | 10 | 0 |
| 02 / OFF | 736 | 94.42 | 102.41 | 116.00 | 99 | 164 | 0 |
| 02 / ON | 751 | 92.89 | 99.34 | 113.02 | 30 | 149 | 0 |

## 선계산·발행 중첩과 준비 비용

| 세트 | 전체 GT준비 OFF→ON ms | Angular 준비 OFF→ON ms | 활성 센서 적중률 | 관측한 발행 중첩 task | 평균 중첩 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 01 | 5.919→4.921 | 1.634→0.538 | 98.99% | 890 | 1.626 |
| 02 | 6.104→5.225 | 1.670→0.765 | 80.29% | 751 | 1.593 |

준비 시간 감소는 CPU 계산을 없앤 결과가 아니라, 별도 Worker로 옮겨 발행 구간과 겹친 결과다. 전체 GT 준비에는 다음 입력 복사·조회 비용도 포함한다.

## 반복별 지연과 시스템 부하

| 세트 / 조건 / 반복 | 평균 ms | p95 ms | 최대 ms | ≥100 ms | busy-drop % | 시스템 GPU평균 % | 시스템 CPU평균 % |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 01 / 0 / 1 | 86.34 | 95.15 | 124.05 | 6 | 2.33 | 6.24 | 32.05 |
| 01 / 0 / 2 | 88.86 | 98.67 | 144.99 | 11 | 3.00 | 25.93 | 31.96 |
| 01 / 0 / 3 | 89.89 | 99.46 | 109.27 | 13 | 6.00 | 27.18 | 32.20 |
| 01 / 1 / 1 | 85.12 | 94.80 | 105.63 | 1 | 1.33 | 6.38 | 31.47 |
| 01 / 1 / 2 | 84.43 | 92.12 | 98.68 | 0 | 0.67 | 6.28 | 30.66 |
| 01 / 1 / 3 | 85.92 | 95.24 | 102.58 | 3 | 1.33 | 6.43 | 31.03 |
| 02 / 0 / 1 | 93.45 | 100.83 | 111.08 | 25 | 16.67 | 18.00 | 31.56 |
| 02 / 0 / 2 | 94.80 | 101.66 | 110.28 | 31 | 19.00 | 30.29 | 30.45 |
| 02 / 0 / 3 | 95.04 | 104.62 | 116.00 | 43 | 19.00 | 30.39 | 31.69 |
| 02 / 1 / 1 | 92.45 | 98.91 | 105.90 | 5 | 16.00 | 5.93 | 32.32 |
| 02 / 1 / 2 | 92.99 | 99.34 | 106.06 | 12 | 16.33 | 5.57 | 30.90 |
| 02 / 1 / 3 | 93.25 | 100.39 | 113.02 | 13 | 17.33 | 5.36 | 31.99 |

## 판단과 남은 작업

local 선계산·현재pose 결합·키 일치·fallback·DropNewest와 번호 계약은 검증됐다. 두 세트에서 GT Angular 준비 감소와 실제 발행 중첩을 확인했다. busy-drop이 많은02에서는 예상한 다음 번호가 drop되면서 적중률이 낮아졌으며, 잘못된 번호를 재사용하지 않고 원래 계산으로 돌아간 결과다.

평균·p95·최대·초과 batch·busy-drop은 두 세트 모두 ON에서 낮게 관측됐다. 그러나 OFF의 시스템 GPU평균이01에서6.24/25.93/27.18%,02에서18.00/30.29/30.39%로 ON보다 높았다. 추가 GPU 부하의 원인이 외부 앱인지 RGL/clock 동작 차이인지는 이 자료만으로 확정하지 않는다. 따라서 전체 지연 차이 전부를 cache 효과로 계산하거나 GPU raytrace kernel이 단축됐다고 주장하지 않는다. 최대100ms 미만과 전체 Noise/발산 합격은 달성하지 못했다.

기본 OFF를 유지한다. 후속 비교에서는 시스템 부하·GPU clock/전력·프로세스별 GPU 계측과 순서 교차를 추가해 전체 성능 효과를 분리할 수 있다. 추가 자동 반복은 종료했다. Noise cache 외의 메쉬 알고리즘·Native 바이너리·센서 asset은 바꾸지 않았다.

## 실행과 검증 기록

[26개 기능 회귀](../../Artifacts/DivergenceRuntime/noise-prefetch-contract-20261108-01/runner-result.json), [실행·빌드·분석 스크립트](../../Artifacts/NoiseRuntime/angular-prefetch-20261108-01).

실제 명령은 `run-contracts.ps1 -RunId noise-prefetch-contract-20261108-01 -Level110`, `run-ab.ps1 -Tag01`, `run-ab.ps1 -Tag02 -GateTag01`이다. PowerShell에서는 각 옵션 이름과 값을 띄워 실행한다. 같은 run ID는 덮어쓰지 않는다. 결과폴더의 build.ps1로 Editor/Game을 각각 빌드했다.

첫 Editor 빌드는 새 테스트의 Sigma 이름이 기존 namespace 상수를 가려 실패했다. PrefetchSigma로 수정한 editor-02와 game-01이 통과했다. 실패 로그는 보존했다. 기존 Noise progress 뷰어는 작업 전부터 main provenance와 과거 evidence scope 불일치가 있었다. 원본을 변경하지 않고 전후 오류와 신규 stage의 추가 오류 여부를 별도 검사한다. 이 기존 뷰어 오류를 물리 모델 실패나 새 기능 통과로 바꾸지 않는다.


[하드웨어·DLL·map·Editor 식별자](../../Artifacts/NoiseRuntime/angular-prefetch-20261108-01/environment.json)와 각 실행 source-snapshot을 보존했다. 고정 native 출처는 d615cd52fcf34bbe14a300375296d55fc9455c1e다. 기존 progress 뷰어 오류30건은 전후 동일했고 [신규 stage 차분 검사](../../Artifacts/NoiseRuntime/angular-prefetch-20261108-01/progress-delta-validation.json)에서 추가 오류가 없었다.


후속순서교차측정에서는전체지연·busy-drop개선을확인하지못했다. 앞의블록실행수치만으로채택하지않으며[새교차결과](ANGULAR_NOISE_PREFETCH_CROSS_2026-11-08.md)를함께본다.
