#!/usr/bin/env bash
# Verify the default threshold. Run after the kernel and pack steps.
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
for sample in 99 100 120; do
    if (( sample < 100 )); then expected=on; else expected=off; fi
    serial=$(timeout "${BOOT_TIMEOUT:-30}" bash "$here/lab.sh" run "$sample" | tr -d '\r') || {
        printf '%s\n' "$serial" >&2
        exit 1
    }
    line="/init: pid=1 sample=$sample light=$expected"
    if ! grep -Fxq "$line" <<< "$serial" || ! grep -Fxq 'reboot: Power down' <<< "$serial"; then
        printf 'Expected %s followed by poweroff, got:\n%s\n' "$line" "$serial" >&2
        exit 1
    fi
    echo "$line"
done
