# Noise 진척도 도구

진척 자료는 상위 폴더의 progress.json에 있습니다. 이 도구는 표준 라이브러리만 사용하며 네트워크, Unreal, ROS, CUDA/GPU를 실행하지 않습니다.

명령은 C:/Users/user/Desktop/GP-noise/Docs/PhysicalModels/noise 폴더에서 실행하세요. 기본 입력은 현재 shell 위치가 아니라 tools/progress_visualizer.py의 위치에서 progress.json을 찾습니다.

## 명령

- python -B tools/progress_visualizer.py --check
- python -B tools/progress_visualizer.py --self-test
- python -B -m unittest tools.test_progress_visualizer -v
- python -B tools/progress_visualizer.py --output tools/noise-progress.html

progress.json의 worktree/branch는 작성 당시 source provenance로 보존합니다. 실행 중인 checkout의 Git branch와 policy role은 별도로 읽어 표시하므로, main checkout은 병합된 Noise 자료를 볼 수 있고 타 모듈 role은 거부합니다. evidence 경로와 --output containment는 항상 실행 중인 tools/progress_visualizer.py의 실제 checkout root를 기준으로 계산합니다.
--check는 schema, branch/policy, 단계 의존성 순환, 상태와 근거 경로를 검사합니다. 근거 누락은 미확인 경고입니다. [검증]/[측정]을 기록하려면 실행된 시험과 적절한 physical_model/integration/measurement 증거, run ID와 raw path가 있어야 합니다. --self-test와 단위 시험은 가짜 데이터만 사용하며 실제 모듈 진척을 변경하지 않습니다.

--output의 상대 경로는 Noise 모듈 폴더를 기준으로 합니다. 절대 경로도 Noise 모듈 폴더 안에 있어야 합니다. 생성 HTML에는 SVG 의존성 그림, 설계 상태, 각 시험의 not_run/passed/failed/blocked, 차단 사유, 환경·명령·판정 기준, 근거와 남은 작업이 표시됩니다.

기존 raw 실험 자료를 덮어쓰지 마세요. 도구 자체의 검사 통과는 물리 모델 시험 통과가 아닙니다.
