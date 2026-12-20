# Radxa ROCK 3A Ubuntu 24.04 프로젝트

- 목적 — ROCK 3A의 OS·커널 전환 이력과 하드웨어 가속 검증 방법 관리
- 대상 — RK3568, Ubuntu 24.04 arm64. 보드에서 빌드·실행하고 이 저장소에서 소스와 문서 관리

## 구성

| 경로 | 내용 |
| --- | --- |
| [samples/](samples/README.md) | CMake·CTest 기반 RGA 축소·색상 변환·회전 예제와 실행 안내 |
| [samples/common/](samples/common/rga-buffer.h) | 예약 DMA 버퍼 할당·동기화·해제 |
| [docs/guides/](docs/guides/rock-3a-rga-memory.md) | RGA2 메모리 제약, 버퍼 선택 및 장애 진단 |
| [docs/feature/](docs/feature/) | 작업별 설계·상세계획·실기 결과와 복구 절차 |

## 보드에서 RGA 확인

- 전역 librga와 예약 DMA 장치가 있는 보드에서 저장소 루트 기준으로 실행

```bash
cmake -S samples -B build
cmake --build build -j4
ctest --test-dir build --output-on-failure
```

- 합격 기준 — 세 예제의 화소 검사 모두 통과. 개별 명령과 환경 조건은 [샘플 안내](samples/README.md) 참조
- 변경 이력 — [Ubuntu 24.04](docs/feature/2026-12/2026-12-19-01-rock-3a-ubuntu-2404-result.md), [커널 6.1](docs/feature/2026-12/2026-12-19-02-rock-3a-kernel-61-result.md), [RGA 전역 설치](docs/feature/2026-12/2026-12-20-01-rock-3a-rga-local-result.md), [RGA 표준 샘플](docs/feature/2026-12/2026-12-20-02-rock-3a-rga-samples-result.md)
