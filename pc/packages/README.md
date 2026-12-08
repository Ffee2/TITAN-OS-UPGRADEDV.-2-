# TITAN OS PC Package Lists

Package lists for Debian (`live-build`) and Arch (`archiso`) are generated dynamically from the C catalog in `core/c/desktop/desktop.c` and `core/c/builder/builder.c`.

To inspect or export package lists manually:

```bash
./build/titan-native desktop packages debian all
./build/titan-native desktop packages debian xfce
./build/titan-native desktop packages arch all
./build/titan-native desktop packages arch kde
```
