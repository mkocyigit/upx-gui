# UPX Packer GUI

A native Windows GUI for [UPX](https://github.com/upx/upx) — pure Win32 API, C++17,
no external libraries, single self-contained exe (`upx.exe` is embedded as a resource).

> This is an unofficial fork of UPX that adds a graphical front-end in [`gui/`](gui/).
> It is **not** affiliated with or endorsed by the UPX authors. The UPX sources in this
> repository are unmodified upstream **UPX v5.3.0**.

Türkçe açıklama ve kullanım: [gui/OKUBENI.md](gui/OKUBENI.md)

## Features
- Drag & drop files/folders, batch compress / decompress (`-d`) / test (`-t`) / info (`-l`)
- Compression level 1–9, `--best`, `--lzma`, `--ultra-brute`, `--force`, backup (`-k`), output folder (`-o`)
- English / Turkish UI (auto-detected, switchable), dark / light theme toggle (remembered), window opens centered, owner-drawn UI, PerMonitorV2 DPI aware, cancellable background jobs

## Build (Visual Studio 2022+)
```bat
git submodule update --init
gui\build_upx.bat   :: builds UPX  -> build\ninja-rel\upx.exe
gui\build.bat       :: builds GUI  -> gui\UpxPacker.exe
```

## License
UPX is licensed under GPL-2.0-or-later with the UPX special exception — see
[COPYING](COPYING) and [LICENSE](LICENSE). The GUI code in `gui/` is released under
GPL-2.0-or-later as well. Upstream UPX README: [README](README).
