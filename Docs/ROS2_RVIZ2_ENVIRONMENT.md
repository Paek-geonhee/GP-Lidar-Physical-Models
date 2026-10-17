# ROS 2 및 RViz2 환경 구축

## 목적

Windows에서 실행되는 Unreal/RGL 프로세스가 `sensor_msgs/msg/PointCloud2`를 발행하고, 같은 Windows 호스트의 RViz2가 이를 구독하도록 구성한다.

초기 기준 구성은 다음과 같다.

```text
Unreal Engine 5.8
  -> RGLUnreal
  -> ROS 2-enabled RGL DLL (Jazzy overlay runtime)
  -> Fast DDS
  -> ROS 2 Jazzy Desktop / RViz2
```

WSL2는 초기 기준 경로로 사용하지 않는다. Windows Unreal 프로세스와 WSL2 사이에서 DDS discovery, multicast, 방화벽 및 그래픽 출력 문제를 추가로 다뤄야 하기 때문이다.

## 현재 환경 점검 결과

2026-09-26 설치 및 점검 기준:

- ROS 2 Jazzy Patch 6 Windows release archive를 `C:\pixi_ws\ros2-windows`에 설치했다.
- Pixi 0.81.0 환경은 `C:\pixi_ws\.pixi`에 구성된다.
- RViz2 실행 파일과 Qt 런타임 로딩을 확인했다.
- Fast DDS talker와 별도 subscriber 사이의 `/chatter` 수신을 확인했다.
- Visual Studio 2022와 Visual Studio 2026이 설치되어 있다.
- Visual Studio 2019는 확인되지 않았다.
- CUDA 12.8, 13.2, 13.4가 설치되어 있다.
- 현재 셸의 `CUDA_PATH`는 13.4지만 프로젝트 기준 버전은 12.8이다.
- 플러그인에 반영된 RGL 빌드는 `RGL_BUILD_ROS2_EXTENSION=ON`이다.
- RGL 소스는 `C:\Users\user\Dev\RobotecGPULidar`에 있다.
- 별도 `build-ros2-jazzy`에서 ROS 2 확장 포함 RGL DLL의 컴파일과 링크가 성공했다.
- standalone 런타임 수집 단계는 RGL의 Windows 스크립트가 OpenSSL 1.1 DLL 이름을 고정하여 실패한다. 따라서 현재 검증 구성은 Pixi/Jazzy overlay 런타임을 사용한다.

## Unreal 직접 실행용 런타임 bootstrap

프로젝트의 `Content/Python/init_unreal.py`가 에디터 초기화 직후 기존
`Scripts/Enter-ROS2Environment-Inner.cmd --print-env`를 실행한다. 배치 파일 내부에서
`local_setup.bat`, Pixi, CUDA, radar_msgs, domain 및 RMW 설정을 모두 완료한 후 전체
환경을 출력하고, Python이 그 값을 현재 Unreal 프로세스의 `os.environ`에 복사한다.
Windows DLL 검색에는 `os.add_dll_directory()`도 함께 적용한다.

이 구조에서는 배치 파일이 환경 설정의 단일 원본이며 Python이나 C++에 ROS 2 설치
경로를 중복 정의하지 않는다. 시스템 전역 환경은 변경하지 않는다.

RGL native DLL 로딩은 모듈 시작 시점이 아니라 PIE/Game에서 Scene 또는 센서가 처음
필요한 시점까지 지연된다. 따라서 Python startup hook이 환경을 적용한 다음 RGL과
ROS 2 종속 DLL이 로드된다.

RGL native runtime을 로드하지 못하면 `URGLSceneSubsystem`은 Scene 생성을 중단한다.
따라서 종속 DLL이 없는 환경에서도 delay-load 예외로 에디터가 종료되지 않고
`LogRGLRuntimeBootstrap`, `LogRGLUnreal`과 `LogRGLScene`에 진단을 남긴다.

예상 시작 로그:

```text
LogRGLRuntimeBootstrap: environment applied ... ROS_DOMAIN_ID=42 RMW_IMPLEMENTATION=rmw_fastrtps_cpp
RobotecGPULidar 0.21.0 loaded on demand ...
RGL scene initialized: ... failed=0
```

다음 명령으로 상태를 반복 점검한다.

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Check-ROS2Prerequisites.ps1
```

## 1. ROS 2 Jazzy Desktop 설치

RGL 0.21의 공식 지원 범위에 맞춰 ROS 2 Jazzy Windows binary archive를 사용한다. 2026년 Jazzy 패치 릴리스부터는 Windows 10 EOL 정책 때문에 새 Windows archive가 제공되지 않는다. 따라서 마지막으로 제공된 Windows Jazzy release archive의 정확한 tag와 SHA-256을 설치 기록에 고정해야 한다. 임의의 nightly나 최신 Lyrical archive로 대체하지 않는다.

고정 archive:

```text
tag: release-jazzy-20250820
file: ros2-jazzy-20250820-windows-release-amd64.zip
sha256: b2decbc86bdc6103fa839aba49dd320ad7a2e00657e97e8e2778ced0106a58c8
```

Jazzy Windows archive는 경로 재배치 문제가 있어 공식 설치 절차가 사용한 짧은 경로를 프로젝트 표준으로 채택한다.

```text
C:\pixi_ws
```

ROS 2 공식 Windows binary 설치 절차에 따라 Pixi와 Jazzy 브랜치의 `pixi.toml`을 사용한다.

```powershell
New-Item -ItemType Directory -Force C:\pixi_ws
Set-Location C:\pixi_ws
Invoke-WebRequest https://raw.githubusercontent.com/ros2/ros2/refs/heads/jazzy/pixi.toml -OutFile pixi.toml
pixi install
```

고정한 Jazzy Windows archive를 `C:\pixi_ws`에 풀어 설치가 끝나면 다음 파일이 있어야 한다. 현재 로컬 환경에는 설치가 완료됐다.

```text
C:\pixi_ws\ros2-windows\local_setup.bat
```

환경 확인 및 재진입:

```bat
cd /d C:\pixi_ws
pixi shell
call C:\pixi_ws\ros2-windows\local_setup.bat
set ROS_DOMAIN_ID=42
set RMW_IMPLEMENTATION=rmw_fastrtps_cpp
ros2 doctor --report
rviz2
```

ROS 2와 CUDA 12.8 환경을 함께 여는 프로젝트용 스크립트:

```bat
Scripts\Enter-ROS2Environment.cmd
```

이 스크립트는 시스템 환경변수를 영구 변경하지 않는다. 새로 열린 자식 `cmd`에만 적용한다.

## 2. ROS 2 자체 통신 검증

환경 스크립트를 두 번 실행하여 터미널 A와 B를 연다.

터미널 A:

```bat
ros2 run demo_nodes_cpp talker
```

터미널 B:

```bat
ros2 run demo_nodes_py listener
```

메시지가 연속 수신된 후 다음 단계로 진행한다. 이 단계가 실패하면 RGL이나 Unreal을 연결하지 않는다.

## 3. RGL ROS 2 standalone 빌드 준비

기존 `build` 디렉터리는 코어 전용 빌드이므로 보존한다. ROS 2 빌드는 `build-ros2-jazzy` 같은 별도 디렉터리를 사용한다.

RGL 공식 Windows 문서는 ROS 2 확장 빌드에 `x64 Native Tools Command Prompt for VS 2019`를 지정한다. 현재 시스템에는 VS2019가 확인되지 않았으므로 다음 중 하나를 검증해야 한다.

1. VS2019 C++ 도구를 추가로 설치하여 공식 절차를 그대로 사용한다.
2. 별도 시험 빌드에서 VS2022를 사용하고 ROS 2 Jazzy 및 Unreal 플러그인 로딩까지 검증한다. 현재 자동화 스크립트는 설치된 VS2022 개발자 환경을 사용하므로 이는 검증 경로이며, 성공 전까지 공식 지원 조합으로 간주하지 않는다.

공식 경로를 우선한다. Unreal 모듈과 RGL 사이에는 C API만 노출하고 C++ 런타임 소유 객체를 경계 밖으로 전달하지 않는다.

빌드 전에 환경 스크립트로 CUDA 12.8을 고정한다. RGL 저장소에서 실제 지원 옵션은 `python setup.py --help`로 확인한다.

```bat
cd /d C:\Users\user\Dev\RobotecGPULidar
python setup.py --help
python setup.py --install-ros2-deps
python setup.py --with-ros2-standalone --build-dir build-ros2-jazzy
```

프로젝트에는 동일 작업을 재현하는 스크립트를 제공한다.

```bat
Scripts\Prepare-RGLROS2.cmd
Scripts\Build-RGLROS2Standalone.cmd
```

두 번째 스크립트는 메모리 사용과 오류 추적을 위해 Ninja 병렬도를 `-j 1`로 제한한다.

사용 중인 `setup.py`가 `--build-dir`를 지원하지 않으면 기존 빌드 폴더를 삭제하지 말고 RGL 소스를 별도 작업 디렉터리에 복제하여 빌드한다.

## 4. RGL 산출물 검증

다음 항목을 한 세트로 취급한다.

- ROS 2 확장이 포함된 `RobotecGPULidar.dll`
- 같은 빌드에서 생성된 import library
- `rgl/api/extensions/ros2.h`
- `build-ros2-jazzy/lib/ros2_standalone` 아래의 모든 런타임 DLL

기존 코어 DLL과 새 헤더 또는 import library를 섞지 않는다. Windows에서는 standalone DLL들을 `RobotecGPULidar.dll`과 같은 디렉터리에 두는 구성이 첫 검증에 가장 단순하다.

현재 생성된 ROS 2 확장 산출물:

```text
C:\Users\user\Dev\RobotecGPULidar\build-ros2-jazzy\RobotecGPULidar.dll
C:\Users\user\Dev\RobotecGPULidar\build-ros2-jazzy\RobotecGPULidar.lib
```

`RGL_BUILD_ROS2_EXTENSION=ON` 구성과 DLL 링크에 성공했고, 해당 DLL,
LIB 및 헤더를 `Plugins/RGLUnreal/Source/ThirdParty/RGL`에 같은 세트로
반영했다. 현재 런타임은 standalone 복사본이 아니라 설치된 Jazzy/Pixi
overlay를 사용한다.

현재 RGL `ros2_standalone/CMakeLists.txt`는 Windows third-party DLL을 다음 이름으로 고정한다.

```text
libssl-1_1-x64.dll
libcrypto-1_1-x64.dll
```

설치된 Jazzy/Pixi 환경은 다음 이름을 제공한다.

```text
libssl-3-x64.dll
libcrypto-3-x64.dll
```

파일 이름만 바꾸어 복사하면 ABI가 달라 위험하다. 이번 검증에서는
동일한 Jazzy archive의 overlay 런타임을 공유하는 방식을 선택했다.
향후 패키징 단계에서 RGL standalone 수집 목록을 OpenSSL 3 기준으로
수정하고 import table을 다시 검증한다.

## 5. 프로젝트 런타임 계약

초기 테스트 값:

```text
ROS_DOMAIN_ID=42
RMW_IMPLEMENTATION=rmw_fastrtps_cpp
topic=/rgl/sensor_01/points
frame_id=rgl_sensor_01
RViz Fixed Frame=rgl_sensor_01
```

RGL graph의 ROS 2 publish 노드는 반드시 `rgl_node_points_format` 뒤에 연결한다. 초기 포인트 필드는 XYZ와 distance로 제한하고, 좌표와 토픽 연결이 검증된 뒤 intensity, ring, timestamp를 추가한다.

단일 센서 최초 검증에서는 RViz Fixed Frame과 PointCloud2 frame ID를 같게 설정한다. 차량 및 월드 기준 시각화 단계에서 `map -> base_link -> rgl_sensor_01` TF를 추가한다.

## 6. RViz2 검증

Unreal을 실행한 상태에서 다음을 확인한다.

```bat
ros2 node list
ros2 topic list
ros2 topic info /rgl/sensor_01/points -v
ros2 topic hz /rgl/sensor_01/points
```

RViz2 설정:

1. Fixed Frame을 `rgl_sensor_01`로 설정한다.
2. `PointCloud2` display를 추가한다.
3. topic을 `/rgl/sensor_01/points`로 설정한다.
4. QoS reliability가 publisher와 호환되는지 확인한다.
5. 최초 확인은 `FlatColor`로 수행한다.

## 7. 플러그인 공존 규칙

향후 RapyutaSimulationPlugins 및 rclUE가 들어오면 ROS 2 런타임을 각 플러그인에 중복 배치하지 않는다. 다음 항목을 통합 전에 비교한다.

- ROS 2 배포판과 빌드 컴파일러
- `rcl`, `rcutils`, `rmw_*`, Fast DDS 및 Fast CDR 버전
- DLL 검색 경로와 로딩 순서
- `rclcpp::init` 또는 context의 소유권
- 동일 프로세스 내 DDS domain과 RMW 구현

가능하면 하나의 ROS 2 런타임 세트를 공유한다. 서로 다른 ABI의 ROS 2 DLL이 필요하면 동일 Unreal 프로세스에 함께 적재하지 않고 외부 브리지 프로세스로 격리한다.

## 8. 완료 조건

- [x] ROS 2 Jazzy와 Fast DDS talker/listener 통신
- [x] RViz2 및 Qt 런타임 실행
- [x] RGL ROS 2 확장 DLL 빌드 및 Unreal 플러그인 반영
- [x] RGL CUDA raytrace 결과의 `PointCloud2` 발행
- [x] ROS 2 CLI 및 RViz2에서 smoke-test 토픽 확인
- [ ] OpenSSL 3 기준 standalone 런타임 패키징

## 9. 프로젝트 smoke test 상태

`RGLROS2Test` 임시 모듈과 `Scripts/Run-RGLROS2SmokeTest.cmd`를 추가했다.
UE 5.8 빌드, ROS 2 확장 포함 RGL 0.21.0 로드, CUDA raytrace 그래프 및
ROS 2 publish 노드 생성까지 성공했다. Unreal 프로세스는 Jazzy의
`rcl`, `rmw_fastrtps_cpp`, Fast RTPS/Fast CDR DLL을 로드하고 domain 42의
DDS 포트 17900/17910/17911을 개방한다.

Windows Defender Firewall에는 관리자 권한 명령 프롬프트에서 다음
규칙을 한 번 적용했다.

```bat
netsh advfirewall firewall add rule name="GP RGL ROS2 Smoke Test" dir=in action=allow program="C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" protocol=UDP profile=private
```

활성 Wi-Fi가 `Public` 프로필이면 `profile=private` 규칙이 적용되지
않는다. 신뢰할 수 있는 내부 네트워크에서 다음과 같이 Private으로
변경했다.

```powershell
Set-NetConnectionProfile -InterfaceAlias "Wi-Fi" -NetworkCategory Private
```

최종적으로 `/RobotecGPULidar` 노드와 `/rgl/smoke_test/points` 토픽,
`PointCloud2` 수신 및 RViz2 표시를 확인했다.

## 10. 재현 절차

관리자 설정은 최초 한 번만 필요하다. 이후에는 다음 순서로 실행한다.

터미널 A에서 Unreal/RGL publisher를 시작한다.

```bat
cd /d C:\Users\user\Desktop\GP
Scripts\Run-RGLROS2SmokeTest.cmd
```

터미널 B에서 Jazzy 환경을 연다. 기존 환경 창은 재사용하지 말고 스크립트
수정 또는 ROS 설치 변경 후에는 새 창을 연다.

```bat
cd /d C:\Users\user\Desktop\GP
Scripts\Enter-ROS2Environment.cmd
```

환경 진입이 성공하면 다음 세 줄이 출력된다.

```text
ROS 2 Jazzy environment ready
ROS_DOMAIN_ID=42
RMW_IMPLEMENTATION=rmw_fastrtps_cpp
```

ROS 그래프와 메시지를 확인한다.

```bat
ros2 daemon stop
ros2 daemon start
ros2 node list
ros2 topic list
ros2 topic info /rgl/smoke_test/points -v
ros2 topic echo /rgl/smoke_test/points --once
ros2 topic hz /rgl/smoke_test/points
```

RViz2를 실행하고 다음처럼 설정한다.

```text
Fixed Frame: rgl_smoke_test
Display: PointCloud2
Topic: /rgl/smoke_test/points
Reliability: Best Effort
Color Transformer: FlatColor
```

## 11. 트러블슈팅 기록

| 증상 | 원인 | 해결 |
| --- | --- | --- |
| `rgl_node_points_ros2_publish` 링크 불가 | 기존 RGL이 코어 전용 빌드이고 `ros2.h`가 없음 | `RGL_BUILD_ROS2_EXTENSION=ON` 빌드의 DLL, LIB, core/ROS2 헤더를 한 세트로 교체 |
| RGL standalone 수집 실패 | RGL 스크립트는 OpenSSL 1.1 이름을 기대하지만 Jazzy/Pixi는 OpenSSL 3을 제공 | 파일 이름을 바꾸지 않고 Jazzy overlay 방식을 채택 |
| `RobotecGPULidar.dll` 로드 오류 126 | `radar_msgs__rosidl_typesupport_cpp.dll`이 Jazzy 기본 `bin`에 없음 | RGL이 빌드한 `external\radar_msgs\build\radar_msgs\Release`를 실행 PATH 앞에 추가 |
| UE에서 새 테스트 모듈을 찾지 못함 | sandbox 환경에서 UBT 사용자 캐시 접근이 거부되어 실제 빌드가 수행되지 않음 | 권한이 있는 셸에서 UE 5.8 `Build.bat GPEditor Win64 Development ...` 실행 및 `UnrealEditor.modules` 확인 |
| smoke test가 즉시 종료 | 기본 `/Game/Main` 맵이 존재하지 않음 | 실행 스크립트에 `/Game/SimBlank/Levels/SimBlank`를 명시 |
| publisher 로그는 정상인데 ROS CLI에서 토픽이 안 보임 | Wi-Fi는 Public인데 방화벽 규칙은 Private 전용 | 신뢰 네트워크를 Private으로 변경하고 `UnrealEditor-Cmd.exe` inbound UDP 허용 |
| `ros2` 명령을 찾을 수 없음 | 중첩 `cmd`에서 `local_setup.bat`의 PATH가 유지되지 않음 | outer/inner 환경 스크립트로 분리하고 inner 셸을 `/k`로 유지 |
| `rmw_fastrtps_cpp.dll` 오류 126 | Pixi `Library\bin`이 PATH에 없거나 다른 OpenSSL DLL이 먼저 검색됨 | `C:\pixi_ws\.pixi\envs\default`, `Scripts`, `Library\bin`을 PATH 맨 앞에 추가 |
| `Unknown topic` 또는 과거 그래프 표시 | ROS CLI daemon 캐시 | 같은 domain/RMW 환경에서 `ros2 daemon stop`, `ros2 daemon start` 실행 |
| RTI Connext 경고 | Connext DDS가 설치되지 않았지만 setup hook은 존재 | 현재 RMW가 Fast DDS이므로 경고는 무시 가능 |

## 12. 런타임 및 ABI 규칙

- Unreal과 RViz2는 동일한 `ROS_DOMAIN_ID=42`와
  `RMW_IMPLEMENTATION=rmw_fastrtps_cpp`를 사용한다.
- RGL ROS2 DLL, import LIB, API 헤더는 항상 같은 빌드 산출물로 교체한다.
- OpenSSL 1.1 파일명으로 OpenSSL 3 DLL을 복사하거나 이름만 바꾸지 않는다.
- `rcl`, `rmw`, Fast DDS/Fast RTPS, Fast CDR을 다른 플러그인에 중복
  배치하지 않는다.
- 현재 RGL이 `rclcpp` 초기화와 종료를 소유한다. rclUE 등을 추가할 때는
  별도 프로세스로 격리하거나 단일 ROS 런타임/컨텍스트 소유자를 정한다.
- `RGLROS2Test`는 `-RGLRos2SmokeTest`가 있을 때만 실행되므로 일반 Editor
  실행에는 테스트 publisher가 생기지 않는다.
