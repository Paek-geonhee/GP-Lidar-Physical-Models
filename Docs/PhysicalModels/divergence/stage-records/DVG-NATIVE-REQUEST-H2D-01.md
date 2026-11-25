# DVG-NATIVE-REQUEST-H2D-01 구현 기록

- 모듈 `divergence`, 공통 Native 실행 경계는 `main` 소유
- GP 기준 `4cea7f2`, Native 기준 `d615cd52fcf34bbe14a300375296d55fc9455c1e`
- 기록일 2026-11-15

## 핵심 개념과 설계

격리 DLL의 기본 OFF 옵션 `RGL_GP_ASYNC_RAYTRACE_REQUEST=1`이 `RaytraceNode::enqueueExecImpl`의 `RaytraceRequestContext` 업로드 한 곳에 적용된다. 기존 단일 pinned host 배열과 `arrayMgr`에 바인딩된 device 배열을 사용한다. 후보는 배열의 크기와 graph stream을 검사하고 `cudaMemcpyAsync` H2D를 해당 스트림에 enqueue한다. OptiX launch와 후속 reduction이 같은 스트림에서 순서대로 실행된다. 기준은 기존 `requestCtxDev->copyFrom(requestCtxHst)` 경로로 대상 스트림에서 복사 완료를 기다린다. 설계 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_GRAPH_START_DESIGN_2026-11-15.md`) · [업로드 코드](../../../../Scripts/NativeRaytraceUpload/request_upload.hpp) · [Divergence 01](../01_divergence_research-plan.md) · [Divergence 02](../02_divergence_core-concepts.md)

노드가 두 버퍼와 context가 가리키는 배열을 소유한다. 직전 run의 CPU 제출과 CUDA 스트림을 `GraphRunCtx`에서 정리한 뒤 같은 노드에 다음 run을 제출하거나 detach한다. 따라서 pinned slot을 덮어쓰거나 해제하기 전에 복사가 끝난다. 부분 제출로 노드 event가 기록되지 않았을 때도 전체 graph stream drain을 사용한다. 평가 동안 상주 워커는 모든 실험 프로세스에서 OFF로 고정했다. [공통 수명 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)

## 트러블슈팅

기존 CUPTI 분석은 H2D의 실행 구간이 호스트 `copyFrom` 범위에 들어온다고 가정했다. 후보에서는 업로드 호출이 실제 H2D가 끝나기 전에 반환할 수 있다. 새 분석은 RaytraceNode correlation ID와 440 B H2D 방향·크기로 전송을 찾고, 같은 CUDA 스트림에서 해당 복사가 첫 raytrace 커널 앞에서 끝났는지 검사한다. 호스트 업로드 호출 경과, Yield 노드 CPU 대기, CUDA event 대기와 제출 이후 실제 첫 커널을 각각 기록한다. [분석 코드](../../../../Scripts/NativeRaytraceUpload/analyze.py)

이전 격리 DLL과 동일한 C++ 객체를 사용하고 `RaytraceNode` 객체만 다시 컴파일해 링크했다. 링크의 `LNK4098` 경고를 빌드 과정에서 관측했다. 배포 DLL의 SHA-256은 원본 값을 유지했다. [실험 DLL 출처](../../../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/provenance.json)

## 자동화 테스트 결과

`test_native.py off/on`은 실제 CUDA·OptiX 한 점 추적을 20회 생성·정리하며 각 회 10회 결과와 재제출·실행 중 graph 편집 및 파괴를 검사했다. 오류 전용 DLL에서는 H2D 직후 같은 스트림에 80 ms 지연 콜백을 넣고 OptiX 호출 전에 예외를 발생시켰다. 복구 가능 오류 재조회와 graph 파괴 재시도, 치명 오류 후 `rgl_cleanup`에서 콜백 완료 확인을 통과했다. 기존 Editor 바이너리의 실제 NullRHI Scene·센서·발산 회귀는 27/27이었다. [정상 OFF](../../../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/native-off.log) · [정상 ON](../../../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/native-on.log) · [복구 가능 오류](../../../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/native-error.log) · [치명 오류](../../../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/native-fatal.log) · [UE 회귀](../../../../Artifacts/DivergenceRuntime/native-request-h2d-20261115-01/regression/automation/index.json)

## 커밋 확정 근거

2026-11-16 재시험에서 UE 회귀 27개와 4센서 원본 144개·선택 리턴 4,636개의 일치, `strict-v1` 새 World 6회 수신·회계를 확인했다. 측정 중 CPU 부하가 높은 회차를 포함한 전체와 부하가 비슷한 쌍을 함께 보고했다. 유휴 조건 재시험 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_RAYTRACE_REQUEST_H2D_RETEST_2026-11-16.md`)

고정 4센서의 PointCloud2 148개 및 선택 리턴 4,636개가 일치했다. 10센서 새 World 교차 6회의 원본 10토픽과 회계, 1,763개 완료 배치의 CUDA 순서와 스트림 귀속을 확인했다. 단계 판정은 `[측정]`이다. 전체 평균·p95 개선은 관측하지 못했다. 실행 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_RAYTRACE_REQUEST_H2D_2026-11-15.md`) · [단계 진행 상태](../progress.json)
