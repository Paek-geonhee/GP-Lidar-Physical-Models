# N-AR-PREFETCH-01 Angular-ray 선계산 캐시

- 모듈 noise, main / C:/Users/user/Desktop/GP, 2026-11-08. 상태 [측정].

## 핵심 개념과 설계

[Noise01](../01_noise_research-plan.md)·[Noise02](../02_noise_core-concepts.md)·[공통 계약](../../../SENSOR_MODEL_IMPLEMENTATION_PLAN.md)을 따른다. 현재 발행과 다음 local noisy pose 계산을 겹친다. Request·Accept·Drop·Finish를 선점하지 않고 현재 pose/실제 capture 키가 일치할 때만 한 번 소비한다. 미완료·불일치는 원래 Build로 fallback한다. 신규 FRGLAngularRayPrefetchCache는 값 전용이고 UObject/native 호출을 하지 않는다. Task 하나와 준비 batch 하나로 한정한다. 원래 Gaussian 계산·hash key·좌표 변환·depth1 DropNewest는 유지한다.

## 트러블슈팅

첫 Editor 빌드의 Sigma shadow를 수정했고 editor-02/Game 빌드가 통과했다. Source는 A/B 두 세트 사이에 변경하지 않았다. 두 세트 모두 OFF의 시스템 GPU 사용률이 높아 전체 성능 효과의 독립 판정에는 한계가 있다. 기존 Noise viewer의 main/과거 scope 오류는 작업 전 진단으로 보존하고 본 stage에서 임의로 고치지 않았다.

## 자동화 테스트 결과

실행 noise-prefetch-contract-20261108-01의26/26에 새 Contract·Invalidation·Runtime이 포함됐다. 11,016 world ray pose 및 injected angle bit exact, invalidation·이동pose·확정 busy-drop·번호+2·Request/Drop 횟수·fallback·toggle/teardown을 검사했다. 4센서 원본 ROS 게이트와10센서 Noise ON 새World 각3회 A/B를 두 세트 수집했다. 각 실행의 원본 수신·시간 회계·시작 유휴는 통과했다. 중첩 task 관측은01에서890개,02에서751개이며 해당 정상 완료 batch 전체에서 양의 발행 중첩을 확인했다. 상세 수치·환경·실행명령·raw는 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/ANGULAR_NOISE_PREFETCH_2026-11-08.md`)에 있다.

## 커밋 확정 근거

기능과 local 준비 감소는 확인했으나 전체 지연 차이를 순수 cache 효과로 확정하지 않는다. 기본 OFF·명시적 opt-in이며 전체 Noise/발산 stage나 모든 실세계 센서 검증 완료가 아니다. 커밋과 기존 사용자 변경의 staging은 수행하지 않았다. 전체 progress 뷰어의 기존 오류도 별도 기록으로 남긴다.
