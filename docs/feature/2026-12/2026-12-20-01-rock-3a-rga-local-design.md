# ROCK 3A RGA 전역 설치와 홈 폴더 예제 전환 설계

## 원 요청

> [$dev-workflow](C:\Users\young\\.agents\skills\dev-workflow\SKILL.md)  기존 RGA 를 /usr/local로 옮기고 검증 하며, 홈폴더에 저장된 예제도 이전한 위치 기준으로 수정보완

- 사용자 선택 — “/usr/local 참조로 샘플만 유지”
- 대상 — Ubuntu 24.04.5 LTS, ROCK 3A Linux ARM64, 커널 `6.1.84-17-rk2410-nocsf`
- 목표 — ARM64 RGA 실파일을 보드의 `/usr/local` 한 곳에서 관리하고 홈 폴더 예제에서 전역 헤더와 공유 라이브러리로 빌드·실행

## 기존 구성과 모듈 이름

- Model Zoo — `~/spike/rknn_model_zoo`의 `3rdparty/librga/Linux/aarch64`. 공통 CMake에서 정적 라이브러리 지정 및 공유 라이브러리 복사. `utils/CMakeLists.txt`의 `imageutils` 대상에서 이미지 처리에 사용
- RKNN Toolkit2 — `~/rknn-toolkit2/rknpu2/examples`의 `3rdparty/rga/libs/Linux/gcc-aarch64`. `rknn_api_demo`, `rknn_internal_mem_reuse_demo`, `rknn_yolov5_demo`의 CMake에서 번들 경로 지정과 설치 시 복사
- 양쪽 `librga.so` SHA-256 `d0f5ae5c18c4c54ccee1d697b60f94507c5827389bb8fe9d4b0a4cb39cdc5972`, SONAME `librga.so`
- 양쪽 `librga.a` SHA-256 `0652d78a12ec14b82a0c07ad1ba980559b6cfadef4084811b9e6c8810618bdb8`
- 헤더 18개 중 5개 상이. Model Zoo의 API 1.10.0과 Toolkit2의 1.10.1 중 공유 라이브러리 내 버전 문자열과 일치하는 Toolkit2의 1.10.1 세트 선택. 실제 버전 및 호환성 검사 통과 조건
- 전역 모듈명 `librga`. 설치 경로 `/usr/local/include/rga/`, `/usr/local/lib/librga.so`, `/usr/local/lib/librga.a`, `/usr/local/lib/pkgconfig/librga.pc`. 기존 로더 및 pkg-config 기본 검색 경로 사용

## 이전 방식과 변경 범위

- 선택안 — 전역 설치와 검증 후 두 저장소의 Linux ARM64 라이브러리 4개 제거. 옛 경로에 심볼릭 링크 미생성. 예제 설치 산출물에도 RGA 재복사 제외
- 대안 — 옛 경로에 링크를 두면 기존 경로 의존을 놓칠 수 있음. 번들 복제본 유지 시 버전이 서로 달라질 수 있음
- 보드의 Linux ARM64 빌드에서 `pkg-config`로 `librga` 탐색. 설치 누락 시 구성 단계에서 실패. 번들 자동 대체 제외. 빌드 임시 경로나 사용자 환경 변수에 의존하지 않는 실행
- Toolkit2의 컴파일러 파일명 기반 ARM64 오판 방지. 보드 기본 컴파일러에서 실제 대상 아키텍처와 포인터 크기로 판별. 기존 Android·32비트 분기와 해당 플랫폼이 공유하는 헤더 원본 보존
- Model Zoo의 Whisper 기본·5s·768 구성은 공통 CMake를 통해 반영. 음성 인식 자체에는 RGA 연산이 없어 이미지 유틸리티와 별도 검증
- 기존 Whisper 소스 수정·사용자 빌드·모델·Toolkit2의 MPP 수정 보존. 커널·RKNN·MPP·GStreamer 설치본 및 다른 플랫폼 예제 수정 제외

## 검증과 복구

- 변경 전 두 저장소의 Git 상태·대상 파일 해시와 전역 경로 충돌 여부 확인. 작업 대상 원본을 저장소 밖에 별도 백업. 사용자 수정과 작업 변경을 분리하고 복구용 차이 기록
- 전역 설치 전 `pkg-config --exists librga` 실패 확인. 설치 후 일반 사용자로 시스템 기본 환경에서 헤더·공유 및 정적 링크 확인. 전역 파일의 해시·소유권·권한 및 런타임 버전 대조
- 입력 패턴을 정해 RGA 크기 변환의 반환값과 출력 화소 확인. `/proc/interrupts`의 `rga2` 카운터 증가 대조. 장치 노드 존재나 예제 종료 코드만으로 가속 성공 판정 금지
- 새 빌드 경로에서 Toolkit2 예제 3종과 Model Zoo 공통 이미지 유틸리티 및 Whisper 구성 확인. 컴파일 의존성·링크 명령·실행 시 로드 경로·임시 설치 결과에서 홈 폴더 RGA 의존 및 복사 부재 확인
- `rknn_create_mem_with_rga_demo`의 `imresize` 결과 검사 누락 보완. 기존 RK3566_RK3568 모델과 입력으로 RGA 연동 추론 검증. 표준 Whisper 인식 결과도 기존 기준과 비교
- 번들 4개 제거 상태에서 최종 검증. 실패 시 이번 작업의 수정 파일과 제거 파일 복원, 전역 신규 파일만 정리 후 로더 캐시 갱신. Git 일괄 초기화 제외
- 성공 시 예제 변경 이력·검증 결과·복원 절차 기록. 향후 원본 저장소를 다시 체크아웃하면 번들 파일이 복원될 수 있으므로 변경 이력 보존
