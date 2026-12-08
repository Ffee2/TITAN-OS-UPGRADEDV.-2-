# TITAN OS Desktop Environments & Window Managers

All 9 desktop environments and window managers from `components.txt` are modeled in `core/c/desktop/desktop.c` and supported across TITAN OS:

| ID | Name | Protocol | PRoot ARM64 | PC Live-ISO |
|---|---|---|---|---|
| `xfce` | XFCE 4 | X11 | Full | Full |
| `lxqt` | LXQt | X11 | Full | Full |
| `i3` | i3 Window Manager | X11 | Full | Full |
| `openbox` | Openbox | X11 | Full | Full |
| `gnome` | GNOME | Wayland / X11 | Experimental (needs systemd/DRM; X11 fallback) | Full |
| `kde` | KDE Plasma | Wayland / X11 | Experimental (heavy software GL under PRoot) | Full |
| `cinnamon` | Cinnamon | X11 | Partial (LLVMpipe software GL) | Full |
| `sway` | Sway | Wayland | Partial (`WLR_BACKENDS=x11`/headless) | Full |
| `mutter` | Mutter | Wayland / X11 | Partial (`--x11` mode) | Full |

Use `titan-native desktop list` or `titan desktop list` to inspect installed sessions and package lists.
