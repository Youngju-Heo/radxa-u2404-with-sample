# ROCK 3A RGA 표준 샘플

- 목적 — OS·커널·librga 변경 후 RGA2 연산과 결과 화소를 보드에서 확인
- 입력 — 실행할 때 메모리에서 생성하는 고정 패턴. 외부 이미지·모델 불필요
- 출력 — 검사한 화소 수 또는 실패한 단계와 첫 불일치 정보. 이미지 파일 생성 없음

## 실행 환경

- 확인 환경 — ROCK 3A RK3568, Ubuntu 24.04.5 LTS arm64, 커널 `6.1.84-17-rk2410-nocsf`, GCC 13.3.0, CMake·CTest 3.28.3, librga 1.10.1
- 필요 항목 — C++11 컴파일러, CMake 3.16 이상, 빌드 도구, pkg-config, Linux DMA 헤더, 전역 librga 개발 파일
- 접근 권한 — 일반 사용자에게 `/dev/rga` 및 `/dev/dma_heap/reserved` 접근 권한 필요. 확인한 보드에서는 두 장치가 `video` 그룹 소유
- 보드 제약 — RGA2에서 접근 가능한 4 GiB 미만 물리 주소에 기본 CMA가 위치해야 함. 이 보드는 `/dev/dma_heap/reserved` 사용
- 실행 위치 — 보드에 저장소 전체 또는 `samples/`만 복사한 뒤 **`samples/`의 상위 디렉터리**에서 실행. 사용자 홈 폴더의 별도 소스나 라이브러리 불필요

```bash
uname -mr
pkg-config --modversion librga
pkg-config --cflags --libs librga
ls -l /dev/rga /dev/dma_heap/reserved
id -nG
```

## 전체 빌드와 시험

```bash
cmake -S samples -B build
cmake --build build -j4
(cd build && ctest --output-on-failure)
```

- 합격 기준 — 테스트 3건 모두 실행 및 통과. 개별 제한 시간 30초. 장치 누락·연산 실패·잘못된 출력은 실패 처리
- 빌드 디렉터리를 다른 보드에서 가져온 경우 새 디렉터리로 구성 권장

| 실행 파일과 CTest 이름 | 입력 → 출력 | 합격 조건 |
| --- | --- | --- |
| [rga-resize](rga/resize/main.cpp) | RGBA8888 128×64 → 64×32 | 사분면별 외곽 2픽셀을 제외한 1,344개 화소 일치 |
| [rga-color-convert](rga/color-convert/main.cpp) | NV12 128×64 → RGB888 128×64 | BT.601 제한 범위의 검정·흰색·빨강·파랑 띠 내부 6,720개 화소, 채널별 절대 오차 3 이하 |
| [rga-rotate](rga/rotate/main.cpp) | RGBA8888 128×64 → 64×128 | 시계 방향 90도 회전 후 `(x, y) → (63 - y, x)` 대응 8,192개 화소 일치 |

## 개별 빌드와 실행

- 축소 예제만 빌드할 때도 최초 CMake 구성 필요. 다른 예제는 대상명과 실행 경로를 표에 맞게 변경

```bash
cmake -S samples -B build
cmake --build build --target rga-resize
(cd build && ctest -R '^rga-resize$' --output-on-failure)
```

- 전체 빌드 후 세 예제 직접 실행

```bash
./build/rga/resize/rga-resize
./build/rga/color-convert/rga-color-convert
./build/rga/rotate/rga-rotate
```

- 정상 출력의 마지막 줄

```text
Resize OK, 1344 pixels verified
NV12 to RGB888 OK, 6720 pixels verified
Clockwise rotation OK, 8192 pixels verified
```

## 장애 진단

| 현상 | 확인할 항목 |
| --- | --- |
| CMake에서 librga 탐색 실패 | `pkg-config --variable=pcfiledir librga`로 `/usr/local/lib/pkgconfig` 확인 |
| 실행 시 라이브러리 누락 | `ldd ./build/rga/resize/rga-resize`에서 `/usr/local/lib/librga.so` 연결 확인 |
| DMA 열기·할당·매핑 실패 | 예약 힙 이름, 사용자 권한, 기본 CMA 여유와 물리 위치 확인 |
| `imcheck` 또는 연산 오류 | 크기·형식·회전 플래그, 드라이버와 헤더 버전, 커널의 버퍼 매핑 로그 확인 |
| 화소 불일치 | 첫 오류 좌표와 기대값·실제값 대조. NV12의 UV 순서, RGB 채널, 회전 방향 확인 |

- [공통 버퍼](common/rga-buffer.h)는 할당 크기 전체를 복사하므로 입력·출력 배열도 같은 크기로 준비해야 함. CPU 접근 전후 캐시 동기화와 동기 RGA 호출을 사용함
- 실물 가속 확인 시 다른 RGA 작업을 멈춘 상태에서 각 실행 전후 `grep rga2 /proc/interrupts`의 CPU별 합계 비교. 인터럽트는 시스템 전체 누적값이므로 화소 검사와 함께 판단
- 저장소 전체를 사용할 때의 참고 문서 — [RGA 메모리 가이드](../docs/guides/rock-3a-rga-memory.md), [전역 설치 검증 결과](../docs/feature/2026-12/2026-12-20-01-rock-3a-rga-local-result.md)

## 라이선스

- 이 디렉터리의 자체 작성 C++ 코드·CMake 파일·사용 안내에 [MIT 라이선스](LICENSE) 적용. 복사본과 실질적 부분에 저작권 및 허락 고지 유지
- 외부 SDK·헤더·라이브러리·드라이버·모델·사진에는 각 제공자의 조건 적용. 저장소의 운영 문서도 샘플 라이선스 적용 범위에서 제외
