# RGL 58표본과 EllipticalCone의 FIRST·LAST 표면 검출

**[검증·측정] 고정 광선 사이의 얇은 표적을 RGL Native가 놓치고 EllipticalCone이 잡는 경우를 실제 교차에서 확인했다. 반대 결과도 확인했다.** 넓어진 빔에서 같은 표적을 놓칠 수 있다는 가설은 이 시험 조건에서 성립한다. 현재 EllipticalCone을 전반적으로 더 정확한 리턴 검출기로 채택할 근거는 부족하다. 운영 경로와 통합 제출은 유지하고 다음 작업은 표면 선택 정확도를 우선한다.

## 한 빔에서 무엇을 선택하는가

- **RGL Native 0.21.0**은 원래 한 광선에 중심 1개와 동심 링 3개 × 19개의 방향을 쓴다. 세 링은 같은 센서 채널의 빔 내부 표본이다. 각 링의 각도 반경은 반각의 1, 2/3, 1/3이고, 방위각은 같은 위상에서 약 18.95° 간격이다. 각 방향에서 처음 만나는 표면을 실제 추적한다. GPU가 유효 교차 중 최소 거리를 FIRST, 최대 거리를 LAST, 최대 강도를 STRONGEST로 선택한다. LAST로도 불투명 표면 뒤를 같은 직선으로 관통해 볼 수 없다. [고정 커밋의 표본 수](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/gpu/MultiReturn.hpp#L19) · [표본 방향과 OptiX 추적](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/gpu/optixPrograms.cu#L46) · [리턴 선택](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/gpu/nodeKernels.cu#L341)
- **EllipticalCone**은 중심 교차가 알려 준 엔티티의 메시에서 타원 원뿔과 겹치는 삼각형을 탐색한다. FIRST/LAST에 유리한 지점을 조준해 보조 광선을 보내고, RGL이 실제로 회수한 교차 중에서 최종 리턴을 고른다. 중심 miss이면 조준을 시작할 메시가 없다. 조준 광선이 다른 엔티티에 맞을 수 있지만, 그 엔티티를 직접 탐색하지는 않는다. [조준점 생성](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergence/MeshGuided/RGLMeshGuided.cpp) · [실제 교차와 선택](../../Plugins/RGLUnreal/Source/RGLUnreal/Private/RGLDivergenceRuntime.cpp)
- **출력 좌표의 의미가 다르다.** Native는 선택한 표본의 거리와 엔티티를 반환하면서 XYZ는 그 거리를 중심축에 투영한다. EllipticalCone은 선택한 보조 광선의 실제 교차점도 제공한다. 따라서 이 시험은 가시 표면과 거리로 리턴을 비교했다. Native 출력 XYZ만 보고 얇은 표적을 놓쳤다고 판정하면 중심축 투영을 검출 실패로 오인할 수 있다. [Native XYZ 저장식](https://github.com/RobotecAI/RobotecGPULidar/blob/d615cd52fcf34bbe14a300375296d55fc9455c1e/src/gpu/nodeKernels.cu#L103)

## 2 mm 표적을 표본 위와 사이에 놓은 결과

실행 ID는 `cone-accuracy-20261121-01`이다. 시험 전용 복사본에서 테스트 배치만 확장했다. 운영 모듈은 복원 소스를 쓰고 동일한 고정 RGL DLL을 로드했다. UE 5.8.4·RTX 4070 Laptop에서 Noise OFF, 정지 장면, 공통 마스크 238, Cone all, 보조 상한 57, LAST 단일 순회를 사용했다. 운영 10센서에서 측정한 Noise ON 결과와 구분한다. [시험 소스와 해시](../../Artifacts/DivergenceRuntime/cone-accuracy-20261121-01/fixture-manifest.json) · [배치 정의](../../Artifacts/DivergenceRuntime/cone-accuracy-20261121-01/SamplingGap.inl) · [Unreal 시험 결과](../../Artifacts/DivergenceRuntime/cone-accuracy-20261121-01/automation/index.json)

표적은 폭·높이 2 mm인 정사각형이다. FIRST는 10 m 표적과 12 m 배경, LAST는 중심 방향 10 m 전경과 옆으로 보이는 12 m 표적을 사용했다. 0.5° 빔 기준으로 안쪽 링의 한 표본, 두 링 사이, 같은 링의 두 방위각 표본 사이에 표적을 배치했다. **장면을 고정하고** 수평·수직 전각만 0.5°에서 1.0°로 바꿨다. 10 m에서 빔 반경은 약 43.6→87.3 mm, 인접 링의 반경 차는 약 14.5→29.1 mm가 된다.

기준값은 실제로 보이는 표적 사각형의 최근점 또는 최원점까지의 해석적 거리다. 빔 안 31,417방향의 독립 RGL 교차가 모든 조건에서 같은 표면을 찾았고, 해석값과의 최대 거리 차이는 0.003 mm 이하였다. Native 고정 방향과 사각형의 교차도 별도로 계산해 30조건 모두에서 실제 API의 hit/miss 및 선택 거리(1 mm 이내)와 대조했다. 표면과 해석값 1 mm 이내 거리를 모두 충족한 경우를 아래에 집계했다. 같은 엔티티의 앞·뒤 표면은 약 2 m 떨어져 있어 깊이로 구별되며, Cone의 선택은 실제 교차 X로도 확인했다. [원시 CSV](../../Artifacts/DivergenceRuntime/cone-accuracy-20261121-01/raw/gap.csv) · [독립 계산·판정 코드](../../Artifacts/DivergenceRuntime/cone-accuracy-20261121-01/Analyze.py)

| 표적 배치 | 리턴 | 조건 수 | RGL Native | EllipticalCone |
| --- | --- | ---: | ---: | ---: |
| 같은 엔티티에 앞·뒤 표면 | FIRST | 6 | 1/6 | 4/6 |
| 같은 엔티티에 앞·뒤 표면 | LAST | 6 | 1/6 | 2/6 |
| 서로 다른 엔티티에 앞·뒤 표면 | FIRST | 6 | 1/6 | 0/6 |
| 서로 다른 엔티티에 앞·뒤 표면 | LAST | 6 | 1/6 | 0/6 |
| 중심 광선이 놓치는 단독 표적 | FIRST | 6 | 1/6 | 0/6 |

- **빔 폭만 바꾼 사례.** 같은 엔티티의 안쪽 링 위치에서 0.5°일 때 두 방식 모두 약 10 m의 FIRST 표적을 찾았다. 1.0°로 넓히자 Native는 12 m 배경을 반환했고 Cone은 계속 10 m 표적을 반환했다.
- **방위각 표본 사이.** 같은 엔티티에서 Cone은 두 빔 폭 모두 FIRST 10 m와 LAST 12 m를 맞혔다. Native는 네 조건 모두 반대 깊이를 골랐다. 고정 패턴의 공백을 메시 조준으로 극복한 직접 사례다.
- **반례.** 같은 엔티티의 두 링 사이에 둔 위치에서는 두 방식 모두 FIRST와 LAST 표적을 놓쳤다. 단독 표적이 0.5°의 안쪽 링 표본 위에 있을 때는 Native가 맞혔고, Cone은 중심 miss로 보조 광선 0개를 제출했다. 표적을 별도 엔티티로 분리한 12조건에서도 Cone은 올바른 표면을 반환하지 못했다.

짝별로는 Cone만 성공 5조건, Native만 성공 4조건, 둘 다 성공 1조건, 둘 다 실패 20조건이다. 이 수는 공백과 반례를 의도적으로 배치한 고정 기하의 결과다. 임의 장면의 검출률이나 빔을 넓힐 때의 평균 누락 확률은 여기서 추정할 수 없다. [조건별 결과](../../Artifacts/DivergenceRuntime/cone-accuracy-20261121-01/accuracy.json)

## 경사면과 부분 가림에서의 교차 확인

같은 실행에서 기존 경사면·부분 가림 시험도 다시 수행했다. 전각 H/V 0.6°/0.2°와 0.2°/0.6°, 정책 FIRST/LAST, 보조 상한 57의 12조건이다. Native는 FIRST 6/6·LAST 6/6, Cone은 FIRST 6/6·LAST 4/6에서 고밀도 기준과 같은 표면을 골랐다. 경사면 FIRST 두 방향에서 Native 거리 오차는 각각 0.999 mm와 0.341 mm였고 Cone은 기록 정밀도에서 기준과 일치했다. 반면 수평각 0.2°의 부분 가림 LAST에서는 같은 엔티티·별도 엔티티 모두 Cone이 보이는 12 m 후면을 놓쳐 약 2 m의 거리 오차가 났다. [기하별 원시 출력](../../Artifacts/DivergenceRuntime/cone-accuracy-20261121-01/raw/quality.csv)

## 후속 정확도 판정 순서

1. **표면 정답을 먼저 고정한다.** Noise OFF·원 광선·센서 원점·장면을 일치시키고, Native와 Cone을 각각 독립적인 가시 표면 정답에 대조한다. FIRST와 LAST를 따로 보고, 표면 선택 성공률·무리턴·틀린 표면의 깊이 차·정답 표면에서의 거리 오차를 분리한다.
2. **같은 엔티티 안에서 놓친 경우부터 분해한다.** 후보 삼각형 포함 여부, 예측 조준점, 실제 보조 방향과 첫 교차, 최종 선택을 같은 원 광선 ID로 연결한다. 이번 결과만으로 링 사이 실패의 원인을 삼각형 기각·경계 조준·가림 중 하나로 확정할 수 없다. 중심 miss와 별도 엔티티 탐색 제외는 별도 실패 유형으로 기록한다.
3. **검출 경향을 일반화할 표본을 확보한다.** 표적 크기·거리·빔 폭·방위 위상·부분 가림 비율을 독립적으로 바꾸고 미리 정한 위치와 보류한 위치에서 각각 비교한다. 동일 방향의 실제 표면 XYZ와 반환 거리의 중심축 투영 XYZ는 따로 평가한다. STRONGEST와 복수 리턴은 그 정책에 맞는 강도·슬롯 정답을 갖춘 뒤 별도 판정한다.

10 Hz 운용을 성능 기준선으로 두고 정확도 검증을 우선한다. 이번 기록은 평균 60 ms·관측 최대 약 80 ms 달성이나 하드웨어의 추가 최적화 불가능성을 입증하지 않는다. [복원 경로의 10센서 성능](ELLIPTICAL_CONE_ROLLBACK_REPRO_2026-11-21.md)
