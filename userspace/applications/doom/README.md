# Doom on SimpleOS

This application uses [doomgeneric](https://github.com/ozkl/doomgeneric) with a 320×200 XRGB8888 buffer, direct SDL scaling and native SimpleOS keyboard input. The active port is in `src/main.c`; the generic game remains under `src/doomgeneric`.

The default `initd.conf` entry is `A:/doom.elf A:/doom1.wad 2`, so Doom starts on display tab 2. Use Ctrl+Alt+F3 to select it. Arrows navigate, Ctrl fires, Space uses, Escape opens the menu, and F10 followed by Y quits. Holding navigation or Backspace does not generate repeated actions.

Only the explicitly supplied WAD is supported. Save, quicksave, load and quickload display an unsupported message because `A:` is read-only. Configuration is not persisted. Sound, mouse and ENDOOM are disabled. The `SIMPLEOS` guards in `m_menu.c` are the local storage patch.

The bundled `doom1.wad` is the shareware Doom data file, not GPL-licensed source code. Its MD5 is `f0cefca49926d00903cf57551d901abe`; its SHA-256 is `1d7d43be501e67d927e415e0b8f3e29c3bf33075e859721816f652a526cac771`. The generic source license is in [LICENSE](LICENSE); historical text in `README.TXT` is separate from that license.
