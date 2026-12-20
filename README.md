# Radxa ROCK 3A · Ubuntu 24.04 하드웨어 가속 샘플

Radxa ROCK 3A(RK3568)에서 Ubuntu 22.04를 24.04로 업그레이드하고 커널을 6.1로 전환한 기록과, 보드에서 직접 실행하는 C++ 검증 예제 모음

- **검증 환경** — Ubuntu 24.04.5 LTS arm64, 커널 `6.1.84-17-rk2410-nocsf`
- **실기 결과** — [RGA·MPP·RKNN 시험 5건 모두 통과](docs/feature/2026-12/2026-12-20-03-rock-3a-mpp-rknn-samples-result.md)

## 빠른 실행

이미 `~/samples/build`에 빌드된 보드에서 전체 시험을 다시 실행하는 명령

```bash
(cd ~/samples/build && ctest -V)
```

### 처음 빌드하는 경우

1. ROCK 3A에서 [개발 라이브러리와 장치 권한](samples/README.md#실행-환경) 확인. C++11 컴파일러, CMake 3.16 이상, pkg-config, Linux DMA 헤더, RGA·MPP·RKNN·JPEG 개발 파일 필요
2. 보드에서 저장소를 복제하고 샘플 빌드

```bash
git clone https://github.com/Youngju-Heo/radxa-u2404-with-sample.git
cd radxa-u2404-with-sample/samples
cmake -S . -B build
cmake --build build -j4
```

3. **RKNN 모델과 사진은 Git에 미포함**. [시험 파일 준비 방법과 SHA-256](samples/README.md#rknn-시험-파일-준비)에 따라 현재 디렉터리의 `rknn/assets/`에 `mobilenet_v1.rknn`과 `dog_224x224.jpg` 배치
4. 같은 디렉터리에서 전체 시험 실행

```bash
(cd build && ctest --output-on-failure)
```

- 모델과 사진을 준비하기 전에는 `(cd build && ctest -E '^rknn-mobilenet$' -V)`로 RGA·MPP 4건만 실행 가능
- 홈에 `docs/`와 `samples/`를 직접 복사한 경우 `cd ~/samples`에서 동일한 빌드·시험 명령 사용

## 시험 항목

| 가속기 | 예제 소스 | 확인 내용 |
| --- | --- | --- |
| RGA | [rga-resize](samples/rga/resize/main.cpp) | RGBA 이미지 축소 후 사분면별 화소 비교 |
| RGA | [rga-color-convert](samples/rga/color-convert/main.cpp) | NV12 → RGB888 변환 후 색상별 채널 오차 검사 |
| RGA | [rga-rotate](samples/rga/rotate/main.cpp) | 시계 방향 90도 회전 후 전체 화소 좌표 비교 |
| MPP | [mpp-h264-roundtrip](samples/mpp/h264-roundtrip/main.cpp) | H.264 인코딩·디코딩 후 8장의 순서·화질·종료 신호 검사 |
| NPU | [rknn-mobilenet](samples/rknn/mobilenet/main.cpp) | MobileNet V1 추론 결과의 1위와 상위 5개 클래스 확인 |

## 구성과 작업 기록

- [프로젝트 개요](PROJECT_OVERVIEW.md) · [개별 예제 실행과 장애 진단](samples/README.md)
- [Ubuntu 22.04 → 24.04 업그레이드](docs/feature/2026-12/2026-12-19-01-rock-3a-ubuntu-2404-result.md) · [커널 6.1 전환 및 5.10 복구 방법](docs/feature/2026-12/2026-12-19-02-rock-3a-kernel-61-result.md)
- [RGA 전역 설치](docs/feature/2026-12/2026-12-20-01-rock-3a-rga-local-result.md) · [RGA2의 4 GiB 물리 주소 제한과 DMA 버퍼 사용법](docs/guides/rock-3a-rga-memory.md)

## 라이선스

- `samples/`의 자체 작성 C++ 코드·CMake 파일·사용 안내에 [MIT 라이선스](samples/LICENSE) 적용
- 외부 SDK·드라이버·라이브러리·모델·사진에는 각 제공자의 조건 적용. 저장소의 운영 문서는 샘플 라이선스 적용 범위에서 제외
