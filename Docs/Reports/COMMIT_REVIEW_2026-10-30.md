# 커밋 범위 검토 — 2026-10-30

사용자 요청에 따라 `.gitignore`와 기존 staging의 신규 파일 120개를 검토했다. 신규 파일 **64개를 선별 커밋하고 56개를 기존 staging에 보존**했다. 관련 문서·하네스 수정본은 필요한 묶음에 함께 포함했다. 이 검토 기록은 별도 문서 커밋이다.

현재 브랜치는 main이다. 실제 프로젝트의 단계 게이트와 Git 훅을 유지했고 푸시하지 않았다. 이번 작업은 커밋·도구 재검증이며 새 물리 모델 검증·GPU 성능 측정·Sim-to-Real 완료를 의미하지 않는다.

## 완료한 커밋

| 커밋 | 내용 |
|---|---|
| `affa0ea` | chore(git): ignore local experiment artifacts and chart data |
| `8a3209c` | docs(references): archive cited papers and implementation provenance |
| `4749236` | docs(divergence): record S0 interface and planned comparison contracts |
| `e0e8759` | docs(intensity): record static inventory and pending model decisions |
| `5f692d6` | tools(harness): add shared viewer and stage-aware Git hooks |
| `bf1444e` | tools(bench): add NVIDIA GPU telemetry monitor |
| `35b76f7` | tools(analysis): add standalone audits for preserved Noise experiment data |
| `dfddb3b` | docs(reports): archive dated physical-model preparation reports |
| `bb3076b` | tools(reports): add three-case summary builder for preserved runs |
| `18ce446` | tools(media): add offline encoders for preserved Noise captures |
| `cda148f` | tools(reports): preserve validated historical PDF and slide producers |

## 검증 범위

- 기존 하네스 테스트 21/21와 모델 self-test를 통과했다. HEAD에서 내보낸 파일만으로 별도 임시 저장소를 구성한 재검증도 21/21 통과했다. 첫 임시 검증에서는 필요한 추적 파일 3개를 내보내지 않아 fixture 오류가 났으며, HEAD의 해당 파일을 보충한 뒤 통과했다.
- 논문 10편의 DOI 중복·로컬 링크와 PDF 4편의 크기·SHA-256·실제 Git blob 일치를 확인했다. `.gitattributes`에서 PDF를 binary로 지정해 Windows 줄바꿈 변환을 방지했다.
- 오프라인 분석·도표 도구 10개를 보존된 원시 데이터로 재실행했다. 새 출력은 별도 경로에 생성했으며 원본 기록을 덮어쓰지 않았다. 과거 relay 수신을 새 직접 수신 검증으로 해석하지 않는다.
- GPU 모니터는 실제 4개 telemetry 표본과 stop marker 종료를 확인했다. 다른 프로세스 제어·GPU 부하 실험은 수행하지 않았다.
- 미디어 생성기 7개를 복사한 입력으로 재실행했다. 이는 파일 처리 검증이며 새 live PIE/ROS/RViz 검증이 아니다. 기존 스크립트가 제공하는 frame/decode 검사 범위만 적용했다.
- 3케이스 요약 생성기의 3개 요약 행이 보존된 CSV와 일치했다.
- 번들 Python으로 PDF 제작기 2개를 실행해 기존 12쪽·15쪽의 페이지별 텍스트 일치를 확인했다. 테스트에서 출력 변수만 새 경로로 바꿨고 원본 제작기·PDF는 수정하지 않았다.
- 두 슬라이드 builder를 실제 보존 데이터로 실행해 각각 16장 생성을 확인했다. 두 exporter도 입력·출력 root만 분리한 fixture에서 16장 PPTX를 생성했고 ZIP 무결성을 통과했다. 렌더링·최종 배치·finalization 통과를 뜻하지 않는다.
- 신규 Python 41개·JavaScript 10개·PowerShell 9개의 문법 검사를 통과했다. 문법 검사는 보류 파일의 실행 검증이나 커밋 허가를 대신하지 않는다.

## 보류한 최초 신규 파일 56개

[AGENTS.md의 단계 커밋 규칙](../../AGENTS.md)을 유지한다. 게이트가 직접 제한하는 파일과 의존성·검증 문제 때문에 함께 보류한 파일을 구분한다.

### 옛 환경 경로에 의존하는 PPTX finalizer (2개)

2개. 하드코딩된 presentations/26.1024.11018 경로가 현재 없다. 다른 버전으로 임의 치환하거나 finalization 통과를 주장하지 않는다.

- `Docs/Reports/finalize_noise_runtime_slides.mjs`
- `Docs/Reports/finalize_three_case_slides.mjs`

### Noise 및 공통 runtime 소스 (19개)

19개. N-02가 [구현]이고 N-UT-02가 blocked다. N-AR-03 등에도 미완료 시험이 있다. 연결된 공통 manager/capture 소스도 분리해 먼저 커밋하지 않는다. (2026-10-31 점검에서 잘못 적힌 not_run을 실제 progress.json 상태로 정정.)

- `Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLCaptureRuntime.cpp`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLNoisePreprocessor.cpp`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLSensorManagerSubsystem.cpp`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLAngularRayNoisePIETests.cpp`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLAngularRayNoiseTests.cpp`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLHitNoiseCalculationTests.cpp`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLHitpointDistanceNoisePIETests.cpp`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLHitpointDistanceNoiseTests.cpp`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLHitpointDistanceThreeCaseVisual.inl`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLHitpointRuntime.inl`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLNativeNoiseParityTests.cpp`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLPosedNoiseVisual.inl`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLRayCombinedAccuracy.inl`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLRuntimeBenchmark.inl`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLRuntimeNoiseTests.inl`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLThreeCaseTests.inl`
- `Plugins/RGLUnreal/Source/RGLUnreal/Private/Tests/RGLNoise/RGLUnifiedAngularRayVisual.inl`
- `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLCaptureRuntime.h`
- `Plugins/RGLUnreal/Source/RGLUnreal/Public/RGLSensorManagerSubsystem.h`

### 단계 게이트에 걸리는 Noise 도구 (5개)

5개. 현재 파일 경로 판정상 Noise 구현 범위에 포함된다. 게이트·이름·시험 상태를 바꾸어 우회하지 않는다.

- `Scripts/Analyze-RGLNoiseRayMatrix.py`
- `Scripts/Analyze-RGLNoiseRuntime.py`
- `Scripts/Run-RGLNoiseRuntime-Inner.cmd`
- `Scripts/Run-RGLNoiseRuntime.ps1`
- `Scripts/Test-RGLNoiseReceipt.py`

### 미커밋 구현에 의존하는 실행·분석 도구 (15개)

15개. 14개 runner는 HEAD에 없는 Noise automation을 실행한다. Analyze-RGLThreeCase.py는 미커밋 Analyze-RGLNoiseRuntime.py를 import한다.

- `Scripts/Analyze-RGLThreeCase.py`
- `Scripts/Run-RGLAngularRayPrototype-Inner.cmd`
- `Scripts/Run-RGLAngularRayPrototype.ps1`
- `Scripts/Run-RGLAngularRayVisual-Inner.cmd`
- `Scripts/Run-RGLAngularRayVisual.ps1`
- `Scripts/Run-RGLHitpointDistanceThreeCaseVisual-Inner.cmd`
- `Scripts/Run-RGLHitpointDistanceThreeCaseVisual.ps1`
- `Scripts/Run-RGLHitpointDistanceVisual-Inner.cmd`
- `Scripts/Run-RGLHitpointDistanceVisual.ps1`
- `Scripts/Run-RGLHitpointRuntime.ps1`
- `Scripts/Run-RGLHitpointRuntimeLive.ps1`
- `Scripts/Run-RGLPosedNoiseVisual-Inner.cmd`
- `Scripts/Run-RGLPosedNoiseVisual.ps1`
- `Scripts/Run-RGLUnifiedNoiseVisual-Inner.cmd`
- `Scripts/Run-RGLUnifiedNoiseVisual.ps1`

### 과거 화면 캡처 SDK 도구 (4개)

4개. 주입된 @oai/sky client를 사용하는 과거 캡처 helper다. 이번 검토에서는 실제 창·SDK 연동을 재검증하지 않았다.

- `Scripts/Capture-RGLAngularRayRViz.mjs`
- `Scripts/Capture-RGLHitpointDistanceRViz.mjs`
- `Scripts/Capture-RGLPosedNoiseRViz.mjs`
- `Scripts/Capture-RGLUnifiedNoiseRViz.mjs`

### 원본 수신 checker (6개)

6개. 대응 센서 fixture와의 재검증·커밋 경계를 함께 정리해야 한다. 문법 통과를 원본 수신 성공으로 승격하지 않는다.

- `Scripts/Check-RGLHitpointDistanceLive.py`
- `Scripts/Check-RGLHitpointDistanceThreeCaseLive.py`
- `Scripts/Check-RGLHitpointRuntime.py`
- `Scripts/Check-RGLPosedNoiseLive.py`
- `Scripts/check_rgl_noise_prototype.py`
- `Scripts/check_rgl_noise_runtime.py`

### 소스 스냅샷 provenance 검사 (1개)

1개. Export-RGLPosedNoiseReport.py를 복사한 streetcanyon-10-20261025-02 입력으로 실행했을 때 source-snapshot 3개가 manifest SHA와 실제로 달라 거부됐다. 대소문자 차이가 아니다. 원시 기록·manifest를 수정해 통과시키지 않았다.

- `Scripts/Export-RGLPosedNoiseReport.py`

### 과거 replay·relay 진단 도구 (4개)

4개. 신규 공통 시각 검증에서는 replay/relay를 사용할 수 없다. 과거 진단 자료의 정리·재검증을 이번 커밋 검토에서 수행하지 않았다.

- `Scripts/Replay-RGLGroupedNoiseVisual.py`
- `Scripts/Verify-RGLGroupedNoiseRosReplay.py`
- `Scripts/relay_rgl_posed_noise_visual.py`
- `Scripts/relay_rgl_unified_noise_visual.py`

## 기존 변경과 기록 보존

최초 작업 파일 156개의 SHA-256이 그대로임을 확인했다. 커밋한 경로 이외의 index entry는 blob·mode·stage까지 보존했다. 보류한 파일을 unstage하거나 삭제하지 않았다. 원시 자료는 실행 ID별 Artifacts에 남아 있고 .gitignore는 새 추적만 제외한다.

별도의 기존 수정본인 Noise progress viewer 테스트는 15개 중 2개가 현재 evidence scope·main 출처·추가 stage 목록 불일치로 실패했다. 이를 물리 모델 실패로 해석하거나 테스트를 완화하지 않았으며 미커밋 상태를 유지했다.

상세 inventory·index 백업·도구 실행 로그·재분석 결과·감사는 로컬 `Artifacts/CommitReview/20261030-01/`에 보존한다. 이 경로는 생성물이므로 Git에서 제외한다. 보존된 raw snapshot 3개 불일치와 기존 viewer schema의 정리는 후속 작업이다.
