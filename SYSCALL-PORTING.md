# iSH syscall 보강 절차

이 문서는 Ubuntu/glibc 또는 최신 Alpine 프로그램이 iSH에서 `Bad system call`로 종료될 때 사용하는 최소 개발 루프입니다.

## 1. 재현 로그 수집

iSH에서 rootfs를 실행하기 전에 기존 로그를 저장합니다.

```sh
dmesg > /tmp/ish-dmesg.before
chroot /root/ubuntu-26.04-i386 /bin/bash -l
# 실패 후 새 iSH 셸로 돌아와서
dmesg > /tmp/ish-dmesg.after
diff -u /tmp/ish-dmesg.before /tmp/ish-dmesg.after
```

관심 있는 줄은 다음 형식입니다.

```text
123(bash) missing syscall 435 eip=0x...
123(bash) stub syscall 422 eip=0x...
```

`missing`은 syscall 테이블에 항목이 없다는 뜻이고, `stub`은 항목은 있지만 아직 `ENOSYS`를 반환하는 뜻입니다. `Bad system call`이 발생한 경우에는 실패 직전의 번호와 `eip`, 여섯 개 인자를 함께 보존해야 합니다.

## 2. 분류

- **선택적 기능**: `rseq`, `futex_time64`, `faccessat2`처럼 glibc가 시도하지만 실패해도 계속할 수 있는 호출은 우선 `ENOSYS` fallback을 유지합니다.
- **관찰/정보 조회**: 반환값을 안전하게 정의할 수 있으면 최소 구현을 추가합니다.
- **프로세스·메모리·동기화**: `clone3`, `set_tid_address`, `futex`, `mmap`처럼 잘못 구현하면 데이터 손상이 생기는 syscall은 성공 stub로 바꾸지 않습니다.
- **위험한 syscall**: mount, ptrace, reboot, namespace 관련 호출은 iSH의 보안 모델을 먼저 검토합니다.

## 3. 구현 순서

1. `kernel/calls.c`의 테이블에 번호와 handler를 등록합니다.
2. handler는 게스트 i386 ABI 레지스터를 검증하고, 실패 시 정확한 `errno`를 반환합니다.
3. 호스트 syscall을 직접 노출하지 말고 기존 `kernel/` 추상화와 파일 디스크립터 검사를 재사용합니다.
4. 동일한 프로그램을 다시 실행해 로그에서 해당 syscall이 사라졌는지 확인합니다.
5. Alpine 기본 셸과 기존 iSH 테스트를 먼저 돌린 후 Ubuntu 재현 케이스를 추가합니다.

## 4. 빌드·검증

macOS/Xcode 환경에서 iSH를 빌드한 뒤 다음을 확인합니다.

```sh
meson setup build
meson compile -C build
meson test -C build
```

iOS 앱 빌드는 Xcode에서 수행합니다. 새 syscall을 추가할 때는 성공 stub을 임시 해결책으로 사용하지 말고, 최소한 `ENOSYS` 경로와 기능 정상 경로를 각각 테스트합니다.

## 현재 패치

`kernel/calls.c`는 이제 누락 또는 명시적 stub syscall에 대해 번호만 출력하지 않고 `eip`와 게스트 인자 6개를 출력합니다. 이 계측 패치로 실제 Ubuntu bash 실패 syscall을 먼저 특정한 뒤, 그 번호에 한정해 보강합니다.
