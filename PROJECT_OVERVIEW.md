# Radxa ROCK 3A Ubuntu 24.04 프로젝트

- 목적 — ROCK 3A의 OS·커널 전환 이력과 하드웨어 가속 검증 방법 관리
- 대상 — RK3568, Ubuntu 24.04 arm64. 보드에서 빌드·실행하고 이 저장소에서 소스와 문서 관리

## 구성

| 경로 | 내용 |
| --- | --- |
| [samples/](samples/README.md) | RGA 3종·MPP H.264 왕복·RKNN MobileNet 추론과 실행 안내 |
| [samples/common/](samples/common/rga-buffer.h) | 예약 DMA 버퍼 할당·동기화·해제 |
| [docs/guides/](docs/guides/rock-3a-rga-memory.md) | RGA2 메모리 제약, 버퍼 선택 및 장애 진단 |
| [docs/feature/](docs/feature/) | 작업별 설계·상세계획·실기 결과와 복구 절차 |

## 보드에서 가속 기능 확인

- 홈에 `docs/`와 `samples/` 직접 배치. [필수 전역 라이브러리·장치 권한 및 모델과 사진 준비](samples/README.md) 확인 후 실행
- [MIT](samples/LICENSE) 적용 범위는 자체 샘플 코드·CMake 파일·사용 안내에 한정. 모델과 사진은 Git에서 제외

```bash
cd ~/samples
cmake -S . -B build
cmake --build build -j4
(cd build && ctest --output-on-failure)
```

- 합격 기준 — RGA 화소 검사 3건, MPP 영상 8장 왕복, RKNN 상위 클래스 검증 총 5건 통과. 개별 명령과 환경 조건은 [샘플 안내](samples/README.md) 참조
- [가속 시험 5종 실기 결과](docs/feature/2026-12/2026-12-20-03-rock-3a-mpp-rknn-samples-result.md) — 화소·프레임·분류 검증, 장치별 인터럽트, 배포와 복구
- 변경 이력 — [Ubuntu 24.04](docs/feature/2026-12/2026-12-19-01-rock-3a-ubuntu-2404-result.md), [커널 6.1](docs/feature/2026-12/2026-12-19-02-rock-3a-kernel-61-result.md), [RGA 전역 설치](docs/feature/2026-12/2026-12-20-01-rock-3a-rga-local-result.md), [RGA 표준 샘플](docs/feature/2026-12/2026-12-20-02-rock-3a-rga-samples-result.md)
