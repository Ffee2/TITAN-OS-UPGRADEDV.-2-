#!/usr/bin/env bash
# Path: pc/test-qemu.sh
# Boots a built TITAN OS ISO image inside QEMU.
set -euo pipefail

ISO_PATH="${1:-}"
ARCH="${2:-x86_64}"
RAM="${3:-2048}"

[ -n "$ISO_PATH" ] || { echo "Usage: pc/test-qemu.sh <path/to/titan-os.iso> [x86_64|aarch64] [ram_mb]"; exit 1; }
[ -r "$ISO_PATH" ] || { echo "ISO file not found: $ISO_PATH" >&2; exit 1; }

if [ "$ARCH" = "aarch64" ]; then
    command -v qemu-system-aarch64 >/dev/null 2>&1 || { echo "qemu-system-aarch64 is not installed." >&2; exit 1; }
    exec qemu-system-aarch64 -M virt -cpu max -m "$RAM" -smp 4 -cdrom "$ISO_PATH" -serial stdio
else
    command -v qemu-system-x86_64 >/dev/null 2>&1 || { echo "qemu-system-x86_64 is not installed." >&2; exit 1; }
    KVM_ARG=""
    [ -w /dev/kvm ] && KVM_ARG="-enable-kvm"
    # shellcheck disable=SC2086
    exec qemu-system-x86_64 $KVM_ARG -m "$RAM" -smp 4 -cdrom "$ISO_PATH" -boot d
fi
