#!/usr/bin/env bash
# Path: titan/commands/desktop.sh
# Sourced by titan/bin/titan for desktop, components, hardware, and iso commands.

_titan_native_bin() {
  local native="$TITAN_ROOT/build/titan-native"
  if [ ! -x "$native" ] && have_cmd make; then
    make -C "$TITAN_ROOT" >/dev/null 2>&1 || true
  fi
  [ -x "$native" ] || die "titan-native binary missing; run 'make' in $TITAN_ROOT"
  printf '%s' "$native"
}

titan_cmd_hardware() {
  local native; native=$(_titan_native_bin)
  "$native" hardware
}

titan_cmd_components() {
  local native; native=$(_titan_native_bin)
  "$native" components "${@:-list}"
}

titan_cmd_iso() {
  local builder="$TITAN_ROOT/pc/build-iso.sh"
  [ -x "$builder" ] || die "ISO builder not found at $builder"
  exec bash "$builder" "$@"
}

titan_cmd_desktop() {
  local sub="${1:-list}"
  [ $# -gt 0 ] && shift
  local native; native=$(_titan_native_bin)

  case "$sub" in
    list|info|packages|xinitrc)
      "$native" desktop "$sub" "$@"
      ;;
    setup)
      local de="${1:-xfce}"
      shift || true
      if titan_is_termux; then
        exec bash "$TITAN_ROOT/android/setup.sh" --desktop "$de" --with-desktop "$@"
      elif titan_is_proot; then
        local pkg_tmp; pkg_tmp="$(mktemp -d)"
        "$native" builder proot "$de" "$pkg_tmp"
        apt-get update
        grep -v '^#' "$pkg_tmp/packages.apt" | xargs apt-get install -y --no-install-recommends \
          -o Dpkg::Options::="--force-confdef" -o Dpkg::Options::="--force-confold"
        cp -f "$pkg_tmp/xinitrc" "$HOME/.xinitrc"
        chmod +x "$HOME/.xinitrc"
        rm -rf "$pkg_tmp"
      elif have_cmd apt-get; then
        local pkg_tmp; pkg_tmp="$(mktemp -d)"
        "$native" desktop packages debian "$de" tools > "$pkg_tmp/pkgs"
        sudo apt-get update && xargs -a "$pkg_tmp/pkgs" sudo apt-get install -y
        rm -rf "$pkg_tmp"
      elif have_cmd pacman; then
        local pkg_tmp; pkg_tmp="$(mktemp -d)"
        "$native" desktop packages arch "$de" tools > "$pkg_tmp/pkgs"
        sudo pacman -Syu --needed - < "$pkg_tmp/pkgs"
        rm -rf "$pkg_tmp"
      else
        die "No supported package manager detected for desktop setup"
      fi
      ;;
    start|stop|status)
      if titan_is_termux || titan_is_proot; then
        exec bash "$TITAN_ROOT/android/launcher.sh" "$sub" "$@"
      elif [ "$sub" = "start" ]; then
        exec bash "$TITAN_ROOT/desktop/settings/titan-session" "$@"
      else
        die "'titan desktop $sub' is for PRoot/Termux sessions; use 'titan desktop start <de>' on Linux"
      fi
      ;;
    *)
      die "usage: titan desktop <list|info|packages|setup|start|stop|status> [ARGS]"
      ;;
  esac
}
