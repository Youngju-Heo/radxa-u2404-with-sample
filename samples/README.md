# ROCK 3A 하드웨어 가속 표준 샘플

- 목적 — OS·커널·라이브러리 변경 후 RGA 이미지 처리 3종, MPP H.264 왕복, RKNN MobileNet 추론 확인
- 입력 — RGA와 MPP는 메모리에서 패턴 생성. RKNN은 아래 모델과 사진 사용
- 배포한 보드의 전체 시험 — `(cd ~/samples/build && ctest -V)`

## 실행 환경

- 확인 환경 — ROCK 3A RK3568, Ubuntu 24.04.5 LTS arm64, 커널 `6.1.84-17-rk2410-nocsf`, GCC 13.3.0, CMake·CTest 3.28.3, librga 1.10.1
- 필요 항목 — C++11 컴파일러, CMake 3.16 이상, 빌드 도구, pkg-config, Linux DMA 헤더, 전역 librga·rockchip_mpp·RKNN·JPEG 개발 파일
- 접근 권한 — 일반 사용자에게 `/dev/rga` 및 `/dev/dma_heap/reserved` 접근 권한 필요. 확인한 보드에서는 두 장치가 `video` 그룹 소유
- 보드 제약 — RGA2에서 접근 가능한 4 GiB 미만 물리 주소에 기본 CMA가 위치해야 함. 이 보드는 `/dev/dma_heap/reserved` 사용
- MPP와 NPU — `/dev/mpp_service`와 NPU의 DRM 장치 접근 필요. 이 보드에서는 사용자가 `video`·`render` 그룹 소속
- 배포 위치 — 홈에 `docs/`와 `samples/` 직접 복사. 다른 시스템의 빌드 결과 복사 제외

```bash
uname -mr
pkg-config --modversion librga rockchip_mpp libjpeg
ls -l /usr/include/rknn_api.h /usr/lib/librknnrt.so
ls -l /dev/rga /dev/dma_heap/reserved /dev/mpp_service /dev/dri/by-path/*npu*
id -nG
```

## RKNN 시험 파일 준비

- 배포한 보드에는 파일 2개 준비 완료. 새 보드에서는 [SDK 조건](https://github.com/airockchip/rknn-toolkit2/blob/59a913d172e7f5ff03c9076e2ec7b1b1288ffd08/LICENSE)을 확인하고 사용 권한이 있는 [Toolkit2 예제의 model 폴더](https://github.com/airockchip/rknn-toolkit2/tree/59a913d172e7f5ff03c9076e2ec7b1b1288ffd08/rknpu2/examples/rknn_api_demo/model)에서 준비
- `mkdir -p ~/samples/rknn/assets` 실행 후 `RK3566_RK3568/mobilenet_v1.rknn`과 `dog_224x224.jpg`를 해당 디렉터리에 나란히 복사. Git 추적 및 자동 다운로드 제외
- 아래 검증에서 두 파일 모두 `OK` 확인. 이후 실행 시 네트워크 불필요

```bash
cd ~/samples
sha256sum -c - <<'EOF'
92b36515616fc568ddc573f07a345cf28441efe0d24ecc9b98051fe8bcfad980  rknn/assets/mobilenet_v1.rknn
c350299c6283d5f62fecf1f845b6b3be9aafec8dff528ca09a129990f0a584b0  rknn/assets/dog_224x224.jpg
EOF
```

## 전체 빌드와 시험

```bash
cd ~/samples
cmake -S . -B build
cmake --build build -j4
(cd build && ctest --output-on-failure)
```

- 합격 기준 — 테스트 5건 모두 실행 및 통과. 개별 제한 시간 30초. 장치 누락·연산 실패·잘못된 출력은 실패 처리
- 모델·사진이 없어도 빌드 가능. 이 경우 전체 시험에서 RKNN만 실패하며 나머지 4건은 `(cd build && ctest -E '^rknn-mobilenet$' -V)`로 선택 가능
- 빌드 디렉터리를 다른 보드에서 가져온 경우 새 디렉터리로 구성 권장

| 실행 파일과 CTest 이름 | 입력 → 출력 | 합격 조건 |
| --- | --- | --- |
| [rga-resize](rga/resize/main.cpp) | RGBA8888 128×64 → 64×32 | 사분면별 외곽 2픽셀을 제외한 1,344개 화소 일치 |
| [rga-color-convert](rga/color-convert/main.cpp) | NV12 128×64 → RGB888 128×64 | BT.601 제한 범위의 검정·흰색·빨강·파랑 띠 내부 6,720개 화소, 채널별 절대 오차 3 이하 |
| [rga-rotate](rga/rotate/main.cpp) | RGBA8888 128×64 → 64×128 | 시계 방향 90도 회전 후 `(x, y) → (63 - y, x)` 대응 8,192개 화소 일치 |
| [mpp-h264-roundtrip](mpp/h264-roundtrip/main.cpp) | NV12 640×384 8장 → H.264 → NV12 | 순서·크기·양쪽 종료 신호 일치, 손상·폐기 0장, 영역 경계 8픽셀 제외 Y·U·V 평균 48개 각각 절대 오차 8 이하 |
| [rknn-mobilenet](rknn/mobilenet/main.cpp) | 224×224 JPEG → RGB → MobileNet V1 | 1,001개 점수 유한, 1위 156 및 상위 5개 집합 {155, 156, 205, 284, 285} 일치 |

## 개별 빌드와 실행

- 축소 예제만 빌드할 때도 최초 CMake 구성 필요. 다른 예제는 대상명과 실행 경로를 표에 맞게 변경

```bash
cd ~/samples
cmake -S . -B build
cmake --build build --target rga-resize
(cd build && ctest -R '^rga-resize$' --output-on-failure)
```

- 전체 빌드 후 `~/samples`에서 개별 실행

```bash
./build/rga/resize/rga-resize
./build/rga/color-convert/rga-color-convert
./build/rga/rotate/rga-rotate
./build/mpp/h264-roundtrip/mpp-h264-roundtrip
./build/rknn/mobilenet/rknn-mobilenet rknn/assets/mobilenet_v1.rknn rknn/assets/dog_224x224.jpg
```

- 정상 출력의 마지막 줄

```text
Resize OK, 1344 pixels verified
NV12 to RGB888 OK, 6720 pixels verified
Clockwise rotation OK, 8192 pixels verified
H.264 round trip OK, 8 frames, 48 channel means, encoder and decoder EOS
MobileNet OK, top class 156 and top five verified
```

## 장애 진단

| 현상 | 확인할 항목 |
| --- | --- |
| CMake에서 librga 탐색 실패 | `pkg-config --variable=pcfiledir librga`로 `/usr/local/lib/pkgconfig` 확인 |
| 실행 시 라이브러리 누락 | `ldd ./build/rga/resize/rga-resize`에서 `/usr/local/lib/librga.so` 연결 확인 |
| DMA 열기·할당·매핑 실패 | 예약 힙 이름, 사용자 권한, 기본 CMA 여유와 물리 위치 확인 |
| `imcheck` 또는 연산 오류 | 크기·형식·회전 플래그, 드라이버와 헤더 버전, 커널의 버퍼 매핑 로그 확인 |
| 화소 불일치 | 첫 오류 좌표와 기대값·실제값 대조. NV12의 UV 순서, RGB 채널, 회전 방향 확인 |
| MPP 초기화·종료 실패 | `ldd ./build/mpp/h264-roundtrip/mpp-h264-roundtrip`에서 librockchip_mpp 경로, 장치 권한, 디코더 오류 및 EOS 도착 여부 확인 |
| RKNN 입력·추론 실패 | 표시된 경로, 파일 해시, JPEG 크기와 RK3568용 모델 확인. `ldd ./build/rknn/mobilenet/rknn-mobilenet`에서 librknnrt·libjpeg 확인 |

- [공통 버퍼](common/rga-buffer.h)는 할당 크기 전체를 복사하므로 입력·출력 배열도 같은 크기로 준비해야 함. CPU 접근 전후 캐시 동기화와 동기 RGA 호출을 사용함
- 실물 가속 교차 확인 — 다른 가속 작업이 없는 상태에서 실행 전후 `grep -E 'rga2|rkvenc|rkvdec|fde40000.npu' /proc/interrupts`의 CPU별 합계 비교. 시스템 누적값이므로 프로그램 결과와 함께 판단
- 저장소 전체를 사용할 때의 참고 문서 — [RGA 메모리 가이드](../docs/guides/rock-3a-rga-memory.md), [전역 설치 검증 결과](../docs/feature/2026-12/2026-12-20-01-rock-3a-rga-local-result.md)

## 라이선스

- 이 디렉터리의 자체 작성 C++ 코드·CMake 파일·사용 안내에 [MIT 라이선스](LICENSE) 적용. 복사본과 실질적 부분에 저작권 및 허락 고지 유지
- 외부 SDK·헤더·라이브러리·드라이버·모델·사진에는 각 제공자의 조건 적용. 저장소의 운영 문서도 샘플 라이선스 적용 범위에서 제외
