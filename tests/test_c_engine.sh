#!/usr/bin/env bash
# Path: tests/test_c_engine.sh
# Tests the compiled C11 TITAN OS engine across diagnostics, components,
# desktops, logo scaling, and ISO/PRoot manifest generation.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
NATIVE="$ROOT/build/titan-native"
TMP="$(mktemp -d)"
pass=0; fail=0

check() {
  local n="$1"; shift
  if "$@" >/dev/null 2>&1; then pass=$((pass+1)); echo "ok   $n"
  else fail=$((fail+1)); echo "FAIL $n"; fi
}
fails() { ! "$@"; }

check "titan-native executable"         test -x "$NATIVE"
check "version reports 0.3.0"           bash -c "'$NATIVE' --version | grep -q '0.3.0'"
check "help lists new commands"         bash -c "'$NATIVE' help | grep -q 'components'"

for cmd in info cpu memory storage network processes battery hardware performance security; do
  check "native $cmd" "$NATIVE" "$cmd"
done

check "components list has 10 layers"   bash -c "'$NATIVE' components list | grep -q 'DEV & ADMIN TOOLS'"
check "components kernel shows arch/"   bash -c "'$NATIVE' components kernel | grep -q 'arch/'"
check "components audit runs"           bash -c "'$NATIVE' components audit | grep -q 'Dev Toolchain'"

for de in xfce lxqt i3 openbox gnome kde cinnamon sway mutter plasma xfce4 i3wm; do
  check "desktop info $de" "$NATIVE" desktop info "$de"
done
check "desktop unknown fails"           fails "$NATIVE" desktop info unknown-de-xyz

check "desktop packages debian all"     bash -c "'$NATIVE' desktop packages debian all | grep -q '^xfce4$'"
check "desktop packages arch all"       bash -c "'$NATIVE' desktop packages arch all | grep -q '^plasma$'"
check "desktop xinitrc writes file"     "$NATIVE" desktop xinitrc xfce "$TMP/.xinitrc"
check "xinitrc starts startxfce4"       grep -q 'startxfce4' "$TMP/.xinitrc"

check "logo scale creates 78x34"        "$NATIVE" logo scale "$ROOT/fastfetch/logo-full.txt" 78 34 "$TMP/scaled.txt"
check "scaled logo has 34 lines"        test "$(wc -l < "$TMP/scaled.txt")" -eq 34

check "builder iso debian amd64"        "$NATIVE" builder iso debian all "$TMP/iso-deb" amd64
check "debian chroot list generated"    test -s "$TMP/iso-deb/config/package-lists/titan.list.chroot"
check "debian os-release is TITAN OS"   grep -q 'NAME="TITAN OS"' "$TMP/iso-deb/config/includes.chroot/etc/os-release"

check "builder iso arch x86_64"         "$NATIVE" builder iso arch all "$TMP/iso-arch" x86_64
check "arch packages.x86_64 generated"  test -s "$TMP/iso-arch/packages.x86_64"
check "arch os-release is TITAN OS"     grep -q 'NAME="TITAN OS"' "$TMP/iso-arch/airootfs/etc/os-release"

check "builder proot xfce"              "$NATIVE" builder proot xfce "$TMP/proot"
check "proot packages.apt has tigervnc" grep -q 'tigervnc-standalone-server' "$TMP/proot/packages.apt"

check "unknown native command fails"    fails "$NATIVE" invalid-subcmd

rm -rf "$TMP"
echo "passed: $pass failed: $fail"
[ "$fail" -eq 0 ]
