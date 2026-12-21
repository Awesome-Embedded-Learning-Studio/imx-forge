#!/usr/bin/env bash
# Build small, independent ext4 roots for the virt labs. Never access a real disk.
set -euo pipefail
export LC_ALL=C
here=$(cd -- "$(dirname -- "$0")" && pwd)
out=${LAB_OUT:-$HOME/imx-virt-lab}
cross=${CROSS_COMPILE:-arm-none-linux-gnueabihf-}
[[ $out == /* && $out != / && $out != *[[:space:]]* ]] || exit 2
mkdir -p "$out"
mode=${2:-static}
case $mode in static|dynamic|missing-loader|service) ;; *) echo 'Unknown lab image' >&2; exit 2 ;; esac

case ${1:-} in
    build)
        work=$(mktemp -d "$out/root.XXXXXX")
        root=$work/tree
        mkdir -p "$root/dev" "$root/lib"
        case $mode in
            static) cp "$out/init" "$root/init" ;;
            service)
                "${cross}gcc" -Wall -Wextra -O2 -static "$here/service.c" -o "$root/init"
                "${cross}gcc" -Wall -Wextra -O2 -static "$here/sample.c" -o "$root/sample"
                ;;
            dynamic|missing-loader)
                "${cross}gcc" -Wall -Wextra -O2 "$here/init.c" -o "$root/init"
                "${cross}readelf" -l "$root/init" | grep -F 'interpreter: /lib/ld-linux-armhf.so.3]'
                cp "$("${cross}gcc" -print-file-name=libc.so.6)" "$root/lib/libc.so.6"
                if [[ $mode == dynamic ]]; then
                    cp "$("${cross}gcc" -print-file-name=ld-linux-armhf.so.3)" "$root/lib/ld-linux-armhf.so.3"
                fi
                ;;
        esac
        truncate -s 16M "$work/root.ext4"
        mke2fs -q -t ext4 -d "$root" -F "$work/root.ext4"
        mv -T -- "$work/root.ext4" "$out/$mode.ext4"
        ;;
    run)
        device=${3:-vda}
        [[ $device == vda || $device == vda2 ]] || exit 2
        exec qemu-system-arm -M virt -cpu cortex-a15 -m 256M -nographic -no-reboot \
            -kernel "${LAB_KERNEL:-$out/zImage}" \
            -drive "if=none,file=$out/$mode.ext4,format=raw,id=root,readonly=on" \
            -device virtio-blk-device,drive=root \
            -append "console=ttyAMA0 root=/dev/$device rootwait=3 ro init=/init panic=1 -- 120"
        ;;
    *) echo "Usage: bash $0 build|run static|dynamic|missing-loader|service [vda|vda2]" >&2; exit 2 ;;
esac
