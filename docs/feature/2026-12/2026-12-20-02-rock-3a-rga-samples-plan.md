# ROCK 3A 표준 샘플 1차 상세계획 — RGA

## 원 요청

> 이 프로젝트에 표준 샘플을 포함해 두는 것이 어떨까요?
>
> 네, 진행.

- 목표 — 저장소의 `samples/`만 보드로 옮겨 RGA2 크기 변환·색상 변환·회전의 정확도를 재현할 수 있는 독립 실행 파일 3개 제공
- 구성 — 공통 예약 DMA 버퍼와 연산별 C++11 프로그램. 각 프로그램이 직접 시험 데이터를 생성하고 결과를 판정하며 CTest는 같은 실행 파일을 호출
- 확인 환경 — ROCK 3A RK3568, Ubuntu 24.04.5 LTS arm64, `6.1.84-17-rk2410-nocsf`, librga 1.10.1, GCC 13.3.0, CMake·CTest 3.28.3
- 기준 — [승인 설계](2026-12-20-02-rock-3a-rga-samples-design.md), [RGA2 메모리 관리 가이드](../../guides/rock-3a-rga-memory.md)
- 실행 — 보드 한 대에서 인터럽트를 구분하기 위해 `superpowers:executing-plans` 및 `superpowers:test-driven-development`로 직접 순차 수행. 체크 항목별 증거는 결과 문서에 기록

## 공통 제약과 파일

| 생성·수정 경로 | 역할 |
| --- | --- |
| `samples/CMakeLists.txt` | C++11, 전역 librga 탐색, 공통 헤더 경로 및 테스트 등록 기반 |
| `samples/common/rga-buffer.h` | `RgaBuffer`의 DMA 할당·CPU 동기화·복사·해제 |
| `samples/rga/resize/{CMakeLists.txt,main.cpp}` | `rga-resize` 실행 파일 및 동명 테스트 |
| `samples/rga/color-convert/{CMakeLists.txt,main.cpp}` | `rga-color-convert` 실행 파일 및 동명 테스트 |
| `samples/rga/rotate/{CMakeLists.txt,main.cpp}` | `rga-rotate` 실행 파일 및 동명 테스트 |
| `samples/README.md`, `PROJECT_OVERVIEW.md`, `docs/guides/rock-3a-rga-memory.md` | 실행 안내, 저장소 구성, 기존 실습과의 연결 |
| `docs/feature/2026-12/2026-12-20-02-rock-3a-rga-samples-result.md` | 실기 검증 결과·제약과 미실행 항목 |

- PC `rock-3a-rga-samples` 브랜치에서 작업. 보드에는 기존 SSH 호스트 키 대조 후 일반 계정으로 `mktemp -d /var/tmp/rock-3a-rga-samples.XXXXXXXX` 아래에 소스만 전송. 자격 증명은 기존 환경 변수로만 사용
- 홈 폴더 예제·전역 라이브러리·커널·부팅 설정 유지. 외부 파일·OpenCV·MPP·RKNN·CPU 대체 경로·바이너리 커밋 제외
- 장치·할당·동기화·연산·검증 오류는 단계별 영어 진단과 0이 아닌 종료 코드 반환. 화소 오류는 첫 불일치 좌표·기대값·실제값 출력. 성공은 연산명·검사 화소 수 출력 및 종료 코드 0
- 각 단계에서 먼저 잘못된 동작을 검출하는 시험을 실행하고 실제 실패 원인 확인 후 정상 구현 적용. 오답 주입은 보드 임시 사본에 한정. 원본에서 기대값과 허용 오차 임의 완화 금지

## 주요 실패 조건

| 조건 | 검출 기준 | 단계 |
| --- | --- | --- |
| 이전 홈 폴더 헤더·라이브러리 의존 | 독립 빌드 성공 및 전역 라이브러리 해석, 모듈 차단 시 구성 실패 | 1·4 |
| 4 GiB 이상 메모리 매핑 또는 DMA 실패 무시 | 예약 힙 사용, 장치 열기 실패 시 테스트 실패, 실제 연산 후 인터럽트 증가 | 1·4 |
| 축소 시 검증 영역 누락 | 검사 건수 1,344 및 내부 화소 오답 검출 | 1 |
| NV12 UV 순서 또는 RGB 채널 뒤바뀜 | 유채색 영역의 채널별 오차 초과 검출 | 2 |
| 회전 방향 반대 또는 행 간격 오류 | 비정사각형의 모든 위치·채널 일치 | 3 |

## 1. 공통 빌드와 크기 변환

- [ ] 작업 전 `git status --short --branch`와 대상 경로 충돌 확인. 보드에서 `uname -mr`, `pkg-config --modversion librga`, `ls -l /dev/rga /dev/dma_heap/reserved`, `grep rga2 /proc/interrupts` 기록
- [ ] `samples/CMakeLists.txt`에서 `find_package(PkgConfig REQUIRED)`, `pkg_check_modules(RGA REQUIRED IMPORTED_TARGET librga)`, `enable_testing()` 적용. C++11 지정 및 `common` 헤더 경로 전달. 각 연산을 추가할 때 `add_subdirectory`로 등록하고 하위 디렉터리에서 `add_executable`, `PkgConfig::RGA` 링크, 동명 `add_test`와 30초 제한 지정
- [ ] 최초 `rga-resize`에서 128×64 RGBA8888 사분면을 빨강·초록·파랑·흰색으로 채움. 64×32 출력은 초기값이 모두 0인 상태로 먼저 검사해 화소 불일치와 CTest 실패 확인
- [ ] 빈 디렉터리를 `PKG_CONFIG_LIBDIR`로 지정하고 `PKG_CONFIG_PATH`를 비운 별도 구성에서 librga 누락 오류 확인. 정상 구성과 캐시 분리
- [ ] `RgaBuffer(size_t bytes)`, `int fd() const`, `bool write(const void*)`, `bool read(void*)` 제공. 생성 시 `/dev/dma_heap/reserved` 열기, `DMA_HEAP_IOCTL_ALLOC`, `mmap` 수행. 실패 시 `fd() == -1`. 복사 생성·대입 금지 및 부분 초기화 실패 포함 자원 정리
- [ ] CPU 전송은 할당 크기만큼만 복사. `DMA_BUF_IOCTL_SYNC`의 START·END에 동일한 READ 또는 WRITE 플래그 사용. `EINTR`·`EAGAIN` 재시도 및 다른 오류 반환 확인
- [ ] 입력·출력을 `wrapbuffer_fd`로 지정. 공통으로 `imcheck` 결과 `IM_STATUS_NOERROR`와 동기 연산 결과 `IM_STATUS_SUCCESS`를 각각 검사. `imresize` 성공 후에만 출력 읽기
- [ ] 출력의 각 32×16 사분면에서 사방 2픽셀 제외. 영역별 28×12, 총 1,344개 화소의 RGBA 전 채널 완전 일치 확인. 별도 사본의 내부 기대 화소 한 개 변경 시 실패 확인
- [ ] 임시 사본에서 예약 힙 경로를 존재하지 않는 경로로 대체해 오류 진단·CTest 실패 확인. 실제 장치 권한 변경 제외
- [ ] `ctest --test-dir build -R '^rga-resize$' --output-on-failure` 1건 통과 후 `feat: rock-3a-rga-samples 예약 DMA 버퍼와 RGA 축소 검증 예제 추가` 커밋

## 2. NV12 색상 변환

- [ ] 128×64 입력을 왼쪽부터 너비 32의 세로 띠 4개로 구성. Y 평면 8,192바이트 뒤에 2×2 화소마다 U·V 한 쌍을 기록한 4,096바이트 평면 배치. RGB888 출력 24,576바이트 할당

| 띠 | Y, U, V | 기대 R, G, B |
| --- | --- | --- |
| 검정 | 16, 128, 128 | 0, 0, 0 |
| 흰색 | 235, 128, 128 | 255, 255, 255 |
| 빨강 | 81, 90, 240 | 255, 0, 0 |
| 파랑 | 41, 240, 110 | 0, 0, 255 |

- [ ] 변환 전 빈 출력이 흰색 띠에서 실패하는지 확인. `RK_FORMAT_YCbCr_420_SP`에서 `RK_FORMAT_RGB_888`로 `imcvtcolor` 호출 시 `IM_YUV_TO_RGB_BT601_LIMIT` 명시
- [ ] 각 띠 사방 2픽셀 제외 후 28×60×4 = 6,720개 화소 검사. 정수 변환 후 채널별 절대 오차 3 이하 확인. 임시 사본에서 U·V를 뒤집은 경우와 기대 R·B를 뒤집은 경우 모두 실패 확인
- [ ] `ctest --test-dir build -R '^rga-color-convert$' --output-on-failure` 1건 통과 후 `feat: rock-3a-rga-samples NV12의 RGB 색상 변환과 채널 검증 추가` 커밋

## 3. 시계 방향 90도 회전

- [ ] 입력 128×64 RGBA8888의 각 좌표에 `(x, y, x ^ y, 255)` 기록. 출력 64×128의 초기값 검사 실패 확인
- [ ] `imcheck`의 다섯 번째 인자와 `imrotate`에 `IM_HAL_TRANSFORM_ROT_90` 지정. 출력 행 너비 64 적용
- [ ] 원본 `(x, y)`와 출력 `(63 - y, x)`의 8,192개 화소 전체 비교. 모서리 `(0,0) → (63,0)`, `(127,63) → (0,127)` 포함. 임시 사본에서 270도 회전 시 실패 확인
- [ ] `ctest --test-dir build -R '^rga-rotate$' --output-on-failure` 1건 통과 후 `feat: rock-3a-rga-samples 직사각형 이미지 회전과 좌표 검증 추가` 커밋

## 4. 새 빌드에서 최종 검증과 문서화

- [ ] 각 커밋 전 해당 경로만 스테이징하고 `git diff --cached --check` 성공 확인. 보드의 별도 빈 디렉터리에 최종 `samples/`만 복사. 소스 해시 일치 및 사용자 지정 검색 경로 해제 확인
- [ ] 아래 명령을 새 디렉터리에서 실행. 세 대상 빌드 성공, CTest 등록 3건·통과 3건·건너뛰기 0건 확인. 각 실행 파일의 `ldd` 결과에서 `/usr/local/lib/librga.so` 확인

```bash
set -eu
cmake -S samples -B build
cmake --build build -j4
ctest --test-dir build -N
ctest --test-dir build --output-on-failure
for op in resize color-convert rotate; do
    exe="./build/rga/$op/rga-$op"
    cmake --build build --target "rga-$op"
    ldd "$exe" | grep -F 'librga.so => /usr/local/lib/librga.so'
    grep 'rga2' /proc/interrupts
    "$exe"
    grep 'rga2' /proc/interrupts
done
```

- [ ] 단독 실행별로 종료 코드 0, 목표 화소 수, 전후 `rga2` CPU별 카운터 합계 증가 확인. 시험 시작 시각 이후의 커널 로그에서 새 메모리 매핑 실패·RGA 제출 오류 확인. 인터럽트 증가만으로 합격 판정 금지
- [ ] `samples/README.md`에 준비 환경·장치 권한·개별 빌드·실행 결과·오류별 점검 방법 기록. `PROJECT_OVERVIEW.md`에서 문서와 샘플 구조 안내. 메모리 가이드에 홈 폴더 없이 실행하는 경로 연결
- [ ] 결과 문서에 보드 환경, 정답·오답 시험, 로드 경로, 인터럽트 증분, 오류 및 검증 한계 기록. PC와 보드의 임시 경로를 확인한 후 이번 작업의 생성물만 정리
- [ ] 문서 링크와 변경 범위 확인 후 `docs: rock-3a-rga-samples 표준 샘플 실행법과 보드 검증 결과 기록` 커밋
- [ ] `superpowers:requesting-code-review` 기준으로 `9815cf2..HEAD`를 한 번 직접 리뷰. 원 요청 충족 여부와 모든 발견 사항 보고 후 사용자 병합 결정 대기
