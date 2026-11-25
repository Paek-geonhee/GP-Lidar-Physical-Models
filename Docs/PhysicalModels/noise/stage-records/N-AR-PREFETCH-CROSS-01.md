# N-AR-PREFETCH-CROSS-01 순서 교차 측정

- main / C:/Users/user/Desktop/GP, 2026-11-08. Noise, [측정].

## 핵심 개념과 설계

[01](../01_noise_research-plan.md)·[02](../02_noise_core-concepts.md)와실험프로토콜을근거로같은계산의cache0/1만바꿨다. 단일repeat index로seed0/1/2를같게맞추고ON→OFF/OFF→ON/ON→OFF,각조건새Editor·World·10초예열/30초측정을했다. 센서알고리즘·DropNewest·key는수정하지않았다.

## 트러블슈팅

시작GPU는한차례유휴에통과후다시상승했다. 사용자가GPU이슈를무시하라고지시해부하진단을허용했다. 실제6성능시작은모두유휴통과였고실패한기능게이트유휴는소급변경하지않았다. runtimeclock/전력/WindowsGPU엔진도기록했다. 전체진척뷰어의기존오류는별도기록이며구현통과로바꾸지않는다.

## 자동화 테스트 결과

Editor테스트하네스빌드·회귀26/26·4센서원본게이트·6개새World성능의원본ROS수신/시간회계가통과했다. 정확한순서·반복index·seed·바이너리/소스/DLL/map동일성과batch계산을검산했다. OFF/ON평균86.25/86.29ms,p95 95.21/97.70ms,최대110.93/141.53ms,≥100ms11/33,busy-drop25/40batch였다. paired평균차이95%구간은[-0.770,+0.875]ms로개선확인이아니다. 보고서와raw ([Git 보존](../../../MATERIAL_ARCHIVE.md) · `Docs/Reports/ANGULAR_NOISE_PREFETCH_CROSS_2026-11-08.md`).

## 커밋 확정 근거

측정수집·회계·조건검사는통과했지만성능개선판정은미충족이다. 기본cacheOFF를유지하며전체모듈완료로승격하지않는다. 커밋이나기존사용자변경staging은수행하지않았다. Game코드는변경하지않았고test-only editor하네스만확장했다.
