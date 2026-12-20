# ROCK 3A 표준 샘플 1차 설계 — RGA

## 원 요청

> 이 프로젝트에 표준 샘플을 포함해 두는 것이 어떨까요?
>
> 네, 진행.

- 합의 범위 — 프로젝트에 공통 CMake·CTest 환경, 예약 DMA 버퍼 클래스, RGA 크기 변환·색상 변환·회전 예제 추가
- 목표 — OS·커널·라이브러리 변경 후 같은 명령으로 실물 ROCK 3A의 RGA 연산 결과를 재검증할 수 있는 기준 제공
- 후속 단계 — MPP·RKNN·통합 파이프라인. 이번 단계에서 관련 의존성 및 빈 디렉터리 생성 제외

## 적용 환경과 방식

- 보드에서 확인한 조합 — Ubuntu 24.04.5 LTS arm64, RK3568, 커널 `6.1.84-17-rk2410-nocsf`, 전역 `librga` 1.10.1, CMake 3.28.3
- 채택 — 연산별 독립 C++ 실행 파일을 CTest에 등록. 프로그램에서 고정 입력을 만들고 기대 화소와 비교하므로 테스트 이미지와 모델 다운로드 불필요
- 대안 — 기존 홈 폴더 예제 호출 시 사용자별 소스·빌드 경로에 의존. 파일 입력과 OpenCV 사용 시 이미지 디코딩 등 RGA 외의 실패 원인 추가
- [메모리 관리 가이드](../../guides/rock-3a-rga-memory.md)의 4 GiB 물리 주소 제한 반영. 보드에서 검증한 예약 DMA 방식을 저장소 안에서 독립 사용
- PC 브랜치 `rock-3a-rga-samples`는 가이드가 포함된 `rock-3a-rga-local`의 `9815cf2`에서 분기. 보드에서는 별도 임시 경로에 샘플만 복사해 일반 사용자로 빌드·검증. 기존 홈 저장소와 전역 설치본·부팅 설정 유지

## 파일과 모듈 이름

| 경로 | 역할 |
| --- | --- |
| `samples/CMakeLists.txt` | C++11, CTest, pkg-config의 `librga` 탐색 및 하위 디렉터리 등록 |
| `samples/common/rga-buffer.h` | `RgaBuffer`의 할당·동기화·복사·해제 관리 |
| `samples/rga/resize/` | `rga-resize` — RGBA8888 축소 |
| `samples/rga/color-convert/` | `rga-color-convert` — NV12에서 RGB888로 변환 |
| `samples/rga/rotate/` | `rga-rotate` — RGBA8888 시계 방향 90도 회전 |
| `samples/README.md` | 한국어 준비 사항, 빌드·실행, 예상 결과, 오류 진단 |
| `PROJECT_OVERVIEW.md` 및 `docs/guides/rock-3a-rga-memory.md` | 프로젝트 구성 안내와 표준 샘플 연결 |

- 연산별 디렉터리에 `CMakeLists.txt`와 `main.cpp` 배치. 개별 대상 빌드 및 실행 지원. 실행 파일명과 CTest 이름 통일
- 전역 헤더·라이브러리는 `PkgConfig::RGA`로 연결. 홈 경로 하드코딩, 번들 복사, CPU 대체 실행 제외
- 입력·출력은 `/dev/dma_heap/reserved`에서 할당하고 `wrapbuffer_fd`로 전달. CPU 접근 전후 `DMA_BUF_IOCTL_SYNC` 수행. 동기 연산 완료 후 결과를 읽고 오류 경로에서도 자원 해제

## 연산별 합격 기준

| 대상 | 입력과 연산 | 결과 검증 |
| --- | --- | --- |
| `rga-resize` | 128×64 사분면별 단색 → `imresize`로 64×32 축소 | 가이드와 동일하게 외곽·보간 경계 2픽셀을 제외한 1,344개 화소 일치 |
| `rga-color-convert` | 128×64 NV12의 검정·흰색·빨강·파랑 영역 → `imcvtcolor`로 BT.601 제한 범위 RGB888 변환 | 독립적으로 정한 RGB 기준값과 영역 내부 채널별 오차 3 이하. U·V 또는 R·B 순서 역전 검출 |
| `rga-rotate` | 위치를 구분할 수 있는 128×64 패턴 → `imrotate`로 64×128 회전 | 원본 좌표 `(x, y)`가 출력 `(63 - y, x)`에 대응하는지 8,192개 화소 전수 비교 |

- `imcheck`의 `IM_STATUS_NOERROR`, 연산의 `IM_STATUS_SUCCESS`, 화소 검증을 모두 통과할 때만 종료 코드 0 반환
- 장치·권한·할당·동기화·연산·화소 오류는 영어 진단과 0이 아닌 코드 반환. 장치 부재를 성공이나 건너뛰기로 처리하지 않음

## 사용자 실행과 실기 확인

```bash
cmake -S samples -B build
cmake --build build -j4
ctest --test-dir build --output-on-failure
./build/rga/resize/rga-resize
./build/rga/color-convert/rga-color-convert
./build/rga/rotate/rga-rotate
```

- 새 빌드에서 세 테스트 모두 통과하고 개별 실행도 성공해야 함. 잘못된 기대 화소를 넣은 별도 시험에서 실패 검출 확인
- `ldd`로 `/usr/local/lib/librga.so` 연결 확인. 보드 단독 실행 전후 `/proc/interrupts`의 `rga2` 합계 증가 및 커널 매핑 오류 부재 확인
- 인터럽트는 시스템 전체 누적값이므로 실기 교차 확인에만 사용. 빌드 산출물·임시 시험 파일 커밋 제외
