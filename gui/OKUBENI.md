# UPX Packer GUI

UPX 5.3.0 için Windows grafik arayüzü. Saf Win32 API ile C++ olarak yazıldı,
harici kütüphane yok. Derleme sonucu **tek bir exe** dosyasıdır (`UpxPacker.exe`,
~835 KB) — `upx.exe` kaynak olarak içine gömülüdür, çalışırken `%TEMP%\UpxGui`
altına açılır.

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
  (`HKCUSoftwarePXPACKER`). PENCERE EKRANıN ORTASıNDA AçıLıR.

### Ayarlar

| Ayar | UPX karşılığı | Not |
|---|---|---|
| Seviye 1–9 | `-1` … `-9` | 9 en iyi (varsayılan) |
| En iyi sıkıştırma | `--best` | seviyeden daha iyi, daha yavaş |
| LZMA algoritması | `--lzma` | ~%5–10 daha küçük, yavaş |
| Ultra brute | `--ultra-brute` | en küçük, çok yavaş |
| Zorla sıkıştır | `--force` | CFG/overlay uyarılarını yok sayar |
| Yedek oluştur | `-k` | orijinali `.bak` olarak saklar |
| Çıktı klasörüne yaz | `-o` | orijinal dosyalara dokunmaz |

> **Not:** Sıkıştırma dosyanın **üzerine yazar**. Geri dönüş istiyorsanız
> "Yedek oluştur" veya "Çıktı klasörüne yaz" seçeneğini kullanın.
> Windows sistem dosyaları (GUARD_CF korumalı) `--force` olmadan sıkıştırılamaz;
> imzalı dosyalarda sıkıştırma imzayı geçersiz kılar.

## Derleme

Visual Studio 2022+ (C++ masaüstü iş yükü) gerekir.

```bat
gui\build_upx.bat     :: UPX'i kaynaktan derler -> build\ninja-rel\upx.exe
gui\build.bat         :: GUI'yi derler          -> gui\UpxPacker.exe
```

`build_upx.bat` ilk kez çalıştırılmadan önce `vendor\` alt modüllerinin dolu
olması gerekir:

```bat
cd vendor
git clone --depth 1 -b upx-vendor https://github.com/upx/upx-vendor-ucl.git ucl
:: bzip2, doctest, lzma-sdk, valgrind, zlib, zstd için de aynısı
```

`build.bat` sırasıyla: ikonu üretir (`make_icon.ps1`), `upx.exe`yi kopyalayıp
kendisiyle sıkıştırır (2.7 MB → 0.55 MB), kaynakları derler (`rc`), ardından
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
