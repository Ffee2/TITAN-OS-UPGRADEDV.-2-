#!/usr/bin/env bash
# Path: tests/test_desktop_and_iso.sh
# Tests desktop manager CLI, ISO staging builder, PRoot dry-run, and shell syntax.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TITAN="$ROOT/titan/bin/titan"
TMP="$(mktemp -d)"
export TITAN_STATE_DIR="$TMP/state"
export TITAN_CONFIG_DIR="$TMP/config"
export NO_COLOR=1
pass=0; fail=0

check() {
  local n="$1"; shift
  if "$@" >/dev/null 2>&1; then pass=$((pass+1)); echo "ok   $n"
  else fail=$((fail+1)); echo "FAIL $n"; fi
}

check "titan hardware"                  "$TITAN" hardware
check "titan components list"           "$TITAN" components list
check "titan components kernel"         "$TITAN" components kernel
check "titan components audit"          "$TITAN" components audit
check "titan desktop list"              "$TITAN" desktop list
check "titan desktop info sway"         "$TITAN" desktop info sway
check "tit --help"                      "$ROOT/titan/bin/tit" --help
check "tit --version"                   "$ROOT/titan/bin/tit" --version
check "tit info"                        "$ROOT/titan/bin/tit" info
check "tit gui --help"                  "$ROOT/titan/bin/tit" gui --help

check "iso prepare debian xfce"         "$TITAN" iso --distro debian --desktop xfce --output "$TMP/deb-xfce" --prepare-only
check "debian hook copied"              test -x "$TMP/deb-xfce/config/hooks/live/0100-titan-branding.hook.chroot"
check "debian grub.cfg copied"          test -s "$TMP/deb-xfce/config/bootloaders/grub-pc/grub.cfg"

check "iso prepare arch all"            "$TITAN" iso --distro arch --desktop all --output "$TMP/arch-all" --prepare-only
check "arch profiledef copied"          test -s "$TMP/arch-all/profiledef.sh"
check "arch customize script exec"      test -x "$TMP/arch-all/airootfs/root/customize_airootfs.sh"

check "android setup dry-run"           bash "$ROOT/android/setup.sh" --desktop lxqt --dry-run

for shfile in \
  "$ROOT/titan/bin/titan" \
  "$ROOT/titan/bin/tit" \
  "$ROOT/titan/commands/desktop.sh" \
  "$ROOT/android/setup.sh" \
  "$ROOT/android/launcher.sh" \
  "$ROOT/desktop/settings/titan-session" \
  "$ROOT/desktop/themes/openbox-autostart.sh" \
  "$ROOT/pc/build-iso.sh" \
  "$ROOT/pc/test-qemu.sh" \
  "$ROOT/pc/live-build/debian/config/hooks/live/0100-titan-branding.hook.chroot" \
  "$ROOT/pc/live-build/arch/airootfs/root/customize_airootfs.sh" \
  "$ROOT/fastfetch/install.sh" \
  "$ROOT/install-android.sh" \
  "$ROOT/install-pc.sh"; do
  check "bash -n $(basename "$shfile")" bash -n "$shfile"
done

rm -rf "$TMP"
echo "passed: $pass failed: $fail"
[ "$fail" -eq 0 ]
