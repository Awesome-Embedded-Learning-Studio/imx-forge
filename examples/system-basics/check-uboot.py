"""Replay the ARM32 virt console exercise. Requires the default threshold."""

import argparse
import os
from pathlib import Path
import select
import subprocess
import sys
import time


def receive(vm, expected):
    deadline = time.monotonic() + 30
    data = bytearray()
    while expected not in data:
        if not select.select([vm.stdout], [], [], max(0, deadline - time.monotonic()))[0]:
            raise TimeoutError(f"waiting for {expected!r}")
        chunk = os.read(vm.stdout.fileno(), 4096)
        if not chunk:
            raise RuntimeError(f"QEMU stopped before {expected!r}")
        sys.stdout.buffer.write(chunk)
        sys.stdout.buffer.flush()
        data.extend(chunk)
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--service', action='store_true', help='boot from the second partition')
    args = parser.parse_args()
    if args.service:
        prepare = ('ext4ls virtio 0:2 /',
                   'env set bootargs console=ttyAMA0 root=/dev/vda2 rootwait=3 ro init=/init panic=1')
        boot = b'bootz 42000000 - ${fdt_addr}\n'
        markers = [b'VFS: Mounted root (ext4 filesystem)', b'parent=1', b'/init: sample exit=0']
    else:
        prepare = ('load virtio 0:1 46000000 /initramfs.cpio.gz',
                   'env set rdsize ${filesize}', 'env print rdsize',
                   'env set bootargs console=ttyAMA0 rdinit=/init -- 120')
        boot = b'bootz 42000000 46000000:${rdsize} ${fdt_addr}\n'
        markers = [b'/init: pid=1 sample=120 light=off']
    script = Path(__file__).with_name('uboot.sh')
    with subprocess.Popen(['bash', script, 'console'], stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT) as vm:
        try:
            receive(vm, b'Hit any key to stop autoboot:')
            vm.stdin.write(b' ')
            vm.stdin.flush()
            receive(vm, b'=> ')
            for cmd in (
                'version', 'bdinfo', 'help bootz',
                'printenv kernel_addr_r ramdisk_addr_r fdt_addr bootdelay bootcmd',
                'virtio scan', 'virtio info', 'ext4ls virtio 0:1 /',
                'load virtio 0:1 42000000 /zImage', 'md.b 42000024 4',
                *prepare,
                'env print bootargs',
            ):
                vm.stdin.write(cmd.encode() + b'\n')
                vm.stdin.flush()
                receive(vm, b'=> ')
            vm.stdin.write(boot)
            vm.stdin.flush()
            log, _ = vm.communicate(timeout=40)
            sys.stdout.buffer.write(log)
            if vm.returncode or not all(m in log for m in [*markers, b'reboot: Power down']):
                raise RuntimeError('The guest did not complete the exercise')
        finally:
            if vm.poll() is None:
                vm.kill()


if __name__ == '__main__':
    main()
