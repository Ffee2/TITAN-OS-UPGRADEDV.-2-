#!/usr/bin/env bash
# Path: tools/report.sh  -  read-only diagnostic report for TITAN OS development
# Usage: bash tools/report.sh [PROJECT_DIR]
# Writes PROJECT_DIR/report.txt and prints it. Changes nothing, collects no
# keys, tokens or full environment. IP and MAC addresses are masked.
set -u
ROOT="${1:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
OUT="${TITAN_REPORT_FILE:-$ROOT/report.txt}"
export NO_COLOR=1 ROOT
command -v timeout >/dev/null 2>&1 || timeout() { shift; "$@"; }

sec()   { printf '\n##### %s\n' "$*"; }
run()   { sec "$*"; timeout 40 "$@" 2>&1; echo "[exit $?]"; }
runsh() { sec "$1"; timeout 40 bash -c "$1" 2>&1; echo "[exit $?]"; }
mask()  { sed -E \
  -e 's/([0-9]{1,3}\.){3}[0-9]{1,3}/x.x.x.x/g' \
  -e 's/([0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2}/xx:xx:xx:xx:xx:xx/g' \
  -e 's/([0-9a-fA-F]{0,4}:){3,7}[0-9a-fA-F]{0,4}/ipv6-masked/g'; }
export -f mask

report() {
  echo "TITAN OS diagnostic report - $(date '+%Y-%m-%d %H:%M:%S')"
  echo "project: $ROOT"

  sec "system"
  uname -a
  echo "SHELL=${SHELL:-} TERM=${TERM:-} LANG=${LANG:-} PREFIX=${PREFIX:-unset}"
  echo "bash $BASH_VERSION"
  for p in ro.build.version.release ro.build.version.sdk ro.product.manufacturer ro.product.model \
           ro.product.cpu.abi ro.soc.model ro.board.platform ro.hardware.egl ro.hardware.vulkan; do
    printf '%s=%s\n' "$p" "$(getprop "$p" 2>/dev/null)"
  done
  grep -E '^(Hardware|model name|Processor)' /proc/cpuinfo 2>/dev/null | sort -u | head -3
  echo "id: $(id 2>&1)"

  sec "tools (path and first version line)"
  for c in bash git curl wget fastfetch shellcheck man less ss ip ifconfig netstat nft iptables ufw \
           ps pgrep awk gawk sed grep timeout nproc stat dpkg apt-get proot proot-distro python3 jq \
           lspci termux-battery-status termux-wifi-connectioninfo; do
    p=$(command -v "$c" 2>/dev/null) || { echo "missing  $c"; continue; }
    v=$(timeout 5 "$c" --version 2>&1 | head -n1)
    printf 'present  %-26s %s\n' "$c" "${v:0:70}"
  done

  sec "termux and related packages"
  dpkg-query -W -f='${Package} ${Version}\n' 2>/dev/null | grep -E 'termux|proot|fastfetch|^man|shellcheck|procps|iproute|nftables|net-tools|python' | head -40
  echo "installed package count: $(dpkg-query -W -f='${db:Status-Abbrev}\n' 2>/dev/null | grep -c '^ii')"

  sec "proot-distro"
  if command -v proot-distro >/dev/null 2>&1; then proot-distro list 2>&1 | head -30
  else echo "proot-distro not installed"; fi
  ls "${PREFIX:-}/var/lib/proot-distro/installed-rootfs" 2>&1 | head

  sec "which system files this device lets apps read"
  for f in /proc/meminfo /proc/cpuinfo /proc/stat /proc/loadavg /proc/uptime /proc/version \
           /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq \
           /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor \
           /sys/class/thermal/thermal_zone0/temp /sys/class/thermal/thermal_zone0/type \
           /sys/class/power_supply/battery/capacity /sys/class/power_supply/battery/status \
           /sys/class/power_supply/battery/temp; do
    if cat "$f" >/dev/null 2>&1; then echo "readable  $f"
    elif [ -e "$f" ]; then echo "DENIED    $f"
    else echo "missing   $f"; fi
  done
  echo "thermal dir:      $(ls /sys/class/thermal 2>&1 | head -5 | tr '\n' ' ')"
  echo "power_supply dir: $(ls /sys/class/power_supply 2>&1 | head -5 | tr '\n' ' ')"

  sec "process and network tool behavior (exit codes)"
  for t in "ps -eo pid,pcpu,pmem,comm --sort=-pcpu" "ps aux" "ps -A" "ss -tuln" "netstat -tuln" \
           "ip -brief addr" "ip route show default" "ifconfig" "uptime" "free -m" "df -hP $HOME"; do
    timeout 10 bash -c "$t" >/dev/null 2>&1; echo "rc=$?  $t"
  done
  echo "process lines visible: $(ps -A 2>/dev/null | wc -l)"

  sec "project files (lines, short sha256, path)"
  ( cd "$ROOT" && find . -type f -not -path './.git/*' -not -name report.txt | sort | while IFS= read -r f; do
      printf '%5s  %s  %s\n' "$(wc -l <"$f")" "$(sha256sum "$f" 2>/dev/null | cut -c1-10)" "${f#./}"
    done )
  echo "git: $(git -C "$ROOT" status --short 2>&1 | wc -l) changed/untracked entries"

  sec "shellcheck"
  if command -v shellcheck >/dev/null 2>&1; then
    ( cd "$ROOT" && find . -name '*.sh' -not -path './.git/*' -print0 | xargs -0 shellcheck -x -f gcc ti/bin/ti titan/bin/titan 2>&1 | head -40; echo "[done]" )
  else echo "shellcheck not installed"; fi

  for t in "$ROOT"/tests/test_*.sh; do [ -f "$t" ] && ( cd "$ROOT" && run bash "tests/$(basename "$t")" ); done

  for c in info status cpu memory thermal gpu battery storage performance "processes -n 5" doctor logs; do
    # shellcheck disable=SC2086
    run "$ROOT/titan/bin/titan" $c
  done
  runsh "'$ROOT/titan/bin/titan' monitor --once"
  runsh "'$ROOT/titan/bin/titan' network | mask"
  runsh "'$ROOT/titan/bin/titan' security | mask"

  run "$ROOT/ti/bin/ti" --version
  run "$ROOT/ti/bin/ti" doctor
  run "$ROOT/ti/bin/ti" repo list
  run "$ROOT/ti/bin/ti" history 5
  runsh "'$ROOT/ti/bin/ti' list | wc -l"

  sec "fastfetch"
  if command -v fastfetch >/dev/null 2>&1; then timeout 30 fastfetch --logo none 2>&1; else echo "fastfetch not installed"; fi
  runsh "ls -la ~/.config/fastfetch 2>&1"
  echo; echo "##### end of report"
}

report 2>&1 | tee "$OUT"
echo
echo "Saved to: $OUT ($(wc -c <"$OUT") bytes)"
