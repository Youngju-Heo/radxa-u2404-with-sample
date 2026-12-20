# ROCK 3A 표준 샘플 2차 설계 — MPP와 RKNN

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

## 목적과 범위

- ROCK 3A의 OS·커널·라이브러리 변경 후 일반 사용자 계정에서 CTest 한 번으로 RGA 3종과 MPP·RKNN 각 1종 확인
- [기존 RGA 예제](../../../samples/README.md)의 실행 파일명·화소 기준·예약 DMA 처리 유지
- 새 예제는 각각 독립 실행. 장치 간 통합 처리, 성능 측정, 장시간 부하, 드라이버 교체는 범위에서 제외
- 보드에서 확인한 환경 — Ubuntu 24.04.5 arm64, 커널 `6.1.84-17-rk2410-nocsf`, MPP 1.3.10, 전역 RKNN 헤더와 런타임, libjpeg 2.1.5
- 기존 홈 개발 폴더 5개 삭제 상태 유지. 보드에는 `~/docs`와 `~/samples`를 직접 배치하고 `~/samples/build` 사용

## 구현 방식과 모듈 이름

- 채택 — 기존 C++11·CMake 3.16·CTest 구조에 독립 실행 파일 2개 추가. 각 가속기 API의 반환값과 실제 결과를 함께 검사하고 실패 단계를 구분
- 대안 — 설치된 MPP 명령행 도구와 SDK 데모 조합은 초기 코드가 적지만 도구별 출력 형식과 별도 데모 빌드에 의존. 기존 개발 폴더 없이 반복 실행하는 목적에 부적합
- `samples/CMakeLists.txt`에서 5종을 기본 등록. `pkg-config`로 `rockchip_mpp`, CMake로 `rknn_api.h`·`librknnrt.so`와 JPEG 탐색. 필수 개발 파일 누락 시 원인을 밝히고 구성 실패
- `samples/mpp/h264-roundtrip/main.cpp`와 하위 CMake 설정 — 실행 파일 및 CTest 이름 `mpp-h264-roundtrip`
- `samples/rknn/mobilenet/main.cpp`와 하위 CMake 설정 — 실행 파일 및 CTest 이름 `rknn-mobilenet`. CTest에서 모델과 사진의 경로를 인자로 전달
- 가속기별 링크 분리. 새 예제에서 RGA·OpenCV·외부 명령 실행 및 네트워크 접속 불필요

## MPP H.264 왕복 시험

- 메모리에서 640×384 NV12 프레임 8장 생성. 순서를 구분할 수 있도록 프레임별 휘도와 영역별 색차를 달리한 고정 패턴 사용
- `/usr/local/lib/librockchip_mpp.so`의 인코더와 디코더 사용. H.264 설정 헤더와 프레임 전달, 해상도 변경 통지 처리, 입력 종료 후 남은 프레임 수신
- 합격 기준 — 디코딩 결과 8장, 순서·표시 크기·종료 신호 일치, 오류 및 폐기 프레임 0장
- 손실 압축을 고려해 가로·세로 정렬 여백과 영역 경계 8픽셀 제외. 각 프레임 영역별 Y·U·V 평균과 입력 기준값의 절대 차이 각각 8 이하를 제안 기준으로 적용
- 프레임 누락·순서 반전·색차 불일치·종료 지연을 실패로 판정. 대기 시간 제한 및 모든 종료 경로에서 MPP 자원 해제

## RKNN MobileNet 시험

- `~/samples/rknn/assets/`의 RK3566·RK3568용 `mobilenet_v1.rknn`과 `dog_224x224.jpg` 사용
- JPEG를 224×224 RGB로 디코딩하고 모델의 입력 개수·크기·채널 및 출력 형상 확인. `/usr/lib/librknnrt.so`로 추론 후 유한한 점수와 상위 5개 클래스 검사
- [이전 보드 기준](2026-12-20-01-rock-3a-rga-local-result.md) 적용 — 최상위 인덱스 156 및 상위 5개 집합 {156, 155, 205, 284, 285} 일치. 디코더별 반올림을 고려해 나머지 4개의 순위와 점수는 기록만 수행
- 모델·사진 누락, 잘못된 크기, 추론 오류, 기준 불일치 시 실패. JPEG 처리 오류를 포함한 모든 종료 경로에서 출력과 컨텍스트 해제

## 라이선스 제안

- 권장 — 권리자가 배포 권한을 가진 자체 작성 C++ 샘플·CMake 파일과 그 사용 안내에 [MIT](https://opensource.org/license/mit) 적용. 복사본과 실질적 부분에 저작권·허락 고지 유지. 소스 재사용과 수정·상업적 이용을 간단하게 허용하려는 목적에 적합
- 대안 — 기여자의 명시적인 특허 허여가 중요한 경우 [Apache-2.0](https://www.apache.org/licenses/LICENSE-2.0) 3·4절 적용 검토. 수정 사실 표시 및 배포물에 해당하는 NOTICE 고지 유지 필요. MIT에는 같은 형태의 명시적 특허 허여 조항 없음
- 적용 위치 제안 — `samples/LICENSE`에 MIT 영문 원문과 실제 권리자 고지 수록. 샘플만 복사해도 고지 동봉. `samples/README.md`에 적용 범위와 외부 의존성 구분. 프로젝트 운영 기록·기존 문서 전체의 일괄 재허가 제외
- 권리자 표기 확정 후 라이선스 파일 추가. 제3자 예제 코드를 복제하지 않고 설치된 개발 환경의 공개 API를 이용하는 자체 예제 작성
- 보드에서 확인한 `im2d.h`와 `rk_mpi.h`에는 Apache-2.0, `rknn_api.h`에는 Rockchip 독점 고지, `jpeglib.h`에는 별도 배포 조건 안내 존재. 헤더별 고지를 라이브러리 전체의 배포 허가로 확대 해석하지 않음
- SDK 헤더·라이브러리·드라이버·모델·사진과 제3자 자료는 자체 MIT 적용 대상에서 제외. 저장소에 동봉하지 않고 보드에 설치된 라이브러리 사용. 실행 파일 및 SDK의 외부 배포는 이번 범위에서 제외

## 모델과 사진의 배포

- 확인 기준 — 기존 Toolkit2 원본 커밋 [59a913d](https://github.com/airockchip/rknn-toolkit2/tree/59a913d172e7f5ff03c9076e2ec7b1b1288ffd08/rknpu2/examples/rknn_api_demo/model)의 두 파일과 기존 보드 파일의 SHA-256 일치
- [SDK 라이선스](https://github.com/airockchip/rknn-toolkit2/blob/59a913d172e7f5ff03c9076e2ec7b1b1288ffd08/LICENSE) 1.1·1.3절의 수정·파생물 배포 범위 및 2.2·2.3절의 제3자 조건 확인. [예제 안내](https://github.com/airockchip/rknn-toolkit2/blob/59a913d172e7f5ff03c9076e2ec7b1b1288ffd08/rknpu2/examples/rknn_api_demo/README.md)에는 실행법과 모델 출처 기재. 두 원본의 독립 재배포 허용 근거 미확인
- 두 바이너리 모두 Git에서 제외. 저장소에는 해당 경로의 무시 규칙과 출처·준비 절차·아래 해시 기록. 자동 다운로드 및 빌드 결과에 원본 복제 금지
- 구현 시 PC 백업 `home-20261220-1229/home-projects.tar.zst`의 `rknn-toolkit2/rknpu2/examples/rknn_api_demo/model/`에서 다음 두 파일만 골라 보드에 배치. 복사 전후 해시 확인 및 기존 파일 충돌 시 덮어쓰기 중단

| 백업 내 상대 경로 | SHA-256 |
| --- | --- |
| `RK3566_RK3568/mobilenet_v1.rknn` | `92b36515616fc568ddc573f07a345cf28441efe0d24ecc9b98051fe8bcfad980` |
| `dog_224x224.jpg` | `c350299c6283d5f62fecf1f845b6b3be9aafec8dff528ca09a129990f0a584b0` |

## 인수 조건과 배포

```bash
cd ~/samples
cmake -S . -B build
cmake --build build -j4
(cd build && ctest -V)
```

- 깨끗한 빌드와 최종 홈 경로에서 등록 5건·성공 5건·건너뛰기 0건. 개별 제한 시간 30초, 오류 시 영어 진단 및 0 이외의 종료 코드
- 자산이 없어도 빌드와 다른 4개 시험 가능. 전체 CTest에서는 RKNN 실패와 누락 파일 경로 표시
- 실기 단독 실행에서 `ldd`로 전역 라이브러리 확인. `rkvenc`·`rkvdec` 및 NPU 인터럽트 증분과 커널 로그를 결과 검사의 보조 근거로 기록
- 별도 시험본에서 프레임 기준값 오류, 모델·사진 누락, 잘못된 기대 클래스가 각각 실패하는지 확인
- [샘플 안내](../../../samples/README.md)와 [프로젝트 개요](../../../PROJECT_OVERVIEW.md)에 준비·빌드·개별 시험·장애 진단 방법 반영. PC 저장소에 실기 결과 기록 후 문서와 예제만 보드에 동기화
- 보드에 기존 사용자 변경이 있으면 보존. 복구는 이번에 추가한 예제와 데이터만 제거하고 이전 RGA 3종 설정으로 재빌드
