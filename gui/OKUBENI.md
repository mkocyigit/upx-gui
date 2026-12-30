# UPX Packer GUI

[UPX](https://github.com/upx/upx) için Windows grafik arayüzü. Saf Win32 API ile C++ olarak yazıldı,
harici kütüphane yok. Derleme sonucu **tek bir exe** dosyasıdır (`UpxPacker.exe`,
~1 MB) — `upx.exe` kaynak olarak içine gömülüdür, çalışırken `%TEMP%\UpxGui`
altına açılır.

**İndir:** [UpxPacker.exe (v1.3.0)](https://github.com/mkocyigit/upx-gui/releases/download/gui-v1.3.0/UpxPacker.exe) — tek dosya, kurulum yok (64 bit Windows 10 ve üzeri). [Tüm sürümler](https://github.com/mkocyigit/upx-gui/releases).

## Kullanım

`UpxPacker.exe` dosyasını çift tıklayın.

- **Dosya ekleme:** pencereye sürükle-bırak, `Dosya Ekle` (çoklu seçim),
  `Klasör Ekle` (alt klasörler dahil taranır) veya komut satırı argümanı.
- **SIKIŞTIR:** listedeki tüm dosyaları sırayla sıkıştırır.
- **Aç:** `upx -d` — sıkıştırılmış dosyayı geri açar.
- **Test:** `upx -t` — sıkıştırılmış dosyanın bütünlüğünü sınar.
- **Bilgi:** `upx -l` — dosya bilgisini günlüğe yazar.
- **İptal:** çalışan işlemi durdurur.
- Listede `Delete` seçilenleri siler, çift tıklama dosyayı Gezgin'de gösterir.
- **English / Türkçe:** arayüz dili sistem diline göre seçilir, sağ üstteki düğmeyle değiştirilir.
- **Beyaz tema / Koyu tema:** sağ üstteki düğme temayı değiştirir; seçim hatırlanır
  (`HKCU\Software\UpxPacker`). Pencere ekranın ortasında açılır.

### Ayarlar

| Ayar | UPX karşılığı | Not |
|---|---|---|
| Seviye 1–9 | `-1` … `-9` | 9 en iyi (varsayılan) |
| En iyi sıkıştırma | `--best` | seviyeden daha iyi, daha yavaş |
| LZMA algoritması | `--lzma` | ~%5–10 daha küçük, yavaş |
| Zstandard | `--zstd` | LZMA'dan çok daha hızlı açılır, dosya genelde biraz daha büyük olur; yalnızca 64 bit EXE/DLL |
| misa77 | `--misa77` | zstd kadar iyi sıkıştırır, daha hızlı açılır; yalnızca 64 bit EXE/DLL |
| Ultra brute | `--ultra-brute` | en küçük, çok yavaş |
| Zorla sıkıştır | `--force` | CFG/overlay uyarılarını yok sayar |
| Yedek oluştur | `-k` | orijinali `.bak` olarak saklar |
| Çıktı klasörüne yaz | `-o` | orijinal dosyalara dokunmaz |
| Bölüm adlarını değiştir | — | sıkıştırma sonrası PE bölüm adlarını (UPX0/UPX1/UPX2) tek tek değiştirir |

> **Not:** Sıkıştırma dosyanın **üzerine yazar**. Geri dönüş istiyorsanız
> "Yedek oluştur" veya "Çıktı klasörüne yaz" seçeneğini kullanın.
> Windows sistem dosyaları (GUARD_CF korumalı) `--force` olmadan sıkıştırılamaz;
> imzalı dosyalarda sıkıştırma imzayı geçersiz kılar.

> **zstd ve misa77 hakkında:** Bu iki yöntem henüz kararlı bir UPX sürümünde yok. Bu yüzden programın içinde
> UPX geliştirme dalının 29 Aralık 2026 tarihli hali (`aaf3ecc5`, 5.3.1 + yayımlanmamış 5.9.0) bulunur.
> UPX bu tür derlemeleri "kararsız beta, yalnızca test için" diye niteler; orijinal dosyalarınızın yedeğini saklayın.
> LZMA, zstd ve misa77'den aynı anda yalnızca biri seçilebilir. 32 bit EXE gibi desteklenmeyen biçimlerde UPX, NRV kullanır ve
> günlüğe not düşülür. Bu iki yöntemle sıkıştırılan dosyalar UPX 5.3.1 ve öncesiyle açılamaz.

### Bölüm adlarını değiştirme

**Bölüm adlarını değiştir** seçildiğinde, her dosya sıkıştırıldıktan sonra PE bölüm adları
yerinde yeniden yazılır: her bölüm için bir metin kutusu vardır (`UPX0`, `UPX1`, `UPX2`/`.rsrc`).
Bir kutuyu boş bırakırsanız o bölümün özgün adı korunur; her ad en çok 8 karakterdir
(A–Z, 0–9, `.`, `_`). Dosya yine çalışır; ancak **ilk bölümün** adını `UPX...` dışında bir şeye
çevirirseniz UPX dosyayı tanıyamaz ve o dosyada **Aç** (`upx -d`) ile **Test** (`upx -t`)
çalışmaz. İlk iki bölümü (`UPX0`/`UPX1`) değiştirmezseniz dosya açılabilir kalır.

## Derleme

Visual Studio 2022+ (C++ masaüstü iş yükü) gerekir. `--misa77` için ayrıca `PATH` içinde MinGW-w64 GCC
bulunmalıdır (örneğin `winget install BrechtSanders.WinLibs.POSIX.UCRT`); GCC yoksa UPX, MSVC ile
`--misa77` desteği olmadan derlenir. Program 64 bit Windows 10 ve üzerinde çalışır.

```bat
gui\build_upx.bat     :: UPX'i kaynaktan derler -> build\upx.exe
gui\build.bat         :: GUI'yi derler          -> gui\UpxPacker.exe
```

İlk derlemeden önce alt modülleri indirin:

```bat
git submodule update --init
```

`build.bat` sırasıyla: ikonu üretir (`make_icon.ps1`), `upx.exe`yi kopyalayıp
kendisiyle sıkıştırır (yaklaşık 3 MB → 0,7 MB), kaynakları derler (`rc`), ardından
`cl /MT` ile statik bağlar — sonuçta VC++ runtime bağımlılığı yoktur.

## Dosyalar

| Dosya | Açıklama |
|---|---|
| `upxgui.cpp` | tüm arayüz kodu (~1600 satır) |
| `upxgui.rc`, `resource.h` | ikon, manifest, sürüm bilgisi, gömülü `upx.exe` |
| `app.manifest` | ComCtl32 v6 + PerMonitorV2 DPI |
| `make_icon.ps1` | `app.ico` üretir (16–256 px) |
| `build.bat` | GUI derleme |
| `build_upx.bat` | UPX derleme |

## Teknik notlar

- Arayüz tamamen sahibi-çizimli (owner-drawn): koyu tema, yuvarlatılmış düğmeler,
  hover/focus durumları, özel segment ve ilerleme kontrolleri.
- Koyu başlık çubuğu `DwmSetWindowAttribute(20)`, koyu kaydırma çubukları
  `uxtheme!SetPreferredAppMode(ForceDark)` + `SetWindowTheme(DarkMode_Explorer)`.
- İşlemler ayrı bir iş parçacığında çalışır; `upx.exe` `CreateProcess` +
  boru hattı ile çağrılır, çıktısı ayrıştırılıp günlüğe ve listeye yazılır.
  İptal, çalışan alt süreci `TerminateProcess` ile sonlandırır.
- Pencere PerMonitorV2 DPI duyarlıdır, tüm ölçüler `S()` ile ölçeklenir.
