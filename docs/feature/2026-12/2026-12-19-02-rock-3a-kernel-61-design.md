# ROCK 3A Ubuntu 24.04 커널 6.1 호환성 검증 설계

## 원 요청

> [$dev-workflow](C:\Users\young\\.agents\skills\dev-workflow\SKILL.md) 호환성 검증하여 가능하면 6.1 기반으로 업그레이드

## 범위와 후보 선택

- 대상은 COM3 1500000 8N1로 연결한 RK3568 ROCK 3A, Ubuntu 24.04.5 LTS arm64, eMMC 루트 `/dev/mmcblk0p3`
- 목표는 [기존 기능](2026-12-19-01-rock-3a-ubuntu-2404-result.md)을 보존하면서 시험 부팅과 회귀 검사를 통과한 경우에만 6.1을 기본값으로 전환하는 것임
- [Radxa 지원표](https://docs.radxa.com/en/software-support-matrix/rockchip)의 ROCK 3A용 RK 6.1은 Debian 12 조합임. Ubuntu 24.04에서의 동작은 실기 검증 필요
- [Noble 색인](https://radxa-repo.github.io/noble/dists/noble/main/binary-arm64/Packages)의 `6.1.43-26-rk2312` 및 `6.1.84-8-rk2410` 이미지 모두 ROCK 3A 전용 DTB 부재로 제외
- [Bookworm 색인](https://radxa-repo.github.io/bookworm/dists/bookworm/main/binary-arm64/Packages)의 `6.1.84-9-rk2410` 선택. 전용 DTB와 동일 버전 헤더 제공. 두 배포판의 `linux-image-rock-3a` 메타패키지는 5.10 계열을 지정하므로 제외
- [Radxa APT 안내](https://docs.radxa.com/en/rock3/rock3a/radxa-os/using-apt)를 고려해 Debian 저장소 추가 및 사용자 공간 패키지 혼합 제외. U-Boot·SPI·파티션·기존 펌웨어 유지
- 자체 커널 빌드는 별도 패치와 유지보수 부담으로 제외. 수동 배치한 후보의 향후 보안 패치도 별도 확인 필요

## 주요 구성 요소와 정적 검증 결과

- 기존 커널 `5.10.160-12-rk356x` 및 extlinux 기본 `l0`·복구 `l0r` 유지
- 후보 `linux-image-6.1.84-9-rk2410`, `linux-headers-6.1.84-9-rk2410` 모두 패키지 버전 `6.1.84-9`
- PC에서 [Radxa 키링](https://github.com/radxa-pkg/radxa-archive-keyring/releases) 0.2.2로 Bookworm InRelease 서명 검증 및 색인·이미지·헤더 SHA-256 대조 완료
  - 이미지 `da5f1cb820642c888e302c17ca77566843bca31680434a06fd3f9421201db117`
  - 헤더 `2c2367b52d6f8048554cde554852a4658d2770bac2c59bf649848b58a1f8e756`
- 후보 `rk3568-rock-3a.dtb`에 실기에서 가져온 `rk3568-npu-enable.dtbo`와 `rock-3ab-rpi-camera-v1p3-ov5647.dtbo` 병합 성공
- 병합 결과 NPU·IOMMU·ISP·카메라·eMMC·GMAC·GPU 노드 및 FIQ 콘솔 1500000 설정 확인. 실기 초기화와 동작은 미검증
- 커널 설정에서 RKNPU·MPP·RGA·OV5647·USB ECM 지원 확인. eMMC용 `sdhci-of-dwcmshc`와 Mali용 `bifrost_kbase` 모듈 파일 확인
- 기존 DKMS `8852be`·`8852bu`·`rtk_btusb`는 후보에 미포함. 헤더의 `Module.symvers`와 빌드 도구 확인. 대상 커널 전용 재빌드와 모듈 버전·심볼·의존성 검증 필요

## 시험과 복구 설계

- 작업 전 현재 24.04.5의 부팅 파일·설정·모듈·교체 대상 별도 암호화 백업 및 재읽기 검증. 기존 22.04 백업과 구분하고 외장 SSD의 이전 I/O 경고를 고려해 내부 사본 보존
- 패키지 설치 후크가 기존 부팅 메뉴를 재생성하므로 PC에서 검증한 파일만 분리 배치. `/boot/rock-3a-kernel-61/`에 압축 해제한 ARM64 Image·병합 DTB·Ubuntu 생성 initramfs 보관. `/lib/modules/6.1.84-9-rk2410/` 사용
- eMMC 초기화 모듈과 의존성·압축 해제 지원·비압축 펌웨어·루트 UUID 확인. 기존 모듈 재사용 및 강제 로드 금지
- COM3에서 U-Boot의 `sysboot` 및 실제 장치·경로 확인 후 독립 설정으로 1회 부팅 우선. 불가 시 기존 기본값을 보존하고 수동 선택 가능한 `rock-3a-61` 항목만 추가하는 방식 검토
- 환경 변수 영구 저장 제외. 5.10 복귀 경로 확보 불가 시 시험 중단. 커널 정지 시 물리적 전원 재인가가 필요할 수 있음
- 통과 시에만 6.1 기본값 전환. 부팅 메뉴 갱신 시에도 5.10 선택 및 6.1 유지 가능 여부 확인 후 기본 부팅 재검증. 실패 시 5.10 복귀 및 변경 지점 복원

## 전환 판정

- 5.10 기준값과 6.1 시험 결과를 동일 조건으로 비교. 필수 기능의 신규 장애 또는 검증 불가 시 전환 보류
- eMMC 마운트·COM3·eth0 링크 및 기존 IP·SSH 호스트 키 및 로그인·DNS·USB 네트워크와 ADB 서비스 확인
- DKMS 3종 빌드 및 로드 가능성, Mali·RGA·오디오·GPIO·I²C·영상 장치와 실제 연결 장치의 드라이버 연결 상태 비교
- `engine-test`·`hello` 실행, 기존 Whisper 모델·음원으로 NPU 인식 문장 일치, MPP H.264 640×480 NV12 30프레임 왕복 결과 해시 일치 확인
- 가속기 사용 후 정상 재부팅 및 신규 커널 오류·서비스 실패·패키지 오류 유무 확인
- 기존 dnsmasq 포트 충돌·Bluetooth 초기화 오류·OV5647 미연결 상태·MPP 정리 경고 별도 기록. 미연결 주변기기는 실제 동작 검증 범위에서 제외하고 한계 명시

## 2026-12-20 커널 후보 변경안

- [후속 실기 시험](2026-12-19-02-rock-3a-kernel-61-result.md)에서 `6.1.84-9-rk2410`으로 부팅 및 Wi-Fi 모듈 적재에 성공했으나 Mali-G52 초기화 실패로 후보 제외
- [Arm Mali-G52 자료](https://documentation-service.arm.com/static/64d496b24a92140bb31d7bab#page=12)상 GPU 작업 스케줄링 방식은 Job Manager임. 기존 5.10은 `CONFIG_MALI_CSF_SUPPORT` 비활성, 최초 6.1 후보는 활성. GPU 노드 자체는 존재하나 레지스터 매핑 실패로 `/dev/mali0` 소실
- 최초 조사에서 누락한 [Radxa RK3568 전용 Bookworm 색인](https://radxa-repo.github.io/rk3568-bookworm/dists/rk3568-bookworm/main/binary-arm64/Packages)에서 `linux-image-rock-3a`가 직접 의존하는 `6.1.84-17-rk2410-nocsf`로 변경 제안
- [Radxa 비CSF 배포판](https://github.com/radxa-pkg/linux-rk2410-nocsf/releases) 중 RK3568 일반 저장소에 등록된 버전 사용. 시험 저장소의 -19 및 개별 GPU 모듈 교체는 제외
- Radxa 2024·2025 키로 InRelease 서명 두 개 검증. 색인 SHA-256과 이미지·헤더 패키지 해시 대조 완료
  - `linux-image-6.1.84-17-rk2410-nocsf` SHA-256 `71fd3d4e42d773f9e4001cbc5afe42e9cc9c55b8c95bb748206bef39c7b88110`
  - `linux-headers-6.1.84-17-rk2410-nocsf` SHA-256 `e7fdb50e9010a5a3639207ddb838fcf99f37ee59c4c7676028458faf54e70757`
- 새 후보의 CSF 비활성 및 `bifrost_kbase` UK 11.47 확인. 기존 두 오버레이 병합 결과는 앞선 시험 DTB와 바이트 일치. GPU 실기 동작은 미검증
- Wi-Fi 패치 두 개는 새 커널에 한정해 적용. 세 외부 모듈 모두 해당 헤더로 재빌드 후 XZ CRC32·1 MiB 사전 사용 및 실제 적재 확인
- 보드 원본과 5.10 복귀 경로 보존. 기존 시험 항목 외에 `/dev/mali0`·GPU 모델·드라이버 바인딩 및 RK809 기본 오디오 경로·장치명 의존성 확인. 회귀 또는 필수 기능 미검증 시 5.10 유지
- 나머지 설계와 기존 권한 범위 유지. Ubuntu 사용자 공간·저장소·U-Boot·SPI 변경 제외
