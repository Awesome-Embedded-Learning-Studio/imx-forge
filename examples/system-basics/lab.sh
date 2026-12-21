#!/usr/bin/env bash
# Build in a dedicated directory. Never touch the i.MX kernel configuration.
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
linux=${LINUX_SRC:-$here/../../third_party/linux_mainline}
out=${LAB_OUT:-$HOME/imx-virt-lab}
export ARCH=arm CROSS_COMPILE=${CROSS_COMPILE:-arm-none-linux-gnueabihf-}
[[ $out == /* && $out != / && $out != *[[:space:]]* ]] || {
    echo 'Set LAB_OUT to a dedicated absolute path without spaces.' >&2
    exit 2
}

case ${1:-} in
    kernel)
        [[ -f $linux/Makefile ]] || { echo 'Initialize third_party/linux_mainline first.' >&2; exit 1; }
        mkdir -p "$out/linux"
        cp "$here/virt.config" "$out/linux/.config"
        make -C "$linux" O="$out/linux" olddefconfig
        make -C "$linux" O="$out/linux" -j"${JOBS:-4}" zImage
        cp "$out/linux/arch/arm/boot/zImage" "$out/zImage"
        ;;
    pack)
        [[ -x $out/linux/usr/gen_init_cpio ]] || { echo 'Run the kernel step first.' >&2; exit 1; }
        "${CROSS_COMPILE}gcc" -O2 -Wall -Wextra -static "$here/init.c" -o "$out/init"
        # gen_init_cpio writes the console node into the archive without root.
        archive=$(mktemp "$out/initramfs.XXXXXX")
        (cd "$out" && printf '%s\n' 'dir /dev 755 0 0' 'nod /dev/console 600 0 0 c 5 1' \
            'file /init init 755 0 0' | linux/usr/gen_init_cpio - | gzip -n > "$archive")
        mv -- "$archive" "$out/initramfs.cpio.gz"
        ;;
    run)
        sample=${2-99}
        [[ $# -le 2 && $sample =~ ^[0-9]{1,5}$ ]] && (( 10#$sample <= 65535 )) || {
            echo 'Use one decimal sample (0..65535).' >&2; exit 2
        }
        exec qemu-system-arm -M virt -cpu cortex-a15 -m 256M -nographic -no-reboot \
            -kernel "$out/zImage" -initrd "$out/initramfs.cpio.gz" \
            -append "console=ttyAMA0 rdinit=/init -- $sample"
        ;;
    *) echo "Usage: bash $0 kernel | pack | run [sample]" >&2; exit 2 ;;
esac
