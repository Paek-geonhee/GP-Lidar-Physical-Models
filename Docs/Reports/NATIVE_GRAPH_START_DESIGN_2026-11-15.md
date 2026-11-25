# Native 그래프 시작 비용 개선 인계 [계획]

작성 2026-11-15. 이 문서는 구현·실험 지시서이며 새 코드나 검증 결과가 아니다. 범위는 발행 실행 재사용과 별도 요청 컨텍스트 전송 실험이다. 물리 모델의 계산·출력 계약, DropNewest depth 1과 배포 DLL은 변경하지 않는다.

## 근거와 현재 경계

- [시작 지연 보고서](DivergenceNativeScheduling_2026-11-15/README.md), [집계](DivergenceNativeScheduling_2026-11-15/summary.json), [직전 서비스 진단](DivergenceNativeService_2026-11-15/README.md). 866 배치·8,660 발행 그래프에서 제출 반환→첫 노드 평균 10.950/p95 19.314/최대 31.517 ms. 보조 첫 CUDA 커널 평균 15.437 ms, 요청 복사 호출 8.209 ms, 실제 440 B H2D 0.0056 ms. 준비→CPU 실행 대기는 관측하지 못했고 이 경과를 OS 스케줄러 시간으로 단정하지 않는다. 계측 ON/OFF 오버헤드 미측정이다.
- 실제 [통합 코드](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLUnifiedLidarSubsystem.cpp)는 `PublisherGraphs[SensorId]`의 input→format→publisher→선택적 yield를 캐시하고 매 capture 입력을 갱신한다. 기존 배치 발행은 준비 후 여러 graph를 제출하고 **제출에 성공한 것 전부** 완료 대기한 뒤 포인트와 native lock을 놓는다. direct-wait와 XYZ Yield는 서로 다른 graph 구조다. 구조 변경은 drain 후 재생성한다. topic/frame/QoS 및 입력 내용 변경 시 캐시 무효화 조건도 다음 구현에서 확인한다. 캐시 존재는 실행 스레드 재사용을 의미하지 않는다.
- 외부 checkout의 `src/graph/GraphRunCtx.cpp/.hpp`: 연결 성분에 context·비차단 CUDA stream을 부착하고 실행 순서를 캐시한다. `executeAsync`는 직전 실행의 `synchronize`, 호출자 스레드 validation, 실행별 상태 초기화 후 매번 `std::thread`를 만든다. graph 연결 변경은 detach/synchronize 후 context를 없앤다. `synchronizeNodeCPU`는 해당 노드의 enqueue CPU 완료 또는 예외만 기다린다. `Node::synchronize`는 이어 해당 노드 CUDA event를 기다린다. 전체 `synchronize`는 순서대로 노드 CPU 완료, graph stream 완료, thread join을 수행한다. `synchronizeAll`은 Scene time/entity 변경의 경계다. Node event·graph stream·CPU 노드 완료는 서로 다른 펜스다.
- `CompactByFieldPointsNode.cpp`는 `isThisThreadGraphThread()`로 enqueue 안과 외부 field 조회를 구별한다. 워커가 살아 있다는 사실을 실행 중이라는 판정으로 대체하면 안 된다. 호출자 직렬화와 `instances`의 기존 가정을 변경 없이 보존하고 재진입·동시 API 사용은 별도 검증한다.
- 통합 subsystem은 등록 변경·모드 변경·종료에서 pending scan을 기다린다. 센서 `StopSensor`/`EndPlay`는 pending 작업과 unregister를 정리하고 Scene subsystem은 센서를 중지한 뒤 공통 native mutex 아래 정리한다. 이 순서와 process-global Scene의 `synchronizeAll`을 독립·통합 모두 유지한다. GT의 UObject/설정 snapshot과 worker의 값 소유 계약은 [구현 계획](../SENSOR_MODEL_IMPLEMENTATION_PLAN.md), [Noise 01](../PhysicalModels/noise/01_noise_research-plan.md)·[02](../PhysicalModels/noise/02_noise_core-concepts.md), [Divergence 01](../PhysicalModels/divergence/01_divergence_research-plan.md)·[02](../PhysicalModels/divergence/02_divergence_core-concepts.md)를 따른다.

## A. 발행 실행 재사용: 우선 실험 [계획]

**선택안:** opt-in 진단 빌드에서 캐시된 `GraphRunCtx`당 상주 워커 하나를 지연 생성하고, graph당 미완료 run을 최대 하나로 제한한다. 기존 10개 발행 graph가 동시에 진행할 수 있어 큐 하나가 전체 발행을 직렬화하지 않는다. 이 방식은 원칙적으로 다른 graph에도 적용되므로 발행 전용이라는 주장을 하지 않는다. graph 수·상주 스레드·메모리·시작/종료 비용을 기록하고 센서 수 확장 시 상한을 평가한다. 선택적 publisher 전용 적용은 native에 명시적 graph 분류/옵션 전달이 필요하므로 별도 설계다. 기존 경로와 재사용 경로는 동일 바이너리의 시작 시 고정 opt-in으로 비교하고 기존 경로를 기본값으로 둔다.

1. `executeAsync`: 이전 run의 CPU/GPU drain 및 예외 수습을 완료한 후 기존과 같은 호출자 validation을 수행한다. 실패 시 새 run을 게시하지 않는다. 새로운 generation의 node 상태와 예외 저장소를 초기화하고 mutex/CV 아래 단일 작업을 게시한 뒤 반환한다. 준비된 worker는 조건변수로 깨어 해당 generation만 처리한다. 호출자와 worker 사이에 게시/완료의 happens-before를 보장한다. 그래프 자체와 입력의 변경은 기존 동기화 경계 밖에서 허용하지 않는다.
2. worker는 현재 graph/generation을 실행 중일 때만 graph-thread identity를 제공한다. 각 노드의 `enqueueExec()` 이후 상태를 release로 게시·notify하고 대기자는 acquire로 확인한다. 첫 실패 시 미시작 노드 **모두**에 해당 run의 예외를 게시·notify하여 특정 노드 대기가 영원히 멈추지 않도록 한다. 이미 enqueue된 노드의 기존 의미를 보존한다. 이전 실행의 상태/예외를 새 실행에 섞지 않는다.
3. `synchronizeNodeCPU`는 여전히 지정 노드까지의 CPU enqueue 및 해당 예외만 기다린다. 노드 이벤트 대기와 전체 stream fence는 생략하지 않는다. `synchronize`는 예외가 있어도 전체 worker 작업 종료 및 이미 제출된 GPU 작업 drain을 시도하고, 정리 완료 후 최초 오류를 호출자에게 반환한다. CUDA 오류/poison 상태는 별도 기록하고 안전한 재사용이 입증되지 않으면 해당 context를 실패 상태로 둔다. 현 코드는 노드 예외가 `synchronize` 중 재던지면 뒤의 stream sync/join에 도달하지 못할 수 있으므로 이 경로를 별도 회귀로 확인한다. 기존 공개 API의 오류 변환과 후속 호출 동작을 유지하도록 정한다.
4. detach/destroy는 신규 제출을 막고 활성 generation을 끝까지 drain한 다음 worker에 종료를 통지·join하고 node detach, stream 및 context 해제한다. idle worker를 join 대상으로 남기지 않는다. GPU 작업 중에도 `synchronizeAll`이 CPU enqueue 완료와 GPU 완료를 보장해야 하며 공통 lock을 잡은 호출자가 기다리는 동안 worker가 그 lock 또는 Game Thread를 요구하지 않도록 한다. DLL/프로세스 종료와 반복 World 생성에서도 worker 누출·자기 join·deadlock이 없어야 한다. CUDA device/context는 기존 스레드와 동등하게 명시적으로 설정하거나 동일성이 확인되어야 한다.

대안은 process-wide **제한된 풀**이다. thread 수를 제한하지만 각 graph 단일 실행, task별 identity/예외, 공정성 및 종료를 명시해야 한다. 특히 10개 발행이 준비된 상황에서 pool 크기 부족이나 동기화 중 재진입이 큐 대기/교착을 만들 수 있으므로 pool 크기와 큐 대기 시간을 계측하고 별도 A/B로 판단한다. 매 실행 스레드 방식은 rollback/기준선이다. worker spin, 우선순위 조정, 관리자 권한이나 kernel ETW는 선행 조건으로 하지 않는다.

## B. Raytrace 요청 컨텍스트 비동기 전송: 독립 실험 [계획]

`RaytraceNode.cpp`의 `requestCtxHst`는 pinned, `requestCtxDev`는 graph `arrayMgr`의 DeviceAsyncArray다(`NodesCore.hpp`). 현재 `copyFrom`은 resize/타입 확인 후 `IAnyArray.hpp`에서 source가 stream-bound면 source fence, 대상 stream에 H2D enqueue 후 대상 stream fence를 수행한다. 관측된 지연은 실제 전송 전이 대부분이나 정확한 원인은 확정되지 않았다.

별도 기본 OFF 옵션에서 이 **한 호출만** 교체한다. destination을 충분한 크기로 준비하고 두 배열의 타입·크기·device 포인터 및 실제 graph stream 동일성을 확인한 후 `cudaMemcpyAsync(..., cudaMemcpyHostToDevice, graphStream)`와 `optixLaunch(..., graphStream, ...)`, 후속 reduction을 이 순서로 넣는다. 이 경우 같은 스트림 선행 작업→H2D→OptiX→reduction 순서는 유지되지만 선행 GPU 작업이 없어지지는 않는다. 다른 `copyFrom`, 타 stream 종속성, Scene AS/SBT 준비는 변경하지 않는다. 다른 stream의 producer가 있다면 선행 event와 `cudaStreamWaitEvent`로 연결하거나 최적화 경로를 거부한다. 포인터 획득/resize가 별도 동기화나 stream 변경을 유발하는지 구현 전에 확인한다.

단일 pinned slot은 **H2D 완료 전에는 CPU가 다시 쓰거나 resize/free할 수 없다**. 정상 재실행은 직전 전체 graph stream 동기화 후 덮어쓰므로 안전해야 한다. 이 조건을 오류·부분 enqueue·graph 재구성 경로에도 강제하고, 필요하면 H2D 직후 기록한 event를 별도로 대기해 slot 소유권을 회수한다. OptiX가 참조하는 device context와 그 내부 포인터 대상은 해당 GPU 작업 및 graph drain까지 유지한다. copy enqueue 직후·event 기록·OptiX 제출·비동기 CUDA 실패 각각에서 제출된 작업을 drain하고 오류를 호출자에게 전파한 다음에만 버퍼를 해제한다. event 생성/기록이 실패했으면 stream drain 등 안전한 대체 경로를 사용한다. detach, Scene 종료 및 graph 동기화 후 해제 순서를 테스트한다. 일반 공용 배열 동작은 바꾸지 않는다.

## 파일과 구현 순서 [계획]

1. 독립적인 A: 외부 RGL `src/graph/GraphRunCtx.cpp/.hpp` 및 native graph 실행/오류/동시성 테스트. 옵션 선택에 필요한 최소 native 설정·테스트 빌드 코드. GP 통합 subsystem은 우선 변경하지 않고 수명·회귀 관찰 지점으로 사용한다. 외부 checkout은 GP workspace 밖이므로 실제 편집·빌드 산출물 배치는 후속 작업에서 권한과 격리 경로를 확인한다.
2. 독립적인 B: `src/graph/RaytraceNode.cpp`, 필요 시 `src/graph/NodesCore.hpp`와 요청 전송 전용 native 테스트·옵션. `IAnyArray.hpp`는 계약 조사 대상이며 일괄 수정하지 않는다. A는 OFF인 기준에서 B를 먼저 비교한다. A/B 개별 판정 후에만 조합을 별도 확인한다.
3. GP 쪽 테스트/harness 변경이 필요한 경우 관련 `Private/Tests`, 실행 스크립트와 실행별 기록을 사용한다. 구현 source/test 커밋은 해당 stage 및 progress, stage-record와 모든 관련 테스트 통과가 선행되어야 한다. 계약/완료 조건이 바뀌면 관련 문서를 같은 변경에 갱신한다. 외부 native 소스 commit·dirty diff·빌드 옵션·DLL SHA-256·의존성 버전 및 GP commit/dirty diff를 manifest에 기록한다. 운영 DLL은 채택 전 교체하지 않는다.

조사 당시 외부 파일 SHA-256: `GraphRunCtx.cpp` E038DE1E87BD69317B098FE60A493FAEFDF852479D860DCB8ACE8CF820DEA6F5, `.hpp` 7216881242CAAAFA98CEBBD333E4517D010D115BD6DA5C3475A9B9C6B9F9CED8, `RaytraceNode.cpp` 39A9ADD50279FB47E2EFB606A7ABADA147B8A7754F42593A85E6B5615CCAD7DA, `IAnyArray.hpp` 1C78DF8315C52F32806A0A15CF4C7CD8074A116AC3F53A29FFE120A8D13986ED. 외부 checkout의 Git 메타데이터 접근은 권한 오류로 commit/dirty 상태를 확인하지 못했다. 보고서의 계측 DLL provenance와 이 파일이 동일 빌드라고 가정하지 않는다.

## 검증 순서와 판정 [계획]

1. 각 변경을 따로 native 단위 검증한다: 반복 run, 같은 graph 중복 제출, 서로 다른 graph 동시 실행, 노드 전/중/후 예외와 CUDA 오류 주입, 대기자 깨움, 재시도/실패 상태, graph 변경·파괴, Scene 변경/종료, 반복 생성·종료, worker 수와 GPU 메모리 누출. B는 지연된 선행 GPU 작업, H2D 중 조기 재실행/해제, 실패 후 drain, stream 일치와 event 오류를 추가한다. 관련 Editor 빌드·`RGL.*` 기능 회귀 및 영향 시 Game 빌드를 실행한다.
2. 각 변경의 성능 시험 전 고정 4센서 A/B/C/Off: 고정 seed·pose·capture 대응으로 원본 PointCloud2의 fields/layout, point count, frame/topic/QoS, payload 바이트와 선택 리턴/sample/ray ID·LAST 동률을 비교한다. timestamp는 독립 실행에서 동일 바이트를 가정하지 않고 capture 관계·단조성·topic 간 일치로 별도 검사한다. zero/기존/native/CPU 경로와 독립·통합 경로, DropNewest·sequence 보존, 중간 제출 실패 시 성공 제출분 모두 drain, 센서 해제·모드 변경·World/Scene 종료를 검증한다. 기대 수신 수·누락·불일치 원본을 기록하며 실패 시 10센서 성능 판정을 중지한다.
3. [공통 시각화 규약](../PARALLEL_DEVELOPMENT_CONVENTION.md#10-물리-특성-시각화-검증-규약)과 [프로토콜 §3.5](../EXPERIMENT_PROTOCOL.md#35-공통-시각화-검증-4센서에서-10센서로-확대-계획-규약-확정-실행별-검증-필요)에 따른 실제 PIE NullRHI의 개별 RGL·통합 RGL·통합 전처리 4센서 기능/원본 수신/live RViz를 선행하고 이후 10센서로 확대한다. checker 준비→원본 전체 topic 통과→RViz 직접 수신 및 캡처 순서와 실행별 raw/manifest/media QA를 지킨다. 재발행·원본 수정 금지. 이 gate와 고정 출력 일치 및 성능 판정은 별개다.
4. A와 B를 각각 별도 비교한다. 각 비교에서 기준 3회와 후보 3회를 새 Editor·새 World로 `기준→후보, 후보→기준, 기준→후보` 순서로 교차한다. 각 쌍에 seed 104729, 130363, 155921을 각각 대응시키며 동일 StreetCanyon 이동·10센서×1,224 원 ray·10 Hz·10초 예열·30초 측정·A/B/C/Off 3/3/3/1·H/V 전각 0.5°·보조 상한 57·EllipticalCone all(7)·마스크 238·LAST 단일 순회·CPU Noise 3종 ON·선계산 OFF·XYZ Yield를 고정한다. A와 B 동시 ON은 독립 결과 확보 후 추가 실험이다. 유휴 조건·HW/SW·씬 재현·조건과 순서·World ID·빌드 해시·모든 실행 ID 및 원시 데이터를 보존한다.
5. 제출→첫 Native 노드 평균/p95/최대와 배치별 가장 늦은 센서, 보조 제출→첫 CUDA 커널 및 H2D 시작/종료·OptiX 제출, CPU node 대기·GPU event 대기·stream fence 경과를 별도 기록한다. A는 worker 게시→진입·queue/활성 worker 수도 측정한다. B는 호스트 복사 호출 반환 감소와 실제 첫 커널/전체 완료 변화를 각각 판정하고 겹친 구간을 합산하지 않는다. 전체 요청→Native 발행 완료의 반복별 및 합산 평균·중앙값·p95·p99·최대, 완료/발급/busy-drop/오류·100 ms 초과, 원본 10토픽 수신과 capture 회계를 보존한다. subscriber 수신과 native 완료는 별개다. 목표 평균 60 ms·관측 최대 약 80 ms는 결과 기준이며 성공을 미리 가정하지 않는다.
6. 계측 ON/OFF를 같은 조건에서 별도로 교차 비교해 계측 영향도 기록한다. 원 자료·집계·trace 연결, 누락/외란·측정 중 시스템 부하 및 실패 회차를 보존한다. 새 실험을 이전 진단과 단순 차감하지 않는다. 재현 가능한 개선과 정확도·종료 gate가 모두 통과해야 채택을 제안한다. Ready→On-CPU 미계측은 그대로 한계로 둔다.
