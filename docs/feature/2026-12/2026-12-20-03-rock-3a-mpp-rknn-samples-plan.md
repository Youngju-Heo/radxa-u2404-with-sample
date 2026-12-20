# ROCK 3A 표준 샘플 2차 상세계획 — MPP와 RKNN

## 원 요청

> 샘플 프로젝트에, 나머지 2가지 가속 기능에 대한 테스트로 함께 포함 하면 어떨까요?
>
> 그리고, 홈 폴더에 docs, samples 만 home 에 직접 복사 하도록 변경할께요
>
> 좋아요
>
> 재배포 조건을 확인한 뒤 허용되는 파일만 Git에 포함
>
> 적절한 라이센스 조건에 맞게 라이센스를 제안 해주세요. 적어도 Apache 2.0정도면 어떨까 생각 합니다.
>
> MIT면 가장 좋고

- 목표 — [승인 설계](2026-12-20-03-rock-3a-mpp-rknn-samples-design.md)에 따라 ROCK 3A에서 CTest 한 번으로 RGA 3종·MPP H.264 왕복·RKNN MobileNet 추론 판정
- 구성 — 기존 CMake에 독립 C++ 실행 파일 두 개 추가. 각 프로그램에서 입력 준비·가속기 호출·결과 검증 수행. CTest에 실행 파일과 같은 이름으로 등록
- 환경 — RK3568, Ubuntu 24.04.5 arm64, 커널 `6.1.84-17-rk2410-nocsf`, C++11, CMake 3.16 이상, MPP 1.3.10, 전역 RKNN 런타임, libjpeg 2.1.5
- 실행 — 한 보드의 가속기별 인터럽트를 구분하기 위해 `superpowers:executing-plans`와 `superpowers:test-driven-development`로 직접 순차 진행. 체크 항목별 실기 근거는 결과 문서에 기록

## 공통 제약과 변경 파일

- 기준 — `rock-3a-mpp-rknn-samples` 브랜치. RGA 실행 파일명·예약 DMA·화소 기준과 기존 전역 설치 유지. 별도 SDK 복사, 자동 다운로드, 커널·부팅 설정 변경 제외
- 시험 — 일반 사용자로 보드 임시 경로에서 먼저 검증. 오류 주입은 임시 사본에 한정. 각 CTest 제한 시간 30초, 실패 시 영어 진단과 0 이외의 종료 코드. 시험 누락·건너뛰기·허용 오차 완화 금지
- 배포 — PC 원본에서 보드 `~/docs`와 `~/samples`로 직접 복사. 빌드는 `~/samples/build`에서 수행. 기존 개발 폴더 및 별도 프로젝트 상위 폴더 생성 제외

| 경로 | 변경 및 책임 |
| --- | --- |
| `samples/LICENSE`, `samples/.gitignore` | MIT 고지 신설, 로컬 시험 자료와 빌드 추적 제외 |
| `samples/CMakeLists.txt` | MPP·RKNN 하위 경로 등록. 기존 RGA 전용 함수 유지 |
| `samples/mpp/h264-roundtrip/{CMakeLists.txt,main.cpp}` | MPP 의존성 탐색, 인코딩·디코딩·화질 검사 |
| `samples/rknn/mobilenet/{CMakeLists.txt,main.cpp}` | RKNN·JPEG 탐색, 입력 경로 전달, 추론·분류 결과 검사 |
| `samples/README.md`, `PROJECT_OVERVIEW.md` | 라이선스 범위, 필요 파일과 권한, 전체·개별 실행, 실패 진단 |
| `docs/feature/2026-12/2026-12-20-03-rock-3a-mpp-rknn-samples-result.md` | 시험 결과·제약·배포 내역과 복구 절차 |

## 중점 확인 사항

| 실패 조건 | 검출 기준 | 단계 |
| --- | --- | --- |
| 모델이나 사진이 Git에 포함되거나 다른 사본으로 대체됨 | 추적 0건, 전송 전후 각각 설계 해시 일치 | 1·4 |
| 디코더 정렬 여백과 색차 평면의 시작 위치 혼동 | 여백 포함 시험 통과, U·V 역전 시 실패 | 2 |
| 마지막 프레임과 종료 신호가 동시에 도착하거나 종료 신호가 누락됨 | 마지막 영상까지 총 8장 집계, 미종료 시 제한 시간 안에 실패 | 2 |
| 입력 파일 누락·손상 또는 잘못된 JPEG 크기 | 해당 경로와 오류 단계 표시, 나머지 4건 실행 가능 | 3 |
| 비정상 점수 또는 상위 5개가 같아도 1위가 바뀜 | 유한성·1위·집합을 각각 검사하고 오류 반환 | 3 |

## 1. 라이선스와 시험 자료 분리

- [ ] 기존 `~/samples/build`의 `ctest -N`으로 RGA 3건 확인. `mktemp -d`로 만든 보드 시험 경로에 추적 중인 샘플만 복사하고 현재 홈 파일 해시와 비교해 배포 전 차이 기록
- [ ] PC에서 `git check-ignore --no-index samples/rknn/assets/mobilenet_v1.rknn samples/rknn/assets/dog_224x224.jpg samples/build/CMakeCache.txt`의 적용 전 결과 확인
- [ ] `samples/.gitignore`에 `/rknn/assets/`와 `/build/` 추가. 같은 명령에서 세 경로가 모두 출력되고 `git ls-files -- samples/rknn/assets samples/build`가 비어 있는지 확인
- [ ] `samples/LICENSE`에 [MIT 영문 원문](https://opensource.org/license/mit)과 `Copyright (c) 2026 radxa-u2404 contributors` 수록. `samples/README.md`에 자체 샘플·CMake·사용 안내로 적용 범위 한정. SDK·헤더·런타임·모델·사진 및 운영 문서 제외 명시
- [ ] PC `%LOCALAPPDATA%\radxa-backups\home-20261220-1229\home-projects.tar.zst`의 SHA-256을 같은 폴더의 `sha256sum.txt`와 대조한 후 [설계의 두 경로](2026-12-20-03-rock-3a-mpp-rknn-samples-design.md#모델과-사진의-배포)만 저장소 밖 임시 위치에 추출. 파일별 SHA-256 대조 후 보드 시험본 `samples/rknn/assets/`로 파일명만 유지해 전송 및 재대조
- [ ] 지정 파일만 커밋 — `docs: rock-3a-mpp-rknn-samples 자체 샘플 MIT 고지와 외부 시험 자료 제외 규칙 추가`

## 2. MPP H.264 왕복

- [ ] `mpp/h264-roundtrip` 등록. 하위 CMake에서 `pkg_check_modules(MPP REQUIRED IMPORTED_TARGET rockchip_mpp)`와 `PkgConfig::MPP` 사용. `int main()` 실행 파일과 CTest 이름은 `mpp-h264-roundtrip`
- [ ] `main.cpp`에서 `bool checkFrame(MppFrame frame, int index)`와 종료 판정부터 작성. `count == 8 && encoderEos && decoderEos` 및 오류·폐기 0건 요구. 출력이 없는 상태에서 아래 개별 시험의 실제 실패 확인
- [ ] `int main()`에서 640×384 NV12 8장 생성. 프레임 번호 `i = 0..7`에 대해 Y는 `32 + 24*i`, 좌우 절반의 (U,V)는 (80,176)과 (176,80) 사용. 매 프레임의 메모리는 인코더 소비 시점까지 유지
- [ ] MPP AVC 인코더와 디코더 초기화. `MPP_ENC_SET_CFG`로 입력 형식·크기 설정, `MPP_ENC_GET_HDR_SYNC`로 헤더 확보. `encode_put_frame`·`encode_get_packet`에서 마지막 프레임의 종료 신호까지 수신
- [ ] `decode_put_packet`·`decode_get_frame` 송수신과 `MPP_DEC_SET_INFO_CHANGE_READY` 처리. 영상과 종료가 함께 오면 영상부터 검사. 대기 기한 20초와 유한한 API 대기 적용. 모든 경로에서 프레임·패킷·버퍼·설정·컨텍스트 해제
- [ ] NV12 표시 크기와 오류 플래그 검사. 실제 가로·세로 stride로 UV 시작점 계산. 좌우 영역별 테두리 8픽셀과 패딩을 제외한 Y·U·V 48개 평균 각각 `abs(mean - reference) <= 8` 확인
- [ ] 보드 시험본 `samples/`에서 아래 명령으로 정상 왕복 8장과 양쪽 종료 신호, 기존 RGA 포함 총 4건 통과 확인

```bash
cmake -S . -B build
cmake --build build -j4
(cd build && ctest -V -R '^mpp-h264-roundtrip$')
(cd build && ctest --output-on-failure)
```

- [ ] 임시 사본에서 정렬 여백을 늘린 합성 프레임 통과 확인. U·V 교환, 인접 프레임 순서 역전, 마지막 장 누락, 종료 신호 누락을 각각 주입해 개별 실패 확인
- [ ] 지정 파일만 커밋 — `feat: rock-3a-mpp-rknn-samples MPP H.264 왕복과 프레임별 화질 검사 추가`

## 3. RKNN MobileNet 추론

- [ ] `rknn/mobilenet` 등록. `find_path`와 `find_library`로 `rknn_api.h`와 `rknnrt` 탐색 후 누락 시 `FATAL_ERROR` 처리. `find_package(JPEG REQUIRED)`와 `JPEG::JPEG` 사용
- [ ] `rknn-mobilenet`의 `int main(int argc, char** argv)`에 모델과 JPEG 경로를 순서대로 전달. CTest는 `samples/rknn/assets/` 기준 절대 경로 사용. 파일 존재 검사는 실행 시 수행
- [ ] `bool checkScores(const float* scores, size_t count)`부터 작성. 전 원소 유한성, `top[0] == 156`, 상위 5개 인덱스의 오름차순 결과 `{155, 156, 205, 284, 285}` 확인. 빈 출력으로 아래 시험이 실패하는지 확인
- [ ] JPEG의 크기와 형식을 확인하고 224×224 RGB 3채널로 디코딩. libjpeg 오류를 호출부로 반환하고 자원 해제. 모델 읽기 크기·반환값 검증 후 `rknn_init` 실행
- [ ] `rknn_query`로 입력·출력 각 1개, 입력 배치 1과 224×224×3, 출력 분류 벡터와 원소 수 확인. `rknn_inputs_set`에 UINT8 NHWC 전달. `rknn_run` 후 `rknn_outputs_get`의 float 출력 크기를 확인하고 순위·점수 출력
- [ ] 출력 해제와 컨텍스트 종료를 오류 경로에도 적용. 아래 명령으로 상위 클래스 기준 통과 및 CTest와 직접 실행 결과 일치 확인

```bash
cmake -S . -B build
cmake --build build -j4
(cd build && ctest -V -R '^rknn-mobilenet$')
./build/rknn/mobilenet/rknn-mobilenet rknn/assets/mobilenet_v1.rknn rknn/assets/dog_224x224.jpg
```

- [ ] 임시 사본에서 모델·사진을 각각 누락해 전체 빌드 성공 및 CTest 4건 통과·RKNN 1건 실패 확인. 손상 JPEG와 다른 해상도 입력의 실패 확인
- [ ] 임시 점수 입력에서 2~5위끼리 교환 시 통과, 1·2위 교환·상위 집합 변경·NaN 삽입 시 각각 실패 확인. 기준과 실기 결과가 다르면 디코딩 차이와 모델 형상부터 조사
- [ ] 지정 파일만 커밋 — `feat: rock-3a-mpp-rknn-samples RKNN MobileNet 추론과 상위 클래스 검사 추가`

## 4. 통합 시험과 홈 배포

- [ ] `samples/README.md`와 `PROJECT_OVERVIEW.md`에 기존 RGA 개별 사용법 유지. 새 시험의 경로·합격 기준·장치 권한·원본 출처·해시·오프라인 준비 절차·실패 진단 반영
- [ ] 새 임시 빌드에서 MPP·RKNN·JPEG 탐색을 각각 차단해 구성 실패 확인. 정상 환경에서 임시 시험본의 `samples/`로 이동해 아래 명령 중 `cmake`부터 실행. 5건 등록·5건 통과·건너뛰기 0건 확인
- [ ] 보드와 원본의 변경 전 해시 대조. 이전 배포 이후 사용자 변경은 보존하고 충돌 파일 덮어쓰기 중단. 변경 대상의 원본과 이전 빌드는 홈 밖 임시 경로에 보관
- [ ] 검증한 소스·안내·라이선스와 별도 자산을 홈에 직접 배치. 이전 빌드의 캐시를 재사용하지 않고 `~/samples`에서 다음 명령 실행

```bash
cd ~/samples
cmake -S . -B build
cmake --build build -j4
(cd build && ctest -N && ctest -V)
```

- [ ] 개별 실행 전후 `grep -E 'rga2|rkvenc|rkvdec|fde40000.npu' /proc/interrupts` 합계와 시험 구간의 커널 오류 확인. 인터럽트는 시스템 누적값으로 결과 판정의 보조 자료로만 사용
- [ ] `ldd`에서 RGA와 MPP는 `/usr/local/lib`, RKNN은 `/usr/lib/librknnrt.so`의 실경로로 해석되는지 확인. 이전 SDK 경로와 미해결 라이브러리 0건 확인
- [ ] 실패 시 이번 배포 파일만 복구하고 RGA 3건 재확인. 성공 시 이번 작업의 임시 파일만 제거. PC 백업 원본 보존
- [ ] 실기 결과 문서에 실제 버전·검사값·오류 주입·한계 기록. 보드의 `~/docs`에 문서 반영 후 추적 파일과 별도 자산의 해시 확인. 홈의 일반 항목은 `docs`와 `samples`만 유지
- [ ] 문서 링크, `git diff --check`, Git 추적 파일 목록 검사. 외부 바이너리·보드 빌드·개인 설정 제외 확인
- [ ] 지정 문서만 커밋 — `docs: rock-3a-mpp-rknn-samples 보드 실행 절차와 가속 시험 5종 결과 기록`
- [ ] 구현 종료 후 전체 브랜치 최종리뷰 1회. 원 요청 충족 여부와 모든 발견 사항 보고 후 수정·병합 결정 대기
