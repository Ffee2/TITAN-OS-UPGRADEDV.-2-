#!/usr/bin/env bash
# Path: android/launcher.sh
# Starts, stops, or checks the TITAN OS PRoot ARM64 desktop session
# via TigerVNC + noVNC (browser/VNC client) or Termux:X11.
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
TITAN_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
. "$TITAN_ROOT/core/lib/common.sh"

# shellcheck disable=SC1091
[ -r "$SCRIPT_DIR/config/titan-proot.conf" ] && . "$SCRIPT_DIR/config/titan-proot.conf"

CONTAINER="${TITAN_PROOT_CONTAINER:-titan}"
DESKTOP="${TITAN_DEFAULT_DESKTOP:-xfce}"
MODE="${TITAN_DISPLAY_MODE:-novnc}"
VNC_DISPLAY="${TITAN_VNC_DISPLAY:-:1}"
VNC_PORT="${TITAN_VNC_PORT:-5901}"
GEOMETRY="${TITAN_VNC_GEOMETRY:-1280x720}"
NOVNC_PORT="${TITAN_NOVNC_PORT:-6080}"

ACTION="${1:-status}"
[ $# -gt 0 ] && shift

while [ $# -gt 0 ]; do
    case "$1" in
        --desktop)  DESKTOP="${2:-}"; shift 2 ;;
        --mode)     MODE="${2:-}"; shift 2 ;;
        --display)  VNC_DISPLAY="${2:-}"; shift 2 ;;
        --geometry) GEOMETRY="${2:-}"; shift 2 ;;
        --port)     NOVNC_PORT="${2:-}"; shift 2 ;;
        -h|--help)
            cat <<USAGE
Usage: android/launcher.sh <start|stop|status> [OPTIONS]

Options:
  --desktop NAME     xfce, lxqt, i3, openbox, gnome, kde, cinnamon, sway, mutter
  --mode MODE        novnc (VNC + web), vnc (VNC only), x11 (Termux:X11)
  --display :N       VNC display (default: :1)
  --geometry WxH     Resolution (default: 1280x720)
  --port PORT        noVNC HTTP port (default: 6080)
USAGE
            exit 0
            ;;
        *) die "Unknown option: $1" ;;
    esac
done

case "$MODE" in
    novnc|vnc|x11) ;;
    *) die "Unsupported display mode '$MODE' (use novnc, vnc, or x11)" ;;
esac

case "$VNC_DISPLAY" in
    :[0-9]*) disp_num="${VNC_DISPLAY#:}" ;;
    *) die "Invalid VNC display '$VNC_DISPLAY' (expected :N)" ;;
esac

run_in_proot() {
    if titan_is_proot; then
        bash -c "$1"
    else
        require_cmd proot-distro || die "proot-distro is required on Termux"
        proot-distro login --shared-tmp --isolated "$CONTAINER" -- bash -c "$1"
    fi
}

cmd_status() {
    log_info "Checking TITAN OS desktop status (container=$CONTAINER)..."
    local found=0
    local out
    out="$(run_in_proot '
        for p in Xtigervnc websockify xfce4-session startlxqt i3 openbox-session gnome-session startplasma-x11 cinnamon-session sway mutter; do
            if pgrep -x "$p" >/dev/null 2>&1; then
                echo "  [running] $p"
            fi
        done
    ' 2>/dev/null || true)"
    if [ -n "$out" ]; then
        printf '%s\n' "$out"
        found=1
    fi
    if [ "$found" -eq 0 ]; then
        log_info "No desktop session is currently running."
    fi
}

cmd_stop() {
    log_info "Stopping TITAN OS desktop processes..."
    run_in_proot "
        pkill -x websockify 2>/dev/null || true
        pkill -x Xtigervnc 2>/dev/null || true
        pkill -f '[t]itan-session' 2>/dev/null || true
        rm -f '/tmp/.X${disp_num}-lock' '/tmp/.X11-unix/X${disp_num}' 2>/dev/null || true
    " || true
    if titan_is_termux; then
        pkill -f '[t]ermux-x11' 2>/dev/null || true
    fi
    log_info "Stopped."
}

cmd_start() {
    if [ "$MODE" = "x11" ]; then
        if titan_is_termux; then
            require_cmd termux-x11 || die "Install Termux:X11 first: pkg install x11-repo && pkg install termux-x11-nightly"
            if ! pgrep -f '[t]ermux-x11' >/dev/null 2>&1; then
                termux-x11 :0 >/dev/null 2>&1 &
                sleep 2
            fi
        fi
        log_info "Launching TITAN OS desktop '$DESKTOP' on Termux:X11 (DISPLAY=:0)..."
        run_in_proot "export DISPLAY=:0 XDG_RUNTIME_DIR=/tmp/titan-runtime; mkdir -p /tmp/titan-runtime; chmod 700 /tmp/titan-runtime; exec /opt/titan-os/desktop/settings/titan-session '$DESKTOP'"
        return
    fi

    if ! run_in_proot "command -v Xtigervnc >/dev/null 2>&1"; then
        die "Xtigervnc missing in PRoot container '$CONTAINER'. Run: titan desktop setup $DESKTOP"
    fi

    log_info "Starting TigerVNC ($VNC_DISPLAY, $GEOMETRY) with desktop '$DESKTOP'..."
    # Stop any previous desktop session cleanly before launching a new one
    run_in_proot "
        pkill -x websockify 2>/dev/null || true
        pkill -x Xtigervnc 2>/dev/null || true
        pkill -f '[t]itan-session' 2>/dev/null || true
        sleep 0.5
        rm -f '/tmp/.X${disp_num}-lock' '/tmp/.X11-unix/X${disp_num}' 2>/dev/null || true
    " >/dev/null 2>&1 || true

    local inner_cmd
    inner_cmd="
        set -e
        mkdir -p /tmp/titan-runtime /var/log/titan-os
        chmod 700 /tmp/titan-runtime
        Xtigervnc '$VNC_DISPLAY' -geometry '$GEOMETRY' -depth 24 -rfbport '$VNC_PORT' -SecurityTypes None -localhost yes >/var/log/titan-os/vnc.log 2>&1 &
        vnc_pid=\$!
        sleep 2
        kill -0 \"\$vnc_pid\" 2>/dev/null || exit 1
        DISPLAY='$VNC_DISPLAY' XDG_RUNTIME_DIR=/tmp/titan-runtime nohup /opt/titan-os/desktop/settings/titan-session '$DESKTOP' >/var/log/titan-os/session.log 2>&1 &
        if [ '$MODE' = 'novnc' ] && command -v websockify >/dev/null 2>&1 && [ -d /usr/share/novnc ]; then
            nohup websockify --web=/usr/share/novnc '$NOVNC_PORT' 'localhost:$VNC_PORT' >/var/log/titan-os/novnc.log 2>&1 &
        fi
    "

    if titan_is_proot; then
        bash -c "$inner_cmd"
    else
        require_cmd proot-distro || die "proot-distro is required on Termux"
        local detached_cmd="$inner_cmd"$'\n'"wait \"\$vnc_pid\""
        local login_help
        login_help="$(proot-distro login --help 2>&1 || true)"
        case "$login_help" in
            *--detach*)
                proot-distro login --detach --shared-tmp --isolated "$CONTAINER" -- bash -c "$detached_cmd" >/dev/null 2>&1
                ;;
            *)
                nohup proot-distro login --shared-tmp --isolated "$CONTAINER" -- bash -c "$detached_cmd" </dev/null >/dev/null 2>&1 &
                ;;
        esac
        sleep 4
        if ! run_in_proot "pgrep -x Xtigervnc >/dev/null 2>&1"; then
            run_in_proot "tail -n 20 /var/log/titan-os/vnc.log 2>/dev/null || true" >&2
            die "TigerVNC failed to stay running inside '$CONTAINER'"
        fi
    fi

    log_info "VNC Server  : 127.0.0.1:$VNC_PORT (display $VNC_DISPLAY)"
    if [ "$MODE" = "novnc" ]; then
        log_info "Web Desktop : http://127.0.0.1:$NOVNC_PORT/vnc.html"
    fi
}

case "$ACTION" in
    start)  cmd_start ;;
    stop)   cmd_stop ;;
    status) cmd_status ;;
    *)      die "Unknown action '$ACTION' (use start, stop, or status)" ;;
esac
