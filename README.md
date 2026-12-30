# UPX Packer GUI

A native Windows GUI for [UPX](https://github.com/upx/upx) — pure Win32 API, C++17,
no external libraries, single self-contained exe (`upx.exe` is embedded as a resource).

> This is an unofficial fork of UPX that adds a graphical front-end in [`gui/`](gui/).
> It is **not** affiliated with or endorsed by the UPX authors. The UPX sources in this
> repository are an unmodified snapshot of the upstream **UPX development branch**
> ([`aaf3ecc5`](https://github.com/upx/upx/commit/aaf3ecc5), 29 Dec 2026: v5.3.1 plus the unreleased 5.9.0 work),
> because `--zstd` and `--misa77` are not in a stable UPX release yet.
> UPX itself labels such builds "unstable beta, use for testing only": keep a copy of your original files.

**Download:** [UpxPacker.exe (v1.3.0)](https://github.com/mkocyigit/upx-gui/releases/download/gui-v1.3.0/UpxPacker.exe) — one file, no installation (64-bit Windows 10 or later). See [all releases](https://github.com/mkocyigit/upx-gui/releases).

Türkçe açıklama ve kullanım: [gui/OKUBENI.md](gui/OKUBENI.md)

## Features
- Drag & drop files/folders, batch compress / decompress (`-d`) / test (`-t`) / info (`-l`)
- Compression level 1–9, `--best`, `--lzma`, `--zstd`, `--misa77`, `--ultra-brute`, `--force`, backup (`-k`), output folder (`-o`)
- English / Turkish UI (auto-detected, switchable), dark / light theme toggle (remembered), window opens centered, owner-drawn UI, PerMonitorV2 DPI aware, cancellable background jobs
- Optionally rename the PE sections (`UPX0`, `UPX1`, `UPX2`/`.rsrc`) of each packed file, one name per section

### Zstandard (`--zstd`) and misa77 (`--misa77`)
Both decompress much faster than LZMA and usually compress better than the default NRV;
LZMA files are usually smaller. According to the UPX documentation, [misa77](https://github.com/upx/upx-vendor-misa77)
decompresses faster than zstd and compresses about as well. Both work for 64-bit Windows EXE/DLL files (and amd64/arm64
Linux ELF files). For other formats, such as 32-bit EXEs, UPX falls back to NRV and the log says so.
Files packed with either method cannot be unpacked by UPX 5.3.1 or older.

### Rename sections
When **Rename sections** is on, after each file is packed the GUI rewrites the PE section
names in place: one text field per section (`UPX0`, `UPX1`, `UPX2`/`.rsrc`). Leave a field empty
to keep that section's original name; each name is up to 8 characters (A–Z, 0–9, `.`, `_`).
The file still runs, but if you rename the first section away from `UPX...`, UPX no longer
recognises it, so **Unpack** (`upx -d`) and **Test** (`upx -t`) stop working on that file.
Leaving the first two (`UPX0`/`UPX1`) unchanged keeps the file unpackable.

## Changes
**1.3.0**
- Rename the PE sections of each packed file individually (optional)
- Renaming the first section away from `UPX...` makes UPX no longer recognise the file, so **Unpack** (`upx -d`) and **Test** (`upx -t`) stop working on it; leave `UPX0`/`UPX1` unchanged to keep it unpackable

**1.2.0**
- New misa77 (`--misa77`) option; the embedded UPX is now built with GCC, which misa77 needs

**1.1.0**
- New Zstandard (`--zstd`) option
- Embedded UPX updated from 5.3.0 to the development snapshot above, including all 5.3.1 fixes
- The theme setting is now stored under `HKCU\Software\UpxPacker` with the language setting (an earlier theme choice is reset once)
- An older extracted `upx.exe` of the same size is no longer reused after an update

## Build
Needs Visual Studio 2022+ (C++ desktop workload), and MinGW-w64 GCC in `PATH` for `--misa77`
(for example `winget install BrechtSanders.WinLibs.POSIX.UCRT`). Without GCC, UPX is built with MSVC and lacks `--misa77`.
```bat
git submodule update --init
gui\build_upx.bat   :: builds UPX  -> build\upx.exe
gui\build.bat       :: builds GUI  -> gui\UpxPacker.exe
```

## License
UPX is licensed under GPL-2.0-or-later with the UPX special exception — see
[COPYING](COPYING) and [LICENSE](LICENSE). The GUI code in `gui/` is released under
GPL-2.0-or-later as well. Upstream UPX README: [README](README).
