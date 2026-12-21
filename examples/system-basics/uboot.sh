#!/usr/bin/env bash
# ARM32 virt only. The disk is a disposable image, never a block device.
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
src=${UBOOT_SRC:-$here/../../third_party/uboot-mainline}
out=${LAB_OUT:-$HOME/imx-virt-lab}
export CROSS_COMPILE=${CROSS_COMPILE:-arm-none-linux-gnueabihf-}
[[ $out == /* && $out != / && $out != *[[:space:]]* ]] || {
    echo 'Use a dedicated absolute LAB_OUT path without spaces.' >&2
    exit 2
}
case ${1:-} in
    build)
        [[ -f $src/Makefile ]] || { echo 'Initialize third_party/uboot-mainline first.' >&2; exit 1; }
        if [[ -d /usr/lib/openssl-3/pkgconfig ]]; then
            export PKG_CONFIG_PATH="/usr/lib/openssl-3/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
        fi
        mkdir -p "$out/uboot"
        make -C "$src" O="$out/uboot" qemu_arm_defconfig
        make -C "$src" O="$out/uboot" -j"${JOBS:-4}" u-boot.bin
        ;;
    disk)
        tmp=$(mktemp -d "$out/boot.XXXXXX")
        mkdir "$tmp/files"
        cp "$out/zImage" "$tmp/files/"
        layout='start=2048,size=65536,type=83'
        case ${2:-ram} in
            ram) cp "$out/initramfs.cpio.gz" "$tmp/files/" ;;
            service)
                [[ $(stat -c %s "$out/service.ext4") == 16777216 ]] || {
                    echo 'Build the 16 MiB service image first.' >&2
                    exit 1
                }
                layout+=$'\nstart=73728,size=32768,type=83'
                ;;
            *) echo 'Use disk or disk service.' >&2; exit 2 ;;
        esac
        truncate -s 32M "$tmp/part.ext4"
        mke2fs -q -t ext4 -d "$tmp/files" -F "$tmp/part.ext4"
        truncate -s 64M "$tmp/boot.img"
        printf 'label: dos\nunit: sectors\n%s\n' "$layout" | sfdisk -q "$tmp/boot.img"
        dd if="$tmp/part.ext4" of="$tmp/boot.img" bs=512 seek=2048 conv=notrunc status=none
        if [[ ${2:-ram} == service ]]; then
            dd if="$out/service.ext4" of="$tmp/boot.img" bs=512 seek=73728 conv=notrunc status=none
        fi
        mv -T -- "$tmp/boot.img" "$out/boot.img"
        # Discard only the staging files made in the fresh mktemp directory.
        unlink "$tmp/part.ext4"
        unlink "$tmp/files/zImage"
        if [[ -f $tmp/files/initramfs.cpio.gz ]]; then unlink "$tmp/files/initramfs.cpio.gz"; fi
        rmdir "$tmp/files" "$tmp"
        ;;
    console)
        exec qemu-system-arm -M virt -cpu cortex-a15 -m 256M -nographic -no-reboot \
            -bios "$out/uboot/u-boot.bin" -drive "if=none,file=$out/boot.img,format=raw,id=hd0,readonly=on" \
            -device virtio-blk-device,drive=hd0
        ;;
    *) echo "Usage: bash $0 build | disk [service] | console" >&2; exit 2 ;;
esac
