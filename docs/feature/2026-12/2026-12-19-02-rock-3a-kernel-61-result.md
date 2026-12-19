# ROCK 3A 커널 6.1 호환성 검증 결과

## 판정

- 기존 Wi-Fi 드라이버 두 종류가 후보 커널에서 빌드되지 않아 6.1 전환 보류
- 보드 재부팅과 기본 메뉴 변경 없이 기존 5.10 유지. 6.1에서 실제 장치 동작 및 부팅 가능 여부 미확인

## 대상과 변경 전 기준

- [설계](2026-12-19-02-rock-3a-kernel-61-design.md) 및 [상세계획](2026-12-19-02-rock-3a-kernel-61-plan.md) 기준으로 2026-12-19 23:44 KST부터 실기 검사
- Ubuntu 24.04.5 LTS arm64, eMMC p3, `5.10.160-12-rk356x` 기준 검사 통과. `6.1.84-9-rk2410` 목표 검사는 변경 전 종료 코드 1
- COM3 1500000 8N1에서 SSH 호스트 공개 키 대조 후 로그인 성공. eth0 1 Gbps, DNS·SSH·USB 네트워크·ADB 서비스 정상, usb0 링크 DOWN
- `dpkg --audit` 및 `apt-get check` 통과. 변경 전 dnsmasq·systemd-networkd-wait-online 실패, Bluetooth BCM 초기화 -110, 카메라 센서 미바인딩, MPP 정리 경고 관찰
- `engine-test`와 `hello` 정상 종료. RKNN 2.3.2, RKNPU 0.8.8, MPP 1.3.10
- Whisper base_20s와 test_en.wav 조합에서 영문 인식 성공. 단일 실행 13.986초
- MPP H.264 NV12 640×480 왕복 결과 30프레임 및 EOS 확인. 프레임 해시 목록의 SHA-256은 `49eee4a967c2e4bed0809ddce4ca193a9fd5e0fb7d79aa61c5762b01d93705e3`

## 복구 백업

- `D:\radxa-backups\kernel-61-20261219-234440\`에 부팅·커널·설정·DKMS 백업 `kernel-backup.tar.zst.gpg`와 복구 안내 및 해시 보관. 전체 eMMC 이미지 제외
- `%LOCALAPPDATA%\radxa-backups\kernel-61-20261219-234440\`에 `verified-copy`와 Windows 사용자 DPAPI 보호 키 `key.dpapi` 보관. 원래 Windows 사용자 프로필 필요
- 두 암호문 SHA-256 `3b46e27a9519964211e962048f40bd730bbe16df2a875da7b924e61ced96ea3c` 일치. 복호화·압축 해제·tar 15,752개 항목 판독 및 8개 파일 메모리 복원 해시 일치

## 6.1 후보 검사

- 설계의 이미지와 헤더 SHA-256이 PC·보드 양쪽에서 일치. 패키지 설치 후크 실행 없이 압축 해제. ARM64 Image 헤더 확인
- 헤더의 기본 `make kernelrelease` 출력은 `6.1.84`임. 배포판 접미사 `LOCALVERSION=-9-rk2410` 적용 후 생성 헤더와 `6.1.84-9-rk2410` 일치
- 전용 DTB에 실기 NPU·OV5647 오버레이 병합 성공. 보드와 PC 결과 해시 일치. FIQ 1500000 및 eMMC·GMAC·NPU·IOMMU·ISP·GPU 노드 활성 확인
- 후보 전용 임시 initramfs의 kmod XZ 지원 및 분리 환경의 `modprobe --show-depends`에서 eMMC 모듈 확인. 분리 배치로 발생한 /boot/config 누락 경고는 이미지 내 설정 파일의 `CONFIG_RD_GZIP=y`로 대조
- 기본 커널 모듈 `depmod` 심볼 검사 경고 0건. DKMS 3종 별도 검사

| 기존 DKMS 소스 | 6.1 최초 빌드 | 관찰 내용 |
| --- | --- | --- |
| rtk_btusb 20220330-1 | 성공 | vermagic의 커널 버전 일치. 내장 hci0는 별도 hci_uart_bcm 장치 |
| 8852be 1.15.10.0.5.0-3 | 실패 | `pci_map_single` 등 PCI DMA 호출과 `prandom_u32` 선언 누락, 열거형 인자 순서 불일치 |
| 8852bu 1.15.7.112-2 | 실패 | `complete_and_exit`·`prandom_u32` 선언 누락, `netif_napi_add` 인자 불일치, const 및 열거형 진단 |

- 후보 패키지의 rtw89 모듈은 8852AE·CE용이며 BE·BU 미포함. 현재 PCI·USB 열거 결과 두 어댑터 미연결

## 중단 및 복구 확인

- 세 모듈을 모두 빌드해야 하는 전환 기준에 따라 소스 변경·진단 무시·강제 적재 없이 시험 부팅 중단
- PC에서 서명 색인과 해시를 대조한 Radxa 패키지 추가 확인. 8852BE의 다음 패키지 리비전 `1.15.10.0.5.0-4`에도 같은 구형 PCI DMA·난수 호출 잔존. 별도 RTL8852BU 소스는 일부 6.1 대응 분기 존재. 두 패키지 모두 보드에 설치하지 않음
- 시험 부팅 전 단계에서 중단해 6.1 실기 가속기·통신·주변 장치 시험, 가속기 사용 후 재부팅, 5.10 복귀 부팅 및 기본 메뉴 전환 시험 미실시
- 이번 실행으로 생성한 Wi-Fi 실패 빌드 경로 및 6.1 전용 rtk_btusb 빌드 기록 제거. 후보 이미지·모듈·헤더·임시 파일 정리
- 정리 후 `linux-version list --paths`에 5.10만 존재. 기존 DKMS 3종 installed, 메뉴·기본 설정·기존 커널·initrd·오버레이 2개·DTB·eMMC 모듈의 해시 8개 모두 일치
- SSH 재접속, eth0 주소, USB 서비스, 패키지 검사 통과. `engine-test`·`hello`·Whisper 인식 문장·입력 해시·영상 해시 모두 기준과 일치
- 5.10 원본을 유지하고 6.1 전용 복사본에 한정한 호환 수정이 다음 검토 대상임. 두 어댑터의 실제 무선 통신은 실물 연결 후 검증 가능
