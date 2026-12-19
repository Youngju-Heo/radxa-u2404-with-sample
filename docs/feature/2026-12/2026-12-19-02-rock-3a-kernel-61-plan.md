# ROCK 3A 커널 6.1 상세계획

## 원 요청

> [$dev-workflow](C:\Users\young\\.agents\skills\dev-workflow\SKILL.md) 호환성 검증하여 가능하면 6.1 기반으로 업그레이드

- 목표 — Ubuntu 24.04.5 LTS arm64의 기존 기능을 보존하고 실기 검증 통과 시에만 `6.1.84-9-rk2410`을 기본 커널로 전환
- 구조 — `5.10.160-12-rk356x` 부팅 경로 유지, 후보 전용 파일과 독립 설정으로 시험, 기존 부팅 경로로 복귀 확인 후 전환
- 도구 — COM3 1500000 8N1, SSH, PowerShell, DPAPI, GnuPG, DKMS, initramfs-tools, U-Boot extlinux
- 기준 — [승인 설계](2026-12-19-02-rock-3a-kernel-61-design.md), [Ubuntu 전환 결과](2026-12-19-01-rock-3a-ubuntu-2404-result.md)
- 수행 — 보드 한 대의 순차 작업으로 `superpowers:executing-plans`와 `superpowers:test-driven-development` 직접 적용. 체크박스별 실행 근거를 결과 문서에 기록

## 공통 제약과 변경 경로

- `K=6.1.84-9-rk2410`, `OLD=5.10.160-12-rk356x`, `B=/boot/rock-3a-kernel-61`, `S=/var/tmp/rock-3a-kernel-61` 사용. 기존 파일 충돌 시 덮어쓰기 금지
- 기존 eMMC `/dev/mmcblk0p3`, 5.10 이미지·initrd·DTB·오버레이·모듈, 펌웨어, U-Boot 바이너리·영구 환경, SPI, 파티션, Ubuntu 저장소·사용자 공간 유지
- 임시 추출 경로는 `$S` 사용. 후보 생성물은 `$B/{Image,initrd.img,rk3568-rock-3a.dtb,extlinux.conf}`, `/lib/modules/$K`, `/usr/src/linux-headers-$K` 및 해당 버전 DKMS 빌드·설치 기록으로 한정
- 변경 가능 설정은 `/boot/extlinux/extlinux.conf`와 `/etc/default/u-boot` 두 파일. 원본은 PC 백업과 `$B/original/`에 보관
- PC 실행 식별자는 `kernel-61-yyyyMMdd-HHmmss`로 생성. 외장 `D:\radxa-backups\<run>\`, 내부 `%LOCALAPPDATA%\radxa-backups\<run>\` 사용
- 저장소 결과 파일은 `docs/feature/2026-12/2026-12-19-02-rock-3a-kernel-61-result.md`. 자격 증명·개인 파일·백업 키·원시 콘솔 로그 커밋 제외

## 주요 실패 조건과 판정

| 실패 조건 | 확인 방법과 처리 | 단계 |
| --- | --- | --- |
| 외장 SSD 재읽기 오류 또는 백업 누락 | 양쪽 암호문 해시와 복원 표본 대조 실패 시 배치 중단 | 2 |
| 새 ABI와 맞지 않는 무선 모듈 | 세 모듈의 빌드·심볼·버전 불일치 시 시험 보류 | 3 |
| initrd에서 eMMC 로드 실패 또는 DTBO 중복 적용 | initrd 내부 의존성 해석과 병합 DTB 단독 지정 확인 | 4 |
| 가속기 사용 후 재부팅 정지 | 추론·영상 시험 직후 5.10 자동 복귀까지 COM3로 확인 | 5 |
| 메뉴 갱신으로 부팅 항목 유실 | 전환 시 생성기 실행 전후 해시 및 3개 항목 비교 | 6 |

## 1. 변경 전 기준 확보

- [ ] COM3로 보드 모델·UUID·`uname -r`·`/etc/os-release` 확인. `RADXA_USER_ID`와 `RADXA_USER_PASS`를 메모리에서만 사용. 콘솔에서 확인한 SSH 호스트 키로 PC 접속 검증
- [ ] 목표 검사 `test "$(uname -r)" = "$K"`가 1로 실패하고 `test "$(uname -r)" = "$OLD"`가 0으로 통과하는지 확인. `findmnt /`와 `lsblk -f`에서 루트 UUID `270394e3-5352-4f26-8527-5d0e9d74b3b3` 확인
- [ ] `df -h`, `free -h`, `dpkg --audit`, `apt-get check`, `systemctl --failed`, `journalctl -k -b`로 여유 공간·실패 서비스·I/O 오류 기록. 진행 중인 패키지 작업 및 사용자 작업 충돌 시 재부팅 보류
- [ ] `ip -br a`, `ethtool eth0`, `getent hosts ports.ubuntu.com`, SSH 로그인, `usb0`와 `radxa-adbd`·`radxa-usbnet` 상태 기록. 실제 유닛명은 `systemctl list-units --all`에서 확인
- [ ] `dkms status`, `lsmod`, `lsusb -t`, `lspci -k`, `media-ctl -p`, `/sys/class`의 장치별 드라이버 링크, `/proc/asound/cards`, `/dev/{dri,mali*,rga*,mpp*,video*,media*,gpiochip*,i2c-*}` 및 NPU 버전 기록. 기존 dnsmasq 포트 충돌·BT 오류 -110·OV5647 미바인딩·MPP 정리 경고 별도 분류
- [ ] 아래 공통 시험 통과 결과를 비교 기준으로 저장. 기존 성공 기능이 재현되지 않으면 원인 확인 전 변경 보류

### 공통 가속기 시험

- [ ] `~/work/*-rock3a`의 단일 프로젝트에서 `build/engine/engine-test`와 `build/bin/hello` 실행. 종료 코드 0, `engine-test: ok`, RKNN·MPP 가용 및 `ldd` 누락 없음 확인
- [ ] `~/spike/rknn_model_zoo/examples/whisper/build`에서 모델·입력 SHA-256 기록 후 아래 명령 실행. 종료 코드 0, NPU 사용 및 비어 있지 않은 영문 인식 문장 일치 확인

```bash
timeout 180 ./rknn_whisper_demo ./model/whisper_encoder_base_20s.rknn \
  ./model/whisper_decoder_base_20s.rknn en ./model/test_en.wav
```

- [ ] 매번 빈 임시 경로에서 다음 명령 실행. 종료 코드 0, EOS, 비어 있지 않은 30프레임 및 파일명 순서별 해시 목록 일치 확인

```bash
timeout 60 gst-launch-1.0 -e videotestsrc num-buffers=30 pattern=smpte ! \
  video/x-raw,format=NV12,width=640,height=480,framerate=30/1 ! \
  mpph264enc ! h264parse ! mppvideodec ! multifilesink location='frame-%03d.raw'
find . -name 'frame-*.raw' -type f -size +0c | wc -l
sha256sum frame-*.raw | sha256sum
```

- [ ] 직전 영상 기준 `49eee4a967c2e4bed0809ddce4ca193a9fd5e0fb7d79aa61c5762b01d93705e3`과 차이가 있으면 해시 생성 방식·포맷·패딩과 실제 화소 차이 구분. 같은 명령으로 얻은 5.10 기준과 6.1 결과 비교

## 2. Ubuntu 24.04 복구 자료 검증

- [ ] 부팅 설정과 `l0`·`l0r` 참조 파일의 SHA-256 기록. `/boot`, `/etc/default/u-boot`, `/etc/kernel`, `/etc/initramfs-tools`, `/etc/dkms`, `/etc/systemd/network`, `/usr/lib/linux-image-$OLD`, `/usr/lib/modules/$OLD`, `/usr/src`의 3단계 DKMS 원본과 `/var/lib/dkms` 백업. 심볼릭 링크 대상 포함 여부 확인
- [ ] SSH로 tar의 권한·ACL·확장 속성을 유지한 zstd 스트림 전송. PC에서 새 임의 키를 Windows 사용자 DPAPI로 보호해 내부 `key.dpapi`에 저장하고 Git GnuPG의 AES256 대칭 암호화로 외장 `kernel-backup.tar.zst.gpg` 생성. 평문 백업과 명령행 키 노출 금지
- [ ] 내부 `verified-copy`로 암호문 복사. 양쪽 `Get-FileHash -Algorithm SHA256` 일치, 저장 키로 복호화한 전체 스트림의 zstd 및 tar 검사 통과, 별도 경로에 복원한 메뉴·커널·DTB·모듈 해시 일치 확인. `sha256sums.txt`와 `recovery.md` 작성
- [ ] 검증 후에만 root 전용 `$S`와 `$B/original` 생성 및 원본 설정 복사. 기존 22.04 백업과 5.10 부팅 파일의 원위치 보존

## 3. 후보 커널과 DKMS 준비

- [ ] PC의 `%TEMP%\rock-3a-61-review-20261219`에서 검증한 이미지·헤더를 `$S`로 전송. 설계의 SHA-256 두 값 및 `dpkg-deb -f`의 패키지명·버전·arm64 대조. 누락 시 동일 서명 색인에서 재확보
- [ ] `dpkg-deb -x`로 별도 경로에 추출. `dpkg -i` 및 패키지 후크 실행 제외. `gzip -dc`로 Image 생성 후 오프셋 56의 ARM64 매직 `41 52 4d 64` 확인
- [ ] `/lib/modules/$K`와 `/usr/src/linux-headers-$K`만 버전별 배치. `build` 링크 및 `make -s -C /lib/modules/$K/build kernelrelease` 결과가 `$K`와 일치하는지 확인
- [ ] `8852be/1.15.10.0.5.0-3`, `8852bu/1.15.7.112-2`, `rtk_btusb/20220330-1` 각각 `dkms build -m "$m" -v "$v" -k "$K"` 성공 후 같은 인자의 `dkms install` 적용. 기존 소스 수정·강제 설치·5.10 모듈 복사 제외
- [ ] `depmod -a "$K"` 후 `depmod -n -e -E "/lib/modules/$K/build/Module.symvers" "$K"` 진단 확인. 각 모듈의 `modinfo -k "$K" -F vermagic` 첫 필드 일치와 `modprobe -S "$K" --show-depends` 성공 확인. `dkms status`에서 두 버전 모두 3종 installed 확인

## 4. 시험 부팅 파일 구성

- [ ] 기존 DTBO 2개를 후보 `rockchip/rk3568-rock-3a.dtb`에 NPU·카메라 순으로 `fdtoverlay` 병합. PC에서 처리한 경우 실기 원본과 입력 해시 일치 확인. `fdtget`으로 모델·FIQ 1500000·eMMC·GMAC·NPU·ISP·GPU 상태 및 OV5647 노드 확인
- [ ] `mkinitramfs -o "$B/initrd.img" "$K"` 실행. `lsinitramfs`와 `unmkinitramfs`로 본문 추출 후 `sdhci-of-dwcmshc` 의존성·XZ 해제 지원·ext4 및 필요한 비압축 펌웨어 확인. 누락 시 후보용 임시 설정에서만 보완 후 재생성
- [ ] `$B/extlinux.conf`에 `label rock-3a-61`, `linux /boot/rock-3a-kernel-61/Image`, 같은 디렉터리의 `initrd`와 `fdt` 절대경로 지정. 기존 `l0`의 `append` 그대로 사용. 후보 블록의 `fdtdir`·`fdtoverlays` 부재 확인
- [ ] 파일별 접근성·크기·해시, 5.10 메뉴와 참조 파일 원본 일치, `linux-version list --paths`의 자동 탐색 대상 불변 확인 후 `sync`

## 5. 1회 시험 부팅과 복귀 검증

- [ ] COM3 기록을 시작하고 정상 재부팅 후 U-Boot 자동 부팅 중단. `help sysboot`, `printenv pxefile_addr_r kernel_addr_r ramdisk_addr_r fdt_addr_r`, `ls mmc 0:3 /boot/rock-3a-kernel-61`로 명령 문법·주소·실제 파티션 확인
- [ ] 지원 확인 시 `sysboot mmc 0:3 any ${pxefile_addr_r} /boot/rock-3a-kernel-61/extlinux.conf` 실행. 영구 환경 저장 금지. 지원하지 않으면 기존 5.10으로 복귀 후 원본 메뉴에 후보만 추가하고 `default l0` 유지, `timeout 50`에서 COM3로 수동 선택. 복귀 수단 미확보 시 중단
- [ ] `test "$(uname -r)" = "$K"`의 종료 코드 0 및 `/proc/cmdline`·실제 마운트·콘솔·모델 확인. 단순 SSH 재접속과 5.10 자동 복귀를 시험 성공으로 판정하지 않음
- [ ] 1단계의 통신·서비스·장치·가속기 시험 재실행. eth0 1 Gbps·기존 IP·호스트 키·SSH 로그인 확인. 3종 모듈의 적재 상태와 연결 장치 드라이버 확인. 미적재 모듈은 기존 바인딩을 해제하지 않고 안전한 경우 실제 로드 검사. 미연결 장치의 물리 시험 한계 기록
- [ ] `journalctl -k -b`에서 새 oops·IOMMU 오류·펌웨어 누락·MMC 오류 확인. 가속기 사용 직후 정상 재부팅하여 조작 없이 `$OLD`로 복귀하고 SSH 로그인까지 확인. 정지·신규 장애·필수 항목 미검증 시 7단계 적용

## 6. 통과 시에만 기본 부팅 전환

- [ ] 검증한 5.10 원본 메뉴에 시험한 후보 블록을 한 번만 추가. `default rock-3a-61`과 `timeout 50` 적용. `l0`·`l0r` 본문 불변 및 모든 경로 확인
- [ ] 현행 `/usr/sbin/u-boot-update`는 별도 경로의 후보를 자동 생성하지 못하므로 `/etc/default/u-boot`에 `U_BOOT_UPDATE="false"` 설정. 메뉴와 설정은 각각 같은 디렉터리의 임시 파일을 검증한 뒤 원자적 교체 및 `sync` 수행
- [ ] `u-boot-update` 실행 결과 비활성 안내와 종료 코드 0 확인. 전후 메뉴 해시 일치 및 세 항목 존재 확인. 이후 커널 변경 시 수동 메뉴 관리와 원상복구 절차를 복구 안내에 기록
- [ ] 조작 없이 재부팅하여 6.1 기본 진입 확인. 1단계의 버전·접속·드라이버·가속기·서비스 및 패키지 검사 통과 시 완료. 실패 시 7단계 적용

## 7. 실패 복구와 결과 기록

- [ ] 설정 변경 전 실패 시 미적용 복원 단계 생략. 실패 시 오류와 마지막 부팅 지점 기록. 시스템 응답 시 정상 재부팅 우선. 정지 시 물리적 전원 재인가 필요 여부 안내. COM3에서 5.10 `l0` 선택 또는 원본 메뉴의 기본 부팅 이용
- [ ] `uname -r`로 5.10 확인 후 원래 메뉴와 `/etc/default/u-boot` 복원. 이번 작업에서 생성한 6.1 전용 DKMS 상태만 `dkms remove -m "$m" -v "$v" -k "$K"`로 해제. 신규 파일 목록과 경로 대조 후 후보 파일만 정리. 기존 커널·백업 보존
- [ ] 복귀 시 원본 해시·기본 부팅·SSH·DKMS·1단계 성공 기능 재확인. 성공 시 후보 파일과 원본 설정 사본 유지. 양쪽 모두 작업용 임시 파일만 정리
- [ ] 결과 문서에 단계별 증거, 실제 기본 커널, 기존 문제와 신규 차이, 미실행 검사 사유, 복구 위치·수동 유지보수 방법 기록. `git diff --cached --check` 통과 후 결과 문서만 `docs: rock-3a-kernel-61 실기 검증 결과와 부팅 상태 기록`으로 커밋
- [ ] `superpowers:requesting-code-review` 기준으로 `56862e8..HEAD` 전체 변경을 한 번 직접 리뷰. 원 요청 충족 여부와 발견한 모든 문제 보고 후 사용자 확인 대기
