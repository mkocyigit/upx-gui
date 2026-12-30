// ---------------------------------------------------------------------------
// Copyright (C) 2026 UPX Packer GUI contributors
// SPDX-License-Identifier: GPL-2.0-or-later
// UPX GUI - UPX icin cok dosyali grafik arayuz
// Saf Win32 API, harici kutuphane yok, tek exe.
// Derleme: build.bat  (MSVC, /MT -> calisma zamani bagimliligi yok)
// ---------------------------------------------------------------------------

#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <commdlg.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include <string>
#include <vector>
#include <map>
#include <algorithm>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "dwmapi.lib")

#include "resource.h"

// ---------------------------------------------------------------- tema ----
static COLORREF C_BG, C_PANEL, C_CARD, C_CARD_HOT, C_BORDER, C_TEXT, C_DIM,
                C_ACCENT, C_ACC_HOT, C_OK, C_ERR, C_WARN, C_ROW_ALT, C_SEL,
                C_BTN_TXT, C_PRIM_DIS, C_GHOST_DN, C_GHOST_HB, C_LOG_TXT;
static bool g_light = false;
static bool g_en = false;   // arayuz dili: false=Turkce, true=English
#define TR(tr, en) (g_en ? (en) : (tr))

static void SetPalette(bool light) {
    g_light = light;
    if (!light) {
        C_BG = RGB(24, 25, 28);      C_PANEL = RGB(32, 34, 38);    C_CARD = RGB(40, 42, 47);
        C_CARD_HOT = RGB(52, 55, 61); C_BORDER = RGB(58, 61, 68);  C_TEXT = RGB(228, 230, 235);
        C_DIM = RGB(148, 152, 161);  C_ACCENT = RGB(66, 148, 235); C_ACC_HOT = RGB(92, 170, 250);
        C_OK = RGB(86, 190, 124);    C_ERR = RGB(228, 90, 90);     C_WARN = RGB(230, 176, 70);
        C_ROW_ALT = RGB(29, 30, 34); C_SEL = RGB(42, 68, 100);
        C_BTN_TXT = RGB(205, 208, 215); C_PRIM_DIS = RGB(52, 60, 72);
        C_GHOST_DN = RGB(60, 64, 71);   C_GHOST_HB = RGB(80, 86, 96); C_LOG_TXT = RGB(196, 200, 208);
    } else {
        C_BG = RGB(245, 246, 248);   C_PANEL = RGB(255, 255, 255); C_CARD = RGB(238, 240, 243);
        C_CARD_HOT = RGB(225, 229, 235); C_BORDER = RGB(214, 218, 224); C_TEXT = RGB(28, 30, 34);
        C_DIM = RGB(105, 110, 120);  C_ACCENT = RGB(30, 120, 215); C_ACC_HOT = RGB(50, 140, 235);
        C_OK = RGB(30, 150, 80);     C_ERR = RGB(210, 60, 60);     C_WARN = RGB(190, 130, 20);
        C_ROW_ALT = RGB(250, 251, 252); C_SEL = RGB(204, 226, 250);
        C_BTN_TXT = RGB(50, 54, 60);    C_PRIM_DIS = RGB(170, 190, 215);
        C_GHOST_DN = RGB(210, 215, 222); C_GHOST_HB = RGB(180, 186, 196); C_LOG_TXT = RGB(50, 54, 60);
    }
}

static HBRUSH g_brBg, g_brPanel, g_brCard;
static HFONT  g_fUi, g_fBold, g_fTitle, g_fSmall, g_fMono;
static int    g_dpi = 96;
static inline int S(int v) { return MulDiv(v, g_dpi, 96); }

// ------------------------------------------------------------- kimlikler --
enum {
    ID_BTN_ADDFILE = 1001, ID_BTN_ADDDIR, ID_BTN_DEL, ID_BTN_CLEAR,
    ID_BTN_PACK, ID_BTN_UNPACK, ID_BTN_TEST, ID_BTN_INFO, ID_BTN_CANCEL,
    ID_BTN_OUTDIR, ID_BTN_THEME, ID_BTN_LANG, ID_LIST, ID_LOG, ID_PROG, ID_SEG, ID_SECTEDIT,
    ID_CHK_BEST = 1100, ID_CHK_LZMA, ID_CHK_ZSTD, ID_CHK_MISA77, ID_CHK_BRUTE, ID_CHK_FORCE,
    ID_CHK_BACKUP, ID_CHK_OUT, ID_CHK_RENAME, ID_CHK_OVERLAY
};
#define APPM_ITEM   (WM_APP + 1)   // wParam = index
#define APPM_LOG    (WM_APP + 2)   // lParam = new wstring*
#define APPM_DONE   (WM_APP + 3)
#define APPM_PROG   (WM_APP + 4)   // wParam = 0..1000

// ------------------------------------------------------------- veri ------
enum ItemStatus { ST_WAIT = 0, ST_WORK, ST_OK, ST_ERR, ST_WARN, ST_SKIP };

struct FileItem {
    std::wstring path;
    std::wstring name;
    std::wstring dir;
    ULONGLONG    orig = 0;
    ULONGLONG    outs = 0;
    int          status = ST_WAIT;
    std::wstring note;
};

enum JobMode { JOB_PACK = 0, JOB_UNPACK, JOB_TEST, JOB_INFO };

struct Options {
    int  level = 9;
    bool best = false, lzma = false, zstd = false, misa77 = false, brute = false, force = false;
    bool backup = false, useOutDir = false, overlayCopy = true;
    bool renameSect = false;
    std::wstring outDir;
    std::wstring sectNames[3];
};

static std::vector<FileItem> g_items;
static CRITICAL_SECTION      g_cs;
static HWND  g_hMain, g_hList, g_hLog, g_hProg, g_hSeg;
static HWND  g_hOutEdit;
static HWND  g_hSectEdit[3];
static std::wstring g_upxPath;
static std::wstring g_upxVer = L"";
static volatile LONG g_running = 0;
static volatile LONG g_cancel  = 0;
static HANDLE g_hChild = NULL;
static CRITICAL_SECTION g_csChild;
static Options g_opt;
static int     g_segSel = 9;

// --------------------------------------------------------- yardimcilar ---
static std::wstring Fmt(const wchar_t *f, ...) {
    wchar_t buf[2048];
    va_list ap; va_start(ap, f);
    _vsnwprintf_s(buf, _TRUNCATE, f, ap);
    va_end(ap);
    return std::wstring(buf);
}

static std::wstring HumanSize(ULONGLONG b) {
    const wchar_t *u[] = {L"B", L"KB", L"MB", L"GB", L"TB"};
    double d = (double) b; int i = 0;
    while (d >= 1024.0 && i < 4) { d /= 1024.0; i++; }
    if (i == 0) return Fmt(L"%llu B", b);
    return Fmt(L"%.1f %s", d, u[i]);
}

static ULONGLONG FileSizeOf(const std::wstring &p) {
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &fad)) return 0;
    return ((ULONGLONG) fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
}

static bool IsDirectory(const std::wstring &p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

static std::wstring BaseName(const std::wstring &p) {
    size_t i = p.find_last_of(L"\\/");
    return (i == std::wstring::npos) ? p : p.substr(i + 1);
}
static std::wstring DirName(const std::wstring &p) {
    size_t i = p.find_last_of(L"\\/");
    return (i == std::wstring::npos) ? L"" : p.substr(0, i);
}
static std::wstring ExtOf(const std::wstring &p) {
    std::wstring n = BaseName(p);
    size_t i = n.find_last_of(L'.');
    if (i == std::wstring::npos) return L"";
    std::wstring e = n.substr(i);
    for (auto &c : e) c = (wchar_t) towlower(c);
    return e;
}
static bool IsPackable(const std::wstring &p) {
    std::wstring e = ExtOf(p);
    return e == L".exe" || e == L".dll" || e == L".ocx" || e == L".scr" ||
           e == L".cpl" || e == L".sys" || e == L".efi" || e == L".com" ||
           e == L".bpl" || e == L".mui" || e == L".node" || e == L"";
}

static std::wstring A2W(const std::string &s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int) s.size(), NULL, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int) s.size(), &w[0], n);
    return w;
}

static void LogLine(const std::wstring &s) {
    std::wstring *p = new std::wstring(s);
    PostMessageW(g_hMain, APPM_LOG, 0, (LPARAM) p);
}

static void DrawRoundRectFilled(HDC hdc, RECT r, int rad, COLORREF fill, COLORREF border) {
    HBRUSH b = CreateSolidBrush(fill);
    HPEN   p = CreatePen(PS_SOLID, 1, border == (COLORREF) -1 ? fill : border);
    HGDIOBJ ob = SelectObject(hdc, b), op = SelectObject(hdc, p);
    RoundRect(hdc, r.left, r.top, r.right, r.bottom, rad, rad);
    SelectObject(hdc, ob); SelectObject(hdc, op);
    DeleteObject(b); DeleteObject(p);
}

static void TextOutCentered(HDC hdc, RECT r, const std::wstring &s, COLORREF col, HFONT f) {
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, col);
    HGDIOBJ of = SelectObject(hdc, f);
    DrawTextW(hdc, s.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(hdc, of);
}

// =========================================================================
//  Ozel cizilmis dugme / onay kutusu
// =========================================================================
enum BtnKind { BK_GHOST = 0, BK_PRIMARY, BK_DANGER, BK_CHECK };

struct BtnData { int kind; bool hot, down, checked, enabled; std::wstring glyph; };
static std::map<HWND, BtnData> g_btn;

static LRESULT CALLBACK BtnSub(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    auto it = g_btn.find(h);
    switch (m) {
    case WM_MOUSEMOVE:
        if (it != g_btn.end() && !it->second.hot) {
            it->second.hot = true;
            TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE, h, 0};
            TrackMouseEvent(&t);
            InvalidateRect(h, NULL, FALSE);
        }
        break;
    case WM_MOUSELEAVE:
        if (it != g_btn.end()) { it->second.hot = false; it->second.down = false; InvalidateRect(h, NULL, FALSE); }
        break;
    case WM_LBUTTONDOWN:
        if (it != g_btn.end()) { it->second.down = true; InvalidateRect(h, NULL, FALSE); }
        break;
    case WM_LBUTTONUP:
        if (it != g_btn.end()) { it->second.down = false; InvalidateRect(h, NULL, FALSE); }
        break;
    case WM_NCDESTROY:
        g_btn.erase(h);
        break;
    }
    return DefSubclassProc(h, m, w, l);
}

static HWND MakeButton(HWND parent, int id, const wchar_t *text, int kind,
                       const wchar_t *glyph = L"") {
    HWND h = CreateWindowExW(0, L"BUTTON", text,
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                             0, 0, 10, 10, parent, (HMENU) (INT_PTR) id,
                             GetModuleHandleW(NULL), NULL);
    BtnData d; d.kind = kind; d.hot = d.down = d.checked = false; d.enabled = true; d.glyph = glyph;
    g_btn[h] = d;
    SetWindowSubclass(h, BtnSub, 1, 0);
    return h;
}

static void SetBtnEnabled(HWND h, bool on) {
    auto it = g_btn.find(h);
    if (it != g_btn.end()) { it->second.enabled = on; it->second.hot = false; }
    EnableWindow(h, on);
    InvalidateRect(h, NULL, FALSE);
}
static bool IsChecked(HWND h) { auto i = g_btn.find(h); return i != g_btn.end() && i->second.checked; }
static void SetChecked(HWND h, bool v) {
    auto i = g_btn.find(h);
    if (i != g_btn.end()) { i->second.checked = v; InvalidateRect(h, NULL, FALSE); }
}

static void DrawBtn(LPDRAWITEMSTRUCT d) {
    HWND h = d->hwndItem;
    auto it = g_btn.find(h);
    if (it == g_btn.end()) return;
    BtnData &b = it->second;
    wchar_t txt[256] = L"";
    GetWindowTextW(h, txt, 255);
    RECT r = d->rcItem;

    FillRect(d->hDC, &r, g_brPanel);
    SetBkMode(d->hDC, TRANSPARENT);

    if (b.kind == BK_CHECK) {
        int box = S(17);
        RECT cb;
        cb.left = r.left;
        cb.top = r.top + (r.bottom - r.top - box) / 2;
        cb.right = cb.left + box;
        cb.bottom = cb.top + box;
        COLORREF fill = b.checked ? (b.hot ? C_ACC_HOT : C_ACCENT) : (b.hot ? C_CARD_HOT : C_CARD);
        COLORREF bord = b.checked ? fill : C_BORDER;
        DrawRoundRectFilled(d->hDC, cb, S(5), fill, bord);
        if (b.checked) {
            HPEN p = CreatePen(PS_SOLID, S(2), RGB(255, 255, 255));
            HGDIOBJ op = SelectObject(d->hDC, p);
            int x = cb.left, y = cb.top, w = box;
            POINT pts[3] = {{x + w * 22 / 100, y + w * 52 / 100},
                            {x + w * 42 / 100, y + w * 72 / 100},
                            {x + w * 78 / 100, y + w * 28 / 100}};
            Polyline(d->hDC, pts, 3);
            SelectObject(d->hDC, op); DeleteObject(p);
        }
        RECT tr = {cb.right + S(9), r.top, r.right, r.bottom};
        SetTextColor(d->hDC, b.enabled ? (b.hot ? C_TEXT : C_BTN_TXT) : C_DIM);
        HGDIOBJ of = SelectObject(d->hDC, g_fUi);
        DrawTextW(d->hDC, txt, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        SelectObject(d->hDC, of);
        return;
    }

    COLORREF fill, bord, fg;
    if (b.kind == BK_PRIMARY) {
        fill = !b.enabled ? C_PRIM_DIS : b.down ? RGB(46, 122, 205) : b.hot ? C_ACC_HOT : C_ACCENT;
        bord = fill;
        fg   = b.enabled ? RGB(255, 255, 255) : C_DIM;
    } else if (b.kind == BK_DANGER) {
        fill = !b.enabled ? C_CARD : b.down ? RGB(180, 62, 62) : b.hot ? RGB(238, 105, 105) : C_ERR;
        bord = fill;
        fg   = b.enabled ? RGB(255, 255, 255) : C_DIM;
    } else {
        fill = !b.enabled ? C_PANEL : b.down ? C_GHOST_DN : b.hot ? C_CARD_HOT : C_CARD;
        bord = (b.hot && b.enabled) ? C_GHOST_HB : C_BORDER;
        fg   = b.enabled ? C_TEXT : C_DIM;
    }
    DrawRoundRectFilled(d->hDC, r, S(7), fill, bord);

    std::wstring label = b.glyph.empty() ? std::wstring(txt) : (b.glyph + L"  " + txt);
    TextOutCentered(d->hDC, r, label, fg, b.kind == BK_PRIMARY ? g_fBold : g_fUi);

    if ((d->itemState & ODS_FOCUS) && b.enabled) {
        RECT fr = r; InflateRect(&fr, -S(3), -S(3));
        HPEN p = CreatePen(PS_DOT, 1, b.kind == BK_GHOST ? C_DIM : RGB(220, 230, 245));
        HGDIOBJ op = SelectObject(d->hDC, p);
        HGDIOBJ ob = SelectObject(d->hDC, GetStockObject(NULL_BRUSH));
        Rectangle(d->hDC, fr.left, fr.top, fr.right, fr.bottom);
        SelectObject(d->hDC, op); SelectObject(d->hDC, ob); DeleteObject(p);
    }
}

// =========================================================================
//  Segment kontrolu (sikistirma seviyesi 1..9)
// =========================================================================
static int g_segHot = -1;

static LRESULT CALLBACK SegProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        RECT rc; GetClientRect(h, &rc);
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bm = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
        HGDIOBJ ob = SelectObject(mem, bm);
        FillRect(mem, &rc, g_brPanel);
        DrawRoundRectFilled(mem, rc, S(8), C_CARD, C_BORDER);
        int n = 9;
        double wdt = (double) (rc.right - rc.left - S(4)) / n;
        for (int i = 0; i < n; i++) {
            RECT s;
            s.left   = rc.left + S(2) + (int) (wdt * i);
            s.right  = rc.left + S(2) + (int) (wdt * (i + 1));
            s.top    = rc.top + S(2);
            s.bottom = rc.bottom - S(2);
            bool sel = (g_segSel == i + 1);
            if (sel)                DrawRoundRectFilled(mem, s, S(6), C_ACCENT, C_ACCENT);
            else if (g_segHot == i) DrawRoundRectFilled(mem, s, S(6), C_CARD_HOT, C_CARD_HOT);
            TextOutCentered(mem, s, Fmt(L"%d", i + 1),
                            sel ? RGB(255, 255, 255) : C_DIM, sel ? g_fBold : g_fSmall);
        }
        BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, ob); DeleteObject(bm); DeleteDC(mem);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        RECT rc; GetClientRect(h, &rc);
        double wdt = (double) (rc.right - rc.left - S(4)) / 9;
        int i = (int) ((GET_X_LPARAM(l) - S(2)) / wdt);
        if (i < 0 || i > 8) i = -1;
        if (i != g_segHot) { g_segHot = i; InvalidateRect(h, NULL, FALSE); }
        TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE, h, 0}; TrackMouseEvent(&t);
        return 0;
    }
    case WM_MOUSELEAVE: g_segHot = -1; InvalidateRect(h, NULL, FALSE); return 0;
    case WM_LBUTTONDOWN: {
        RECT rc; GetClientRect(h, &rc);
        double wdt = (double) (rc.right - rc.left - S(4)) / 9;
        int i = (int) ((GET_X_LPARAM(l) - S(2)) / wdt);
        if (i >= 0 && i <= 8) { g_segSel = i + 1; InvalidateRect(h, NULL, FALSE); }
        return 0;
    }
    }
    return DefWindowProcW(h, m, w, l);
}

// =========================================================================
//  Ilerleme cubugu
// =========================================================================
static int g_progVal = 0;   // 0..1000

static LRESULT CALLBACK ProgProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_ERASEBKGND) return 1;
    if (m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        RECT rc; GetClientRect(h, &rc);
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bm = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
        HGDIOBJ ob = SelectObject(mem, bm);
        FillRect(mem, &rc, g_brBg);

        RECT bar = rc;
        bar.top += (rc.bottom - rc.top - S(8)) / 2;
        bar.bottom = bar.top + S(8);
        DrawRoundRectFilled(mem, bar, S(4), C_CARD, C_CARD);
        if (g_progVal > 0) {
            RECT f = bar;
            f.right = f.left + (int) ((double) (bar.right - bar.left) * g_progVal / 1000.0);
            if (f.right - f.left < S(8)) f.right = f.left + S(8);
            DrawRoundRectFilled(mem, f, S(4), C_ACCENT, C_ACCENT);
        }
        BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, ob); DeleteObject(bm); DeleteDC(mem);
        EndPaint(h, &ps);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

// =========================================================================
//  upx.exe cikarma / bulma
// =========================================================================
static std::wstring ExeDir() {
    wchar_t buf[MAX_PATH];
    GetModuleFileNameW(NULL, buf, MAX_PATH);
    return DirName(buf);
}

static std::wstring ExtractUpx() {
    HRSRC hr = FindResourceW(NULL, MAKEINTRESOURCEW(IDR_UPXEXE), RT_RCDATA);
    if (hr) {
        DWORD sz = SizeofResource(NULL, hr);
        HGLOBAL hg = LoadResource(NULL, hr);
        void *p = hg ? LockResource(hg) : NULL;
        if (p && sz > 0) {
            wchar_t tmp[MAX_PATH];
            GetTempPathW(MAX_PATH, tmp);
            std::wstring dir = std::wstring(tmp) + L"UpxGui";
            CreateDirectoryW(dir.c_str(), NULL);
            // ad icerige bagli: ayni boyuttaki eski surum yanlislikla kullanilmasin
            unsigned long long hash = 14695981039346656037ULL;   // FNV-1a
            for (DWORD i = 0; i < sz; i++)
                hash = (hash ^ ((const BYTE *) p)[i]) * 1099511628211ULL;
            std::wstring dst = dir + Fmt(L"\\upx_%016llx.exe", hash);
            if (FileSizeOf(dst) != sz) {
                HANDLE f = CreateFileW(dst.c_str(), GENERIC_WRITE, 0, NULL,
                                       CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
                if (f != INVALID_HANDLE_VALUE) {
                    DWORD wr = 0;
                    WriteFile(f, p, sz, &wr, NULL);
                    CloseHandle(f);
                }
            }
            if (FileSizeOf(dst) == sz) return dst;
        }
    }
    std::wstring side = ExeDir() + L"\\upx.exe";
    if (FileSizeOf(side) > 0) return side;
    wchar_t found[MAX_PATH];
    if (SearchPathW(NULL, L"upx.exe", NULL, MAX_PATH, found, NULL)) return found;
    return L"";
}

// =========================================================================
//  upx.exe calistirma (cikti boru hattiyla)
// =========================================================================
static DWORD RunUpx(const std::wstring &args, std::wstring &out) {
    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};
    HANDLE rd = NULL, wr = NULL;
    if (!CreatePipe(&rd, &wr, &sa, 0)) return (DWORD) -1;
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si = {sizeof(si)};
    si.dwFlags     = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput  = wr;
    si.hStdError   = wr;
    si.hStdInput   = NULL;

    PROCESS_INFORMATION pi = {0};
    std::wstring cmd = L"\"" + g_upxPath + L"\" " + args;
    std::vector<wchar_t> cl(cmd.begin(), cmd.end());
    cl.push_back(0);

    if (!CreateProcessW(NULL, cl.data(), NULL, NULL, TRUE,
                        CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        CloseHandle(rd); CloseHandle(wr);
        out = TR(L"upx.exe başlatılamadı.", L"Could not start upx.exe.");
        return (DWORD) -1;
    }
    CloseHandle(wr);
    EnterCriticalSection(&g_csChild); g_hChild = pi.hProcess; LeaveCriticalSection(&g_csChild);

    std::string acc;
    char buf[4096];
    DWORD n = 0;
    while (ReadFile(rd, buf, sizeof(buf), &n, NULL) && n > 0) acc.append(buf, n);
    CloseHandle(rd);

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);

    EnterCriticalSection(&g_csChild); g_hChild = NULL; LeaveCriticalSection(&g_csChild);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);

    std::wstring raw = A2W(acc);
    std::wstring clean;
    clean.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); i++)
        if (raw[i] != L'\r') clean.push_back(raw[i]);
    out = clean;
    return code;
}

static std::vector<std::wstring> SplitLines(const std::wstring &s) {
    std::vector<std::wstring> lines;
    std::wstring cur;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == L'\n') { lines.push_back(cur); cur.clear(); }
        else cur.push_back(s[i]);
    }
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

static std::wstring Trim(const std::wstring &s) {
    size_t b = s.find_first_not_of(L" \t");
    if (b == std::wstring::npos) return L"";
    size_t e = s.find_last_not_of(L" \t");
    return s.substr(b, e - b + 1);
}

// Hata mesaji olarak kullanilabilecek son anlamli satir
static std::wstring LastMeaningfulLine(const std::wstring &s) {
    std::vector<std::wstring> lines = SplitLines(s);
    for (int i = (int) lines.size() - 1; i >= 0; i--) {
        std::wstring t = Trim(lines[i]);
        if (t.empty()) continue;
        if (t.find(L"unstable beta version") != std::wstring::npos) continue;
        if (t.find(L"Packed 1 file") != std::wstring::npos) continue;
        if (t.find(L"Unpacked 1 file") != std::wstring::npos) continue;
        if (t.find(L"ed 0 files") != std::wstring::npos) continue;
        if (t.find(L"Tested 1 file") != std::wstring::npos) continue;
        return t;
    }
    return L"";
}

// =========================================================================
//  Is parcacigi
// =========================================================================
struct Job { int mode; Options opt; };

static HWND g_chk[8];
static HWND g_btnAddFile, g_btnAddDir, g_btnDel, g_btnClear;
static HWND g_btnPack, g_btnUnpack, g_btnTest, g_btnInfo, g_btnCancel, g_btnOutDir;
static std::wstring g_status;

static std::wstring BuildArgs(int mode, const Options &o, const FileItem &it,
                              std::wstring &outPath) {
    std::wstring a = L"--no-color --no-progress";
    outPath = it.path;

    if (mode == JOB_PACK) {
        if (o.brute)      a += L" --ultra-brute";
        else if (o.best)  a += L" --best";
        else              a += Fmt(L" -%d", o.level);
        if (o.lzma)      a += L" --lzma";
        else if (o.zstd) a += L" --zstd";
        else if (o.misa77) a += L" --misa77";
    }
    if (mode == JOB_UNPACK) a += L" -d";
    if (mode == JOB_TEST)   a += L" -t";
    if (mode == JOB_INFO)   a += L" -l";

    if (mode == JOB_PACK || mode == JOB_UNPACK) {
        if (o.force)  a += L" -f";
        if (o.backup) a += L" -k";
        if (o.useOutDir && !o.outDir.empty()) {
            outPath = o.outDir + L"\\" + it.name;
            a += L" -o \"" + outPath + L"\"";
        }
    }
    a += L" \"" + it.path + L"\"";
    return a;
}

// PE bolum (section) adlarini degistir: UPX0/UPX1/UPX2 -> <taban>0/1/2
// Dosya calismaya devam eder ama "upx -d"/"upx -t" artik taniyamaz.
static std::string SanitizeSectName(const std::wstring &in) {
    std::string out;
    for (wchar_t c : in) {
        if ((c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') ||
            (c >= L'0' && c <= L'9') || c == L'.' || c == L'_')
            out.push_back((char) c);
        if (out.size() >= 8) break;
    }
    return out;
}

static int RenamePeSections(const std::wstring &path, const std::string names[3]) {
    bool any = false;
    for (int i = 0; i < 3; i++)
        if (!names[i].empty()) any = true;
    if (!any) return -1;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return -1;
    BYTE hdr[0x10000];
    DWORD got = 0;
    if (!ReadFile(f, hdr, sizeof(hdr), &got, NULL) || got < 0x40) { CloseHandle(f); return -1; }
    auto u16 = [&](DWORD o) { return (DWORD) hdr[o] | ((DWORD) hdr[o + 1] << 8); };
    auto u32 = [&](DWORD o) { return (DWORD) hdr[o] | ((DWORD) hdr[o + 1] << 8) |
                                     ((DWORD) hdr[o + 2] << 16) | ((DWORD) hdr[o + 3] << 24); };
    if (hdr[0] != 'M' || hdr[1] != 'Z') { CloseHandle(f); return -1; }
    DWORD pe = u32(0x3c);
    if (pe + 24 + 2 > got || hdr[pe] != 'P' || hdr[pe + 1] != 'E' || hdr[pe + 2] || hdr[pe + 3]) {
        CloseHandle(f); return -1;
    }
    DWORD nsec = u16(pe + 6), optsz = u16(pe + 20);
    DWORD secoff = pe + 24 + optsz;
    if (nsec == 0 || nsec > 96 || secoff + (DWORD) nsec * 40 > got) { CloseHandle(f); return -1; }
    int count = 0;
    for (int i = 0; i < 3 && (DWORD) i < nsec; i++) {
        if (names[i].empty()) continue;
        DWORD o = secoff + (DWORD) i * 40;
        BYTE name8[8] = {0};
        size_t n = names[i].size();
        if (n > 8) n = 8;
        memcpy(name8, names[i].data(), n);
        LONG lo = (LONG) o;
        if (SetFilePointer(f, lo, NULL, FILE_BEGIN) != (DWORD) lo) continue;
        DWORD wr = 0;
        if (WriteFile(f, name8, 8, &wr, NULL) && wr == 8) count++;
    }
    CloseHandle(f);
    return count;
}

static DWORD WINAPI WorkerProc(LPVOID param) {
    Job *job = (Job *) param;
    size_t n;
    EnterCriticalSection(&g_cs);
    n = g_items.size();
    LeaveCriticalSection(&g_cs);

    ULONGLONG sumIn = 0, sumOut = 0;
    int okc = 0, errc = 0;

    const wchar_t *modeName[] = {TR(L"Sıkıştırma", L"Compression"), TR(L"Açma", L"Decompression"), L"Test", TR(L"Bilgi", L"Info")};
    LogLine(Fmt(TR(L"== %s başladı (%zu dosya) ==", L"== %s started (%zu files) =="), modeName[job->mode], n));

    for (size_t i = 0; i < n; i++) {
        if (InterlockedCompareExchange(&g_cancel, 0, 0)) {
            LogLine(TR(L"!! Kullanıcı tarafından iptal edildi.", L"!! Cancelled by user."));
            break;
        }
        FileItem it;
        EnterCriticalSection(&g_cs);
        it = g_items[i];
        g_items[i].status = ST_WORK;
        g_items[i].note = TR(L"işleniyor...", L"processing...");
        LeaveCriticalSection(&g_cs);
        PostMessageW(g_hMain, APPM_ITEM, (WPARAM) i, 0);

        ULONGLONG before = FileSizeOf(it.path);
        std::wstring outPath;
        std::wstring args = BuildArgs(job->mode, job->opt, it, outPath);
        std::wstring out;

        if (job->opt.useOutDir && (job->mode == JOB_PACK || job->mode == JOB_UNPACK))
            SHCreateDirectoryExW(NULL, job->opt.outDir.c_str(), NULL);

        DWORD code = RunUpx(args, out);

        int    st   = ST_OK;
        std::wstring note;
        ULONGLONG after = 0;

        if (job->mode == JOB_INFO) {
            std::vector<std::wstring> ls = SplitLines(out);
            LogLine(L"--- " + it.name + L" ---");
            for (size_t k = 0; k < ls.size(); k++) {
                std::wstring t = Trim(ls[k]);
                if (!t.empty()) LogLine(L"  " + t);
            }
            note = (code == 0) ? TR(L"bilgi alındı", L"info retrieved") : LastMeaningfulLine(out);
            st   = (code == 0) ? ST_OK : ST_WARN;
            if (code == 0) okc++; else errc++;
        } else if (job->mode == JOB_TEST) {
            st   = (code == 0) ? ST_OK : ST_ERR;
            if (code == 0) okc++; else errc++;
            note = (code == 0) ? TR(L"test başarılı", L"test passed") : LastMeaningfulLine(out);
            LogLine((code == 0 ? L"[OK]  " : TR(L"[HATA] ", L"[ERROR] ")) + it.name + L"  " + note);
        } else {
            after = FileSizeOf(outPath);
            if (code == 0 && after > 0) {
                st = ST_OK;
                okc++;
                sumIn  += before;
                sumOut += after;
                double pct = before ? (100.0 * after / before) : 0.0;
                note = Fmt(TR(L"%%%.1f  (%s kazanç)", L"%%%.1f  (%s saved)"), pct, HumanSize(before > after ? before - after : 0).c_str());
                LogLine(Fmt(TR(L"[TAMAM] %s  %s -> %s  (%%%.1f)", L"[DONE] %s  %s -> %s  (%%%.1f)"), it.name.c_str(),
                            HumanSize(before).c_str(), HumanSize(after).c_str(), pct));
                if (out.find(L"is not supported for this format: use NRV") != std::wstring::npos)
                    LogLine(TR(L"        Seçilen yöntem bu biçimde desteklenmiyor, NRV kullanıldı.", L"        The selected method is not supported for this format, NRV was used."));
                if (job->opt.renameSect) {
                    std::string sn[3];
                    for (int k = 0; k < 3; k++) sn[k] = SanitizeSectName(job->opt.sectNames[k]);
                    int rc2 = RenamePeSections(outPath, sn);
                    bool breaks = !sn[0].empty() &&
                                  !(sn[0].size() >= 3 && sn[0][0] == 'U' && sn[0][1] == 'P' && sn[0][2] == 'X');
                    if (rc2 > 0) {
                        LogLine(Fmt(TR(L"        %d bölüm adı değiştirildi.", L"        renamed %d section(s)."), rc2));
                        if (breaks)
                            LogLine(TR(L"        1. bölüm UPX adını kaybetti: dosya artık UPX ile açılamaz.", L"        the first section lost its UPX name: the file can no longer be unpacked by UPX."));
                    } else if (rc2 == 0) {
                        LogLine(TR(L"        değiştirilecek bölüm bulunamadı.", L"        no section to rename."));
                    } else {
                        LogLine(TR(L"        bölüm adları değiştirilemedi.", L"        could not rename sections."));
                    }
                }
            } else {
                std::wstring msg = LastMeaningfulLine(out);
                if (msg.find(L"AlreadyPacked") != std::wstring::npos ||
                    msg.find(L"already packed") != std::wstring::npos) {
                    st = ST_SKIP; note = TR(L"zaten sıkıştırılmış", L"already packed");
                } else if (msg.find(L"NotPacked") != std::wstring::npos ||
                           msg.find(L"not packed") != std::wstring::npos) {
                    st = ST_SKIP; note = TR(L"UPX ile sıkıştırılmamış", L"not packed with UPX");
                } else {
                    st = ST_ERR;
                    errc++;
                    note = msg.empty() ? Fmt(TR(L"hata (kod %lu)", L"error (code %lu)"), (unsigned long) code) : msg;
                }
                LogLine((st == ST_SKIP ? TR(L"[ATLA] ", L"[SKIP] ") : TR(L"[HATA] ", L"[ERROR] ")) + it.name + L"  " + note);
            }
        }

        EnterCriticalSection(&g_cs);
        if (i < g_items.size()) {
            g_items[i].status = st;
            g_items[i].note   = note;
            g_items[i].orig   = before ? before : g_items[i].orig;
            g_items[i].outs   = after;
        }
        LeaveCriticalSection(&g_cs);
        PostMessageW(g_hMain, APPM_ITEM, (WPARAM) i, 0);
        PostMessageW(g_hMain, APPM_PROG, (WPARAM) ((i + 1) * 1000 / (n ? n : 1)), 0);
    }

    if (job->mode == JOB_PACK && sumIn > 0) {
        double pct = 100.0 * sumOut / sumIn;
        LogLine(Fmt(TR(L"== Bitti: %d başarılı, %d hata | %s -> %s  (toplam %%%.1f, %s kazanç) ==", L"== Done: %d succeeded, %d failed | %s -> %s  (total %%%.1f, %s saved) =="),
                    okc, errc, HumanSize(sumIn).c_str(), HumanSize(sumOut).c_str(),
                    pct, HumanSize(sumIn - sumOut).c_str()));
    } else {
        LogLine(Fmt(TR(L"== Bitti: %d başarılı, %d hata ==", L"== Done: %d succeeded, %d failed =="), okc, errc));
    }
    delete job;
    PostMessageW(g_hMain, APPM_DONE, 0, 0);
    return 0;
}

// =========================================================================
//  Liste islemleri
// =========================================================================
static void ListRefreshRow(int i) {
    EnterCriticalSection(&g_cs);
    if (i < 0 || (size_t) i >= g_items.size()) { LeaveCriticalSection(&g_cs); return; }
    FileItem it = g_items[i];
    LeaveCriticalSection(&g_cs);

    ListView_SetItemText(g_hList, i, 0, (LPWSTR) it.name.c_str());
    ListView_SetItemText(g_hList, i, 1, (LPWSTR) it.dir.c_str());
    std::wstring s1 = HumanSize(it.orig);
    ListView_SetItemText(g_hList, i, 2, (LPWSTR) s1.c_str());
    std::wstring s2 = it.outs ? HumanSize(it.outs) : L"-";
    ListView_SetItemText(g_hList, i, 3, (LPWSTR) s2.c_str());
    std::wstring s3 = (it.outs && it.orig) ? Fmt(L"%%%.1f", 100.0 * it.outs / it.orig) : L"-";
    ListView_SetItemText(g_hList, i, 4, (LPWSTR) s3.c_str());
    const wchar_t *stx[] = {TR(L"Bekliyor", L"Waiting"), TR(L"İşleniyor...", L"Processing..."), TR(L"Tamam", L"Done"), TR(L"Hata", L"Error"), TR(L"Uyarı", L"Warning"), TR(L"Atlandı", L"Skipped")};
    std::wstring s4 = std::wstring(stx[it.status]);
    if (!it.note.empty() && it.status != ST_WAIT) s4 = it.note;
    ListView_SetItemText(g_hList, i, 5, (LPWSTR) s4.c_str());
}

static void UpdateStatusBar() {
    EnterCriticalSection(&g_cs);
    size_t n = g_items.size();
    ULONGLONG tot = 0, out = 0;
    int done = 0;
    for (size_t i = 0; i < n; i++) {
        tot += g_items[i].orig;
        if (g_items[i].status == ST_OK && g_items[i].outs) { out += g_items[i].outs; done++; }
    }
    LeaveCriticalSection(&g_cs);

    if (n == 0) g_status = TR(L"Dosya ekleyin ya da pencereye sürükleyip bırakın", L"Add files or drag and drop them onto the window");
    else if (out > 0 && done > 0)
        g_status = Fmt(TR(L"%zu dosya  •  toplam %s  •  %d işlendi -> %s  (%%%.1f)", L"%zu file(s)  •  total %s  •  %d processed -> %s  (%%%.1f)"),
                       n, HumanSize(tot).c_str(), done, HumanSize(out).c_str(),
                       tot ? 100.0 * out / tot : 0.0);
    else
        g_status = Fmt(TR(L"%zu dosya  •  toplam %s", L"%zu file(s)  •  total %s"), n, HumanSize(tot).c_str());
    InvalidateRect(g_hMain, NULL, FALSE);
}

static bool AlreadyInList(const std::wstring &p) {
    for (size_t i = 0; i < g_items.size(); i++)
        if (_wcsicmp(g_items[i].path.c_str(), p.c_str()) == 0) return true;
    return false;
}

static int AddOneFile(const std::wstring &path, bool filterExt) {
    if (IsDirectory(path)) return 0;
    if (filterExt && !IsPackable(path)) return 0;
    EnterCriticalSection(&g_cs);
    if (AlreadyInList(path)) { LeaveCriticalSection(&g_cs); return 0; }
    FileItem it;
    it.path = path;
    it.name = BaseName(path);
    it.dir  = DirName(path);
    it.orig = FileSizeOf(path);
    g_items.push_back(it);
    int idx = (int) g_items.size() - 1;
    LeaveCriticalSection(&g_cs);

    LVITEMW lvi = {0};
    lvi.mask = LVIF_TEXT;
    lvi.iItem = idx;
    lvi.pszText = (LPWSTR) L"";
    ListView_InsertItem(g_hList, &lvi);
    ListRefreshRow(idx);
    return 1;
}

static int AddFolder(const std::wstring &dir, bool recurse) {
    int cnt = 0;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        std::wstring nm = fd.cFileName;
        if (nm == L"." || nm == L"..") continue;
        std::wstring full = dir + L"\\" + nm;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (recurse) cnt += AddFolder(full, true);
        } else {
            cnt += AddOneFile(full, true);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return cnt;
}

static void RemoveSelected() {
    std::vector<int> sel;
    int i = -1;
    while ((i = ListView_GetNextItem(g_hList, i, LVNI_SELECTED)) != -1) sel.push_back(i);
    for (int k = (int) sel.size() - 1; k >= 0; k--) {
        EnterCriticalSection(&g_cs);
        if ((size_t) sel[k] < g_items.size()) g_items.erase(g_items.begin() + sel[k]);
        LeaveCriticalSection(&g_cs);
        ListView_DeleteItem(g_hList, sel[k]);
    }
    EnterCriticalSection(&g_cs);
    size_t n = g_items.size();
    LeaveCriticalSection(&g_cs);
    for (size_t j = 0; j < n; j++) ListRefreshRow((int) j);
    UpdateStatusBar();
}

static void ClearAll() {
    EnterCriticalSection(&g_cs);
    g_items.clear();
    LeaveCriticalSection(&g_cs);
    ListView_DeleteAllItems(g_hList);
    g_progVal = 0;
    InvalidateRect(g_hProg, NULL, FALSE);
    UpdateStatusBar();
}

// =========================================================================
//  Dosya secim diyaloglari
// =========================================================================
static void DlgAddFiles() {
    std::vector<wchar_t> buf(1 << 16, 0);
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner   = g_hMain;
    ofn.lpstrFilter = TR(L"Çalıştırılabilir dosyalar\0*.exe;*.dll;*.ocx;*.scr;*.cpl;*.sys;*.efi;*.com\0"
                         L"EXE dosyaları\0*.exe\0DLL dosyaları\0*.dll\0Tüm dosyalar\0*.*\0\0",
                         L"Executable files\0*.exe;*.dll;*.ocx;*.scr;*.cpl;*.sys;*.efi;*.com\0"
                         L"EXE files\0*.exe\0DLL files\0*.dll\0All files\0*.*\0\0");
    ofn.lpstrFile   = buf.data();
    ofn.nMaxFile    = (DWORD) buf.size();
    ofn.lpstrTitle  = TR(L"Sıkıştırılacak dosyaları seçin", L"Select files to compress");
    ofn.Flags = OFN_EXPLORER | OFN_ALLOWMULTISELECT | OFN_FILEMUSTEXIST |
                OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&ofn)) return;

    std::wstring first = buf.data();
    size_t pos = first.size() + 1;
    int cnt = 0;
    if (buf[pos] == 0) {
        cnt += AddOneFile(first, false);
    } else {
        while (buf[pos]) {
            std::wstring nm = &buf[pos];
            cnt += AddOneFile(first + L"\\" + nm, false);
            pos += nm.size() + 1;
        }
    }
    LogLine(Fmt(TR(L"%d dosya eklendi.", L"%d file(s) added."), cnt));
    UpdateStatusBar();
}

static void DlgAddFolder() {
    BROWSEINFOW bi = {0};
    wchar_t disp[MAX_PATH] = L"";
    bi.hwndOwner = g_hMain;
    bi.pszDisplayName = disp;
    bi.lpszTitle = TR(L"Klasör seçin (alt klasörler dahil taranır)", L"Select a folder (subfolders included)");
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_USENEWUI;
    LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return;
    wchar_t path[MAX_PATH];
    if (SHGetPathFromIDListW(pidl, path)) {
        int c = AddFolder(path, true);
        LogLine(Fmt(TR(L"Klasörden %d dosya eklendi: %s", L"%d file(s) added from folder: %s"), c, path));
        UpdateStatusBar();
    }
    CoTaskMemFree(pidl);
}

static bool DlgPickFolder(std::wstring &result, const wchar_t *title) {
    BROWSEINFOW bi = {0};
    wchar_t disp[MAX_PATH] = L"";
    bi.hwndOwner = g_hMain;
    bi.pszDisplayName = disp;
    bi.lpszTitle = title;
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_USENEWUI;
    LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return false;
    wchar_t path[MAX_PATH];
    bool ok = SHGetPathFromIDListW(pidl, path) != FALSE;
    if (ok) result = path;
    CoTaskMemFree(pidl);
    return ok;
}

static HWND g_btnTheme;
static void InitDarkMode();
static void DarkTitleBar(HWND h);

static bool LoadThemeSetting() {
    DWORD v = 0, sz = sizeof(v);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\UpxPacker", L"LightTheme",
                     RRF_RT_REG_DWORD, NULL, &v, &sz) == ERROR_SUCCESS) return v != 0;
    return false;
}

static void SaveThemeSetting(bool light) {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\UpxPacker", 0, NULL, 0,
                        KEY_SET_VALUE, NULL, &k, NULL) == ERROR_SUCCESS) {
        DWORD v = light ? 1 : 0;
        RegSetValueExW(k, L"LightTheme", 0, REG_DWORD, (const BYTE *) &v, sizeof(v));
        RegCloseKey(k);
    }
}

static HWND g_btnLang;

static bool LoadLangSetting() {
    DWORD v = 0, sz = sizeof(v);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\UpxPacker", L"English",
                     RRF_RT_REG_DWORD, NULL, &v, &sz) == ERROR_SUCCESS) return v != 0;
    return PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_TURKISH;
}

static void SaveLangSetting(bool en) {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\UpxPacker", 0, NULL, 0,
                        KEY_SET_VALUE, NULL, &k, NULL) == ERROR_SUCCESS) {
        DWORD v = en ? 1 : 0;
        RegSetValueExW(k, L"English", 0, REG_DWORD, (const BYTE *) &v, sizeof(v));
        RegCloseKey(k);
    }
}

static void MakeBrushes() {
    if (g_brBg) { DeleteObject(g_brBg); DeleteObject(g_brPanel); DeleteObject(g_brCard); }
    g_brBg    = CreateSolidBrush(C_BG);
    g_brPanel = CreateSolidBrush(C_PANEL);
    g_brCard  = CreateSolidBrush(C_CARD);
}

static void ToggleTheme(HWND hwnd) {
    SetPalette(!g_light);
    SaveThemeSetting(g_light);
    MakeBrushes();
    SetClassLongPtrW(hwnd, GCLP_HBRBACKGROUND, (LONG_PTR) g_brBg);
    if (g_hSeg)  SetClassLongPtrW(g_hSeg,  GCLP_HBRBACKGROUND, (LONG_PTR) g_brPanel);
    if (g_hProg) SetClassLongPtrW(g_hProg, GCLP_HBRBACKGROUND, (LONG_PTR) g_brBg);
    InitDarkMode();
    DarkTitleBar(hwnd);
    ListView_SetBkColor(g_hList, C_BG);
    ListView_SetTextBkColor(g_hList, C_BG);
    ListView_SetTextColor(g_hList, C_TEXT);
    SetWindowTheme(g_hList, g_light ? L"Explorer" : L"DarkMode_Explorer", NULL);
    SetWindowTheme(g_hLog,  g_light ? L"Explorer" : L"DarkMode_Explorer", NULL);
    for (int i = 0; i < 3; i++) SetWindowTheme(g_hSectEdit[i], g_light ? L"Explorer" : L"DarkMode_Explorer", NULL);
    SetWindowTextW(g_btnTheme, g_light ? TR(L"Koyu tema", L"Dark theme") : TR(L"Beyaz tema", L"Light theme"));
    SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
}

// =========================================================================
//  Yerlesim
// =========================================================================
static const int HDR_H  = 56;
static const int TB_H   = 52;
static const int PANEL_W = 272;
static const int SB_H   = 30;
static int g_logTop = 0, g_panelX = 0, g_contentTop = 0;

static void MoveW(HWND h, int x, int y, int w, int hh) {
    if (h) SetWindowPos(h, NULL, x, y, w, hh, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void LayoutAll(HWND hwnd) {
    RECT rc; GetClientRect(hwnd, &rc);
    int cw = rc.right, ch = rc.bottom;
    int M = S(14);

    g_contentTop = S(HDR_H) + S(TB_H);
    g_panelX     = cw - S(PANEL_W);
    g_logTop     = ch - S(SB_H) - S(150);

    // arac cubugu dugmeleri
    int bx = M, by = S(HDR_H) + (S(TB_H) - S(32)) / 2, bh = S(32);
    int w1 = S(112), w2 = S(104), w3 = S(88), w4 = S(88);
    MoveW(g_btnAddFile, bx, by, w1, bh); bx += w1 + S(8);
    MoveW(g_btnAddDir,  bx, by, w2, bh); bx += w2 + S(8);
    MoveW(g_btnDel,     bx, by, w3, bh); bx += w3 + S(8);
    MoveW(g_btnClear,   bx, by, w4, bh);
    MoveW(g_btnTheme, cw - M - S(110), (S(HDR_H) - S(32)) / 2 + S(2), S(110), S(32));
    MoveW(g_btnLang,  cw - M - S(110) - S(8) - S(90), (S(HDR_H) - S(32)) / 2 + S(2), S(90), S(32));

    // liste
    int lx = M, ly = g_contentTop + S(4);
    int lw = g_panelX - M - S(12);
    int lh = g_logTop - ly - S(10);
    MoveW(g_hList, lx, ly, lw, lh);
    {
        int avail = lw - GetSystemMetrics(SM_CXVSCROLL) - S(6);
        if (avail > S(400)) {
            const int pc[6] = {26, 24, 10, 10, 8, 22};
            int used = 0;
            for (int c = 0; c < 5; c++) {
                int w = avail * pc[c] / 100;
                ListView_SetColumnWidth(g_hList, c, w);
                used += w;
            }
            ListView_SetColumnWidth(g_hList, 5, avail - used);
        }
    }

    // ilerleme + gunluk
    MoveW(g_hProg, lx, g_logTop, lw, S(18));
    MoveW(g_hLog,  lx, g_logTop + S(26), lw, ch - S(SB_H) - (g_logTop + S(26)) - S(8));

    // sag panel
    int px = g_panelX + S(16), pw = S(PANEL_W) - S(32);
    int py = S(HDR_H) + S(20);

    py += S(22);                       // "SIKISTIRMA SEVIYESI" basligi
    MoveW(g_hSeg, px, py, pw, S(34));
    py += S(34) + S(18);

    for (int i = 0; i < 8; i++) {
        MoveW(g_chk[i], px, py, pw, S(24));
        py += S(28);
        if (i == 6) py += S(6);        // "Cikti klasoru" oncesi bosluk
    }
    MoveW(g_btnOutDir, px, py, pw, S(28));
    py += S(28) + S(10);
    MoveW(g_chk[8], px, py, pw, S(24));
    py += S(28);
    for (int i = 0; i < 3; i++) {
        MoveW(g_hSectEdit[i], px + S(22), py, pw - S(22), S(24));
        py += S(28);
    }

    // alt dugmeler
    int bYb = ch - S(SB_H) - S(16);
    int hBig = S(44), hSml = S(32);
    MoveW(g_btnCancel, px, bYb - hSml, pw, hSml);
    int y2 = bYb - hSml - S(10) - hSml;
    int third = (pw - S(12)) / 3;
    MoveW(g_btnUnpack, px, y2, third, hSml);
    MoveW(g_btnTest,   px + third + S(6), y2, third, hSml);
    MoveW(g_btnInfo,   px + 2 * (third + S(6)), y2, pw - 2 * (third + S(6)), hSml);
    MoveW(g_btnPack,   px, y2 - S(12) - hBig, pw, hBig);

    InvalidateRect(hwnd, NULL, FALSE);
}

// =========================================================================
//  Ana pencere cizimi
// =========================================================================
static void PaintMain(HWND hwnd, HDC hdc) {
    RECT rc; GetClientRect(hwnd, &rc);
    int cw = rc.right, ch = rc.bottom;

    FillRect(hdc, &rc, g_brBg);

    RECT top = {0, 0, cw, S(HDR_H) + S(TB_H)};
    FillRect(hdc, &top, g_brPanel);
    RECT ln = {0, S(HDR_H) + S(TB_H) - 1, cw, S(HDR_H) + S(TB_H)};
    HBRUSH bb = CreateSolidBrush(C_BORDER);
    FillRect(hdc, &ln, bb);

    RECT pan = {g_panelX, 0, cw, ch};
    FillRect(hdc, &pan, g_brPanel);
    RECT pln = {g_panelX, S(HDR_H) + S(TB_H), g_panelX + 1, ch};
    FillRect(hdc, &pln, bb);

    RECT sb = {0, ch - S(SB_H), g_panelX, ch};
    FillRect(hdc, &sb, g_brPanel);
    RECT sln = {0, ch - S(SB_H), g_panelX, ch - S(SB_H) + 1};
    FillRect(hdc, &sln, bb);
    DeleteObject(bb);

    SetBkMode(hdc, TRANSPARENT);

    // logo karesi
    RECT lg = {S(16), S(14), S(16) + S(30), S(14) + S(30)};
    DrawRoundRectFilled(hdc, lg, S(8), C_ACCENT, C_ACCENT);
    TextOutCentered(hdc, lg, L"U", RGB(255, 255, 255), g_fTitle);

    // baslik
    SetTextColor(hdc, C_TEXT);
    HGDIOBJ of = SelectObject(hdc, g_fTitle);
    RECT tr = {S(56), S(12), cw, S(34)};
    DrawTextW(hdc, L"UPX Packer", -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, g_fSmall);
    SetTextColor(hdc, C_DIM);
    RECT tr2 = {S(57), S(32), cw, S(50)};
    std::wstring sub = TR(L"Çoklu dosya sıkıştırıcı", L"Multi-file packer") + (g_upxVer.empty() ? L"" : (L"  \x2022  " + g_upxVer));
    DrawTextW(hdc, sub.c_str(), -1, &tr2, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    // panel basliklari
    SetTextColor(hdc, C_DIM);
    SelectObject(hdc, g_fSmall);
    RECT h1 = {g_panelX + S(16), S(HDR_H) + S(18), cw - S(16), S(HDR_H) + S(40)};
    DrawTextW(hdc, TR(L"SIKIŞTIRMA SEVİYESİ", L"COMPRESSION LEVEL"), -1, &h1, DT_LEFT | DT_TOP | DT_SINGLELINE);

    // gunluk basligi
    RECT h2 = {S(14), g_logTop + S(26) - S(20), g_panelX - S(12), g_logTop + S(26) - S(2)};
    DrawTextW(hdc, TR(L"GÜNLÜK", L"LOG"), -1, &h2, DT_LEFT | DT_TOP | DT_SINGLELINE);

    // durum cubugu
    SetTextColor(hdc, C_DIM);
    SelectObject(hdc, g_fUi);
    RECT st = {S(16), ch - S(SB_H), g_panelX - S(10), ch};
    DrawTextW(hdc, g_status.c_str(), -1, &st, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(hdc, of);
}

// =========================================================================
//  ListView alt siniflama (koyu baslik)
// =========================================================================
static LRESULT CALLBACK HdrSub(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    if (m == WM_PAINT) {
        LRESULT res = DefSubclassProc(h, m, w, l);
        RECT cr;
        GetClientRect(h, &cr);
        int cnt = Header_GetItemCount(h);
        RECT last = {0, 0, 0, 0};
        if (cnt > 0) Header_GetItemRect(h, cnt - 1, &last);
        if (last.right < cr.right) {              // son sutunun sagindaki bos alan
            RECT blank = {last.right, cr.top, cr.right, cr.bottom};
            HDC dc = GetDC(h);
            HBRUSH b = CreateSolidBrush(C_PANEL);
            FillRect(dc, &blank, b);
            DeleteObject(b);
            RECT line = {blank.left, blank.bottom - 1, blank.right, blank.bottom};
            HBRUSH b2 = CreateSolidBrush(C_BORDER);
            FillRect(dc, &line, b2);
            DeleteObject(b2);
            ReleaseDC(h, dc);
        }
        return res;
    }
    if (m == WM_ERASEBKGND) {
        RECT r;
        GetClientRect(h, &r);
        HBRUSH b = CreateSolidBrush(C_PANEL);
        FillRect((HDC) w, &r, b);
        DeleteObject(b);
        return 1;
    }
    return DefSubclassProc(h, m, w, l);
}
static LRESULT CALLBACK ListSub(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    if (m == WM_PAINT) {
        LRESULT res = DefSubclassProc(h, m, w, l);
        HWND hd = ListView_GetHeader(h);
        if (hd) {
            RECT hr;
            GetWindowRect(hd, &hr);
            MapWindowPoints(NULL, h, (POINT *) &hr, 2);
            RECT cr;
            GetClientRect(h, &cr);
            if (hr.right < cr.right) {           // basligin sagindaki bos kose
                RECT blank = {hr.right, hr.top, cr.right, hr.bottom};
                HDC dc = GetDC(h);
                HBRUSH b = CreateSolidBrush(C_PANEL);
                FillRect(dc, &blank, b);
                DeleteObject(b);
                RECT line = {blank.left, blank.bottom - 1, blank.right, blank.bottom};
                HBRUSH b2 = CreateSolidBrush(C_BORDER);
                FillRect(dc, &line, b2);
                DeleteObject(b2);
                ReleaseDC(h, dc);
            }
        }
        return res;
    }
    if (m == WM_NOTIFY) {
        NMHDR *nh = (NMHDR *) l;
        if (nh->code == NM_CUSTOMDRAW && nh->hwndFrom == ListView_GetHeader(h)) {
            NMCUSTOMDRAW *cd = (NMCUSTOMDRAW *) l;
            if (cd->dwDrawStage == CDDS_PREPAINT) {
                RECT hr;
                GetClientRect(nh->hwndFrom, &hr);
                HBRUSH hb = CreateSolidBrush(C_PANEL);
                FillRect(cd->hdc, &hr, hb);
                DeleteObject(hb);
                RECT hl = {hr.left, hr.bottom - 1, hr.right, hr.bottom};
                HBRUSH hb2 = CreateSolidBrush(C_BORDER);
                FillRect(cd->hdc, &hl, hb2);
                DeleteObject(hb2);
                return CDRF_NOTIFYITEMDRAW;
            }
            if (cd->dwDrawStage == CDDS_ITEMPREPAINT) {
                RECT r = cd->rc;
                HBRUSH b = CreateSolidBrush(C_PANEL);
                FillRect(cd->hdc, &r, b);
                DeleteObject(b);
                RECT bl = {r.right - 1, r.top + S(6), r.right, r.bottom - S(6)};
                HBRUSH b2 = CreateSolidBrush(C_BORDER);
                FillRect(cd->hdc, &bl, b2);
                RECT bt = {r.left, r.bottom - 1, r.right, r.bottom};
                FillRect(cd->hdc, &bt, b2);
                DeleteObject(b2);
                wchar_t buf[160] = L"";
                HDITEMW hd = {0};
                hd.mask = HDI_TEXT;
                hd.pszText = buf;
                hd.cchTextMax = 159;
                Header_GetItem(nh->hwndFrom, (int) cd->dwItemSpec, &hd);
                RECT tr = r;
                tr.left += S(9);
                tr.right -= S(6);
                SetBkMode(cd->hdc, TRANSPARENT);
                SetTextColor(cd->hdc, C_DIM);
                HGDIOBJ of = SelectObject(cd->hdc, g_fSmall);
                DrawTextW(cd->hdc, buf, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                SelectObject(cd->hdc, of);
                return CDRF_SKIPDEFAULT;
            }
        }
    }
    return DefSubclassProc(h, m, w, l);
}

// =========================================================================
//  Is baslatma
// =========================================================================
static void SetBusy(bool busy) {
    SetBtnEnabled(g_btnAddFile, !busy);
    SetBtnEnabled(g_btnAddDir,  !busy);
    SetBtnEnabled(g_btnDel,     !busy);
    SetBtnEnabled(g_btnClear,   !busy);
    SetBtnEnabled(g_btnPack,    !busy);
    SetBtnEnabled(g_btnUnpack,  !busy);
    SetBtnEnabled(g_btnTest,    !busy);
    SetBtnEnabled(g_btnInfo,    !busy);
    SetBtnEnabled(g_btnOutDir,  !busy);
    for (int i = 0; i < 9; i++) SetBtnEnabled(g_chk[i], !busy);
    for (int i = 0; i < 3; i++) EnableWindow(g_hSectEdit[i], !busy && IsChecked(g_chk[8]));
    SetBtnEnabled(g_btnCancel, busy);
    EnableWindow(g_hSeg, !busy);
}

static void StartJob(int mode) {
    if (InterlockedCompareExchange(&g_running, 0, 0)) return;
    EnterCriticalSection(&g_cs);
    size_t n = g_items.size();
    LeaveCriticalSection(&g_cs);
    if (n == 0) {
        MessageBoxW(g_hMain, TR(L"Önce listeye dosya ekleyin.\n\nDosyaları pencereye sürükleyip bırakabilirsiniz.", L"Add files to the list first.\n\nYou can drag and drop files onto the window."),
                    L"UPX Packer", MB_ICONINFORMATION);
        return;
    }
    if (g_upxPath.empty()) {
        MessageBoxW(g_hMain, TR(L"upx.exe bulunamadı.", L"upx.exe not found."), L"UPX Packer", MB_ICONERROR);
        return;
    }

    Options o;
    o.level  = g_segSel;
    o.best   = IsChecked(g_chk[0]);
    o.lzma   = IsChecked(g_chk[1]);
    o.zstd   = IsChecked(g_chk[2]);
    o.misa77 = IsChecked(g_chk[3]);
    o.brute  = IsChecked(g_chk[4]);
    o.force  = IsChecked(g_chk[5]);
    o.backup = IsChecked(g_chk[6]);
    o.useOutDir = IsChecked(g_chk[7]);
    o.renameSect = IsChecked(g_chk[8]);
    o.outDir = g_opt.outDir;
    if (o.renameSect) {
        bool any = false;
        for (int k = 0; k < 3; k++) {
            wchar_t sb[32] = L"";
            GetWindowTextW(g_hSectEdit[k], sb, 31);
            std::string sn = SanitizeSectName(sb);
            o.sectNames[k].assign(sn.begin(), sn.end());
            if (!sn.empty()) any = true;
        }
        if (!any) {
            MessageBoxW(g_hMain, TR(L"En az bir bölüm için ad girin (A-Z, 0-9, en çok 8 karakter).", L"Enter a name for at least one section (A-Z, 0-9, up to 8 characters)."), L"UPX Packer", MB_ICONWARNING);
            return;
        }
    }
    if (o.useOutDir && o.outDir.empty()) {
        MessageBoxW(g_hMain, TR(L"Çıktı klasörü seçilmedi.", L"No output folder selected."), L"UPX Packer", MB_ICONWARNING);
        return;
    }
    g_opt = o;

    EnterCriticalSection(&g_cs);
    for (size_t i = 0; i < g_items.size(); i++) {
        g_items[i].status = ST_WAIT;
        g_items[i].note.clear();
        g_items[i].outs = 0;
        if (mode == JOB_PACK || mode == JOB_UNPACK) g_items[i].orig = FileSizeOf(g_items[i].path);
    }
    LeaveCriticalSection(&g_cs);
    for (size_t i = 0; i < n; i++) ListRefreshRow((int) i);

    g_progVal = 0;
    InvalidateRect(g_hProg, NULL, FALSE);
    InterlockedExchange(&g_cancel, 0);
    InterlockedExchange(&g_running, 1);
    SetBusy(true);

    Job *j = new Job();
    j->mode = mode;
    j->opt  = o;
    HANDLE th = CreateThread(NULL, 0, WorkerProc, j, 0, NULL);
    if (th) CloseHandle(th);
}

static void CancelJob() {
    InterlockedExchange(&g_cancel, 1);
    EnterCriticalSection(&g_csChild);
    if (g_hChild) TerminateProcess(g_hChild, 1);
    LeaveCriticalSection(&g_csChild);
}

// =========================================================================
//  Koyu mod (baslik cubugu + kaydirma cubuklari)
// =========================================================================
static void InitDarkMode() {
    HMODULE ux = LoadLibraryExW(L"uxtheme.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!ux) return;
    typedef int(WINAPI * SetPreferredAppMode_t)(int);
    SetPreferredAppMode_t f = (SetPreferredAppMode_t) GetProcAddress(ux, MAKEINTRESOURCEA(135));
    if (f) f(g_light ? 3 : 2);   // ForceLight / ForceDark
    typedef void(WINAPI * Refresh_t)(void);
    Refresh_t r = (Refresh_t) GetProcAddress(ux, MAKEINTRESOURCEA(104));
    if (r) r();
    typedef void(WINAPI * FlushMenuThemes_t)(void);
    FlushMenuThemes_t g = (FlushMenuThemes_t) GetProcAddress(ux, MAKEINTRESOURCEA(136));
    if (g) g();
}

static void DarkTitleBar(HWND h) {
    BOOL dark = g_light ? FALSE : TRUE;
    DwmSetWindowAttribute(h, 20, &dark, sizeof(dark));   // DWMWA_USE_IMMERSIVE_DARK_MODE
}

// =========================================================================
//  Gunluk
// =========================================================================
static void AppendLog(const std::wstring &s) {
    int len = GetWindowTextLengthW(g_hLog);
    SendMessageW(g_hLog, EM_SETSEL, (WPARAM) len, (LPARAM) len);
    std::wstring t = s + L"\r\n";
    SendMessageW(g_hLog, EM_REPLACESEL, FALSE, (LPARAM) t.c_str());
    SendMessageW(g_hLog, EM_SCROLLCARET, 0, 0);
}

static void MakeFonts() {
    if (g_fUi) { DeleteObject(g_fUi); DeleteObject(g_fBold); DeleteObject(g_fTitle);
                 DeleteObject(g_fSmall); DeleteObject(g_fMono); }
    int h  = -MulDiv(9,  g_dpi, 72);
    int hb = -MulDiv(9,  g_dpi, 72);
    int ht = -MulDiv(13, g_dpi, 72);
    int hs = -MulDiv(8,  g_dpi, 72);
    g_fUi    = CreateFontW(h,  0,0,0, FW_NORMAL,   0,0,0, DEFAULT_CHARSET, 0,0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_fBold  = CreateFontW(hb, 0,0,0, FW_SEMIBOLD, 0,0,0, DEFAULT_CHARSET, 0,0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_fTitle = CreateFontW(ht, 0,0,0, FW_SEMIBOLD, 0,0,0, DEFAULT_CHARSET, 0,0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_fSmall = CreateFontW(hs, 0,0,0, FW_SEMIBOLD, 0,0,0, DEFAULT_CHARSET, 0,0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_fMono  = CreateFontW(h,  0,0,0, FW_NORMAL,   0,0,0, DEFAULT_CHARSET, 0,0, CLEARTYPE_QUALITY, 0, L"Consolas");
}

static void AddCol(int i, const wchar_t *t, int w, int fmt = LVCFMT_LEFT) {
    LVCOLUMNW c = {0};
    c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
    c.pszText = (LPWSTR) t;
    c.cx = S(w);
    c.fmt = fmt;
    ListView_InsertColumn(g_hList, i, &c);
}

static void SetColText(int i, const wchar_t *t) {
    LVCOLUMNW c = {0};
    c.mask = LVCF_TEXT;
    c.pszText = (LPWSTR) t;
    ListView_SetColumn(g_hList, i, &c);
}

static void ApplyLanguage(HWND hwnd) {
    SetWindowTextW(g_btnAddFile, TR(L"Dosya Ekle", L"Add Files"));
    SetWindowTextW(g_btnAddDir,  TR(L"Klasör Ekle", L"Add Folder"));
    SetWindowTextW(g_btnDel,     TR(L"Kaldır", L"Remove"));
    SetWindowTextW(g_btnClear,   TR(L"Temizle", L"Clear"));
    const wchar_t *chk[9][2] = {
        {L"En iyi sıkıştırma (--best)", L"Best compression (--best)"},
        {L"LZMA algoritması (--lzma)",  L"LZMA algorithm (--lzma)"},
        {L"Zstandard (--zstd, 64 bit)", L"Zstandard (--zstd, 64-bit)"},
        {L"misa77 (--misa77, 64 bit)",  L"misa77 (--misa77, 64-bit)"},
        {L"Ultra brute (çok yavaş)",    L"Ultra brute (very slow)"},
        {L"Zorla sıkıştır (--force)",   L"Force compression (--force)"},
        {L"Yedek oluştur (.bak)",       L"Create backup (.bak)"},
        {L"Çıktı klasörüne yaz",        L"Write to output folder"},
        {L"Bölüm adlarını değiştir",     L"Rename sections"}};
    for (int i = 0; i < 9; i++) SetWindowTextW(g_chk[i], chk[i][g_en ? 1 : 0]);
    SetWindowTextW(g_btnOutDir, TR(L"Klasör seç...", L"Choose folder..."));
    SetWindowTextW(g_btnPack,   TR(L"SIKIŞTIR", L"COMPRESS"));
    SetWindowTextW(g_btnUnpack, TR(L"Aç", L"Unpack"));
    SetWindowTextW(g_btnInfo,   TR(L"Bilgi", L"Info"));
    SetWindowTextW(g_btnCancel, TR(L"İptal", L"Cancel"));
    SetWindowTextW(g_btnTheme,  g_light ? TR(L"Koyu tema", L"Dark theme") : TR(L"Beyaz tema", L"Light theme"));
    SetWindowTextW(g_btnLang,   g_en ? L"Türkçe" : L"English");
    const wchar_t *cols[6][2] = {{L"DOSYA", L"FILE"}, {L"KONUM", L"LOCATION"}, {L"BOYUT", L"SIZE"},
                                 {L"YENİ", L"NEW"}, {L"ORAN", L"RATIO"}, {L"DURUM", L"STATUS"}};
    for (int i = 0; i < 6; i++) SetColText(i, cols[i][g_en ? 1 : 0]);
    int n = ListView_GetItemCount(g_hList);
    for (int i = 0; i < n; i++) ListRefreshRow(i);
    UpdateStatusBar();
    RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

static void ToggleLanguage(HWND hwnd) {
    g_en = !g_en;
    SaveLangSetting(g_en);
    ApplyLanguage(hwnd);
}

static void CreateUi(HWND hwnd) {
    HINSTANCE hi = GetModuleHandleW(NULL);

    g_hList = CreateWindowExW(0, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SHOWSELALWAYS,
        0, 0, 10, 10, hwnd, (HMENU) ID_LIST, hi, NULL);
    ListView_SetExtendedListViewStyle(g_hList,
        LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
    ListView_SetBkColor(g_hList, C_BG);
    ListView_SetTextBkColor(g_hList, C_BG);
    ListView_SetTextColor(g_hList, C_TEXT);
    SendMessageW(g_hList, WM_SETFONT, (WPARAM) g_fUi, TRUE);
    SetWindowSubclass(g_hList, ListSub, 1, 0);
    SetWindowTheme(g_hList, g_light ? L"Explorer" : L"DarkMode_Explorer", NULL);
    SetWindowSubclass(ListView_GetHeader(g_hList), HdrSub, 1, 0);
    AddCol(0, TR(L"DOSYA", L"FILE"),  230);
    AddCol(1, TR(L"KONUM", L"LOCATION"),  210);
    AddCol(2, TR(L"BOYUT", L"SIZE"),   85, LVCFMT_RIGHT);
    AddCol(3, TR(L"YENİ", L"NEW"),    85, LVCFMT_RIGHT);
    AddCol(4, TR(L"ORAN", L"RATIO"),    70, LVCFMT_RIGHT);
    AddCol(5, TR(L"DURUM", L"STATUS"),  190);

    g_hProg = CreateWindowExW(0, L"UpxProg", L"", WS_CHILD | WS_VISIBLE,
                              0, 0, 10, 10, hwnd, (HMENU) ID_PROG, hi, NULL);

    g_hLog = CreateWindowExW(0, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY |
        ES_AUTOVSCROLL | ES_NOHIDESEL,
        0, 0, 10, 10, hwnd, (HMENU) ID_LOG, hi, NULL);
    SendMessageW(g_hLog, WM_SETFONT, (WPARAM) g_fMono, TRUE);
    SetWindowTheme(g_hLog, g_light ? L"Explorer" : L"DarkMode_Explorer", NULL);

    g_hSeg = CreateWindowExW(0, L"UpxSeg", L"", WS_CHILD | WS_VISIBLE,
                             0, 0, 10, 10, hwnd, (HMENU) ID_SEG, hi, NULL);

    g_btnAddFile = MakeButton(hwnd, ID_BTN_ADDFILE, TR(L"Dosya Ekle", L"Add Files"), BK_GHOST, L"+");
    g_btnAddDir  = MakeButton(hwnd, ID_BTN_ADDDIR,  TR(L"Klasör Ekle", L"Add Folder"), BK_GHOST, L"+");
    g_btnDel     = MakeButton(hwnd, ID_BTN_DEL,     TR(L"Kaldır", L"Remove"),     BK_GHOST);
    g_btnClear   = MakeButton(hwnd, ID_BTN_CLEAR,   TR(L"Temizle", L"Clear"),    BK_GHOST);

    const wchar_t *chkText[9] = {
        TR(L"En iyi sıkıştırma (--best)", L"Best compression (--best)"),
        TR(L"LZMA algoritması (--lzma)", L"LZMA algorithm (--lzma)"),
        TR(L"Zstandard (--zstd, 64 bit)", L"Zstandard (--zstd, 64-bit)"),
        TR(L"misa77 (--misa77, 64 bit)", L"misa77 (--misa77, 64-bit)"),
        TR(L"Ultra brute (çok yavaş)", L"Ultra brute (very slow)"),
        TR(L"Zorla sıkıştır (--force)", L"Force compression (--force)"),
        TR(L"Yedek oluştur (.bak)", L"Create backup (.bak)"),
        TR(L"Çıktı klasörüne yaz", L"Write to output folder"),
        TR(L"Bölüm adlarını değiştir", L"Rename sections")
    };
    for (int i = 0; i < 9; i++)
        g_chk[i] = MakeButton(hwnd, ID_CHK_BEST + i, chkText[i], BK_CHECK);

    const wchar_t *cue[3] = {L"UPX0", L"UPX1", L"UPX2 / .rsrc"};
    for (int i = 0; i < 3; i++) {
        g_hSectEdit[i] = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | ES_LEFT | ES_AUTOHSCROLL,
            0, 0, 10, 10, hwnd, (HMENU) (ID_SECTEDIT + i), hi, NULL);
        SendMessageW(g_hSectEdit[i], EM_SETLIMITTEXT, 8, 0);
        SendMessageW(g_hSectEdit[i], WM_SETFONT, (WPARAM) g_fUi, TRUE);
        SendMessageW(g_hSectEdit[i], EM_SETCUEBANNER, TRUE, (LPARAM) cue[i]);
        SetWindowTheme(g_hSectEdit[i], g_light ? L"Explorer" : L"DarkMode_Explorer", NULL);
        EnableWindow(g_hSectEdit[i], FALSE);
    }

    g_btnTheme = MakeButton(hwnd, ID_BTN_THEME, g_light ? TR(L"Koyu tema", L"Dark theme") : TR(L"Beyaz tema", L"Light theme"), BK_GHOST);
    g_btnLang = MakeButton(hwnd, ID_BTN_LANG, g_en ? L"Türkçe" : L"English", BK_GHOST);
    g_btnOutDir = MakeButton(hwnd, ID_BTN_OUTDIR, TR(L"Klasör seç...", L"Choose folder..."), BK_GHOST);
    EnableWindow(g_btnOutDir, FALSE);

    g_btnPack   = MakeButton(hwnd, ID_BTN_PACK,   TR(L"SIKIŞTIR", L"COMPRESS"), BK_PRIMARY);
    g_btnUnpack = MakeButton(hwnd, ID_BTN_UNPACK, TR(L"Aç", L"Unpack"),       BK_GHOST);
    g_btnTest   = MakeButton(hwnd, ID_BTN_TEST,   L"Test",     BK_GHOST);
    g_btnInfo   = MakeButton(hwnd, ID_BTN_INFO,   TR(L"Bilgi", L"Info"),    BK_GHOST);
    g_btnCancel = MakeButton(hwnd, ID_BTN_CANCEL, TR(L"İptal", L"Cancel"),    BK_DANGER);
    SetBtnEnabled(g_btnCancel, false);

    DragAcceptFiles(hwnd, TRUE);
}

// =========================================================================
//  Ana pencere yordami
// =========================================================================
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        g_hMain = hwnd;
        DarkTitleBar(hwnd);
        CreateUi(hwnd);
        LayoutAll(hwnd);
        return 0;

    case WM_SIZE:
        LayoutAll(hwnd);
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *) lp;
        mm->ptMinTrackSize.x = S(920);
        mm->ptMinTrackSize.y = S(820);
        return 0;
    }

    case WM_DPICHANGED: {
        g_dpi = HIWORD(wp);
        MakeFonts();
        SendMessageW(g_hList, WM_SETFONT, (WPARAM) g_fUi, TRUE);
        SendMessageW(g_hLog,  WM_SETFONT, (WPARAM) g_fMono, TRUE);
        RECT *r = (RECT *) lp;
        SetWindowPos(hwnd, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        LayoutAll(hwnd);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bm = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
        HGDIOBJ ob = SelectObject(mem, bm);
        PaintMain(hwnd, mem);
        BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, ob);
        DeleteObject(bm);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DRAWITEM:
        DrawBtn((LPDRAWITEMSTRUCT) lp);
        return TRUE;

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC) wp;
        SetBkColor(dc, C_BG);
        SetTextColor(dc, C_LOG_TXT);
        return (LRESULT) g_brBg;
    }

    case WM_DROPFILES: {
        HDROP hd = (HDROP) wp;
        UINT n = DragQueryFileW(hd, 0xFFFFFFFF, NULL, 0);
        int cnt = 0;
        for (UINT i = 0; i < n; i++) {
            wchar_t p[MAX_PATH * 2];
            DragQueryFileW(hd, i, p, MAX_PATH * 2);
            if (IsDirectory(p)) cnt += AddFolder(p, true);
            else                cnt += AddOneFile(p, false);
        }
        DragFinish(hd);
        AppendLog(Fmt(TR(L"%d dosya eklendi (sürükle-bırak).", L"%d file(s) added (drag and drop)."), cnt));
        UpdateStatusBar();
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id >= ID_CHK_BEST && id <= ID_CHK_RENAME) {
            HWND h = (HWND) lp;
            if (!h) h = GetDlgItem(hwnd, id);
            SetChecked(h, !IsChecked(h));
            if (id == ID_CHK_BEST && IsChecked(h))  SetChecked(g_chk[4], false);
            if (id == ID_CHK_BRUTE && IsChecked(h)) SetChecked(g_chk[0], false);
            if (id >= ID_CHK_LZMA && id <= ID_CHK_MISA77 && IsChecked(h))   // yontemlerden yalnizca biri
                for (int k = ID_CHK_LZMA; k <= ID_CHK_MISA77; k++)
                    if (k != id) SetChecked(g_chk[k - ID_CHK_BEST], false);
            if (id == ID_CHK_RENAME) {
                bool on = IsChecked(g_chk[8]);
                for (int k = 0; k < 3; k++) EnableWindow(g_hSectEdit[k], on);
                if (on) SetFocus(g_hSectEdit[0]);
            }
            if (id == ID_CHK_OUT) {
                bool on = IsChecked(g_chk[7]);
                SetBtnEnabled(g_btnOutDir, on);
                if (on && g_opt.outDir.empty()) {
                    std::wstring d;
                    if (DlgPickFolder(d, TR(L"Çıktı klasörünü seçin", L"Select output folder"))) {
                        g_opt.outDir = d;
                        SetWindowTextW(g_btnOutDir, d.c_str());
                        InvalidateRect(g_btnOutDir, NULL, FALSE);
                    } else {
                        SetChecked(g_chk[7], false);
                        SetBtnEnabled(g_btnOutDir, false);
                    }
                }
            }
            return 0;
        }
        switch (id) {
        case ID_BTN_ADDFILE: DlgAddFiles();   break;
        case ID_BTN_ADDDIR:  DlgAddFolder();  break;
        case ID_BTN_DEL:     RemoveSelected();break;
        case ID_BTN_CLEAR:   ClearAll();      break;
        case ID_BTN_PACK:    StartJob(JOB_PACK);   break;
        case ID_BTN_UNPACK:  StartJob(JOB_UNPACK); break;
        case ID_BTN_TEST:    StartJob(JOB_TEST);   break;
        case ID_BTN_INFO:    StartJob(JOB_INFO);   break;
        case ID_BTN_CANCEL:  CancelJob();     break;
        case ID_BTN_THEME:   ToggleTheme(hwnd); break;
        case ID_BTN_LANG:    ToggleLanguage(hwnd); break;
        case ID_BTN_OUTDIR: {
            std::wstring d;
            if (DlgPickFolder(d, TR(L"Çıktı klasörünü seçin", L"Select output folder"))) {
                g_opt.outDir = d;
                SetWindowTextW(g_btnOutDir, d.c_str());
                InvalidateRect(g_btnOutDir, NULL, FALSE);
            }
            break;
        }
        }
        return 0;
    }

    case WM_NOTIFY: {
        NMHDR *nh = (NMHDR *) lp;
        if (nh->idFrom == ID_LIST) {
            if (nh->code == NM_CUSTOMDRAW) {
                NMLVCUSTOMDRAW *cd = (NMLVCUSTOMDRAW *) lp;
                switch (cd->nmcd.dwDrawStage) {
                case CDDS_PREPAINT:
                    return CDRF_NOTIFYITEMDRAW;
                case CDDS_ITEMPREPAINT: {
                    int i = (int) cd->nmcd.dwItemSpec;
                    cd->clrTextBk = (i % 2) ? C_ROW_ALT : C_BG;
                    cd->clrText   = C_TEXT;
                    return CDRF_NOTIFYSUBITEMDRAW;
                }
                case CDDS_ITEMPREPAINT | CDDS_SUBITEM: {
                    int i = (int) cd->nmcd.dwItemSpec;
                    int sub = cd->iSubItem;
                    int st = ST_WAIT;
                    EnterCriticalSection(&g_cs);
                    if ((size_t) i < g_items.size()) st = g_items[i].status;
                    LeaveCriticalSection(&g_cs);
                    if (sub == 5) {
                        cd->clrText = st == ST_OK ? C_OK : st == ST_ERR ? C_ERR :
                                      st == ST_WARN ? C_WARN : st == ST_SKIP ? C_WARN :
                                      st == ST_WORK ? C_ACCENT : C_DIM;
                    } else if (sub == 1) {
                        cd->clrText = C_DIM;
                    } else if (sub == 4) {
                        cd->clrText = st == ST_OK ? C_OK : C_DIM;
                    } else if (sub == 3) {
                        cd->clrText = st == ST_OK ? C_TEXT : C_DIM;
                    } else {
                        cd->clrText = C_TEXT;
                    }
                    return CDRF_NEWFONT;
                }
                }
                return CDRF_DODEFAULT;
            }
            if (nh->code == LVN_KEYDOWN) {
                NMLVKEYDOWN *kd = (NMLVKEYDOWN *) lp;
                if (kd->wVKey == VK_DELETE && !InterlockedCompareExchange(&g_running, 0, 0))
                    RemoveSelected();
                if (kd->wVKey == 'A' && GetKeyState(VK_CONTROL) < 0)
                    ListView_SetItemState(g_hList, -1, LVIS_SELECTED, LVIS_SELECTED);
                return 0;
            }
            if (nh->code == NM_DBLCLK) {
                NMITEMACTIVATE *ia = (NMITEMACTIVATE *) lp;
                if (ia->iItem >= 0) {
                    EnterCriticalSection(&g_cs);
                    std::wstring p = (size_t) ia->iItem < g_items.size() ? g_items[ia->iItem].path : L"";
                    LeaveCriticalSection(&g_cs);
                    if (!p.empty()) {
                        std::wstring arg = L"/select,\"" + p + L"\"";
                        ShellExecuteW(hwnd, L"open", L"explorer.exe", arg.c_str(), NULL, SW_SHOWNORMAL);
                    }
                }
                return 0;
            }
        }
        return 0;
    }

    case APPM_ITEM:
        ListRefreshRow((int) wp);
        return 0;

    case APPM_LOG: {
        std::wstring *s = (std::wstring *) lp;
        AppendLog(*s);
        delete s;
        return 0;
    }

    case APPM_PROG:
        g_progVal = (int) wp;
        InvalidateRect(g_hProg, NULL, FALSE);
        UpdateStatusBar();
        return 0;

    case APPM_DONE:
        InterlockedExchange(&g_running, 0);
        SetBusy(false);
        UpdateStatusBar();
        FlashWindow(hwnd, TRUE);
        return 0;

    case WM_CLOSE:
        if (InterlockedCompareExchange(&g_running, 0, 0)) {
            if (MessageBoxW(hwnd, TR(L"İşlem devam ediyor. Yine de kapatılsın mı?", L"A job is still running. Close anyway?"),
                            L"UPX Packer", MB_ICONWARNING | MB_YESNO) != IDYES)
                return 0;
            CancelJob();
        }
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// =========================================================================
//  WinMain
// =========================================================================
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, LPWSTR lpCmdLine, int nShow) {
    InitializeCriticalSection(&g_cs);
    InitializeCriticalSection(&g_csChild);
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    INITCOMMONCONTROLSEX ic = {sizeof(ic), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES |
                                           ICC_BAR_CLASSES | ICC_PROGRESS_CLASS};
    InitCommonControlsEx(&ic);
    SetPalette(LoadThemeSetting());
    g_en = LoadLangSetting();
    g_status = TR(L"Hazır", L"Ready");
    InitDarkMode();

    HDC sdc = GetDC(NULL);
    g_dpi = GetDeviceCaps(sdc, LOGPIXELSX);
    ReleaseDC(NULL, sdc);
    MakeFonts();

    MakeBrushes();

    WNDCLASSEXW wc = {sizeof(wc)};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hi;
    wc.hCursor       = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_brBg;
    wc.lpszClassName = L"UpxGuiMain";
    wc.hIcon         = LoadIconW(hi, MAKEINTRESOURCEW(IDI_APPICON));
    wc.hIconSm       = wc.hIcon;
    RegisterClassExW(&wc);

    WNDCLASSEXW wc2 = {sizeof(wc2)};
    wc2.lpfnWndProc   = SegProc;
    wc2.hInstance     = hi;
    wc2.hCursor       = LoadCursorW(NULL, IDC_HAND);
    wc2.hbrBackground = g_brPanel;
    wc2.lpszClassName = L"UpxSeg";
    RegisterClassExW(&wc2);

    WNDCLASSEXW wc3 = {sizeof(wc3)};
    wc3.lpfnWndProc   = ProgProc;
    wc3.hInstance     = hi;
    wc3.hCursor       = LoadCursorW(NULL, IDC_ARROW);
    wc3.hbrBackground = g_brBg;
    wc3.lpszClassName = L"UpxProg";
    RegisterClassExW(&wc3);

    // pencereyi birincil ekranin calisma alaninda ortala
    RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int ww = (std::min)(S(1060), (int) (wa.right - wa.left));
    int wh = (std::min)(S(840),  (int) (wa.bottom - wa.top));
    int wx = wa.left + ((wa.right - wa.left) - ww) / 2;
    int wy = wa.top  + ((wa.bottom - wa.top) - wh) / 2;
    HWND hwnd = CreateWindowExW(WS_EX_ACCEPTFILES, L"UpxGuiMain", L"UPX Packer",
                                WS_OVERLAPPEDWINDOW,
                                wx, wy, ww, wh,
                                NULL, NULL, hi, NULL);
    if (!hwnd) return 1;
    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    g_upxPath = ExtractUpx();
    if (g_upxPath.empty()) {
        AppendLog(TR(L"HATA: upx.exe bulunamadı. upx.exe dosyasını bu programın yanına koyun.", L"ERROR: upx.exe not found. Place upx.exe next to this program."));
        MessageBoxW(hwnd, TR(L"upx.exe bulunamadı.\n\nupx.exe dosyasını bu programın bulunduğu klasöre kopyalayın.", L"upx.exe not found.\n\nCopy upx.exe into the folder containing this program."),
                    L"UPX Packer", MB_ICONERROR);
    } else {
        std::wstring out;
        if (RunUpx(L"--version", out) == 0) {
            std::vector<std::wstring> ls = SplitLines(out);
            if (!ls.empty()) g_upxVer = Trim(ls[0]);
        }
        AppendLog(TR(L"UPX Packer hazır  •  ", L"UPX Packer ready  •  ") + g_upxVer);
        AppendLog(TR(L"Dosyaları pencereye sürükleyip bırakın ya da 'Dosya Ekle' ile seçin.", L"Drag and drop files onto the window or use 'Add Files'."));
    }

    // komut satirindan gelen dosyalar
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv) {
        int c = 0;
        for (int i = 1; i < argc; i++) {
            if (IsDirectory(argv[i])) c += AddFolder(argv[i], true);
            else                      c += AddOneFile(argv[i], false);
        }
        if (c) AppendLog(Fmt(TR(L"%d dosya komut satırından eklendi.", L"%d file(s) added from the command line."), c));
        LocalFree(argv);
    }
    UpdateStatusBar();
    InvalidateRect(hwnd, NULL, FALSE);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    CoUninitialize();
    return (int) msg.wParam;
}
