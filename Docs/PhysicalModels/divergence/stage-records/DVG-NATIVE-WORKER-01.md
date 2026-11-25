# DVG-NATIVE-WORKER-01 구현 기록

- 모듈 `divergence`, 공통 native 실행 경계는 `main` 소유
- 기준 GP commit `4cea7f2`, Native 기준 `d615cd52fcf34bbe14a300375296d55fc9455c1e`
- 기록일 2026-11-15

## 핵심 개념과 설계

격리된 실험 DLL에서 `RGL_GP_PERSISTENT_GRAPH_WORKER=1`이면 실행 순서가 준비된 `GraphRunCtx`마다 워커 하나를 처음 실행에서 생성한다. 조건변수로 작업 하나를 전달하고 직전 run의 CPU 작업 종료와 CUDA 스트림 완료 뒤 다음 실행을 게시한다. 검증은 호출자가 수행한다. 노드별 완료 이벤트 및 공개 RGL C API와 GP의 기존 호출 지점을 그대로 쓴다. OFF는 실행마다 스레드를 시작하며 두 경로는 같은 오류 정리와 같은 빌드로 비교한다. 이 옵션은 발행·교차를 포함한 모든 `GraphRunCtx`에 적용된다. 실험 설계 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_GRAPH_START_DESIGN_2026-11-15.md`) · [Divergence 01](../01_divergence_research-plan.md) · [Divergence 02](../02_divergence_core-concepts.md) · [공통 구현 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)

작업의 예외는 실패한 노드와 뒤에 실행되지 않은 노드에 저장한다. 같은 run의 반복 결과 조회도 계속 실패하며, 다음 실행이 준비되면 상태를 초기화한다. 전체 동기화는 CPU enqueue 종료와 스트림 동기화를 끝까지 시도하고 첫 예외를 전달한다. CUDA 동기화에 실패한 context는 재실행을 거부한다. graph detach는 워커를 종료하고 join한 뒤 노드와 context를 분리한다. 실험 빌드에서 사용하는 `RaytraceNode.cpp`에는 이전 진단의 호출 범위 마커만 있으며 요청 컨텍스트 전송은 기존 `copyFrom`을 사용한다.

`rgl_cleanup()`은 치명 오류를 받은 상태에서도 등록된 graph를 drain하고 워커를 join한다. 이 경우 공개 API의 기존 `RGL_INVALID_STATE` 반환을 보존한다. 이 경로가 필요한 이유는 GP의 모듈 종료가 cleanup 직후 DLL을 해제하기 때문이다. [cleanup 변경](../../../../Scripts/NativeGraphWorker/cleanup_overlay.py)

## 트러블슈팅

`GraphRunCtx` 레이아웃이 바뀌므로 RGL C++ 객체 40개를 한 헤더로 컴파일했다. CUDA 객체 5개와 종속 라이브러리는 원본 로컬 빌드에서 가져왔다. 이전 빌드의 전체 심볼 목록은 예전 객체의 내부 이름을 포함하므로 실험 DLL은 C API 심볼을 내보낸다. 내부 시험 DLL은 현재 객체로 별도의 export 목록을 생성한다. 링크에서 `LNK4098` 경고를 관측했다. 로컬 빌드와 배포 DLL은 기존 해시를 유지했다. [빌드 출처](../../../../Artifacts/DivergenceRuntime/native-worker-20261115-03/provenance.json)

직접 실행한 Editor가 제한 환경에서 automation report 없이 종료됐다. 별도 실행에서 작업 영역 내부 `ROS_LOG_DIR`를 쓰고 Editor 실행 권한이 적용된 뒤 PIE를 실행할 수 있었다. UE 회귀 첫 시도에서는 원시 디렉터리가 없어 5개 테스트가 fixture를 시작하지 못했다. 디렉터리를 만들어 재실행했고 종료 보강을 포함한 최종 DLL에서도 27개가 통과했다. [첫 시도](../../../../Artifacts/DivergenceRuntime/native-worker-20261115-02/regression/automation/index.json) · [최종 회귀](../../../../Artifacts/DivergenceRuntime/native-worker-20261115-03/regression/automation/index.json)

## 자동화 테스트 결과

`Scripts/NativeGraphWorker/build.cmd --reuse`, `build_test.cmd`, `smoke.py`, `regression.ps1`을 사용했다. 네이티브 내부 시험은 50회 생성·해제, 같은 thread의 40회 재사용, 앞·뒤 노드 오류와 반복 조회, 재시도, 실패·실행 중 detach를 검사했다. CUDA 스트림에 지연 콜백을 넣고 예외 뒤 drain을 확인했다. 공개 Scene API로 치명 오류를 관측한 뒤 `rgl_cleanup()`이 실패·실행 중·idle graph를 모두 분리하고 제출된 CUDA 작업을 마치는지도 검사했다. C API smoke는 ON/OFF 각각 20회에 걸쳐 10개 그래프를 실행하고 결과 바이트와 제출 직후 파괴·cleanup을 확인했다. 기존 Editor 바이너리를 격리 복사해 Scene·센서 모드·Divergence 포함 27개 기능 회귀를 실행했다. [내부 시험](../../../../Artifacts/DivergenceRuntime/native-worker-20261115-03/worker-test.log) · [C API ON](../../../../Artifacts/DivergenceRuntime/native-worker-20261115-03/smoke-on.log) · [C API OFF](../../../../Artifacts/DivergenceRuntime/native-worker-20261115-03/smoke-off.log)

고정 4센서와 이동 10센서 결과는 실행 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/NATIVE_GRAPH_WORKER_2026-11-15.md`)에 기록한다.

## 커밋 확정 근거

원본 출력, Native 오류·수명, UE 기능 및 두 10센서 비교의 회계를 검증했다. 실험 옵션의 단계 판정은 `[측정]`이며 진행 파일과 증거를 연결했다. 배치 평균 60 ms·관측 최대 약 80 ms 목표는 미달했다. [단계 진행 상태](../progress.json) · [추적 OFF 결과](../../../../Artifacts/DivergenceRuntime/native-worker-20261115-03/summary-plain.json)
