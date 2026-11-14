# Query 저장 공간 110/238 교차 측정 근거

2026-11-14. StreetCanyon 이동 10센서×1,224 ray, FIRST, Noise OFF, 빔 전각 0.15°/0.15°, 보조 한도 57, 매 실행 새 Editor·새 World. UE 5.8 Win64 Development, Ryzen 7 8845HS, RTX 4070 Laptop GPU 드라이버 596.36, RGL 0.21.0, ROS 2 Jazzy, NullRHI. 예열 10초 및 계측 30초, 목표 10 Hz. 원뿔 경로의 양쪽 마스크에서 자체 최적화 `all`을 사용했다.

- [출력 일치](output-parity.json). 마스크별 회귀, 양 경로의 실제 RGL fixture, 고정 4센서 선택 리턴과 ROS 2 데이터 해시.
- [최초 12실행](performance-original.json). 원래 교차 순서와 CPU 부하가 오른 실행을 포함한 결과.
- [재검증 집계](performance-rechecked.json). EllipticalCone 세 번째 쌍을 같은 110→238 순서로 재측정한 결과를 반영했다. 나머지 다섯 쌍은 최초 집계와 같다.

개별 원본은 `Artifacts/DivergenceRuntime/dvg-storage-cross-20261114-01-*`에 있다. 재현 명령과 성능 판정은 [단계 기록](../../PhysicalModels/divergence/stage-records/DVG-MESH-STORAGE-01.md)을 확인한다.

[실행 출처와 시작 유휴 검사](provenance.json)에 Editor 모듈·native DLL·맵·소스 해시와 14개 개별 실행의 유휴 결과를 보존했다. HEAD는 실행 당시의 기준 커밋이며 실제 측정 빌드에는 작업 트리의 소스가 포함됐다.
