# 논문 외 참조 자료

이 목록은 기존 모듈 조사 문서에 인용된 기술서·공식 문서·로컬 API 헤더의 위치를 보존한다. 학술 논문 10편의 집계와 분리하며, 외부 페이지의 로컬 원문 복사본은 만들지 않았다. 최초 조사일은 기존 `03` 문서에 기록된 2026-10-17이며, 이 목록의 정리일은 2026-10-18(Asia/Seoul)이다. 이번 작업에서 아래 웹 문서 내용을 재검증한 것으로 해석하지 않는다.

| 모듈 | 종류 | 자료와 위치 | 기존 조사 문서 |
|---|---|---|---|
| Noise | 공식 문서 | RobotecAI, [Gaussian noise](https://github.com/RobotecAI/RobotecGPULidar/blob/main/docs/GaussianNoise.md). `main` URL은 가변이며 고정 native checkout의 버전 근거를 대신하지 않는다. | [Noise §3](../../PhysicalModels/noise/03_noise_literature-summary.md#3-robotecai-공식-rgl-문서) |
| Divergence | 기술서 | Pharr, Jakob, Humphreys, *Physically Based Rendering*, 4판(2023), [Improving Efficiency](https://www.pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency) | [Divergence §1.5](../../PhysicalModels/divergence/03_divergence_literature-summary.md#15-monte-carlostratified-sampling-원리) |
| Divergence | 고정 API 헤더 | [core.h](../../../Plugins/RGLUnreal/Source/ThirdParty/RGL/include/rgl/api/core.h), divergence·return-mode 선언. 고정 출처 commit `d615cd52fcf34bbe14a300375296d55fc9455c1e`는 [플러그인 README](../../../Plugins/RGLUnreal/README.md)와 대조한다. | [Divergence §1.6](../../PhysicalModels/divergence/03_divergence_literature-summary.md#16-저장소의-공식-rgl-api-주석) |
| Intensity | 메시지 API 문서 | Open Robotics, [PointCloud2](https://docs.ros2.org/latest/api/sensor_msgs/msg/PointCloud2.html). 기존 조사 URL이며 현재 프로젝트의 Jazzy 실행 검증을 뜻하지 않는다. | [Intensity §5](../../PhysicalModels/intensity/03_intensity_literature-summary.md#5-ros-2-pointcloud2-권위-문서) |

[논문 보관함으로 돌아가기](README.md)
