# DVG-BUFFER-REUSE · 통합 캡처 버퍼의 단계별 재사용

## 핵심 개념과 설계

스냅샷 문자열 복사와 중복 native 입력을 생략하고 교차 버퍼·그래프는 같은 캡처, 후보 면은 병렬 작업 묶음, 센서별 발행 버퍼는 World 안에서 재사용한다. 선택 정책은 유지하고 첫 두 후보 인덱스는 그룹 안에 보관한다. 각 변경은 한 비트로 독립 선택한다. 비교 보고서 ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/BUFFER_REUSE_CROSS_2026-11-22.md`)

## 트러블슈팅

World 재생성 때 ROS 장면 시각이 달라지므로 각 World의 timestamp를 capture sequence에 연결하고 같은 센서·번호의 원본 바이트 해시를 비교했다. 개별 변경과 전체 조합은 각각 같은 바이너리의 기준과 비교했고, 리턴 선택기 변경과 저장 공간 변경을 분리했다. host 경과 시간은 allocator 이벤트 시간과 구분한다.

## 자동화 테스트 결과

Editor·Game 빌드, 4센서 기하 고정·변형 장면의 기준과 전체 조합, 오류·종료 7개와 통합 회귀를 통과했다. 고정 StreetCanyon에서 7개 조건 각각 148개 원본 메시지 해시가 기준과 일치했다. 10센서 새 World 27회에서 완료 배치의 원본 10토픽과 실제 통합 제출을 검사했다. [실행 원장](../../../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01/summary.json)

## 커밋 확정 근거

인접 기준과 전체 조합 3쌍의 전체 평균은 77.93→76.78ms, p95는 90.15→89.06ms였다. 모든 비교를 마친 실험 옵션으로 기록하고 전역 기본값은 0으로 둔다. [전체 조합 재집계](../../../../Artifacts/DivergenceRuntime/buffer-reuse-20261122-01/paired-final.json)
