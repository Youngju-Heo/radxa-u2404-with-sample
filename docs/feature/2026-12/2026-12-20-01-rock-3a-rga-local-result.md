# ROCK 3A RGA 전역 설치와 홈 폴더 예제 검증 결과

## 전환 판정

- [설계](2026-12-20-01-rock-3a-rga-local-design.md)와 [상세계획](2026-12-20-01-rock-3a-rga-local-plan.md) 기준으로 2026-12-20 11:35~11:49 KST 보드 작업 완료
- Ubuntu 24.04.5 LTS arm64, `6.1.84-17-rk2410-nocsf` 유지. SSH 접속 및 일반 사용자 빌드·실행. 재부팅 없음
- 전역 라이브러리 1.10.1과 Toolkit2 헤더 18개 설치. Linux ARM64 번들 4개 제거 후 별도 빌드 6개 통과. 제거 경로 링크와 설치 산출물의 RGA 복제본 없음
- 양쪽 공용 헤더와 Android·32비트용 파일 보존. 기존 사용자 소스·빌드·모델 등 376개 파일 해시 및 두 저장소의 작업 전 변경 목록 일치

## 설치 및 이력

| 대상 | 결과 |
| --- | --- |
| `/usr/local/lib/librga.so` | SHA-256 `d0f5ae5c18c4c54ccee1d697b60f94507c5827389bb8fe9d4b0a4cb39cdc5972`, root 소유 0755 |
| `/usr/local/lib/librga.a` | SHA-256 `0652d78a12ec14b82a0c07ad1ba980559b6cfadef4084811b9e6c8810618bdb8`, root 소유 0644 |
| `/usr/local/include/rga/` | Toolkit2의 1.10.1 헤더, 디렉터리 0755·파일 0644 |
| `/usr/local/lib/pkgconfig/librga.pc` | 0644, 기본 경로에서 `pkg-config --modversion librga` 결과 1.10.1 |
| 보드 `~/spike/rknn_model_zoo` | `bad6c73` → `2a312b2`. 공통 CMake에서 전역 RGA 선택, ARM64 라이브러리 2개 제거 |
| 보드 `~/rknn-toolkit2` | `59a913d` → `09ce274`. 예제 3종 빌드 설정과 이미지 버퍼 처리 보완, ARM64 라이브러리 2개 제거 |

- 보드의 두 커밋은 각각 로컬 `rock-3a-rga-local` 브랜치에 보관. PC의 동명 브랜치는 설계·계획·결과 문서 관리용. 외부 전송 없음
- 전역 설치 전 pkg-config 모듈·헤더 탐색 실패, Model Zoo의 번들 복사, Toolkit2 3종의 기본 컴파일러 사용 시 armhf 경로 선택 재현
- 전환 후 4개 CMake 진입점에서 전역 모듈이 없으면 구성 실패 확인. 기본 환경 빌드에서 ARM64 판별, `/usr/local/include/rga` 의존성 및 실제 RGA 호출 실행 파일의 `/usr/local/lib/librga.so` 로드 확인

## 실기 발견과 처리

- [ROCK 3A RGA2 메모리 관리 가이드](../../guides/rock-3a-rga-memory.md) — 4 GiB 물리 주소 제한, CMA 용량 계산, 예약 DMA 실습과 오류 진단
- 원본 MobileNet·YOLOv5 및 독립 시험에서 가상 주소 버퍼 사용 시 종료 139 재현. RGA 드라이버 1.3.5의 4 GiB 이상 메모리 매핑 실패와 인터럽트 미발생 확인
- RK3568 보드의 기본 CMA가 4 GiB 아래에 있어 `/dev/dma_heap/reserved`와 DMA 동기화 사용. 커널·전역 바이너리 변경 없이 Toolkit2 예제에 `rga-buffer.h` 추가. YOLOv5의 `preprocess.cc`와 `main_video.cc`는 별도 백업 후 보완. 영상 입력은 MPP의 DMA 파일 디스크립터 사용
- 기존 Toolkit2의 MPP 심볼릭 링크가 깨져 영상 예제 링크 실패. 사용자 수정 링크 보존 후 Linux ARM64에서 설치된 `rockchip_mpp` 사용. MPP 설치본 불변
- 번들 FFTW의 재배치 오류 재현. Whisper는 기존 사용자 빌드 3개의 `-DCMAKE_EXE_LINKER_FLAGS=-no-pie` 옵션 유지
- 원본 RGA 예제의 추론 실패로 동일 모델과 사진을 사용하는 기존 비RGA 예제 및 입력만 예약 DMA로 바꾼 번들 시험의 일치 결과를 비교 기준으로 사용

## 검증 결과

| 시험 | 결과 |
| --- | --- |
| 공유·정적 링크 | `imcheckHeader()` 1, API 1.10.1. 128×64→64×32 RGBA 변환 후 내부 화소 1,344개씩 일치. 최종 `rga2` 인터럽트 23→24→25 |
| Model Zoo | 새 `imageutils`와 `fileutils`로 예약 DMA 입력·출력의 `convert_image` 성공. 화소 1,344개 일치 및 인터럽트 22→23 |
| Whisper | 기본·5s·768 빌드 및 임시 설치 통과. 기본 20초 모델의 영문 결과 일치, 단일 추론 12.831초. 5s·768 추론 제외 |
| MobileNet | 224×224 사진의 상위 5개 클래스 156·155·205·284·285 및 출력 점수 일치. 320×160 입력 추가 추론 성공. 인터럽트 25→26→27 |
| 실패 처리 | 변환 실패 대역 시험에서 수정 전 160×320으로 전달 후 Top5 출력. 수정 후 320×160 확인, 오류 출력과 종료 코드 1, Top5 미출력 |
| 메모리 재사용 | `rknn_internal_mem_reuse_demo`의 YOLOv5와 MobileNet 연속 추론 성공. 직접 RGA 호출 없는 프로그램의 동적 의존성 강제 제외 |
| YOLOv5 | 320×160→640×640 변환과 추론 성공. 640×384 H.264 8프레임 디코딩·RGA·추론·재인코딩 후 출력 재디코딩 8프레임 확인 |

- 최종 시험 구간에 커널 RGA 매핑 실패·IOMMU 오류·중단 미관찰. 시험 대상 CMake 프로젝트의 별도 CTest 등록 미확인
- 기존 Model Zoo의 삼각함수 선언, 포인터 형식·const 한정자, Whisper 문자열 및 출력 형식 관련 컴파일 경고 유지
- 일반 가상 주소를 직접 넘기는 별도 프로그램에는 동일한 4 GiB 제한 존재. 예약 DMA의 여유 용량 및 접근 권한 필요. 새 보드·다른 플랫폼·대용량 연속 처리 미검증

## 재빌드와 복구

- 기존 빌드 디렉터리는 사용자 수정 보호를 위해 유지. 새 디렉터리에서 아래와 같이 빌드. Toolkit2의 다른 두 예제도 동일 옵션 적용 가능

```bash
set -eu
pkg-config --cflags --libs librga
build=$(mktemp -d)
cmake -S "$HOME/rknn-toolkit2/rknpu2/examples/rknn_api_demo" -B "$build/api" \
  -DTARGET_SOC=RK3566_RK3568 -DCMAKE_BUILD_TYPE=Release
cmake --build "$build/api" --parallel 2
cmake --install "$build/api" --prefix "$build/run"
cmake -S "$HOME/spike/rknn_model_zoo/examples/whisper/cpp" -B "$build/whisper" \
  -DTARGET_SOC=rk356x -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXE_LINKER_FLAGS=-no-pie
cmake --build "$build/whisper" --parallel 2
cd "$build/run"
./rknn_create_mem_with_rga_demo model/RK3566_RK3568/mobilenet_v1.rknn model/dog_224x224.jpg 1
```

- 보드 `/var/tmp/rock-3a-rga-backup.1FHt9sd2/`와 PC `%LOCALAPPDATA%\radxa-backups\rga-local-20261220-113614\`에 원본 9개와 추가 2개, 패치·해시·시험 자료 보관. PC 사본 19개 해시 일치. 보드 임시 빌드 제거
- 복구 시 백업 폴더에서 `sha256sum -c manifest.txt` 확인. 현재 사용자 변경을 보존한 상태로 Model Zoo에서 `git revert --no-edit 2a312b2`, Toolkit2에서 `git revert --no-edit 09ce274` 적용. 충돌 시 자동 덮어쓰기 금지
- Git 이력 유실 시 `original.tar.gz`와 `extra.tar.gz`를 별도 위치에 추출해 `original.sha256`과 `extra.sha256` 대조 후 해당 원본만 복원. 추가한 예제 헤더는 작업본과 일치할 때만 제거
- 전역 제거가 필요한 경우 다른 사용처 확인 후 `/usr/local` 기준 `installed.sha256` 일치 파일 21개만 제거. 신규 `include/rga`가 비었을 때만 디렉터리 제거 후 `sudo ldconfig` 실행. 번들 복귀 시 기존 주소 제한과 예제 오류 재발 가능
