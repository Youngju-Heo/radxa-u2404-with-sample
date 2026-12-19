# ROCK 3A Ubuntu 24.04 업그레이드 결과

## 실행 결과

- 2026-12-19 21:56~23:19 KST, COM3 1500000 8N1 및 키를 대조한 SSH 사용
- Ubuntu 22.04.5 LTS arm64에서 24.04.5 LTS arm64로 현재 eMMC 업그레이드 완료
- 공식 do-release-upgrade 종료 코드 0. 22.04 정비 후 1회, 24.04 전환 후 2회 재부팅
- [설계](2026-12-19-01-rock-3a-ubuntu-2404-design.md) 및 [상세계획](2026-12-19-01-rock-3a-ubuntu-2404-plan.md) 기준 검증

## 전후 비교

| 검증 | 변경 전 | 최종 재부팅 후 |
| --- | --- | --- |
| 목표 검사 | 버전 불일치로 종료 코드 1 | 24.04·noble·arm64·지정 커널 일치 |
| 커널·부팅 | 5.10.160-12-rk356x, U-Boot 2023.07.02 | 커널·DTB·오버레이 해시 동일, 기본·복구 메뉴의 버전 표시만 변경 |
| eMMC | p3 루트, p1 /config, p2 /boot/efi | 마운트 및 UUID 유지, 루트 여유 43 GiB |
| 접속 | COM3, SSH 22, eth0 | 관리자 인증·동일 SSH 호스트 키·실제 로그인·DNS 정상, eth0 1 Gbps 및 기존 IPv4 유지 |
| 드라이버 | 보드 패키지 18종, DKMS 3종 | 설치 버전·DKMS 상태 동일, 펌웨어 61개 해시 일치 |
| 주변 장치 | Mali, RGA, NPU, MPP, USB, hci0, RK809·HDMI 오디오, GPIO·I²C, 영상 장치 | 수집 목록 일치, Radxa USB 서비스 2개 활성 |
| engine-test·hello | RKNN 2.3.2, RKNPU 0.8.8, MPP 1.3.10 | 동일 버전, 두 실행 파일 정상 종료, 공유 라이브러리 누락 없음 |
| Whisper NPU | test_en.wav, base_20s, 14.738초 | 동일 모델·음원 해시, 영문 인식 문장 일치, 14.653초 |
| H.264 MPP | 640×480 NV12 합성 영상 30프레임 | 같은 요소로 인코딩·디코딩, EOS 도달, 프레임별 해시 목록의 SHA-256 일치 |
| 개발 환경 | Python 3.10.12, OpenCV 4.5.4, GStreamer 1.20 | Python 3.12.3, pip check 정상, OpenCV 4.6.0 개발 패키지 20종, GStreamer 1.24.2 |
| 패키지·서비스 | dnsmasq 53번 포트 충돌 | dpkg --audit 및 apt-get check 통과, 신규 실패 서비스 없음 |

- 영상 비교 해시 `49eee4a967c2e4bed0809ddce4ca193a9fd5e0fb7d79aa61c5762b01d93705e3`
- 추론 시간은 단일 실행 기록으로 성능 비교 판정에서 제외

## 호환성 조치

- 업그레이더의 dthelper 자기 대체 판정으로 제거된 dthelper·libreelec-alsa-utils를 기존 파일로 재구성한 패키지에서 복원. dpkg 검증 통과
- TBB 의존성 충돌에 따라 Noble용 OpenCV·GStreamer 관련 46개 패키지 반영. 기존 4.5 ABI에 직접 연결된 별도 프로그램은 재빌드 필요 가능
- 기존 커널의 압축 펌웨어 미지원에 따라 누락된 비압축 펌웨어 경로 12개와 링크 대상 복원. 새 커널용 전체 펌웨어 호환은 검증 범위 밖
- 초기 cpio 4458블록 뒤 gzip 본문 검사 통과. 분리한 initrd 환경에서 kmod의 XZ 지원 및 sdhci-of-dwcmshc.ko.xz 의존성 해석 확인
- 첫 Noble 부팅에서 end1으로 바뀐 내장 포트만 `/etc/systemd/network/10-rock-3a-eth.link`로 eth0 유지
- 설치 과정에서 활성화된 samba-ad-dc를 기존 마스크 상태로 복원. 재부팅 후 systemd-networkd-wait-online 시간 초과 해소
- 기존 패키지 239개 일괄 삭제 거절. 18종 임시 보류 해제 후 모의 업그레이드에서 교체 대상인 u-boot-menu만 4.1.0ubuntu1로 보류
- Radxa 전용 커널 공급원 미설정. Ubuntu 사용자 공간 업데이트와 별개로 커널 유지보수 필요

## 백업과 복구

- 외장 SSD `D:\radxa-backups\20261219-215659\`에 boot.tar.zst.gpg, root.tar.zst.gpg, sha256sums.txt, recovery.md 보관
- Windows 디스크 이벤트 51 두 차례 발생. 두 암호문 재읽기 및 SHA-256 일치 확인 후 `%LOCALAPPDATA%\radxa-backups\20261219-215659\verified-copy\`에 내부 사본 보존(약 6.4 GB)
- 키 파일 `%LOCALAPPDATA%\radxa-backups\20261219-215659\key.dpapi` 및 원래 Windows 사용자 프로필 필요
- 최초 루트 백업의 가상 파일시스템 변동 경고로 재수집. 별도 읽기 전용 마운트에서 실행 중인 소켓 3개 제외. 단일 시점 디스크 복제와 차이 있음
- 잘린 암호문·잘못된 키 거부, 정상 전체 복호화, 부트 영역 7개 크기·해시 및 루트 119,827항목과 표본 15개 복원 확인
- PowerShell 복구 예시의 줄바꿈 처리 수정 후 실제 부팅 백업 복호화·zstd 검사 통과
- 보드 `/boot/rock-3a-20261219-215659/`에 원본 부팅 파일과 호환성 복구 자료 보관. 별도 매체 전체 복원 부팅은 미실시

## 잔여 사항

- 기존 dnsmasq 실패, Bluetooth 초기화 오류 -110, OV5647 드라이버 미바인딩, RKNPU 전력 모델 및 MPP 종료 경고 유지
- U-Boot의 OP-TEE 초기화·크기 0 FDT 메모리 예약 오류와 커널의 PCIe·SCMI 등 초기화 경고 관찰. 실제 부팅과 검증 대상 가속 기능 통과
- 22.04 정비 후 재부팅 중 rk_iommu_read에서 약 60초 RCU 지연 후 자동 재시작. 최종 재부팅은 약 29초 내 로그인 화면 도달
- 실제 카메라 촬영, 무선 연결, HDMI·오디오 출력, GPIO·I²C 외부 신호, GPU 렌더링 및 모든 사용자 프로그램의 개별 동작은 미검증
- Windows OpenSSH의 표준 입력 설정 미지원으로 격리한 Paramiko 사용. 한국어 계획 제목을 자동 추출하지 못해 전용 브랜치의 단계별 실행 기록으로 관리

## 최종리뷰

- 승인된 직접 실행 방식으로 전체 브랜치 1회 자체 검토. 독립 검토자 없음
- 계획 대비 변경 사항은 펌웨어·오디오 설정 복원, 유선 포트명 고정, Samba AD 마스크 복구, 내부 백업 사본 추가. 첫 부팅에서 확인한 문제와 외장 SSD 오류에 대응한 조치
- 중요 사항은 외장 SSD 오류 이력, 원래 Windows 사용자 프로필에 종속된 키, 전용 커널의 별도 유지보수 및 구 OpenCV ABI 호환 범위
- 후속 관찰 대상은 기존 서비스·하드웨어 경고와 종료 시 지연. 실물 주변기기 및 전체 복원 부팅은 별도 검증 필요

### 원 요청 충족 판정

- [원 요청](2026-12-19-01-rock-3a-ubuntu-2404-design.md#원-요청)의 24.04 전환은 eMMC 재부팅과 실제 시스템 식별 결과로 충족
- 현재 기능 유지 조건은 기존 응용 프로그램 시험, 실제 NPU·MPP 출력, 통신·드라이버 비교 범위에서 충족
- 미연결 장치 및 미실행 기능의 실동작 보장은 판정에서 제외. 인증 값은 Git 및 결과 문서에 저장하지 않음
