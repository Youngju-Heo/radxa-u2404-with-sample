# ROCK 3A에서 RGA2 이미지 버퍼 관리하기

**핵심 기준은 RGA2가 읽고 쓰는 물리 주소가 4 GiB 미만인지 여부임.** 이 보드에서는 새 버퍼를 `/dev/dma_heap/reserved`에서 할당하고, RGA에 DMA-BUF 파일 디스크립터(FD)를 전달하는 방식으로 검증함.

- 적용 환경 — Radxa ROCK 3A, RK3568, RAM 8 GB, Ubuntu 24.04.5 LTS arm64
- 검증 조합 — 커널 `6.1.84-17-rk2410-nocsf`, RGA2 Enhanced, 드라이버 1.3.5, librga 1.10.1
- 관련 자료 — [전역 설치 경로·예제 재빌드·복구 절차](../feature/2026-12/2026-12-20-01-rock-3a-rga-local-result.md)

## 1. 작은 이미지도 메모리 오류가 나는 이유

- CPU의 가상 주소 — 프로그램이 `malloc`, `new`, `cv::Mat` 등으로 얻는 포인터. Linux가 이를 실제 RAM의 여러 물리 페이지에 연결함
- 물리 주소 — 이미지 데이터가 놓인 RAM의 위치. 연속된 가상 주소에 대응하는 물리 페이지는 서로 떨어질 수 있음
- DMA 주소 — 장치가 데이터를 읽고 쓸 때 사용하는 주소. 장치의 주소 변환 구조에 따라 CPU 물리 주소와 다를 수 있음. [Linux DMA 주소 체계](https://docs.kernel.org/6.3/core-api/dma-api-howto.html)
- RK3568의 RGA2 MMU는 32비트 물리 주소 지원. 직접 매핑 가능한 범위는 `0x00000000`부터 `0xFFFFFFFF`까지로 총 2³²바이트. [Rockchip RGA FAQ Q1.9·Q4.5](https://github.com/airockchip/librga/blob/main/docs/Rockchip_FAQ_RGA_EN.md)

```text
CPU 가상 주소로 연속된 이미지 버퍼 (예시)
┌───────────────┬───────────────┐
│ 페이지 A      │ 페이지 B      │
└───────┬───────┴───────┬───────┘
        ↓               ↓
  0x2000_0000      0x1_2000_0000     물리 주소
  4 GiB 미만       4 GiB 이상
  직접 매핑 가능   RGA2 직접 매핑 범위 초과
```

- 위 예시에서는 페이지 B 때문에 전체 작업의 버퍼 매핑이 실패할 수 있음. 입력·출력·중간 버퍼 모두 같은 제약 대상
- 프로세스의 메모리 사용량, 남은 RAM, 포인터 숫자만으로 판별 불가. 8 GB RAM은 계속 사용 가능
- 보드에서 원본 예제와 독립 시험 모두 매핑 실패 후 종료 코드 139 관찰. 이 종료 코드만으로 원인을 단정할 수 없어 커널 로그와 함께 확인 필요

## 2. 이 보드의 DMA 메모리 배치

CMA(Contiguous Memory Allocator)는 장치에 필요한 물리적으로 연속된 메모리 할당을 지원함. 2026-12-20 부팅 로그에서 확인한 두 영역은 다음과 같음.

| 용도 | 물리 시작 주소 | 끝 주소 포함 | 크기 | RGA2 직접 매핑 |
| --- | --- | --- | ---: | --- |
| 기본 CMA | `0xEF000000` | `0xEFFFFFFF` | 16 MiB | 가능 |
| RKNPU 예약 CMA | `0x1F8000000` | `0x1FFFFFFFF` | 128 MiB | 범위 초과 |

- `/proc/meminfo`의 `CmaTotal: 147456 kB`는 두 영역의 합계인 144 MiB. `CmaFree` 합계가 커도 기본 CMA의 16 MiB 전부를 한 번에 할당할 수 있다는 보장은 없음
- `/dev/dma_heap/reserved` — 이 부팅 구성의 기본 CMA를 사용하는 힙. 일반 사용자로 할당 및 RGA 연산 성공
- `/dev/dma_heap/system` — 일반 메모리에서 할당. 4 GiB 미만 물리 주소를 보장하지 않음
- DMA-BUF FD는 버퍼를 공유하는 수단임. FD만으로 물리 주소 제약 충족 여부를 판정할 수 없음
- 다른 커널에서는 기본 CMA 힙 이름과 위치가 달라질 수 있어 부팅 로그와 실제 장치 재확인 필요. [Linux DMA-BUF 힙 문서](https://docs.kernel.org/userspace-api/dma-buf-heaps.html)

## 3. 어떤 버퍼를 사용할지 결정하기

| 입력 상황 | 권장 처리 | 보드에서 확인한 예제 |
| --- | --- | --- |
| JPEG 디코딩 결과, 일반 RGB 배열 | 예약 DMA 입력에 복사 후 `wrapbuffer_fd`로 전달 | Toolkit2 MobileNet |
| 연속된 OpenCV 이미지 | 입력과 출력 모두 예약 DMA 할당. 출력만 필요 시 CPU로 복사 | Toolkit2 YOLOv5 이미지 |
| MPP가 제공한 사용 가능한 DMA-BUF | 디코더의 FD와 실제 너비·높이·스트라이드를 전달. 처리 완료까지 원본 프레임 유지 | Toolkit2 YOLOv5 영상 |
| Model Zoo 이미지 유틸리티 | `image_buffer_t.fd`에 호환되는 입력·출력 FD 전달 후 `convert_image` 실행 | 별도 화소 비교 시험 |

- 헤더 `~/rknn-toolkit2/rknpu2/examples/rga-buffer.h`는 보드 예제의 C++ 보조 클래스임. 전역 librga의 공식 헤더와 별도 관리
- `RgaBuffer::write`와 `read`는 생성 시 지정한 크기 전체를 복사함. 패딩이나 ROI가 있는 비연속 이미지에는 행별 복사 또는 연속 버퍼 변환 필요
- `mmap` 영역을 CPU로 접근할 때 `DMA_BUF_IOCTL_SYNC`의 START와 END 사용. 캐시 동기화와 장치 작업 완료 대기는 별도 절차. 비동기 처리 시 완료 신호를 확인한 후 버퍼 재사용. [Linux DMA-BUF 동기화](https://docs.kernel.org/driver-api/dma-buf.html)

## 4. 실습 — 128×64 RGBA 이미지를 64×32로 축소

- [저장소의 RGA 표준 샘플](../../samples/README.md)은 공통 버퍼 헤더를 포함하므로 홈 폴더에 Toolkit2 소스가 없어도 실행 가능. 축소·색상 변환·회전을 CTest로 일괄 검증
- 아래 단일 파일 실습은 기존 Toolkit2의 보조 헤더를 사용하는 경우에 해당함

보드의 작업 디렉터리에 아래 코드를 `rga-resize.cpp`로 저장. 사분면마다 다른 색을 넣고 보간 경계와 외곽 2픽셀을 제외한 1,344개 화소를 검사함.

```cpp
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include "rga-buffer.h"
#include <im2d.h>

int main() {
    const uint32_t colors[] = {0xff0000ff, 0xff00ff00, 0xffff0000, 0xffffffff};
    uint32_t src[64][128], dst[32][64] = {};
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 128; ++x)
            src[y][x] = colors[2 * (y >= 32) + (x >= 64)];

    RgaBuffer input(sizeof(src)), output(sizeof(dst));
    if (input.fd() < 0 || output.fd() < 0 || !input.write(src)) return 1;

    auto a = wrapbuffer_fd(input.fd(), 128, 64, RK_FORMAT_RGBA_8888);
    auto b = wrapbuffer_fd(output.fd(), 64, 32, RK_FORMAT_RGBA_8888);
    im_rect rect = {};
    if (imcheck(a, b, rect, rect) != IM_STATUS_NOERROR) return 2;
    if (imresize(a, b) != IM_STATUS_SUCCESS) return 3;
    if (!output.read(dst)) return 4;

    int checked = 0;
    for (int y = 2; y < 30; ++y) {
        for (int x = 2; x < 62; ++x) {
            if ((x >= 30 && x < 34) || (y >= 14 && y < 18)) continue;
            if (dst[y][x] != colors[2 * (y >= 16) + (x >= 32)]) return 5;
            ++checked;
        }
    }
    std::printf("Resize OK, %d pixels verified\n", checked);
    return 0;
}
```

```bash
pkg-config --modversion librga
g++ -std=c++11 -I"$HOME/rknn-toolkit2/rknpu2/examples" \
    rga-resize.cpp $(pkg-config --cflags --libs librga) -o rga-resize
ldd ./rga-resize | grep librga
grep 'rga2' /proc/interrupts
./rga-resize
echo "exit=$?"
grep 'rga2' /proc/interrupts
```

- 합격 기준 — 전역 `/usr/local/lib/librga.so` 연결, `Resize OK, 1344 pixels verified`, 종료 코드 0 및 단독 실행 전후 `rga2` 인터럽트 합계 증가. 보드 실측 44→45
- 종료 코드 — 1은 DMA 할당·입력 복사, 2는 작업 조건 검사, 3은 크기 변환, 4는 출력 복사, 5는 화소 불일치
- 인터럽트는 시스템 전체 누적값임. 다른 RGA 작업이 있으면 함께 증가할 수 있으므로 반환값과 출력 화소를 함께 확인함

## 5. 해상도와 동시 처리량으로 용량 계산하기

- 아래 표는 패딩 없는 8비트 영상 한 장 기준. 폭과 높이는 픽셀 단위, 1 MiB = 1,048,576바이트
- 실제 할당량은 각 평면의 바이트 단위 행 간격과 할당 높이를 곱해 합산하고 정렬·페이지 단위 반올림까지 고려함

| 해상도 | NV12, 폭 × 높이 × 1.5 | RGB888, 폭 × 높이 × 3 | RGBA8888, 폭 × 높이 × 4 |
| --- | ---: | ---: | ---: |
| 640×480 | 0.44 MiB | 0.88 MiB | 1.17 MiB |
| 640×640 | 0.59 MiB | 1.17 MiB | 1.56 MiB |
| 1280×720 | 1.32 MiB | 2.64 MiB | 3.52 MiB |
| 1920×1080 | 2.97 MiB | 5.93 MiB | 7.91 MiB |
| 3840×2160 | 11.87 MiB | 23.73 MiB | 31.64 MiB |

**예산은 같은 힙에서 동시에 살아 있는 버퍼의 합계로 계산함.** 아래 예시는 입력과 출력 모두 기본 CMA에서 할당하는 경우임.

- 1080p NV12 입력과 640×640 RGB 출력 한 쌍은 약 4.14 MiB. 세 쌍은 약 12.41 MiB로 정렬과 다른 장치 사용량에 따라 여유가 적음
- 4K NV12 입력과 640×640 RGB 출력 두 쌍은 약 26.07 MiB. 현재 16 MiB를 초과함
- 4K RGB888 한 장은 약 23.73 MiB. 단일 버퍼도 현재 기본 CMA에 들어가지 않음
- 이미 할당한 MPP 프레임의 FD를 공유할 때는 같은 버퍼의 이중 합산 제외. 별도 디코더 큐가 같은 CMA를 사용하면 해당 프레임도 포함

## 6. MPP·RGA·NPU 연결과 복사 줄이기

```text
현재 검증한 YOLOv5 영상 경로
MPP 디코더 ── FD ──▶ RGA ── 예약 DMA 출력 ──▶ CPU 복사 ──▶ RKNN 입력

추가 검증이 필요한 Zero-Copy 경로
MPP 디코더 ── 입력 FD ──▶ RGA ── 출력 FD 공유 ──▶ RKNN 입력
```

- 현재 영상 경로는 디코더 입력 프레임 공유와 8프레임 추론·재인코딩까지 검증함. RGA 출력에서 CPU 복사 한 단계가 남음
- MobileNet 예제는 RKNN 입력 메모리의 FD를 RGA 출력으로 사용함. JPEG를 예약 DMA 입력에 옮길 때 CPU 복사 수행
- 전체 경로에서 CPU 복사를 없애려면 RGA와 RKNN 양쪽이 같은 출력 버퍼를 사용할 수 있어야 함. 물리 주소, RGB/BGR 순서, 자료형, NHWC/NCHW 배치, 실제 행 간격 및 텐서 크기 대조 필요
- 출력 FD를 다음 프레임에 재사용하는 시점은 NPU 읽기 완료 이후임. 카메라·다중 스트림·장시간 부하는 별도 검증 대상

## 7. 오류 진단과 CMA 확대 기준

```bash
uname -r
id -nG
ls -l /dev/rga /dev/dma_heap/*
grep -E 'MemTotal|Cma' /proc/meminfo
sudo journalctl -k -b -o cat | grep -Ei 'created CMA|cma: Reserved|initialized node rknpu'
sudo journalctl -k -b --since '5 minutes ago' -o cat | grep -Ei 'rga|iommu|cma'
```

| 증상 | 먼저 확인할 항목 |
| --- | --- |
| `RGA_MMU unsupported memory larger than 4G!` | 매핑 실패 채널의 할당 출처 확인. 일반 포인터 또는 출처 미상의 FD를 예약 DMA 버퍼로 바꿔 비교 |
| `Permission denied` | 일반 계정의 `video` 그룹과 두 장치의 읽기·쓰기 권한 확인 |
| 예약 DMA 할당 실패 | 입력·출력 합계, 패딩, 동시 보유 프레임 수, 이전 프레임의 FD 해제 확인 |
| `imcheck` 실패 | 크기·픽셀 형식·스트라이드·정렬 확인. 이 단계의 성공만으로 실제 매핑 성공을 보장할 수 없음 |
| 종료 코드 0이나 잘못된 출력 | 변환 반환값, 입력 폭·높이 순서, 캐시 동기화, 작업 완료 전 재사용 여부 확인 |

**CMA 확대는 용량 부족을 확인한 경우에만 검토함.** 이번 작업에서는 부팅 설정과 CMA 크기를 유지함.

1. 실제 최대 해상도와 버퍼 큐 깊이로 필요량 산출. 불필요한 복사 제거와 버퍼 재사용 후 동시 할당 시험
2. 16 MiB가 부족한 경우 64 MiB 또는 128 MiB 등을 시험 후보로 비교. 용량을 늘리면 다른 용도의 메모리 배치에도 영향을 줄 수 있음
3. [Linux 커널의 CMA 부팅 매개변수](https://docs.kernel.org/admin-guide/kernel-parameters.html)와 해당 커널의 장치 트리 예약 영역 대조. 크기만 지정하면 물리 위치를 보장할 수 없으므로 **기본 CMA의 끝 주소까지 4 GiB 미만**인지 확인
4. 기존 부팅 항목과 직렬 콘솔 복구 경로를 보존한 별도 시험 부팅에서 기본 CMA 위치와 RKNPU 예약 영역 확인. 위 화소 시험·동시 버퍼 할당·영상 인코딩·추론을 함께 통과한 경우에만 적용 검토
