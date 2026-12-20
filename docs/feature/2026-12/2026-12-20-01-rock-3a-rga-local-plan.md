# ROCK 3A RGA 전역 설치와 홈 폴더 예제 전환 상세계획

## 원 요청

> [$dev-workflow](C:\Users\young\\.agents\skills\dev-workflow\SKILL.md)  기존 RGA 를 /usr/local로 옮기고 검증 하며, 홈폴더에 저장된 예제도 이전한 위치 기준으로 수정보완

- 목표 — “/usr/local 참조로 샘플만 유지” 선택에 따라 Linux ARM64 RGA 원본 4개를 전역 한 세트로 통합하고 번들 없이 빌드·가속·추론 성공 확인
- 구성 — 보드의 기존 1.10.1 바이너리와 Toolkit2 헤더 사용. 예제는 `pkg-config`로 공유 라이브러리 연결. 기존 사용자 변경 보존
- 환경 — Ubuntu 24.04.5 LTS, `6.1.84-17-rk2410-nocsf`, SSH, Git, CMake 3.28.3, GCC, pkg-config, ldconfig
- 기준 — [승인 설계](2026-12-20-01-rock-3a-rga-local-design.md). 보드 한 대에서 `superpowers:executing-plans`와 `superpowers:test-driven-development`로 순차 직접 실행. 단계별 증거는 결과 문서에 기록

## 공통 제약과 파일

- `Z=$HOME/spike/rknn_model_zoo`, `T=$HOME/rknn-toolkit2`, `E=$T/rknpu2/examples`, `W=$Z/examples/whisper`
- 생성 — `/usr/local/include/rga/` 헤더 18개, `/usr/local/lib/librga.so`, `/usr/local/lib/librga.a`, `/usr/local/lib/pkgconfig/librga.pc`
- 수정 — `$Z/3rdparty/CMakeLists.txt`, `$E/{rknn_api_demo,rknn_internal_mem_reuse_demo,rknn_yolov5_demo}/CMakeLists.txt`, `$E/rknn_api_demo/src/rknn_create_mem_with_rga_demo.cpp`
- 제거 — `$Z/3rdparty/librga/Linux/aarch64/librga.{so,a}`, `$E/3rdparty/rga/libs/Linux/gcc-aarch64/librga.{so,a}`. 링크 미생성
- 보존 — Android·32비트 분기 및 공용 헤더, Whisper 수정본과 기존 빌드·모델, 변경된 Toolkit2 MPP 두 파일. 커널·RKNN·MPP·GStreamer 변경 및 재부팅 제외
- 일반 계정으로 빌드·시험·Git 작업 수행. 전역 배치와 복구 및 로더 캐시 갱신에만 sudo 사용. 자격 증명·바이너리·원시 로그의 PC 저장소 커밋 제외

## 주요 실패 조건

| 조건 | 통과 기준 | 단계 |
| --- | --- | --- |
| 경로 충돌 또는 기존 수정 혼입 | 대상 원본 복원 가능 및 사용자 변경 해시 동일 | 1·4 |
| 서로 다른 버전의 헤더 혼용 | 전역 헤더 18개 일치 및 1.10.1 호환 검사 통과 | 1 |
| ARM64 오판 또는 번들 재사용 | 기본 컴파일러로 ELF AArch64 생성, 전역 모듈 미탐색 시 구성 실패 | 2·3 |
| 연산 실패 무시 또는 가로·세로 뒤바뀜 | RGA 인터럽트·화소 일치, 직사각형 크기 유지, 실패 시 추론 중단 | 1·3 |
| 설치 시 재복사 또는 과거 빌드에만 의존 | 번들 제거 후 새 빌드와 임시 설치본의 전역 경로 확인 | 4 |

## 1. 변경 전 보호와 전역 RGA 검증

- [ ] COM3에서 대조한 기존 SSH 호스트 키 고정. `uname -r`, `uname -m`, `/dev/rga` 사용자 읽기·쓰기, `/proc/interrupts`의 `rga2` 행 확인
- [ ] 양쪽 `git status --short` 및 HEAD 기록. 대상 파일의 로컬 변경·스테이징 충돌 확인. 두 저장소에서 기존 작업을 유지한 채 `rock-3a-rga-local` 브랜치 생성. 기존 동명 브랜치 덮어쓰기 금지
- [ ] 작업마다 `umask 077`로 보드 저장소 밖에 `B=$(mktemp -d /var/tmp/rock-3a-rga-backup.XXXXXXXX)`, `S=$(mktemp -d /var/tmp/rock-3a-rga-test.XXXXXXXX)` 생성. `$B`에 홈 기준 대상 원본 9개와 양쪽 헤더·보존할 사용자 수정의 해시 기록. 원본 9개 별도 추출 후 `sha256sum -c` 전부 성공 확인
- [ ] 양쪽 바이너리 SHA-256과 SONAME을 설계와 대조. 전역 4개 대상 경로에 기존 파일·링크가 있으면 덮어쓰기 중단. `pkg-config --exists librga` 실패 및 `ldconfig -p`의 librga 부재 확인
- [ ] `$S/rga-check.cpp`에 `im2d.h` 사용 시험 작성. 설치 전 시스템 기본 검색만으로 컴파일 실패 확인. `imcheckHeader()` 양수 및 `querystring(RGA_ALL)`의 라이브러리 API 1.10.1 확인. GPU·RGA 하드웨어 버전과 구분
- [ ] 시험 입력은 128×64 RGBA 4분면별 서로 다른 단색, 출력은 64×32. `wrapbuffer_virtualaddr`, `imcheck` 결과 `IM_STATUS_NOERROR`, 동기 `imresize` 결과 `IM_STATUS_SUCCESS` 확인. 경계 2픽셀을 제외한 내부 화소 전수 비교 및 시험 전후 `rga2` CPU별 합계 증가 확인
- [ ] Toolkit2 `$E/3rdparty/rga/include/`의 일반 파일 18개와 `libs/Linux/gcc-aarch64/`의 두 파일 사용. `librga.pc`에 `prefix=/usr/local`, `Name: librga`, 설명, `Version: 1.10.1`, `Cflags: -I/usr/local/include/rga`, `Libs: -L/usr/local/lib -lrga` 지정. `pkg-config --validate` 성공 확인
- [ ] 검증한 파일만 root 소유로 설치. 디렉터리 0755, 헤더·정적 라이브러리·pc 0644, 공유 라이브러리 0755. 설치 목록과 해시 보관 후 `ldconfig` 실행. 원본 바이트 및 권한 대조
- [ ] 사용자 지정 검색 환경을 해제한 일반 계정에서 아래 두 실행 모두 성공 확인. 공유본은 `ldd`에서 `/usr/local/lib/librga.so` 확인. 정적본은 RGA만 정적 연결하고 `NEEDED`에 librga 없음 확인

```bash
cd "$S"
test "$(pkg-config --modversion librga)" = 1.10.1
test "$(pkg-config --variable=pcfiledir librga)" = /usr/local/lib/pkgconfig
g++ -std=c++11 rga-check.cpp $(pkg-config --cflags --libs librga) -o rga-shared
g++ -std=c++11 rga-check.cpp $(pkg-config --cflags librga) /usr/local/lib/librga.a -pthread -ldl -o rga-static
timeout 15 ./rga-shared
timeout 15 ./rga-static
```

## 2. Model Zoo 공통 빌드 전환

- [ ] 기존 `$W/cpp`를 `cmake -S "$W/cpp" -B "$S/z-before" -DTARGET_SOC=rk356x -DCMAKE_EXPORT_COMPILE_COMMANDS=ON`으로 구성. 이미지 유틸리티의 번들 헤더와 설치 스크립트의 RGA 복사 규칙 검출로 전역 전용 검사 실패 확인
- [ ] `$Z/3rdparty/CMakeLists.txt`에서 Linux, 대상 프로세서 aarch64 또는 arm64, 포인터 8바이트인 경우에만 `find_package(PkgConfig REQUIRED)` 및 `pkg_check_modules(RGA REQUIRED IMPORTED_TARGET GLOBAL librga)` 적용
- [ ] 형제 디렉터리 `utils`에서 사용할 `LIBRGA=PkgConfig::RGA`, `LIBRGA_INCLUDES=${RGA_INCLUDE_DIRS}`를 부모 범위로 전달. 전역 분기의 RGA 복사 제외. 다른 플랫폼은 기존 규칙 유지
- [ ] 새 구성 디렉터리에서 `PKG_CONFIG_LIBDIR="$S/empty"`와 빈 `PKG_CONFIG_PATH`로 librga 탐색을 차단하고 원본 번들이 있어도 librga 누락으로 구성 실패 확인. 시험 전에 `mkdir -p "$S/empty"` 실행. 정상 환경으로 복원 후 4단계와 분리한 임시 경로에서 같은 방식으로 `imageutils`와 Whisper 빌드 확인

## 3. Toolkit2 예제 3종 전환과 오류 처리

- [ ] 각 예제 기본 컴파일러 구성에서 `armhf` 오판 또는 번들 RGA 경로 검출 확인. 변경 전 기준 실행은 `CC=aarch64-linux-gnu-gcc CXX=aarch64-linux-gnu-g++`로 별도 빌드. 4단계 MobileNet 입력의 Top5와 종료 코드 저장
- [ ] `$S/resize-fail.cpp`에 `IM_STATUS imresize(rga_buffer_t src, rga_buffer_t dst, double, double, int, int, int*)` 대역 작성. 시험용 실행 파일에만 별도 링크. `src.width`·`src.height` 기록 후 `IM_STATUS_FAILED` 반환. 320×160 RGB PPM 입력의 폭·높이 역전과 오류 후 추론 시도 재현. 운영 라이브러리 교체 제외
- [ ] 예제 3종 CMake에서 2단계와 같은 Linux ARM64 조건을 기존 컴파일러명 판정보다 우선 적용. RKNN·OpenCV 경로도 aarch64로 선택. RGA는 `pkg_check_modules(RGA REQUIRED IMPORTED_TARGET librga)` 및 `RGA_LIB=PkgConfig::RGA` 사용. 번들 include·설치 복사 규칙은 다른 플랫폼에만 적용
- [ ] `rknn_create_mem_with_rga_demo.cpp`의 `stbi_load`에 폭·높이 순으로 전달. `imresize` 실패 시 영어 오류 출력, 입력 메모리·RKNN 컨텍스트·이미지 해제 후 0이 아닌 값 반환. 기존 `imcheck` 실패도 같은 정리 경로 사용
- [ ] 대역 시험에서 320×160 및 오류 출력·비정상 종료·Top5 미출력 확인. 실제 실행 파일은 대역 제거 후 새로 빌드. 예제별 librga 탐색 차단 시 CMake 실패 확인. 정상 환경에서 3종 별도 빌드 및 4단계의 MobileNet 실행 성공 확인

## 4. 번들 제거 및 인수 시험

- [ ] 전역 연산 및 예제 전환 시험 통과 후 원본 4개의 해시 재대조. 두 저장소에서 해당 경로만 제거. 각 경로의 `test ! -e` 및 `test ! -L` 성공 확인
- [ ] 6개 소스에 각각 새 빌드·설치 디렉터리 사용. Model Zoo는 `$W/{cpp,cpp5s,cpp768}`와 `soc=rk356x`, Toolkit2는 변경한 예제 3개와 `soc=RK3566_RK3568` 사용. `src`는 각 소스 디렉터리, `name`은 해당 디렉터리명

```bash
cmake -S "$src" -B "$S/build/$name" -DCMAKE_BUILD_TYPE=Release \
  -DTARGET_SOC="$soc" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build "$S/build/$name" --parallel 2
cmake --install "$S/build/$name" --prefix "$S/install/$name"
```

- [ ] 빌드 의존성·컴파일 명령·링크 명령 및 설치 트리에서 이전 RGA 경로와 복사본 부재 확인. `imageutils`는 정적 타깃이므로 전역 헤더 의존성 검사. 실제 RGA 호출 바이너리는 `readelf -h -d`와 `ldd`로 AArch64, `librga.so`, 전역 해석 및 누락 없음 확인. 호출이 없는 실행 파일의 불필요한 링크 강제 제외
- [ ] `$S/install/rknn_api_demo`에서 `timeout 60 ./rknn_create_mem_with_rga_demo model/RK3566_RK3568/mobilenet_v1.rknn model/dog_224x224.jpg 1` 실행. 정상 종료·기존 Top5 클래스 순서 일치 확인. 320×160 입력 추가 실행으로 크기 변환 성공과 RGA 인터럽트 증가 확인
- [ ] `$S/install/cpp`에서 `timeout 180 ./rknn_whisper_demo model/whisper_encoder_base_20s.rknn model/whisper_decoder_base_20s.rknn en model/test_en.wav` 실행. 동일 입력의 기존 영문 인식 결과와 일치 확인. 5s·768은 빌드와 설치까지만 확인
- [ ] 전역 시험 재실행 및 사용자 수정 해시 대조. 두 저장소에서 해당 경로만 `git diff --cached --check` 후 각각 `build: rock-3a-rga-local Model Zoo 이미지 유틸리티의 전역 RGA 연결`, `fix: rock-3a-rga-local Toolkit2 예제의 전역 RGA 연결과 크기 변환 오류 처리`로 커밋. 작성자 미설정 시 해당 커밋에만 Codex 작업자 식별 사용. 전역 Git 설정 변경·원격 전송 제외

## 5. 복구와 결과 기록

- [ ] 실패 원인과 진행 지점 기록. 복구가 필요하면 수정한 경로만 작업 전 백업과 대조해 복원. 커밋 후에는 해당 변경만 되돌리는 커밋 사용. 사용자 변경과 충돌 시 덮어쓰기 금지. 전역 신규 파일은 설치 목록·해시 일치분만 제거하고 빈 신규 디렉터리만 정리 후 `ldconfig` 및 원래 경로 확인
- [ ] 성공 시 두 저장소의 기준·최종 커밋과 해당 변경 패치를 `$B`에 보관. 임시 경로 자동 정리에 대비해 백업과 복구 자료를 PC의 `%LOCALAPPDATA%\radxa-backups\rga-local-<실행시각>\`에 복제 후 해시 대조. 작업용 `$S`만 경로 확인 후 정리. 기존 빌드 결과물에 남을 수 있는 과거 경로는 새 빌드 방법으로 안내
- [ ] PC의 `docs/feature/2026-12/2026-12-20-01-rock-3a-rga-local-result.md`에 파일·해시·테스트 결과·한계·백업 위치·복구 절차 기록. 문서만 `git diff --cached --check` 후 `docs: rock-3a-rga-local RGA 설치와 예제 실기 검증 결과 기록`으로 커밋
- [ ] `superpowers:requesting-code-review` 기준으로 PC의 `e1383a7..HEAD`와 보드 두 저장소의 변경을 함께 한 번 직접 리뷰. 원 요청 충족 판정 및 발견 사항 보고 후 병합 여부 확인
