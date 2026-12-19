## 원 요청

> [$dev-workflow](C:\Users\young\\.agents\skills\dev-workflow\SKILL.md)  COM3/1500000bps 에 연결된 radxa rock-3a 임베디드 컴퓨터의 OS 를 ubuntu 22.04 -> 24.04로 업그레이드
> 드라이버등을 확인하여 현재 기능을 유지하는 조건에서 24.04로 업그레이드
> ID/PW 는 환경 변수 RADXA_USER_ID, RADXA_USER_PASS 를 확인할것.

## 목표와 방식

- 사용자 선택에 따라 PC 외장 SSD D:에 암호화 백업 후 현재 eMMC에서 Ubuntu 22.04.5 LTS arm64를 24.04 LTS로 업그레이드
- Radxa 커널과 부트로더 유지로 보드 전용 드라이버 및 오버레이 변경 최소화
- 기존 5.10 커널의 보안 업데이트는 Ubuntu 24.04 일반 커널과 별개이며 현재 Radxa 패키지 공급원 미설정
- 대안인 여분 eMMC·microSD 복제 후 검증은 원본 보존에 유리하나 별도 매체와 부팅 전환 필요
- 신규 이미지 설치는 기존 수동 설치 라이브러리와 설정 손실 위험으로 제외

## 현황과 보존 대상

| 구성 요소와 식별자 | COM3 실측 결과 및 보존 기준 |
| --- | --- |
| 콘솔·네트워크 | COM3 1500000 8N1, ttyFIQ0, 관리자 인증 확인. NetworkManager의 eth0 연결과 DNS 유지. ssh.socket의 TCP 22 수신 및 PC에서 확인한 호스트 키 유지 |
| 저장장치 | 58.2 GiB eMMC의 GPT, p1 /config, p2 /boot/efi, p3 ext4 루트(여유 44 GiB). SPI NOR 16 MiB 및 eMMC 부트 영역 변경 금지 |
| U-Boot·커널 | u-boot-rock-3a, u-boot-latest, u-boot-menu, rsetup, radxa-* 및 linux-image/headers-rock-3a와 실제 5.10.160-12-rk356x 패키지 보존 |
| 부팅 파일 | /boot/extlinux/extlinux.conf의 기본·복구 항목, /etc/kernel/cmdline, /etc/default/u-boot, rk3568-rock-3a.dtb, gzip initrd의 sdhci-of-dwcmshc.ko 유지 |
| NPU·카메라 | rk3568-npu-enable.dtbo, rock-3ab-rpi-camera-v1p3-ov5647.dtbo 유지. RKNPU 0.8.8, RKISP 미디어 구성 보존 |
| 영상·오디오 | bifrost_kbase와 /dev/mali0, /dev/rga, /dev/mpp_service, RK809·HDMI 오디오 장치 보존 |
| 무선·USB·입출력 | 8852be, 8852bu, rtk_btusb DKMS 모듈 3종 설치 상태 유지. hci0, usb0, Radxa USB 서비스, GPIO·I²C 장치 보존 |
| 로컬 프로그램 | /usr/lib/librknnrt.so, rknn_server, /usr/local/lib/librockchip_mpp.so 및 VPU 라이브러리, libgstrockchipmpp.so, 홈 디렉터리의 소스·모델·실행 파일 보존 |

- 신규 서비스·모듈 개발 없음. 위 표의 기존 패키지·장치·파일 이름을 검증 식별자로 사용
- 기존 예외로 dnsmasq의 53번 포트 충돌, RKNPU 전력 모델 경고, OV5647 센서 미연결 상태 기록
- OV5647은 I²C 5-0036에 드라이버 바인딩이 없고 미디어 그래프에 센서가 없음. 촬영 성공은 미확인
- Wi-Fi 인터페이스 부재, HDMI 미연결 등 실장비 시험이 어려운 항목은 드라이버 확인과 실제 동작 검증을 구분
- 기존 장애 수리와 신규 하드웨어 활성화는 범위에서 제외

## 백업과 복구

- COM3를 제어·복구 콘솔로 사용. 대용량 전송은 COM3에서 대조한 호스트 키를 고정한 SSH 사용
- RADXA_USER_ID, RADXA_USER_PASS는 인증에만 사용. 명령행 인수·로그·Git에 값 기록 금지
- 백업 위치는 D:\radxa-backups 아래 작업별 새 디렉터리. 기존 파일 덮어쓰기 금지
- 암호화 키는 계정 비밀번호와 별도로 생성해 Windows 사용자 보호 저장소에 보관. 해당 PC와 사용자 프로필을 잃으면 복구가 제한되므로 키 복구 수단 확인 후 진행
- 쓰기 작업을 최소화한 상태에서 루트 파일을 소유권·권한·링크·ACL·확장 속성과 함께 보관. 가상 파일시스템과 별도 마운트 제외
- GPT 양끝과 첫 파티션 앞 부트 영역, p1·p2, eMMC boot0·boot1, SPI NOR 별도 보관. 루트 UUID, 파일시스템 정보, 패키지·설정 목록 동봉
- 실행 중인 파일 단위 백업은 오프라인 디스크 복제와 달리 단일 시점의 일관성을 보장하지 못함. 변경 파일 재확인 및 중요 데이터 불일치 시 중단
- 암호화 파일의 해시, 전체 복호화 무결성, 아카이브 목록, 원본 대비 부팅 파일·로컬 라이브러리 해시와 표본 복원 확인 후에만 패키지 변경
- 변경 전 eMMC에도 커널·initrd·DTB·오버레이·부팅 설정 사본 별도 보관. 기존 복구 메뉴는 기본 항목과 동일한 initrd를 사용하므로 독립 복구 수단에서 제외
- 부팅 실패 시 COM3로 U-Boot 진입 가능 여부 확인 후 보존한 사본으로 부팅 시도. 이 방법만으로 이전 사용자 공간 복원 불가
- 루트 복구 시 별도 부팅 매체 또는 eMMC 리더 필요. 대상 확인 후 기존 UUID와 메타데이터를 유지해 파일 복원. 부트 영역은 손상 확인 시에만 복원 검토
- 복호화·표본 복원 실패 시 업그레이드 보류. 파티션 재작성 및 저장장치 초기화는 자동 실행 금지

## 업그레이드와 중단 기준

- 변경 전 기존 기능 시험 및 백업 검증 완료. COM3와 SSH 인증, 전원·여유 공간, 패키지 무결성 및 저장소 접근 확인
- 현재 Ubuntu Ports Jammy 저장소만 구성됨. do-release-upgrade 미설치. 설치 후보와 22.04 업데이트의 의존성 변경 검토 후 공식 업그레이더 준비
- [Ubuntu 공식 절차](https://ubuntu.com/server/docs/how-to/software/upgrade-your-release/)에 따라 24.04 LTS 대상과 변경 목록 확인. 개발 릴리스 및 수동 저장소 일괄 치환 제외
- 보드 패키지와 부팅 훅 보호. 새 범용 커널로 기본 부팅 변경, 필수 드라이버·라이브러리 제거, 의존성 충돌 또는 업그레이더의 진행 거부 시 강행 금지
- 패키지 작업 도중 오류 발생 시 진행 중인 트랜잭션 강제 종료 금지. 콘솔을 유지해 오류 원인과 복구 가능성 확인
- 재부팅 전 커널·DTB·오버레이 해시, 루트 UUID, 콘솔 인자, initrd 압축 및 eMMC 모듈, SSH·네트워크 설정, 패키지 상태 검사. 하나라도 불일치 시 재부팅 보류
- 커널 유지 방식으로 해결 불가능할 경우 설계 재검토. 기존 패키지 자동 정리와 펌웨어 재기록 제외

## 인수 기준

- 재부팅 후 Ubuntu 24.04 LTS arm64, 지정 커널, eMMC 루트와 부가 마운트, 정상 패키지 의존성 확인
- COM3 로그인·관리자 권한, eth0·DNS, 동일 호스트 키의 SSH 실제 로그인 성공. 신규 실패 서비스 없음
- 변경 전후 같은 입력으로 engine-test, hello의 안전한 시험 경로, RKNN Whisper 공개 예제 추론, MPP 합성 영상 인코딩·디코딩, GStreamer 플러그인 로드 결과 비교
- 실행 파일의 공유 라이브러리 누락 및 [Ubuntu 24.04의 Python 3.12 전환](https://documentation.ubuntu.com/release-notes/24.04/)에 따른 기존 작업 환경 영향 확인
- 보존 대상별 기존 성공 기능의 회귀 없음. 미검증 항목은 별도 명시하고 핵심 기능의 기준 시험이 불가능하면 변경 전 원인 확인
- 실제 복구 부팅 검증 여부와 남은 위험을 결과에 포함. [Radxa 백업 문서](https://docs.radxa.com/en/rock3/rock3a/radxa-os/backup) 및 [ROCK 3A eMMC 복구 경로](https://docs.radxa.com/en/rock3/rock3a/low-level-dev/install-os-on-emmc) 참조
