# ROCK 3A 커널 6.1 호환성 검증 결과

## 2026-12-20 최종 판정

- Ubuntu 24.04.5 LTS에서 `6.1.84-17-rk2410-nocsf` 기본 부팅 전환 완료. 기존 `5.10.160-12-rk356x` 일반·복구 항목 보존
- 최초 `6.1.84-9-rk2410` 후보는 GPU 초기화 실패로 제외. [비CSF 후보 검증](#2026-12-20-비csf-후보-검증)에서 전환 근거·시험 한계·복구 방법 확인 가능

## 2026-12-19 최초 판정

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

## 2026-12-20 후속 시험과 최종 상태

- 사용자 선택 1에 따라 기존 소스를 보존하고 `8852be`와 `8852bu`의 6.1 전용 복사본에 한정해 수정함
- 두 종류 모두 원래 오류 재현 후 커널 API·PCI DMA·무선 네트워크 콜백·작업 처리 함수·고정 배열 검사와 분기 표시 수정. 커널의 경고 처리 기준 유지
- `8852be/1.15.10.0.5.0-3.61`과 `8852bu/1.15.7.112-2.61`의 빌드 대상을 `6.1.84-9-rk2410`으로 제한. 기존 `rtk_btusb/20220330-1`과 함께 전체 빌드 및 설치 성공
- 세 모듈의 커널 버전 및 장치 별칭 목록이 각각 대상 커널과 5.10 기준에 일치. `depmod` 심볼 진단 0건
- 첫 종료가 콘솔 대기 90초를 초과함. 이후 U-Boot의 자동 부팅 중단 제한 시간 0초 확인. 5.10 기본값을 보존하고 메뉴 대기 5초 동안 COM3에서 세 번째 항목을 수동 선택함
- Ubuntu 24.04.5 LTS에서 `uname -r` 결과 `6.1.84-9-rk2410` 확인

| 시험 | 6.1.84-9 결과 |
| --- | --- |
| 부팅·접속 | 기존 eMMC 루트·COM3·eth0 1 Gbps·IP·SSH 호스트 키·DNS 유지 |
| 외부 모듈 | 최초 적재 시 XZ 해제 오류 6. 기존 DKMS의 CRC64·8 MiB 사전 대신 배포 모듈과 동일한 CRC32·1 MiB 사전으로 재압축. 압축 해제 바이트 일치 및 3종 동시 적재 확인 |
| 무선 실기 | 대상 Wi-Fi 어댑터와 Realtek USB Bluetooth 실물 미연결. 기존 BCM hci0 초기화 오류 -110 지속 |
| NPU·영상 | `engine-test`·`hello` 정상, RKNPU 0.9.8. Whisper 14.109초로 기준 문장 동일. MPP 30프레임·EOS·해시 동일 |
| USB | 초기 UDC 오류 -19는 5.10 복귀 시에도 관찰. 이후 두 유닛·adbd 프로세스·ECM 및 ADB 기능 연결 확인. 케이블 미연결로 실전송 미확인 |
| 오디오 | RK809와 HDMI 모두 열거됨. 카드 순번 역전 및 HDMI 카드명 변경. 기본 출력과 실제 재생은 미검증 |
| Mali-G52 | `bifrost_kbase` 모듈은 적재됐으나 레지스터 매핑 -5 및 초기화 실패. `/dev/mali0` 없음 |

- GPU 회귀로 전환 중단. 원래 메뉴 복원 후 가속기 사용 상태에서 정상 재부팅하여 5.10 자동 복귀 확인
- `/dev/mali0`와 Mali-G52 정보·기존 오디오 순서·SSH·DKMS 3종·원본 해시 8개·패키지 상태 재확인. 복귀 후 Whisper 인식 문장과 H.264 해시 동일
- 기존 Wi-Fi 원본 소스 전체 해시 확인 후 6.1 전용 DKMS 상태·소스·커널·부팅 후보·임시 파일 제거. U-Boot 영구 환경과 메뉴 자동 생성 설정 변경 없음

### 보존한 패치

- `%LOCALAPPDATA%\radxa-backups\kernel-61-20261219-234440\kernel-61-patches\`에 패치 두 개 보존. 원본 복사본에 `patch --fuzz=0 -p1` 적용 후 수정 소스와 재귀 비교 통과
- `8852be-kernel-61.patch` SHA-256 `4ce5ce9042f4a466cf04b9de491f1b4a4392cea634fd4a96a3120e71cd85e479`
- `8852bu-kernel-61.patch` SHA-256 `12ff8ba726b1506407bb005b7de8bc0be4804fd867e5b535680e68a463c5c3e9`
- 다른 커널에 적용 시 대상 버전 제한 변경 및 해당 헤더로 재빌드 필요

## 2026-12-20 비CSF 후보 검증

### 백업과 준비

- 5.10에서 목표 커널 판정 실패와 현재 커널 판정 성공 확인. eMMC p3 UUID·COM3·SSH 호스트 키 대조 후 기존 가속기·오디오·GPU 기준 수집
- 10:12 KST 백업 경로 `D:\radxa-backups\kernel-61-20261220-101218\` 및 `%LOCALAPPDATA%\radxa-backups\kernel-61-20261220-101218\verified-copy\`. 내부 상위 폴더의 `key.dpapi` 및 Windows 사용자 프로필 보존 필요
- 외장 디스크 이벤트 51 관찰 후 내부 저장본부터 검증. 양쪽 AES256 암호문 SHA-256 `769fa83c4fc9326c9129535432c83121eb887bc8dbcde26338972616157fb583` 일치. 복호화·zstd 해제·tar 15,752개 항목과 복원 표본 8개 확인. 부팅·설정·모듈 복구용 부분 백업
- 설계의 Radxa 서명 색인과 이미지·헤더 해시, arm64 및 패키지 버전 일치. 패키지 추출 후 ARM64 매직·비CSF·Bifrost UK 11.47·헤더 릴리스 확인. 커널 본체는 배포 바이너리 사용
- 5.10 소스에서 복사한 Wi-Fi 전용 두 버전에 위 패치 적용. `BUILD_EXCLUSIVE_KERNEL`을 `^6[.]1[.]84-17-rk2410-nocsf$`로 한정
- ROCK 3A에서 4개 코어로 외부 모듈 3종 빌드. 10:14~10:34 KST. 장치 별칭·vermagic·의존성 및 심볼 확인. XZ CRC32·1 MiB 사전으로 재압축 후 원본과 해제 바이트 일치 확인
- 기존 NPU·OV5647 오버레이 순서로 병합. initramfs 내부의 eMMC 모듈 및 XZ 해제 확인. 5.10의 부팅 인자 유지
- 5.10에서 가속기 시험 후 첫 종료 중 `rk_iommu_read` 정지 관찰. 10분 이상 대기 후 사용자가 전원 재인가. COM3 메뉴 3번으로 6.1 시험 진입

### 6.1 전용 장치 트리 보정

- 비CSF 커널에서 Mali-G52 인식 및 일반 사용자 접근 성공. 최초 병합본은 IRQ 이름 불일치와 `opp-supported-hw` 누락으로 GPU 주파수 조절 실패
- [동일 버전 RK356x 장치 트리](https://github.com/radxa/kernel/blob/05e5b99dfa5ac568ab684ad83c1001491d1a70e5/arch/arm64/boot/dts/rockchip/rk356x.dtsi#L1362-L1389) 및 실기 DTB에서 두 GPU 노드의 주소·클럭·인터럽트 번호·전원 도메인 일치 확인
- 활성 GPU 노드에 같은 DTB의 Mali 전용 OPP 표 참조 및 IRQ·클럭 이름 적용. 전압·주파수 수치와 전원 공급·냉각 연결 유지
- 전력 모델의 기존 계수와 GPU 온도 센서를 [Mali 드라이버](https://github.com/radxa/kernel/blob/05e5b99dfa5ac568ab684ad83c1001491d1a70e5/drivers/gpu/arm/bifrost/ipa/mali_kbase_ipa.c)가 읽도록 호환 문자열 추가. 고정 온도 대체 경고 해소
- 후보에서 비활성화된 PMIC RTC 노드 재활성화. 기존 `rtc0` RK808 드라이버 및 `rtc1` HYM8563 순서와 두 시계의 현재 시각 확인
- 재생성 시 동일 후보의 오버레이 병합 직후 복사본에만 아래 명령 적용. 다른 버전은 속성·경로·배선 재확인 필요

```bash
set -eu
f=rk3568-rock-3a.dtb
gpu=/gpu@fde60000
opp=$(fdtget -tx "$f" /gpu-opp-table-mali phandle)
fdtput -tx "$f" "$gpu" operating-points-v2 "$opp"
fdtput -ts "$f" "$gpu" interrupt-names GPU MMU JOB
fdtput -ts "$f" "$gpu" clock-names clk_mali clk_gpu
fdtput -ts "$f" "$gpu/power-model" compatible arm,mali-simple-power-model simple-power-model
fdtput -ts "$f" /i2c@fdd40000/pmic@20/rtc status okay
sha256sum "$f"
```

### 실기 전환 결과

- 가속기 시험 직후 COM3 입력 없이 두 차례 5.10 자동 복귀 및 SSH 재접속 성공. 최종 DTB로도 복귀 확인
- 5.10 일반·복구 항목 보존. `/etc/default/u-boot`의 `U_BOOT_UPDATE="false"`와 `/boot/extlinux/extlinux.conf`의 `default rock-3a-61` 및 `timeout 50` 반영. `u-boot-update` 비활성 안내 및 종료 코드 0, 전후 메뉴 해시 동일
- 11:00 KST 무입력 부팅에서 3번 자동 선택 확인. `uname -r` 결과 `6.1.84-17-rk2410-nocsf`. U-Boot 바이너리·영구 환경·SPI·파티션 변경 없음
- 시험 및 기본 부팅에서 아래 항목 확인

| 항목 | 검증 결과 |
| --- | --- |
| 부팅·통신 | Ubuntu 24.04.5 LTS arm64, eMMC p3 UUID·COM3 1500000 8N1·eth0 1 Gbps·기존 IP·SSH 호스트 키·로그인·DNS 유지 |
| USB | USB 네트워크·ADB 서비스, adbd 프로세스, UDC·ECM·FFS 연결 확인. 케이블 미연결로 usb0 DOWN, 물리 전송 미검증 |
| GPU | Mali-G52, mali 드라이버 및 일반 사용자 `/dev/mali0` 열기 성공. 200~800 MHz 6단계, 600→200 MHz 전환과 냉각 장치 확인. 렌더링 미검증 |
| 오디오 | RK809 재생·녹음과 HDMI 재생 장치 열거. RK809 기본 출력 유지 및 48 kHz 무음 재생 성공. 마이크 녹음·실제 음질 미검증 |
| 무선 | 8852be·8852bu·rtk_btusb 모두 5.10 및 6.1 DKMS 설치 상태 확인. 6.1에서 3종 실제 적재 성공. 해당 어댑터 미연결로 무선 통신 미검증 |
| NPU | `engine-test`·`hello` 통과. RKNN 2.3.2, RKNPU 0.8.8→0.9.8. 동일 모델·음원의 Whisper 영문 결과 일치. 단일 실행 5.10 14.465초, 6.1 시험 14.005초, 기본 부팅 13.951초 |
| 영상 | MPP 1.3.10 H.264 왕복 30프레임·EOS 및 기준 SHA-256 `49eee4a967c2e4bed0809ddce4ca193a9fd5e0fb7d79aa61c5762b01d93705e3` 일치 |
| 시스템 | `dpkg --audit` 출력 없음, `apt-get check` 성공. 새 커널 중단·IOMMU 페이지 오류·eMMC 입출력 오류 미관찰. 5.10 참조 파일 6개·원본 설정 2개·기존 무선 소스 해시 보존 |

### 차이와 잔여 위험

- ALSA RK809 카드 0→1, HDMI 1→0 및 `rockchiphdmi0`→`rockchiphdmi`. 조사한 프로젝트와 ALSA 설정에 고정 참조 미발견. 외부 프로그램의 번호·이름 직접 지정 시 재확인 필요
- `/dev/video9` 및 usb0 드라이버 링크 추가. 기존 비교 대상 장치 소실 없음
- 6.1의 NPU 이름 기반 IRQ 조회 경고에도 추론 중 공유 인터럽트 계수 0→315 확인. GPU·NPU 별도 mem-supply 조회, SCMI 프로토콜 17·22 비활성, RK817 배터리·충전기 노드 및 MTD vendor storage 탐색 관련 메시지 관찰. SPI NOR 16 MiB 및 `/dev/vendor_storage` 존재 확인
- 기존 dnsmasq 실패, BCM Bluetooth -110, OV5647 미바인딩, ADC 키맵 누락, PCIe 링크 실패, UART 인터럽트 모드, MPP 프레임 해제 경고 지속. 부팅 중 간헐적 UDC -19 관찰. 카메라 촬영 및 PCIe 주변기기 실동작 미검증

### 유지보수 및 복구

- `/boot/rock-3a-kernel-61/`에 전용 파일 유지. 실제 부팅 메뉴는 `/boot/extlinux/extlinux.conf`. 보드의 임시 작업 디렉터리 제거
- Image SHA-256 `e48fbf1095da714155aa610f031273d76e6878bc7079251c7927d6dd5abb31e8`
- initrd.img SHA-256 `4deb6d3b90abab93402499f867dac99532bff34664c9adb50428462aaf845399`
- rk3568-rock-3a.dtb SHA-256 `5650b95814ed465631bbc81d01de2af3ca1039a76a593ce85c6b62a6ed24aa33`
- 실제 메뉴 SHA-256 `c1832dabd76a370a786d34e8ec5ead69704e10bed89c930a479a1f640ca706bd`
- 수동 배치로 6.1 커널 보안 업데이트·initramfs·장치 트리·메뉴 동기화는 별도 관리 필요. DKMS 재빌드 시 [상세계획 3단계](2026-12-19-02-rock-3a-kernel-61-plan.md)의 LOCALVERSION 및 XZ 조건 확인 후 적재 재검증
- 부팅 실패 시 자동 하향 전환 없음. 전원 재인가 후 COM3 메뉴에서 5초 이내 1번 선택. 5.10 로그인 후 `/boot/rock-3a-kernel-61/original/`의 설정 두 개를 원위치에 복원하고 동기화 후 재부팅. 양쪽 백업의 `recovery.md`에 명령 보관
