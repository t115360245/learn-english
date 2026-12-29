#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <windows.h>
#include <commctrl.h>
#include <sapi.h>
#include <stdio.h>
#include <string.h>
#pragma comment(lib, "sapi.lib")
#include "common.h"
#include "favorite.h"
#include "vocab_bank.h"
#include "quiz_choice.h"
#include "quiz_spell.h"
#include "quiz_stats.h"

/*
 * [組長負責模組] src/main.c
 * 課外延伸技術一：Win32 API / GDI 圖形化視窗介面
 *   - Per-Monitor V2 HiDPI 銳利化縮放（解決高解析度螢幕文字模糊問題）
 *   - 雙緩衝 GDI 繪製 (CreateCompatibleDC/Bitmap) 防縮放閃爍
 *   - 響應式 WM_SIZE 動態排版、支援視窗最大化與 F11 真無邊框全螢幕切換
 *   - BS_OWNERDRAW 自繪圓角按鈕、四選一綠紅回饋與右上角愛心 Icon 按鈕
 * 課外延伸技術二：串接 cJSON 讀取 JSON 題庫，並透過 favorite.h 將右上角愛心收藏獨立存於 favorites.txt
 * 課堂技術應用：switch-case 頁面與事件狀態機、全域結構管理、指標與陣列
 */

/* 預設視窗邏輯尺寸 (96 DPI 基準，啟動時自動依螢幕 DPI 等比縮放) */
#define BASE_WIN_WIDTH        1000
#define BASE_WIN_HEIGHT       680
#define MIN_WIN_WIDTH         860
#define MIN_WIN_HEIGHT        580
#define ROUND_TOTAL_QUESTIONS 10

/* 配色常數 (清爽現代化學習介面配色) */
#define CLR_BG_MAIN      RGB(244, 247, 251)
#define CLR_CARD_BG      RGB(255, 255, 255)
#define CLR_SUBCARD_BG   RGB(248, 250, 252)
#define CLR_CARD_BORDER  RGB(218, 226, 236)
#define CLR_HEADER_BG    RGB(30, 58, 138)
#define CLR_PRIMARY      RGB(37, 99, 235)
#define CLR_PRIMARY_DARK RGB(29, 78, 216)
#define CLR_TEXT_MAIN    RGB(30, 41, 59)
#define CLR_TEXT_MUTED   RGB(100, 116, 139)
#define CLR_HEART_RED    RGB(225, 29, 72)
#define CLR_HEART_BG     RGB(255, 241, 242)
#define CLR_HEART_BORDER RGB(251, 182, 206)
#define CLR_SUCCESS      RGB(22, 163, 74)
#define CLR_SUCCESS_BG   RGB(220, 252, 231)
#define CLR_ERROR        RGB(220, 38, 38)
#define CLR_ERROR_BG     RGB(254, 226, 226)
#define CLR_AMBER        RGB(217, 119, 6)
#define CLR_AMBER_BG     RGB(254, 243, 199)

/* 控制項 ID 定義 */
enum {
    ID_NAV_VOCAB = 1001,
    ID_NAV_ENG_CHT,
    ID_NAV_CHT_ENG,
    ID_NAV_SPELLING,
    ID_NAV_FAVORITES,
    ID_STATUS_BAR,

    /* 功能 1：單字庫瀏覽控制項 */
    ID_VOCAB_SEARCH_LBL = 2001,
    ID_VOCAB_SEARCH,
    ID_VOCAB_CLEAR,
    ID_VOCAB_SORT,
    ID_VOCAB_COUNT,
    ID_VOCAB_LIST,
    ID_VOCAB_HEART,
    ID_VOCAB_SPEAK,

    /* 功能 2、3、4、5：測驗共用、選擇題與拼字控制項 */
    ID_QUIZ_ONLY_FAV = 3001,
    ID_QUIZ_ONLY_WRONG,
    ID_STATS_RESET,
    ID_STATS_WRONG,
    ID_QUIZ_HEART,
    ID_QUIZ_NEXT,
    ID_CHOICE_SPEAK,
    ID_CHOICE_OPT_0,
    ID_CHOICE_OPT_1,
    ID_CHOICE_OPT_2,
    ID_CHOICE_OPT_3,

    /* 功能 4：看中文拼英文控制項 */
    ID_SPELL_INPUT = 4001,
    ID_SPELL_HINT,
    ID_SPELL_SUBMIT,
    ID_SPELL_SPEAK,

    /* 回合結算成績頁控制項 */
    ID_ROUND_RESTART = 5001,
    ID_ROUND_TO_VOCAB,

    /* 錯題回顧清單頁控制項 */
    ID_WRONG_BACK = 6001,
    ID_WRONG_COUNT,
    ID_WRONG_LIST,
    ID_WRONG_SPEAK,
    ID_WRONG_HEART
};

/* 應用程式頁面列舉 */
typedef enum {
    PAGE_VOCAB = 0,          /* 功能 1：直接看單字庫 (全部 / 不太會的單字) */
    PAGE_CHOICE_ENG_CHT = 1, /* 功能 2：英文選中文 */
    PAGE_CHOICE_CHT_ENG = 2, /* 功能 3：中文選英文 */
    PAGE_SPELLING       = 3, /* 功能 4：中文拼出英文 */
    PAGE_WRONG_REVIEW   = 4  /* 錯題回顧可捲動清單頁 */
} AppPage;

/* 全域核心狀態 */
static VocabList      g_vocab;
static QuizStats      g_stats;
static AppPage        g_current_page         = PAGE_VOCAB;
static int            g_vocab_only_favorites = 0;
static VocabSortMode  g_vocab_sort_mode      = SORT_BY_ID;
static int            g_vocab_indices[MAX_WORDS];
static int            g_vocab_visible_count  = 0;
static int            g_vocab_selected_word  = -1;

/* 測驗共用與選擇題狀態 */
static char           g_stats_path[260]      = "data/stats.txt";
static int            g_quiz_only_favorites  = 0;
static int            g_quiz_only_wrong      = 0; /* 1 代表「只考錯過的」題池模式 */
static int            g_round_index          = 0; /* 目前第幾題 (1 ~ ROUND_TOTAL_QUESTIONS) */
static int            g_round_answered       = 0; /* 本回合已作答題數 (0 ~ 10，供進度條計算) */
static int            g_round_correct        = 0; /* 本回合答對題數 */
static int            g_round_wrong          = 0; /* 本回合答錯題數 */
static int            g_round_finished       = 0; /* 1 代表已答完 10 題並顯示成績結算頁 */
static int            g_round_wrong_indices[ROUND_TOTAL_QUESTIONS];
static int            g_round_wrong_count    = 0;
static ChoiceQuestion g_choice_q;
static int            g_choice_has_q         = 0;
static int            g_choice_answered      = 0;
static int            g_choice_selected      = -1;
static int            g_choice_last_correct  = 0;
static int            g_choice_last_word_idx = -1;

/* 功能 4：拼字測驗狀態 */
static SpellQuestion  g_spell_q;
static int            g_spell_has_q          = 0;
static int            g_spell_answered       = 0;
static int            g_spell_last_correct   = 0;
static int            g_spell_last_word_idx  = -1;
static WNDPROC        g_origSpellEditProc    = NULL;

/* 錯題回顧頁狀態 */
static AppPage        g_wrong_return_page    = PAGE_CHOICE_ENG_CHT;
static int            g_wrong_selected_word  = -1;

/* HiDPI 與全螢幕狀態 */
static UINT            g_dpi           = 96;
static int             g_is_fullscreen = 0;
static WINDOWPLACEMENT g_wp_prev       = { sizeof(WINDOWPLACEMENT) };

/* 動態計算之繪製區塊矩形 (於 LayoutControls 中更新，確保全螢幕與縮放皆對齊) */
static RECT g_rcHeader      = { 0 };
static RECT g_rcMainCard    = { 0 };
static RECT g_rcVocabDetail = { 0 };
static RECT g_rcProgressRow = { 0 };
static RECT g_rcProgressBar = { 0 };
static RECT g_rcPromptBox   = { 0 };
static RECT g_rcFeedback    = { 0 };
static RECT g_rcExample     = { 0 };
static int  g_quiz_title_x  = 0;
static int  g_quiz_title_y  = 0;

/* GDI 字型與畫刷資源 */
static HFONT  g_fontHeader = NULL;
static HFONT  g_fontTitle  = NULL;
static HFONT  g_fontSub    = NULL;
static HFONT  g_fontNormal = NULL;
static HFONT  g_fontSmall  = NULL;
static HFONT  g_fontHeart  = NULL;
static HFONT  g_fontMono   = NULL;
static HBRUSH g_brushBg    = NULL;
static HBRUSH g_brushCard  = NULL;
static HBRUSH g_brushHdr   = NULL;

/* 導覽列與狀態列控制項 */
static HWND g_hNavVocab      = NULL;
static HWND g_hNavEngCht     = NULL;
static HWND g_hNavChtEng     = NULL;
static HWND g_hNavSpell      = NULL;
static HWND g_hNavFav        = NULL;
static HWND g_hStatus        = NULL;

/* 功能 1：單字庫頁控制項 */
static HWND g_hVocabSearchLbl = NULL;
static HWND g_hVocabSearch    = NULL;
static HWND g_hVocabClear     = NULL;
static HWND g_hVocabSort      = NULL;
static HWND g_hVocabCount     = NULL;
static HWND g_hVocabList      = NULL;
static HWND g_hVocabHeart     = NULL;
static HWND g_hVocabSpeak     = NULL;

/* 功能 2、3、4、5：測驗頁控制項 */
static HWND g_hQuizOnlyFav              = NULL;
static HWND g_hQuizOnlyWrong            = NULL;
static HWND g_hStatsReset               = NULL;
static HWND g_hStatsWrong               = NULL;
static HWND g_hQuizHeart                = NULL;
static HWND g_hQuizNext                 = NULL;
static HWND g_hChoiceSpeak              = NULL;
static HWND g_hChoiceOpts[CHOICE_COUNT] = { NULL, NULL, NULL, NULL };
static HWND g_hSpellInput               = NULL;
static HWND g_hSpellHint                = NULL;
static HWND g_hSpellSubmit              = NULL;
static HWND g_hSpellSpeak               = NULL;
static HWND g_hRoundRestart             = NULL;
static HWND g_hRoundToVocab             = NULL;
static HWND g_hWrongBack                = NULL;
static HWND g_hWrongCount               = NULL;
static HWND g_hWrongList                = NULL;
static HWND g_hWrongSpeak               = NULL;
static HWND g_hWrongHeart               = NULL;
static ISpVoice* g_pTtsVoice            = NULL;

/* 自繪按鈕滑鼠移入 (Hover) 狀態追蹤 */
static HWND    g_hHoveredBtn            = NULL;
static WNDPROC g_origButtonProc         = NULL;

/* 依據題庫路徑組出同資料夾下的其他檔名路徑 (例如 data/toeic_words.json -> data/stats.txt) */
static void BuildSiblingFilePath(const char* ref_path, const char* filename, char* out_buf, size_t out_size) {
    const char* last_fwd;
    const char* last_bwd;
    const char* last_sep;
    size_t dir_len = 0;

    if (!out_buf || out_size == 0) return;
    out_buf[0] = '\0';
    if (!filename) return;

    if (ref_path && ref_path[0] != '\0') {
        last_fwd = strrchr(ref_path, '/');
        last_bwd = strrchr(ref_path, '\\');
        last_sep = last_fwd;
        if (last_bwd && (!last_sep || last_bwd > last_sep)) {
            last_sep = last_bwd;
        }
        if (last_sep) {
            dir_len = (size_t)(last_sep - ref_path + 1);
        }
    }
    snprintf(out_buf, out_size, "%.*s%s", (int)dir_len, (ref_path ? ref_path : ""), filename);
}

/* 依目前螢幕 DPI 等比換算實體像素 (96 DPI 為基準) */
static int S(int px) {
    return MulDiv(px, (int)g_dpi, 96);
}

/* 啟用 Per-Monitor V2 HiDPI 感知，避免高解析度筆電螢幕顯示模糊 */
static void EnableHiDpiAwareness(void) {
    HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
    if (hUser32) {
        typedef BOOL (WINAPI *PFN_SetProcessDpiAwarenessContext)(HANDLE);
        PFN_SetProcessDpiAwarenessContext fnSetCtx =
            (PFN_SetProcessDpiAwarenessContext)(void*)GetProcAddress(hUser32, "SetProcessDpiAwarenessContext");
        if (fnSetCtx && fnSetCtx((HANDLE)(LONG_PTR)-4)) { /* DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 */
            return;
        }
    }
    SetProcessDPIAware();
}

/* 取得指定視窗所在螢幕之目前 DPI */
static UINT QueryWindowDpi(HWND hwnd) {
    HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
    if (hUser32 && hwnd) {
        typedef UINT (WINAPI *PFN_GetDpiForWindow)(HWND);
        PFN_GetDpiForWindow fnGetDpi =
            (PFN_GetDpiForWindow)(void*)GetProcAddress(hUser32, "GetDpiForWindow");
        if (fnGetDpi) {
            UINT d = fnGetDpi(hwnd);
            if (d >= 96) return d;
        }
    }
    {
        HDC hdc = GetDC(hwnd);
        UINT d = 96;
        if (hdc) {
            d = (UINT)GetDeviceCaps(hdc, LOGPIXELSY);
            ReleaseDC(hwnd, hdc);
        }
        return (d >= 96) ? d : 96;
    }
}

/* UTF-8 char* 轉 Win32 Unicode wchar_t* */
static void Utf8ToWide(const char* utf8, wchar_t* wide, int max_chars) {
    if (!wide || max_chars <= 0) return;
    wide[0] = L'\0';
    if (!utf8 || utf8[0] == '\0') return;
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, wide, max_chars);
    wide[max_chars - 1] = L'\0';
}

/* Win32 Unicode wchar_t* 轉 UTF-8 char* */
static void WideToUtf8(const wchar_t* wide, char* utf8, int max_bytes) {
    if (!utf8 || max_bytes <= 0) return;
    utf8[0] = '\0';
    if (!wide || wide[0] == L'\0') return;
    WideCharToMultiByte(CP_UTF8, 0, wide, -1, utf8, max_bytes, NULL, NULL);
    utf8[max_bytes - 1] = '\0';
}

static void DestroyFonts(void) {
    if (g_fontHeader) { DeleteObject(g_fontHeader); g_fontHeader = NULL; }
    if (g_fontTitle)  { DeleteObject(g_fontTitle);  g_fontTitle  = NULL; }
    if (g_fontSub)    { DeleteObject(g_fontSub);    g_fontSub    = NULL; }
    if (g_fontNormal) { DeleteObject(g_fontNormal); g_fontNormal = NULL; }
    if (g_fontSmall)  { DeleteObject(g_fontSmall);  g_fontSmall  = NULL; }
    if (g_fontHeart)  { DeleteObject(g_fontHeart);  g_fontHeart  = NULL; }
    if (g_fontMono)   { DeleteObject(g_fontMono);   g_fontMono   = NULL; }
}

/* 依目前 DPI 重建 ClearType 銳利字型 */
static void CreateScaledFonts(void) {
    DestroyFonts();
    g_fontHeader = CreateFontW(-S(20), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_fontTitle = CreateFontW(-S(28), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_fontSub = CreateFontW(-S(18), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_fontNormal = CreateFontW(-S(15), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_fontSmall = CreateFontW(-S(13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_fontHeart = CreateFontW(-S(22), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_fontMono = CreateFontW(-S(22), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        FIXED_PITCH | FF_MODERN, L"Consolas");
}

static void ApplyFontsToControls(void) {
    if (g_hVocabSearchLbl) SendMessageW(g_hVocabSearchLbl, WM_SETFONT, (WPARAM)g_fontSmall,  TRUE);
    if (g_hVocabSearch)    SendMessageW(g_hVocabSearch,    WM_SETFONT, (WPARAM)g_fontNormal, TRUE);
    if (g_hVocabCount)     SendMessageW(g_hVocabCount,     WM_SETFONT, (WPARAM)g_fontSmall,  TRUE);
    if (g_hVocabList)      SendMessageW(g_hVocabList,      WM_SETFONT, (WPARAM)g_fontNormal, TRUE);
    if (g_hSpellInput)     SendMessageW(g_hSpellInput,     WM_SETFONT, (WPARAM)g_fontSub,    TRUE);
    if (g_hWrongCount)     SendMessageW(g_hWrongCount,     WM_SETFONT, (WPARAM)g_fontSmall,  TRUE);
    if (g_hWrongList)      SendMessageW(g_hWrongList,      WM_SETFONT, (WPARAM)g_fontNormal, TRUE);
    if (g_hStatus)         SendMessageW(g_hStatus,         WM_SETFONT, (WPARAM)g_fontSmall,  TRUE);
}

static void InitGdiResources(void) {
    CreateScaledFonts();
    g_brushBg   = CreateSolidBrush(CLR_BG_MAIN);
    g_brushCard = CreateSolidBrush(CLR_CARD_BG);
    g_brushHdr  = CreateSolidBrush(CLR_HEADER_BG);
}

static void CleanupGdiResources(void) {
    DestroyFonts();
    if (g_brushBg)   DeleteObject(g_brushBg);
    if (g_brushCard) DeleteObject(g_brushCard);
    if (g_brushHdr)  DeleteObject(g_brushHdr);
}

/* 釋放 Windows SAPI 語音物件資源 */
static void CleanupTtsVoice(void) {
    if (g_pTtsVoice) {
        g_pTtsVoice->lpVtbl->Release(g_pTtsVoice);
        g_pTtsVoice = NULL;
    }
}

/* 使用 Windows 內建 SAPI 非同步朗讀英文單字發音（不阻塞視窗操作、離線可用） */
static void SpeakEnglishWord(const char* word_utf8) {
    wchar_t word_w[MAX_ENG_LEN];
    wchar_t xml_buf[MAX_ENG_LEN * 6 + 64];
    size_t src_i = 0;
    size_t dst_i = 0;
    const wchar_t* prefix = L"<lang langid=\"409\">";
    const wchar_t* suffix = L"</lang>";
    size_t max_dst = (sizeof(xml_buf) / sizeof(xml_buf[0])) - 16;

    if (!word_utf8 || word_utf8[0] == '\0') {
        return;
    }

    if (!g_pTtsVoice) {
        HRESULT hr = CoCreateInstance(
            &CLSID_SpVoice,
            NULL,
            CLSCTX_ALL,
            &IID_ISpVoice,
            (void**)&g_pTtsVoice
        );
        if (FAILED(hr) || !g_pTtsVoice) {
            g_pTtsVoice = NULL;
            return;
        }
    }

    Utf8ToWide(word_utf8, word_w, MAX_ENG_LEN);

    /* 包裝 SAPI XML 英文語系標籤並跳脫特殊字元 */
    wcscpy(xml_buf, prefix);
    dst_i = wcslen(xml_buf);
    for (src_i = 0; word_w[src_i] != L'\0' && dst_i + 8 < max_dst; ++src_i) {
        wchar_t c = word_w[src_i];
        if (c == L'&') {
            wcscpy(xml_buf + dst_i, L"&amp;");
            dst_i += 5;
        } else if (c == L'<') {
            wcscpy(xml_buf + dst_i, L"&lt;");
            dst_i += 4;
        } else if (c == L'>') {
            wcscpy(xml_buf + dst_i, L"&gt;");
            dst_i += 4;
        } else if (c == L'"') {
            wcscpy(xml_buf + dst_i, L"&quot;");
            dst_i += 6;
        } else if (c == L'\'') {
            wcscpy(xml_buf + dst_i, L"&apos;");
            dst_i += 6;
        } else {
            xml_buf[dst_i++] = c;
        }
    }
    wcscpy(xml_buf + dst_i, suffix);

    g_pTtsVoice->lpVtbl->Speak(
        g_pTtsVoice,
        xml_buf,
        SPF_ASYNC | SPF_PURGEBEFORESPEAK | SPF_IS_XML,
        NULL
    );
}

/* 切換真無邊框全螢幕 (F11 / 右上角按鈕) 與一般可縮放視窗 */
static void ToggleFullscreen(HWND hwnd) {
    DWORD dwStyle = (DWORD)GetWindowLongPtrW(hwnd, GWL_STYLE);
    if (!g_is_fullscreen) {
        MONITORINFO mi = { sizeof(MONITORINFO) };
        if (GetWindowPlacement(hwnd, &g_wp_prev) &&
            GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            g_is_fullscreen = 1;
            SetWindowLongPtrW(hwnd, GWL_STYLE, (LONG_PTR)(dwStyle & ~WS_OVERLAPPEDWINDOW));
            SetWindowPos(hwnd, HWND_TOP,
                mi.rcMonitor.left, mi.rcMonitor.top,
                mi.rcMonitor.right - mi.rcMonitor.left,
                mi.rcMonitor.bottom - mi.rcMonitor.top,
                SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    } else {
        g_is_fullscreen = 0;
        SetWindowLongPtrW(hwnd, GWL_STYLE, (LONG_PTR)(dwStyle | WS_OVERLAPPEDWINDOW));
        SetWindowPlacement(hwnd, &g_wp_prev);
        SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
}

/* 響應式重新排版所有控制項與卡片座標 (支援任意視窗縮放、最大化與全螢幕) */
static void LayoutControls(HWND hwnd) {
    RECT rc;
    int W, H;
    int pad, gap, hdrH, navY, navH, statusH;
    int innerW, navW, navFavW, x;
    int cardL, cardT, cardR, cardB, cardW, cardH;

    if (!hwnd || !g_hNavVocab) return;
    GetClientRect(hwnd, &rc);
    W = rc.right - rc.left;
    H = rc.bottom - rc.top;
    if (W < S(400) || H < S(300)) return;

    pad     = S(24);
    gap     = S(12);
    hdrH    = S(56);
    navY    = hdrH + S(14);
    navH    = S(40);
    statusH = S(32);

    g_rcHeader.left   = 0;
    g_rcHeader.top    = 0;
    g_rcHeader.right  = W;
    g_rcHeader.bottom = hdrH;

    /* 頂部 5 顆導覽分頁按鈕 (隨寬度自動等比延伸) */
    innerW  = W - 2 * pad;
    navFavW = (innerW - 4 * gap) * 24 / 100;
    if (navFavW < S(200)) navFavW = S(200);
    navW    = (innerW - 4 * gap - navFavW) / 4;
    x       = pad;

    MoveWindow(g_hNavVocab,  x, navY, navW, navH, TRUE); x += navW + gap;
    MoveWindow(g_hNavEngCht, x, navY, navW, navH, TRUE); x += navW + gap;
    MoveWindow(g_hNavChtEng, x, navY, navW, navH, TRUE); x += navW + gap;
    MoveWindow(g_hNavSpell,  x, navY, navW, navH, TRUE); x += navW + gap;
    MoveWindow(g_hNavFav,    x, navY, W - pad - x, navH, TRUE);

    /* 中央主卡片區域 */
    cardL = pad;
    cardT = navY + navH + S(14);
    cardR = W - pad;
    cardB = H - statusH - S(10);
    cardW = cardR - cardL;
    cardH = cardB - cardT;

    g_rcMainCard.left   = cardL;
    g_rcMainCard.top    = cardT;
    g_rcMainCard.right  = cardR;
    g_rcMainCard.bottom = cardB;

    /* === 功能 1：單字庫瀏覽響應式佈局 === */
    {
        int inPad   = S(20);
        int tbY     = cardT + S(16);
        int tbH     = S(32);
        int lblW    = S(80);
        int clrW    = S(62);
        int sortW   = S(156);
        int srchW   = (cardW - 2 * inPad) * 28 / 100;
        int curX    = cardL + inPad;
        int bodyY   = tbY + tbH + S(14);
        int bodyH   = cardB - inPad - bodyY;
        int bodyW   = cardW - 2 * inPad;
        int splitG  = S(18);
        int listW   = (bodyW - splitG) * 52 / 100;
        int detailX = cardL + inPad + listW + splitG;
        int detailW = cardR - inPad - detailX;

        if (srchW < S(180)) srchW = S(180);
        if (srchW > S(340)) srchW = S(340);

        MoveWindow(g_hVocabSearchLbl, curX, tbY, lblW, tbH, TRUE); curX += lblW + S(4);
        MoveWindow(g_hVocabSearch,    curX, tbY, srchW, tbH, TRUE); curX += srchW + S(8);
        MoveWindow(g_hVocabClear,     curX, tbY, clrW, tbH, TRUE); curX += clrW + S(10);
        MoveWindow(g_hVocabSort,      curX, tbY, sortW, tbH, TRUE); curX += sortW + S(12);
        MoveWindow(g_hVocabCount,     curX, tbY, (cardR - inPad) - curX, tbH, TRUE);

        MoveWindow(g_hVocabList, cardL + inPad, bodyY, listW, bodyH, TRUE);

        g_rcVocabDetail.left   = detailX;
        g_rcVocabDetail.top    = bodyY;
        g_rcVocabDetail.right  = detailX + detailW;
        g_rcVocabDetail.bottom = bodyY + bodyH;

        MoveWindow(g_hVocabHeart,
            g_rcVocabDetail.right - S(62),
            g_rcVocabDetail.top + S(14),
            S(48), S(42), TRUE);

        /* 單字詳情卡片右上角：發音按鈕放在愛心按鈕左側 */
        if (g_hVocabSpeak) {
            int speakW = S(88);
            MoveWindow(g_hVocabSpeak,
                g_rcVocabDetail.right - S(62) - S(8) - speakW,
                g_rcVocabDetail.top + S(14),
                speakW, S(42), TRUE);
        }

        /* === 錯題回顧清單頁響應式佈局 (共用左右雙欄比例與詳情卡片座標) === */
        if (g_hWrongList) {
            int backW  = S(132);
            int speakW = S(88);
            MoveWindow(g_hWrongBack,  cardL + inPad, tbY, backW, tbH, TRUE);
            MoveWindow(g_hWrongCount, cardL + inPad + backW + S(14), tbY,
                (cardR - inPad) - (cardL + inPad + backW + S(14)), tbH, TRUE);
            MoveWindow(g_hWrongList,  cardL + inPad, bodyY, listW, bodyH, TRUE);
            MoveWindow(g_hWrongHeart,
                g_rcVocabDetail.right - S(62),
                g_rcVocabDetail.top + S(14),
                S(48), S(42), TRUE);
            MoveWindow(g_hWrongSpeak,
                g_rcVocabDetail.right - S(62) - S(8) - speakW,
                g_rcVocabDetail.top + S(14),
                speakW, S(42), TRUE);
        }
    }

    /* === 功能 2、3、4、5：測驗頁響應式佈局 === */
    {
        int inPad   = S(24);
        int tbY     = cardT + S(14);
        int tbH     = S(36);
        int heartW  = S(146);
        int heartH  = S(38);
        int favBtnW = S(136);
        int wrgBtnW = S(132);
        int statW   = S(84);
        int tbX     = cardL + inPad + S(112);
        int cInnerW = cardW - 2 * inPad;
        int progY   = tbY + tbH + S(10);
        int progH   = S(22);
        int promptY = progY + progH + S(10);
        int promptH = cardH * 22 / 100;
        int nextW   = S(176);
        int nextH   = S(46);
        int optTop, optH, optGapX, optGapY, optW, i;
        int spellY, spellH, hintW, subW, inputW;

        if (promptH < S(90))  promptH = S(90);
        if (promptH > S(156)) promptH = S(156);

        g_quiz_title_x = cardL + inPad;
        g_quiz_title_y = tbY + S(6);

        MoveWindow(g_hQuizOnlyFav,   tbX, tbY, favBtnW, tbH, TRUE); tbX += favBtnW + S(6);
        MoveWindow(g_hQuizOnlyWrong, tbX, tbY, wrgBtnW, tbH, TRUE); tbX += wrgBtnW + S(8);
        MoveWindow(g_hStatsWrong,    tbX, tbY, statW,   tbH, TRUE); tbX += statW + S(6);
        MoveWindow(g_hStatsReset,    tbX, tbY, statW,   tbH, TRUE);
        MoveWindow(g_hQuizHeart,     cardR - inPad - heartW, tbY - S(1), heartW, heartH, TRUE);

        /* 回合進度列與進度條座標 */
        g_rcProgressRow.left   = cardL + inPad;
        g_rcProgressRow.top    = progY;
        g_rcProgressRow.right  = cardR - inPad;
        g_rcProgressRow.bottom = progY + progH;

        g_rcProgressBar.left   = g_rcProgressRow.left + S(146);
        g_rcProgressBar.top    = progY + S(5);
        g_rcProgressBar.right  = g_rcProgressRow.right - S(72);
        g_rcProgressBar.bottom = progY + progH - S(5);

        g_rcPromptBox.left   = cardL + inPad;
        g_rcPromptBox.top    = promptY;
        g_rcPromptBox.right  = cardR - inPad;
        g_rcPromptBox.bottom = promptY + promptH;

        /* 成績結算頁底部兩顆置中按鈕 */
        if (g_hRoundRestart && g_hRoundToVocab) {
            int btnW = S(176);
            int btnH = S(44);
            int btnG = S(18);
            int totalW = btnW * 2 + btnG;
            int startX = cardL + (cardW - totalW) / 2;
            int btnY   = cardB - inPad - btnH;
            MoveWindow(g_hRoundRestart, startX, btnY, btnW, btnH, TRUE);
            MoveWindow(g_hRoundToVocab, startX + btnW + btnG, btnY, btnW, btnH, TRUE);
        }

        /* 功能 2 & 3：題目框右側的英文發音按鈕 */
        if (g_hChoiceSpeak) {
            int speakW = S(104);
            int speakH = S(36);
            int speakX = g_rcPromptBox.right - S(20) - speakW;
            int speakY = g_rcPromptBox.top + ((g_rcPromptBox.bottom - g_rcPromptBox.top) - speakH) / 2;
            MoveWindow(g_hChoiceSpeak, speakX, speakY, speakW, speakH, TRUE);
        }

        /* 功能 2 & 3：2x2 四選一按鈕 */
        optTop  = g_rcPromptBox.bottom + S(18);
        optGapX = S(18);
        optGapY = S(14);
        optW    = (cInnerW - optGapX) / 2;
        optH    = (cardB - optTop - S(130)) / 2;
        if (optH < S(54)) optH = S(54);
        if (optH > S(84)) optH = S(84);

        for (i = 0; i < CHOICE_COUNT; ++i) {
            int col = i % 2;
            int row = i / 2;
            MoveWindow(g_hChoiceOpts[i],
                cardL + inPad + col * (optW + optGapX),
                optTop + row * (optH + optGapY),
                optW, optH, TRUE);
        }

        /* 功能 4：拼字輸入列 */
        spellY = g_rcPromptBox.bottom + S(22);
        spellH = S(46);
        hintW  = S(146);
        subW   = S(146);
        inputW = cInnerW - hintW - subW - S(28);
        if (inputW < S(220)) inputW = S(220);

        MoveWindow(g_hSpellInput,  cardL + inPad, spellY, inputW, spellH, TRUE);
        MoveWindow(g_hSpellHint,   cardL + inPad + inputW + S(14), spellY, hintW, spellH, TRUE);
        MoveWindow(g_hSpellSubmit, cardL + inPad + inputW + S(14) + hintW + S(14), spellY, subW, spellH, TRUE);

        /* 功能 4：題目框內中文旁的英文發音按鈕 */
        if (g_hSpellSpeak) {
            int midY   = (g_rcPromptBox.top + g_rcPromptBox.bottom) / 2;
            int speakW = S(104);
            int speakH = S(36);
            int speakX = g_rcPromptBox.right - S(20) - speakW;
            int speakY = g_rcPromptBox.top + ((midY + S(2) - g_rcPromptBox.top) - speakH) / 2;
            if (speakY < g_rcPromptBox.top + S(8)) speakY = g_rcPromptBox.top + S(8);
            MoveWindow(g_hSpellSpeak, speakX, speakY, speakW, speakH, TRUE);
        }

        /* 右下角下一題按鈕 */
        MoveWindow(g_hQuizNext,
            cardR - inPad - nextW,
            cardB - inPad - nextH,
            nextW, nextH, TRUE);

        /* 底部作答回饋與例句繪製區域 */
        {
            int fbTop = (g_current_page == PAGE_SPELLING)
                ? (spellY + spellH + S(20))
                : (optTop + 2 * optH + optGapY + S(16));
            g_rcFeedback.left   = cardL + inPad;
            g_rcFeedback.top    = fbTop;
            g_rcFeedback.right  = cardR - inPad - nextW - S(18);
            g_rcFeedback.bottom = fbTop + S(36);

            g_rcExample.left   = cardL + inPad;
            g_rcExample.top    = g_rcFeedback.bottom + S(4);
            g_rcExample.right  = cardR - inPad - nextW - S(18);
            g_rcExample.bottom = cardB - S(14);
        }
    }

    /* 底部狀態列 */
    MoveWindow(g_hStatus, 0, H - statusH, W, statusH, TRUE);
}

/* 取得目前測驗頁面所對應的單字索引 (功能 2、3、4 共用右上角愛心 Icon) */
static int GetCurrentQuizWordIndex(void) {
    switch (g_current_page) {
    case PAGE_CHOICE_ENG_CHT:
    case PAGE_CHOICE_CHT_ENG:
        return g_choice_has_q ? g_choice_q.target_word_index : -1;
    case PAGE_SPELLING:
        return g_spell_has_q ? g_spell_q.target_word_index : -1;
    default:
        return -1;
    }
}

/* 更新「不太會的單字」導覽按鈕上的即時數量與底部狀態列 */
static void UpdateHeaderAndStatus(void) {
    wchar_t fav_label[64];
    wchar_t status_text[256];
    int fav_count = Favorite_Count(&g_vocab);

    swprintf(fav_label, 64, L"\x2665 不太會的單字 (%d)", fav_count);
    if (g_hNavFav) {
        SetWindowTextW(g_hNavFav, fav_label);
        InvalidateRect(g_hNavFav, NULL, TRUE);
    }

    if (g_hStatus) {
        if (g_current_page == PAGE_VOCAB) {
            swprintf(status_text, 256,
                L"  題庫總單字：%d 字   |   \x2665 不太會的單字：%d 字   |   提示：可搜尋中英文關鍵字或 CEFR 等級 (A1~C2)",
                g_vocab.count, fav_count);
        } else {
            char summary_utf8[200];
            wchar_t summary_wide[200];
            QuizStats_FormatSummary(&g_stats, summary_utf8, sizeof(summary_utf8));
            Utf8ToWide(summary_utf8, summary_wide, 200);
            swprintf(status_text, 256, L"  %s   |   \x2665 不太會的單字：%d 字",
                summary_wide, fav_count);
        }
        SetWindowTextW(g_hStatus, status_text);
    }
}

/* 重置本回合 10 題測驗狀態 */
static void ResetRoundState(void) {
    g_round_index       = 1;
    g_round_answered    = 0;
    g_round_correct     = 0;
    g_round_wrong       = 0;
    g_round_finished    = 0;
    g_round_wrong_count = 0;
}

/* 記錄本回合單題作答結果，並在第 10 題答完時把按鈕改為「查看本回合成績」 */
static void RecordRoundResult(int word_index, int is_correct) {
    int i, exists = 0;
    if (g_round_answered < ROUND_TOTAL_QUESTIONS) {
        g_round_answered++;
    }
    if (is_correct) {
        g_round_correct++;
    } else {
        g_round_wrong++;
        for (i = 0; i < g_round_wrong_count; ++i) {
            if (g_round_wrong_indices[i] == word_index) {
                exists = 1;
                break;
            }
        }
        if (!exists && g_round_wrong_count < ROUND_TOTAL_QUESTIONS) {
            g_round_wrong_indices[g_round_wrong_count++] = word_index;
        }
    }

    if (g_hQuizNext) {
        SetWindowTextW(g_hQuizNext,
            (g_round_answered >= ROUND_TOTAL_QUESTIONS)
                ? L"查看本回合成績 \x2192"
                : L"下一題  \x2192");
        InvalidateRect(g_hQuizNext, NULL, TRUE);
    }
}

/* 進入本回合 10 題結束後的成績結算頁 */
static void EnterRoundSummaryPage(HWND hwnd) {
    int i;
    g_round_finished = 1;
    g_hHoveredBtn    = NULL;

    ShowWindow(g_hQuizHeart,   SW_HIDE);
    ShowWindow(g_hQuizNext,    SW_HIDE);
    ShowWindow(g_hChoiceSpeak, SW_HIDE);
    for (i = 0; i < CHOICE_COUNT; ++i) {
        ShowWindow(g_hChoiceOpts[i], SW_HIDE);
    }
    ShowWindow(g_hSpellInput,  SW_HIDE);
    ShowWindow(g_hSpellHint,   SW_HIDE);
    ShowWindow(g_hSpellSubmit, SW_HIDE);
    ShowWindow(g_hSpellSpeak,  SW_HIDE);

    ShowWindow(g_hRoundRestart, SW_SHOW);
    ShowWindow(g_hRoundToVocab, SW_SHOW);
    InvalidateRect(g_hRoundRestart, NULL, TRUE);
    InvalidateRect(g_hRoundToVocab, NULL, TRUE);
    UpdateHeaderAndStatus();
    InvalidateRect(hwnd, NULL, FALSE);
}

/* 判斷選擇題目前是否允許發音：英選中隨時可聽；中選英需作答後才能聽，避免洩漏答案 */
static int CanSpeakCurrentChoice(void) {
    if (!g_choice_has_q) return 0;
    if (g_current_page == PAGE_CHOICE_ENG_CHT) return 1;
    if (g_current_page == PAGE_CHOICE_CHT_ENG) return g_choice_answered ? 1 : 0;
    return 0;
}

/* 依目前題型與作答狀態更新選擇題發音按鈕的啟用狀態與文字 */
static void UpdateChoiceSpeakButton(void) {
    int can_speak;
    if (!g_hChoiceSpeak) return;
    if (!g_choice_has_q ||
        (g_current_page != PAGE_CHOICE_ENG_CHT && g_current_page != PAGE_CHOICE_CHT_ENG)) {
        ShowWindow(g_hChoiceSpeak, SW_HIDE);
        return;
    }

    can_speak = CanSpeakCurrentChoice();
    SetWindowTextW(g_hChoiceSpeak, can_speak ? L"\xD83D\xDD0A 發音" : L"作答後發音");
    EnableWindow(g_hChoiceSpeak, can_speak ? TRUE : FALSE);
    ShowWindow(g_hChoiceSpeak, SW_SHOW);
    InvalidateRect(g_hChoiceSpeak, NULL, TRUE);
}

/* 載入下一題「功能 2：英文選中文」或「功能 3：中文選英文」 */
static void LoadNextChoiceQuestion(HWND hwnd) {
    QuizMode mode = (g_current_page == PAGE_CHOICE_CHT_ENG)
        ? QUIZ_MODE_CHT_TO_ENG
        : QUIZ_MODE_ENG_TO_CHT;
    int i;
    static const wchar_t kLabels[CHOICE_COUNT] = { L'A', L'B', L'C', L'D' };

    g_choice_answered     = 0;
    g_choice_selected     = -1;
    g_choice_last_correct = 0;
    if (g_hQuizNext) {
        SetWindowTextW(g_hQuizNext, L"下一題  \x2192");
    }
    ShowWindow(g_hRoundRestart, SW_HIDE);
    ShowWindow(g_hRoundToVocab, SW_HIDE);

    if (g_quiz_only_wrong) {
        /* 串接組員 A 的 QuizChoice_GenerateFromPool：只從答錯過的單字池出題 */
        g_choice_has_q = QuizChoice_GenerateFromPool(
            &g_vocab,
            mode,
            g_stats.wrong_word_indices,
            g_stats.wrong_word_count,
            g_choice_last_word_idx,
            &g_choice_q
        );
    } else {
        g_choice_has_q = QuizChoice_Generate(
            &g_vocab,
            mode,
            g_quiz_only_favorites,
            g_choice_last_word_idx,
            &g_choice_q
        );
    }

    if (g_choice_has_q) {
        g_choice_last_word_idx = g_choice_q.target_word_index;
        for (i = 0; i < CHOICE_COUNT; ++i) {
            wchar_t opt_w[256];
            wchar_t btn_w[280];
            Utf8ToWide(g_choice_q.option_texts[i], opt_w, 256);
            swprintf(btn_w, 280, L"  %c.  %s", kLabels[i], opt_w);
            SetWindowTextW(g_hChoiceOpts[i], btn_w);
            ShowWindow(g_hChoiceOpts[i], SW_SHOW);
            InvalidateRect(g_hChoiceOpts[i], NULL, TRUE);
        }
        ShowWindow(g_hQuizHeart, SW_SHOW);
        ShowWindow(g_hQuizNext,  SW_SHOW);
        InvalidateRect(g_hQuizHeart, NULL, TRUE);
        UpdateChoiceSpeakButton();
    } else {
        for (i = 0; i < CHOICE_COUNT; ++i) {
            ShowWindow(g_hChoiceOpts[i], SW_HIDE);
        }
        ShowWindow(g_hQuizHeart, SW_HIDE);
        ShowWindow(g_hQuizNext,  SW_HIDE);
        UpdateChoiceSpeakButton();
    }

    UpdateHeaderAndStatus();
    InvalidateRect(hwnd, NULL, FALSE);
}

/* 載入下一題「功能 4：看中文拼出英文」 */
static void LoadNextSpellQuestion(HWND hwnd) {
    g_spell_answered     = 0;
    g_spell_last_correct = 0;
    if (g_hQuizNext) {
        SetWindowTextW(g_hQuizNext, L"下一題  \x2192");
    }
    ShowWindow(g_hRoundRestart, SW_HIDE);
    ShowWindow(g_hRoundToVocab, SW_HIDE);

    if (g_quiz_only_wrong) {
        /* 串接組員 B 的 QuizSpell_GenerateFromPool：只從答錯過的單字池抽拼字題 */
        g_spell_has_q = QuizSpell_GenerateFromPool(
            &g_vocab,
            g_stats.wrong_word_indices,
            g_stats.wrong_word_count,
            g_spell_last_word_idx,
            &g_spell_q
        );
    } else {
        g_spell_has_q = QuizSpell_Generate(
            &g_vocab,
            g_quiz_only_favorites,
            g_spell_last_word_idx,
            &g_spell_q
        );
    }

    if (g_spell_has_q) {
        g_spell_last_word_idx = g_spell_q.target_word_index;
        SetWindowTextW(g_hSpellInput, L"");
        ShowWindow(g_hSpellInput,  SW_SHOW);
        ShowWindow(g_hSpellHint,   SW_SHOW);
        ShowWindow(g_hSpellSubmit, SW_SHOW);
        ShowWindow(g_hSpellSpeak,  SW_SHOW);
        ShowWindow(g_hQuizHeart,   SW_SHOW);
        ShowWindow(g_hQuizNext,    SW_SHOW);
        InvalidateRect(g_hQuizHeart, NULL, TRUE);
        SetFocus(g_hSpellInput);
    } else {
        ShowWindow(g_hSpellInput,  SW_HIDE);
        ShowWindow(g_hSpellHint,   SW_HIDE);
        ShowWindow(g_hSpellSubmit, SW_HIDE);
        ShowWindow(g_hSpellSpeak,  SW_HIDE);
        ShowWindow(g_hQuizHeart,   SW_HIDE);
        ShowWindow(g_hQuizNext,    SW_HIDE);
    }

    UpdateHeaderAndStatus();
    InvalidateRect(hwnd, NULL, FALSE);
}

/* 處理功能 4 拼字送出驗證 */
static void SubmitSpellAnswer(HWND hwnd) {
    wchar_t input_w[MAX_ENG_LEN];
    char input_utf8[MAX_ENG_LEN * 2];

    if (!g_spell_has_q || g_spell_answered) {
        if (g_hSpellInput) {
            SetFocus(g_hSpellInput);
        }
        return;
    }

    GetWindowTextW(g_hSpellInput, input_w, MAX_ENG_LEN);
    WideToUtf8(input_w, input_utf8, sizeof(input_utf8));

    g_spell_last_correct = QuizSpell_CheckAnswer(&g_vocab, &g_spell_q, input_utf8);
    g_spell_answered     = 1;
    QuizStats_Record(&g_stats, g_spell_q.target_word_index, g_spell_last_correct);
    QuizStats_Save(&g_stats, &g_vocab, g_stats_path);
    RecordRoundResult(g_spell_q.target_word_index, g_spell_last_correct);

    UpdateHeaderAndStatus();
    InvalidateRect(hwnd, NULL, FALSE);

    /* 批改後將鍵盤焦點設回輸入框，確保滑鼠點完「送出答案」後按 Enter 可直接跳下一題 */
    if (g_hSpellInput) {
        SetFocus(g_hSpellInput);
    }
}

/* 刷新「錯題回顧」可捲動清單頁並保留選取狀態 */
static void RefreshWrongReviewList(HWND hwnd, int keep_word_index) {
    wchar_t count_label[128];
    int i, new_sel = -1;

    if (!g_hWrongList) return;

    SendMessageW(g_hWrongList, WM_SETREDRAW, FALSE, 0);
    SendMessageW(g_hWrongList, LB_RESETCONTENT, 0, 0);

    for (i = 0; i < g_stats.wrong_word_count; ++i) {
        int word_idx = g_stats.wrong_word_indices[i];
        if (word_idx >= 0 && word_idx < g_vocab.count) {
            char row_utf8[320];
            wchar_t row_wide[320];
            VocabBank_FormatRow(&g_vocab.words[word_idx], row_utf8, sizeof(row_utf8));
            Utf8ToWide(row_utf8, row_wide, 320);
            SendMessageW(g_hWrongList, LB_ADDSTRING, 0, (LPARAM)row_wide);
            if (word_idx == keep_word_index) {
                new_sel = i;
            }
        }
    }

    SendMessageW(g_hWrongList, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_hWrongList, NULL, TRUE);

    if (g_stats.wrong_word_count > 0) {
        if (new_sel < 0) new_sel = 0;
        SendMessageW(g_hWrongList, LB_SETCURSEL, (WPARAM)new_sel, 0);
        g_wrong_selected_word = g_stats.wrong_word_indices[new_sel];
    } else {
        g_wrong_selected_word = -1;
    }

    if (g_hWrongCount) {
        swprintf(count_label, 128, L"本次錯題回顧：共 %d 個不重複單字  |  累積正確率 %.1f%%",
            g_stats.wrong_word_count, QuizStats_GetAccuracy(&g_stats));
        SetWindowTextW(g_hWrongCount, count_label);
    }

    if (g_hWrongHeart) {
        ShowWindow(g_hWrongHeart, (g_current_page == PAGE_WRONG_REVIEW && g_wrong_selected_word >= 0) ? SW_SHOW : SW_HIDE);
        InvalidateRect(g_hWrongHeart, NULL, TRUE);
    }
    if (g_hWrongSpeak) {
        ShowWindow(g_hWrongSpeak, (g_current_page == PAGE_WRONG_REVIEW && g_wrong_selected_word >= 0) ? SW_SHOW : SW_HIDE);
        InvalidateRect(g_hWrongSpeak, NULL, TRUE);
    }

    UpdateHeaderAndStatus();
    InvalidateRect(hwnd, NULL, FALSE);
}

/* 顯示或隱藏錯題回顧清單頁控制項 */
static void ShowWrongControls(int show) {
    int cmd = show ? SW_SHOW : SW_HIDE;
    ShowWindow(g_hWrongBack,  cmd);
    ShowWindow(g_hWrongCount, cmd);
    ShowWindow(g_hWrongList,  cmd);
    ShowWindow(g_hWrongHeart, (show && g_wrong_selected_word >= 0) ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hWrongSpeak, (show && g_wrong_selected_word >= 0) ? SW_SHOW : SW_HIDE);
}

/* 拼字輸入框子類化：按 Enter 鍵直接送出答案或切換下一題 */
static LRESULT CALLBACK SpellEditSubclassProc(HWND hwndEdit, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_KEYDOWN && wParam == VK_RETURN) {
        HWND hParent = GetParent(hwndEdit);
        if (g_spell_answered) {
            PostMessageW(hParent, WM_COMMAND, MAKEWPARAM(ID_QUIZ_NEXT, BN_CLICKED), 0);
        } else {
            PostMessageW(hParent, WM_COMMAND, MAKEWPARAM(ID_SPELL_SUBMIT, BN_CLICKED), 0);
        }
        return 0;
    }
    if (msg == WM_CHAR && wParam == VK_RETURN) {
        return 0;
    }
    return CallWindowProcW(g_origSpellEditProc, hwndEdit, msg, wParam, lParam);
}

/* 重新查詢並刷新「功能 1：單字庫」清單與右側單字詳情 */
static void RefreshVocabList(HWND hwnd, int keep_word_index) {
    wchar_t kw_wide[128];
    char kw_utf8[256];
    wchar_t count_label[128];
    VocabFilterMode filter_mode;
    int i, new_sel = -1;

    if (!g_hVocabList) return;

    kw_wide[0] = L'\0';
    if (g_hVocabSearch) {
        GetWindowTextW(g_hVocabSearch, kw_wide, 128);
    }
    WideToUtf8(kw_wide, kw_utf8, sizeof(kw_utf8));

    filter_mode = g_vocab_only_favorites ? FILTER_FAVORITES : FILTER_ALL;

    g_vocab_visible_count = VocabBank_Query(
        &g_vocab,
        filter_mode,
        kw_utf8,
        g_vocab_sort_mode,
        g_vocab_indices,
        MAX_WORDS
    );

    SendMessageW(g_hVocabList, WM_SETREDRAW, FALSE, 0);
    SendMessageW(g_hVocabList, LB_RESETCONTENT, 0, 0);
    if (g_vocab_visible_count > 0) {
        SendMessageW(g_hVocabList, LB_INITSTORAGE,
            (WPARAM)g_vocab_visible_count,
            (LPARAM)((size_t)g_vocab_visible_count * 72));
    }
    for (i = 0; i < g_vocab_visible_count; ++i) {
        int word_idx = g_vocab_indices[i];
        char row_utf8[320];
        wchar_t row_wide[320];

        VocabBank_FormatRow(&g_vocab.words[word_idx], row_utf8, sizeof(row_utf8));
        Utf8ToWide(row_utf8, row_wide, 320);
        SendMessageW(g_hVocabList, LB_ADDSTRING, 0, (LPARAM)row_wide);

        if (word_idx == keep_word_index) {
            new_sel = i;
        }
    }
    SendMessageW(g_hVocabList, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_hVocabList, NULL, TRUE);

    if (g_vocab_visible_count > 0) {
        if (new_sel < 0) new_sel = 0;
        SendMessageW(g_hVocabList, LB_SETCURSEL, (WPARAM)new_sel, 0);
        g_vocab_selected_word = g_vocab_indices[new_sel];
    } else {
        g_vocab_selected_word = -1;
    }

    if (g_hVocabCount) {
        if (g_vocab_only_favorites) {
            swprintf(count_label, 128, L"\x2665 不太會的單字：顯示 %d 筆", g_vocab_visible_count);
        } else {
            swprintf(count_label, 128, L"全部多益單字：顯示 %d / %d 筆", g_vocab_visible_count, g_vocab.count);
        }
        SetWindowTextW(g_hVocabCount, count_label);
    }

    if (g_hVocabHeart) {
        ShowWindow(g_hVocabHeart, (g_current_page == PAGE_VOCAB && g_vocab_selected_word >= 0) ? SW_SHOW : SW_HIDE);
        InvalidateRect(g_hVocabHeart, NULL, TRUE);
    }
    if (g_hVocabSpeak) {
        ShowWindow(g_hVocabSpeak, (g_current_page == PAGE_VOCAB && g_vocab_selected_word >= 0) ? SW_SHOW : SW_HIDE);
        InvalidateRect(g_hVocabSpeak, NULL, TRUE);
    }

    UpdateHeaderAndStatus();
    InvalidateRect(hwnd, NULL, FALSE);
}

/* 顯示或隱藏功能 1 單字庫控制項 */
static void ShowVocabControls(int show) {
    int cmd = show ? SW_SHOW : SW_HIDE;
    ShowWindow(g_hVocabSearchLbl, cmd);
    ShowWindow(g_hVocabSearch,    cmd);
    ShowWindow(g_hVocabClear,     cmd);
    ShowWindow(g_hVocabSort,      cmd);
    ShowWindow(g_hVocabCount,     cmd);
    ShowWindow(g_hVocabList,      cmd);
    ShowWindow(g_hVocabHeart,     (show && g_vocab_selected_word >= 0) ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hVocabSpeak,     (show && g_vocab_selected_word >= 0) ? SW_SHOW : SW_HIDE);
}

/* 隱藏所有測驗頁專屬控制項 */
static void HideAllQuizControls(void) {
    int i;
    ShowWindow(g_hQuizOnlyFav,   SW_HIDE);
    ShowWindow(g_hQuizOnlyWrong, SW_HIDE);
    ShowWindow(g_hStatsReset,    SW_HIDE);
    ShowWindow(g_hStatsWrong,  SW_HIDE);
    ShowWindow(g_hQuizHeart,   SW_HIDE);
    ShowWindow(g_hQuizNext,    SW_HIDE);
    ShowWindow(g_hChoiceSpeak, SW_HIDE);
    for (i = 0; i < CHOICE_COUNT; ++i) {
        ShowWindow(g_hChoiceOpts[i], SW_HIDE);
    }
    ShowWindow(g_hSpellInput,   SW_HIDE);
    ShowWindow(g_hSpellHint,    SW_HIDE);
    ShowWindow(g_hSpellSubmit,  SW_HIDE);
    ShowWindow(g_hSpellSpeak,   SW_HIDE);
    ShowWindow(g_hRoundRestart, SW_HIDE);
    ShowWindow(g_hRoundToVocab, SW_HIDE);
}

/* 判斷指定導覽按鈕是否為目前啟用中分頁 */
static int IsNavButtonActive(UINT ctrl_id) {
    switch (ctrl_id) {
    case ID_NAV_VOCAB:     return (g_current_page == PAGE_VOCAB && !g_vocab_only_favorites);
    case ID_NAV_FAVORITES: return (g_current_page == PAGE_VOCAB && g_vocab_only_favorites);
    case ID_NAV_ENG_CHT:   return (g_current_page == PAGE_CHOICE_ENG_CHT);
    case ID_NAV_CHT_ENG:   return (g_current_page == PAGE_CHOICE_CHT_ENG);
    case ID_NAV_SPELLING:  return (g_current_page == PAGE_SPELLING);
    default:               return 0;
    }
}

/* 將 RGB 顏色等量調暗，用於滑鼠移入 (Hover) 有色按鈕時的回饋效果 */
static COLORREF DarkenColor(COLORREF clr, int delta) {
    int r = (int)GetRValue(clr) - delta;
    int g = (int)GetGValue(clr) - delta;
    int b = (int)GetBValue(clr) - delta;
    if (r < 0) r = 0;
    if (g < 0) g = 0;
    if (b < 0) b = 0;
    return RGB(r, g, b);
}

/*
 * 自繪按鈕子類化程序：追蹤滑鼠移入 (WM_MOUSEMOVE) 與移出 (WM_MOUSELEAVE)
 * 滑鼠移到按鈕上時更新 g_hHoveredBtn 並重繪；離開時還原原色，同時顯示手指游標
 */
static LRESULT CALLBACK HoverButtonSubclassProc(HWND hBtn, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_MOUSEMOVE) {
        if (g_hHoveredBtn != hBtn) {
            HWND hPrev = g_hHoveredBtn;
            TRACKMOUSEEVENT tme;
            g_hHoveredBtn = hBtn;
            if (hPrev) {
                InvalidateRect(hPrev, NULL, FALSE);
            }
            InvalidateRect(hBtn, NULL, FALSE);

            /* 註冊 TME_LEAVE，讓滑鼠離開按鈕範圍時 Windows 主動送出 WM_MOUSELEAVE */
            ZeroMemory(&tme, sizeof(tme));
            tme.cbSize    = sizeof(tme);
            tme.dwFlags   = TME_LEAVE;
            tme.hwndTrack = hBtn;
            TrackMouseEvent(&tme);
        }
    } else if (msg == WM_MOUSELEAVE) {
        if (g_hHoveredBtn == hBtn) {
            g_hHoveredBtn = NULL;
            InvalidateRect(hBtn, NULL, FALSE);
        }
    } else if (msg == WM_SETCURSOR && IsWindowEnabled(hBtn)) {
        SetCursor(LoadCursor(NULL, IDC_HAND));
        return TRUE;
    }
    return CallWindowProcW(g_origButtonProc, hBtn, msg, wParam, lParam);
}

/* 幫自繪按鈕掛載滑鼠移入變色事件 */
static void AttachButtonHover(HWND hBtn) {
    WNDPROC prev;
    if (!hBtn) return;
    prev = (WNDPROC)SetWindowLongPtrW(hBtn, GWLP_WNDPROC, (LONG_PTR)HoverButtonSubclassProc);
    if (!g_origButtonProc) {
        g_origButtonProc = prev;
    }
}

/* 使用 Win32 GDI 自繪圓角現代化按鈕、選項卡與右上角愛心按鈕 (WM_DRAWITEM) */
static void DrawOwnerButton(const DRAWITEMSTRUCT* dis) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    UINT id = dis->CtlID;
    int is_pressed  = (dis->itemState & ODS_SELECTED) != 0;
    int is_disabled = (dis->itemState & ODS_DISABLED) != 0;
    int is_hovered  = (!is_disabled && dis->hwndItem == g_hHoveredBtn);
    int is_active   = IsNavButtonActive(id);
    COLORREF fill_clr    = CLR_CARD_BG;
    COLORREF border_clr  = CLR_CARD_BORDER;
    COLORREF text_clr    = CLR_TEXT_MAIN;
    HBRUSH   parent_bg   = g_brushBg;
    HFONT    use_font    = g_fontNormal;
    UINT     text_align  = DT_CENTER | DT_VCENTER | DT_SINGLELINE;
    int      own_bg      = 0;
    int      radius      = S(10);
    int      pen_width   = S(1);
    HBRUSH hBrush, hOldBrush;
    HPEN hPen, hOldPen;
    HFONT hOldFont;
    wchar_t text[280];

    if (pen_width < 1) pen_width = 1;
    text[0] = L'\0';

    if (id == ID_VOCAB_HEART || id == ID_WRONG_HEART) {
        int target_idx = (id == ID_WRONG_HEART) ? g_wrong_selected_word : g_vocab_selected_word;
        int is_fav = (target_idx >= 0 && target_idx < g_vocab.count)
            ? g_vocab.words[target_idx].is_favorite : 0;
        parent_bg = CreateSolidBrush(CLR_SUBCARD_BG);
        own_bg    = 1;
        use_font  = g_fontHeart;
        if (is_fav) {
            fill_clr   = CLR_HEART_BG;
            border_clr = CLR_HEART_RED;
            text_clr   = CLR_HEART_RED;
            wcscpy(text, L"\x2665");
        } else {
            fill_clr   = CLR_CARD_BG;
            border_clr = CLR_CARD_BORDER;
            text_clr   = CLR_TEXT_MUTED;
            wcscpy(text, L"\x2661");
        }
    } else if (id == ID_QUIZ_HEART) {
        int w_idx  = GetCurrentQuizWordIndex();
        int is_fav = (w_idx >= 0 && w_idx < g_vocab.count) ? g_vocab.words[w_idx].is_favorite : 0;
        parent_bg  = g_brushCard;
        use_font   = g_fontNormal;
        pen_width  = S(2);
        if (is_fav) {
            fill_clr   = CLR_HEART_BG;
            border_clr = CLR_HEART_RED;
            text_clr   = CLR_HEART_RED;
            wcscpy(text, L"\x2665 已加入不太會");
        } else {
            fill_clr   = CLR_CARD_BG;
            border_clr = CLR_CARD_BORDER;
            text_clr   = CLR_TEXT_MUTED;
            wcscpy(text, L"\x2661 加入不太會");
        }
    } else if (id == ID_QUIZ_ONLY_FAV) {
        parent_bg = g_brushCard;
        use_font  = g_fontSmall;
        if (g_quiz_only_favorites) {
            fill_clr   = CLR_HEART_BG;
            border_clr = CLR_HEART_RED;
            text_clr   = CLR_HEART_RED;
            wcscpy(text, L"\x2611 只考 \x2665 最愛");
        } else {
            fill_clr   = CLR_SUBCARD_BG;
            border_clr = CLR_CARD_BORDER;
            text_clr   = CLR_TEXT_MAIN;
            wcscpy(text, L"\x2610 只考 \x2665 最愛");
        }
    } else if (id == ID_QUIZ_ONLY_WRONG) {
        parent_bg = g_brushCard;
        use_font  = g_fontSmall;
        if (g_quiz_only_wrong) {
            fill_clr   = CLR_AMBER_BG;
            border_clr = CLR_AMBER;
            text_clr   = CLR_AMBER;
            wcscpy(text, L"\x2611 只考錯過的");
        } else {
            fill_clr   = CLR_SUBCARD_BG;
            border_clr = CLR_CARD_BORDER;
            text_clr   = CLR_TEXT_MAIN;
            wcscpy(text, L"\x2610 只考錯過的");
        }
    } else if (id == ID_QUIZ_NEXT || id == ID_ROUND_RESTART) {
        parent_bg  = g_brushCard;
        fill_clr   = CLR_PRIMARY;
        border_clr = CLR_PRIMARY_DARK;
        text_clr   = RGB(255, 255, 255);
        use_font   = g_fontSub;
        GetWindowTextW(dis->hwndItem, text, 280);
    } else if (id == ID_ROUND_TO_VOCAB) {
        parent_bg  = g_brushCard;
        fill_clr   = CLR_CARD_BG;
        border_clr = CLR_CARD_BORDER;
        text_clr   = CLR_TEXT_MAIN;
        use_font   = g_fontSub;
        GetWindowTextW(dis->hwndItem, text, 280);
    } else if (id == ID_SPELL_SUBMIT) {
        parent_bg  = g_brushCard;
        fill_clr   = CLR_SUCCESS;
        border_clr = RGB(21, 128, 61);
        text_clr   = RGB(255, 255, 255);
        use_font   = g_fontSub;
        GetWindowTextW(dis->hwndItem, text, 280);
    } else if (id == ID_SPELL_HINT) {
        parent_bg  = g_brushCard;
        fill_clr   = CLR_AMBER_BG;
        border_clr = CLR_AMBER;
        text_clr   = CLR_AMBER;
        use_font   = g_fontNormal;
        GetWindowTextW(dis->hwndItem, text, 280);
    } else if (id == ID_SPELL_SPEAK || id == ID_VOCAB_SPEAK || id == ID_CHOICE_SPEAK || id == ID_WRONG_SPEAK) {
        parent_bg  = CreateSolidBrush(CLR_SUBCARD_BG);
        own_bg     = 1;
        use_font   = g_fontSmall;
        GetWindowTextW(dis->hwndItem, text, 280);
        if (is_disabled) {
            fill_clr   = CLR_SUBCARD_BG;
            border_clr = CLR_CARD_BORDER;
            text_clr   = CLR_TEXT_MUTED;
        } else {
            fill_clr   = RGB(239, 246, 255);
            border_clr = CLR_PRIMARY;
            text_clr   = CLR_PRIMARY_DARK;
        }
    } else if (id >= ID_CHOICE_OPT_0 && id <= ID_CHOICE_OPT_3) {
        int opt_idx = (int)(id - ID_CHOICE_OPT_0);
        parent_bg   = g_brushCard;
        text_align  = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS;
        GetWindowTextW(dis->hwndItem, text, 280);
        if (g_choice_answered) {
            pen_width = S(2);
            if (opt_idx == g_choice_q.correct_option) {
                fill_clr   = CLR_SUCCESS_BG;
                border_clr = CLR_SUCCESS;
                text_clr   = CLR_SUCCESS;
            } else if (opt_idx == g_choice_selected) {
                fill_clr   = CLR_ERROR_BG;
                border_clr = CLR_ERROR;
                text_clr   = CLR_ERROR;
            } else {
                fill_clr   = CLR_SUBCARD_BG;
                border_clr = CLR_CARD_BORDER;
                text_clr   = CLR_TEXT_MUTED;
            }
        }
    } else if (id == ID_NAV_FAVORITES) {
        GetWindowTextW(dis->hwndItem, text, 280);
        if (is_active) {
            fill_clr   = CLR_HEART_RED;
            border_clr = CLR_HEART_RED;
            text_clr   = RGB(255, 255, 255);
        } else {
            fill_clr   = CLR_HEART_BG;
            border_clr = CLR_HEART_BORDER;
            text_clr   = CLR_HEART_RED;
        }
    } else if (id >= ID_NAV_VOCAB && id <= ID_NAV_SPELLING) {
        GetWindowTextW(dis->hwndItem, text, 280);
        if (is_active) {
            fill_clr   = CLR_PRIMARY;
            border_clr = CLR_PRIMARY_DARK;
            text_clr   = RGB(255, 255, 255);
        }
    } else {
        parent_bg = g_brushCard;
        use_font  = g_fontSmall;
        GetWindowTextW(dis->hwndItem, text, 280);
        if (id == ID_VOCAB_SORT && g_vocab_sort_mode == SORT_BY_ALPHA_AZ) {
            fill_clr   = RGB(239, 246, 255);
            border_clr = CLR_PRIMARY;
            text_clr   = CLR_PRIMARY_DARK;
        } else if (id == ID_STATS_WRONG && g_stats.wrong_word_count > 0) {
            fill_clr   = CLR_ERROR_BG;
            border_clr = CLR_ERROR;
            text_clr   = CLR_ERROR;
        }
    }

    /* 滑鼠移入 (Hover) 變色效果：已批改鎖定的選擇題選項不變色 */
    if (is_hovered && !(id >= ID_CHOICE_OPT_0 && id <= ID_CHOICE_OPT_3 && g_choice_answered)) {
        if (id == ID_VOCAB_HEART || id == ID_QUIZ_HEART || id == ID_WRONG_HEART) {
            fill_clr   = (fill_clr == CLR_HEART_BG) ? RGB(255, 224, 230) : CLR_HEART_BG;
            border_clr = CLR_HEART_RED;
            text_clr   = CLR_HEART_RED;
        } else if (fill_clr == CLR_CARD_BG || fill_clr == CLR_SUBCARD_BG) {
            fill_clr   = RGB(238, 244, 255);
            border_clr = CLR_PRIMARY;
        } else {
            fill_clr   = DarkenColor(fill_clr, 18);
        }
    }

    if (is_pressed) {
        OffsetRect(&rc, 1, 1);
    }

    FillRect(hdc, &dis->rcItem, parent_bg);
    if (own_bg) {
        DeleteObject(parent_bg);
    }

    hBrush = CreateSolidBrush(fill_clr);
    hPen   = CreatePen(PS_SOLID, pen_width, border_clr);
    hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    hOldPen   = (HPEN)SelectObject(hdc, hPen);

    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, radius, radius);

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, text_clr);
    hOldFont = (HFONT)SelectObject(hdc, use_font);
    if (text_align & DT_LEFT) {
        RECT rcText = rc;
        rcText.left += S(12);
        rcText.right -= S(12);
        DrawTextW(hdc, text, -1, &rcText, text_align);
    } else {
        DrawTextW(hdc, text, -1, &rc, text_align);
    }
    SelectObject(hdc, hOldFont);
}

/* 切換應用程式頁面 */
static void SwitchPage(HWND hwnd, AppPage page, int only_fav_vocab) {
    g_hHoveredBtn = NULL;
    g_current_page = page;
    g_vocab_only_favorites = only_fav_vocab;

    ShowVocabControls(page == PAGE_VOCAB);
    ShowWrongControls(page == PAGE_WRONG_REVIEW);
    HideAllQuizControls();
    LayoutControls(hwnd);

    if (page == PAGE_VOCAB) {
        RefreshVocabList(hwnd, g_vocab_selected_word);
    } else if (page == PAGE_WRONG_REVIEW) {
        RefreshWrongReviewList(hwnd, g_wrong_selected_word);
    } else if (page == PAGE_CHOICE_ENG_CHT || page == PAGE_CHOICE_CHT_ENG) {
        ResetRoundState();
        ShowWindow(g_hQuizOnlyFav,   SW_SHOW);
        ShowWindow(g_hQuizOnlyWrong, SW_SHOW);
        ShowWindow(g_hStatsReset,    SW_SHOW);
        ShowWindow(g_hStatsWrong,    SW_SHOW);
        LoadNextChoiceQuestion(hwnd);
    } else if (page == PAGE_SPELLING) {
        ResetRoundState();
        ShowWindow(g_hQuizOnlyFav,   SW_SHOW);
        ShowWindow(g_hQuizOnlyWrong, SW_SHOW);
        ShowWindow(g_hStatsReset,    SW_SHOW);
        ShowWindow(g_hStatsWrong,    SW_SHOW);
        LoadNextSpellQuestion(hwnd);
    }

    InvalidateRect(g_hNavVocab, NULL, TRUE);
    InvalidateRect(g_hNavEngCht, NULL, TRUE);
    InvalidateRect(g_hNavChtEng, NULL, TRUE);
    InvalidateRect(g_hNavSpell, NULL, TRUE);
    InvalidateRect(g_hNavFav, NULL, TRUE);
    InvalidateRect(hwnd, NULL, FALSE);
}

/* 建立全部頁面控制項 (座標由 LayoutControls 統一動態配置) */
static void CreateLayoutControls(HWND hwnd) {
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
    int i;

    /* 頂部 5 顆導覽按鈕 */
    g_hNavVocab = CreateWindowW(L"BUTTON", L"1. 單字庫瀏覽",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0, 0, 100, 30, hwnd, (HMENU)(INT_PTR)ID_NAV_VOCAB, hInst, NULL);

    g_hNavEngCht = CreateWindowW(L"BUTTON", L"2. 英文選中文",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0, 0, 100, 30, hwnd, (HMENU)(INT_PTR)ID_NAV_ENG_CHT, hInst, NULL);

    g_hNavChtEng = CreateWindowW(L"BUTTON", L"3. 中文選英文",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0, 0, 100, 30, hwnd, (HMENU)(INT_PTR)ID_NAV_CHT_ENG, hInst, NULL);

    g_hNavSpell = CreateWindowW(L"BUTTON", L"4. 中文拼英文",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0, 0, 100, 30, hwnd, (HMENU)(INT_PTR)ID_NAV_SPELLING, hInst, NULL);

    g_hNavFav = CreateWindowW(L"BUTTON", L"\x2665 不太會的單字 (0)",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0, 0, 100, 30, hwnd, (HMENU)(INT_PTR)ID_NAV_FAVORITES, hInst, NULL);

    /* 功能 1：單字庫搜尋列、排序按鈕、清單與右側詳情愛心按鈕 */
    g_hVocabSearchLbl = CreateWindowW(L"STATIC", L"搜尋單字：",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
        0, 0, 80, 28, hwnd, (HMENU)(INT_PTR)ID_VOCAB_SEARCH_LBL, hInst, NULL);

    g_hVocabSearch = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_LEFT | ES_AUTOHSCROLL,
        0, 0, 200, 28, hwnd, (HMENU)(INT_PTR)ID_VOCAB_SEARCH, hInst, NULL);

    g_hVocabClear = CreateWindowW(L"BUTTON", L"清除",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0, 0, 60, 28, hwnd, (HMENU)(INT_PTR)ID_VOCAB_CLEAR, hInst, NULL);

    g_hVocabSort = CreateWindowW(L"BUTTON", L"排序：預設編號",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0, 0, 140, 28, hwnd, (HMENU)(INT_PTR)ID_VOCAB_SORT, hInst, NULL);

    g_hVocabCount = CreateWindowW(L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_CENTERIMAGE,
        0, 0, 200, 28, hwnd, (HMENU)(INT_PTR)ID_VOCAB_COUNT, hInst, NULL);

    g_hVocabList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
        0, 0, 400, 300, hwnd, (HMENU)(INT_PTR)ID_VOCAB_LIST, hInst, NULL);

    g_hVocabHeart = CreateWindowW(L"BUTTON", L"\x2661",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0, 0, 46, 40, hwnd, (HMENU)(INT_PTR)ID_VOCAB_HEART, hInst, NULL);

    g_hVocabSpeak = CreateWindowW(L"BUTTON", L"\xD83D\xDD0A 發音",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0, 0, 88, 40, hwnd, (HMENU)(INT_PTR)ID_VOCAB_SPEAK, hInst, NULL);

    /* 功能 2、3、4、5：測驗頁共用工具列 */
    g_hQuizOnlyFav = CreateWindowW(L"BUTTON", L"",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 136, 36, hwnd, (HMENU)(INT_PTR)ID_QUIZ_ONLY_FAV, hInst, NULL);

    g_hQuizOnlyWrong = CreateWindowW(L"BUTTON", L"",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 132, 36, hwnd, (HMENU)(INT_PTR)ID_QUIZ_ONLY_WRONG, hInst, NULL);

    g_hStatsWrong = CreateWindowW(L"BUTTON", L"本次錯題",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 90, 36, hwnd, (HMENU)(INT_PTR)ID_STATS_WRONG, hInst, NULL);

    g_hStatsReset = CreateWindowW(L"BUTTON", L"重置計分",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 90, 36, hwnd, (HMENU)(INT_PTR)ID_STATS_RESET, hInst, NULL);

    g_hQuizHeart = CreateWindowW(L"BUTTON", L"",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 160, 40, hwnd, (HMENU)(INT_PTR)ID_QUIZ_HEART, hInst, NULL);

    g_hChoiceSpeak = CreateWindowW(L"BUTTON", L"\xD83D\xDD0A 發音",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 104, 36, hwnd, (HMENU)(INT_PTR)ID_CHOICE_SPEAK, hInst, NULL);

    for (i = 0; i < CHOICE_COUNT; ++i) {
        g_hChoiceOpts[i] = CreateWindowW(L"BUTTON", L"",
            WS_CHILD | BS_OWNERDRAW,
            0, 0, 300, 56, hwnd, (HMENU)(INT_PTR)(ID_CHOICE_OPT_0 + i), hInst, NULL);
    }

    g_hSpellInput = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | ES_LEFT | ES_AUTOHSCROLL,
        0, 0, 360, 44, hwnd, (HMENU)(INT_PTR)ID_SPELL_INPUT, hInst, NULL);
    g_origSpellEditProc = (WNDPROC)SetWindowLongPtrW(g_hSpellInput, GWLP_WNDPROC, (LONG_PTR)SpellEditSubclassProc);

    g_hSpellHint = CreateWindowW(L"BUTTON", L"顯示字母提示",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 140, 44, hwnd, (HMENU)(INT_PTR)ID_SPELL_HINT, hInst, NULL);

    g_hSpellSubmit = CreateWindowW(L"BUTTON", L"\x2714 送出答案",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 140, 44, hwnd, (HMENU)(INT_PTR)ID_SPELL_SUBMIT, hInst, NULL);

    g_hSpellSpeak = CreateWindowW(L"BUTTON", L"\xD83D\xDD0A 發音",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 104, 36, hwnd, (HMENU)(INT_PTR)ID_SPELL_SPEAK, hInst, NULL);

    g_hQuizNext = CreateWindowW(L"BUTTON", L"下一題  \x2192",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 176, 44, hwnd, (HMENU)(INT_PTR)ID_QUIZ_NEXT, hInst, NULL);

    g_hRoundRestart = CreateWindowW(L"BUTTON", L"再測驗一回合",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 176, 44, hwnd, (HMENU)(INT_PTR)ID_ROUND_RESTART, hInst, NULL);

    g_hRoundToVocab = CreateWindowW(L"BUTTON", L"回到單字庫",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 176, 44, hwnd, (HMENU)(INT_PTR)ID_ROUND_TO_VOCAB, hInst, NULL);

    /* 錯題回顧清單頁控制項 */
    g_hWrongBack = CreateWindowW(L"BUTTON", L"\x2190 返回測驗",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 132, 32, hwnd, (HMENU)(INT_PTR)ID_WRONG_BACK, hInst, NULL);

    g_hWrongCount = CreateWindowW(L"STATIC", L"",
        WS_CHILD | SS_RIGHT | SS_CENTERIMAGE,
        0, 0, 300, 32, hwnd, (HMENU)(INT_PTR)ID_WRONG_COUNT, hInst, NULL);

    g_hWrongList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
        0, 0, 400, 300, hwnd, (HMENU)(INT_PTR)ID_WRONG_LIST, hInst, NULL);

    g_hWrongHeart = CreateWindowW(L"BUTTON", L"\x2661",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 46, 40, hwnd, (HMENU)(INT_PTR)ID_WRONG_HEART, hInst, NULL);

    g_hWrongSpeak = CreateWindowW(L"BUTTON", L"\xD83D\xDD0A 發音",
        WS_CHILD | BS_OWNERDRAW,
        0, 0, 88, 40, hwnd, (HMENU)(INT_PTR)ID_WRONG_SPEAK, hInst, NULL);

    g_hStatus = CreateWindowW(L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
        0, 0, 800, 30, hwnd, (HMENU)(INT_PTR)ID_STATUS_BAR, hInst, NULL);

    /* 幫所有自繪按鈕掛載滑鼠移入變色 (Hover) 監聽 */
    AttachButtonHover(g_hNavVocab);
    AttachButtonHover(g_hNavEngCht);
    AttachButtonHover(g_hNavChtEng);
    AttachButtonHover(g_hNavSpell);
    AttachButtonHover(g_hNavFav);
    AttachButtonHover(g_hVocabClear);
    AttachButtonHover(g_hVocabSort);
    AttachButtonHover(g_hVocabHeart);
    AttachButtonHover(g_hVocabSpeak);
    AttachButtonHover(g_hQuizOnlyFav);
    AttachButtonHover(g_hQuizOnlyWrong);
    AttachButtonHover(g_hStatsWrong);
    AttachButtonHover(g_hStatsReset);
    AttachButtonHover(g_hQuizHeart);
    AttachButtonHover(g_hChoiceSpeak);
    for (i = 0; i < CHOICE_COUNT; ++i) {
        AttachButtonHover(g_hChoiceOpts[i]);
    }
    AttachButtonHover(g_hSpellHint);
    AttachButtonHover(g_hSpellSubmit);
    AttachButtonHover(g_hSpellSpeak);
    AttachButtonHover(g_hQuizNext);
    AttachButtonHover(g_hRoundRestart);
    AttachButtonHover(g_hRoundToVocab);
    AttachButtonHover(g_hWrongBack);
    AttachButtonHover(g_hWrongHeart);
    AttachButtonHover(g_hWrongSpeak);

    ApplyFontsToControls();
    LayoutControls(hwnd);
    RefreshVocabList(hwnd, -1);
}

/* 共用右側單字詳情卡片繪製函式 (單字庫頁與錯題回顧頁共用) */
static void PaintWordDetailCard(HDC hdc, int word_index, const wchar_t* empty_msg) {
    RECT rcDetail = g_rcVocabDetail;
    HBRUSH hSubBrush = CreateSolidBrush(CLR_SUBCARD_BG);
    HPEN   hPen      = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hSubBrush);
    HPEN   hOldPen   = (HPEN)SelectObject(hdc, hPen);
    HFONT  hOldFont  = (HFONT)SelectObject(hdc, g_fontNormal);
    int pad = S(20);

    RoundRect(hdc, rcDetail.left, rcDetail.top, rcDetail.right, rcDetail.bottom, S(12), S(12));
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hSubBrush);
    DeleteObject(hPen);

    SetBkMode(hdc, TRANSPARENT);

    if (word_index < 0 || word_index >= g_vocab.count) {
        RECT rcEmpty = {
            rcDetail.left + pad,
            rcDetail.top + (rcDetail.bottom - rcDetail.top) / 3,
            rcDetail.right - pad,
            rcDetail.bottom - pad
        };
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontNormal);
        DrawTextW(hdc, empty_msg, -1, &rcEmpty, DT_CENTER | DT_WORDBREAK);
        SelectObject(hdc, hOldFont);
        return;
    }

    {
        const VocabWord* w = &g_vocab.words[word_index];
        wchar_t eng_w[MAX_ENG_LEN];
        wchar_t pos_w[MAX_POS_LEN];
        wchar_t cht_w[MAX_CHT_LEN];
        wchar_t ex_w[MAX_EX_LEN];
        wchar_t meta_w[128];
        int xL = rcDetail.left + pad;
        int xR = rcDetail.right - pad;
        int y  = rcDetail.top + S(16);
        RECT rcEng  = { xL, y, rcDetail.right - S(166), y + S(42) };
        RECT rcMeta = { xL, y + S(46), xR, y + S(70) };
        int  divY   = y + S(78);
        RECT rcCht  = { xL, divY + S(34), xR, divY + S(104) };
        RECT rcEx   = { xL, divY + S(138), xR, rcDetail.bottom - S(16) };

        Utf8ToWide(w->english, eng_w, MAX_ENG_LEN);
        Utf8ToWide(w->pos,     pos_w, MAX_POS_LEN);
        Utf8ToWide(w->chinese, cht_w, MAX_CHT_LEN);
        Utf8ToWide(w->example, ex_w,  MAX_EX_LEN);

        SetTextColor(hdc, CLR_HEADER_BG);
        SelectObject(hdc, g_fontTitle);
        DrawTextW(hdc, eng_w, -1, &rcEng, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        swprintf(meta_w, 128, L"級別/詞性：%s   |   %s",
            pos_w,
            w->is_favorite ? L"\x2665 已收錄至不太會" : L"\x2661 尚未收錄最愛");
        SetTextColor(hdc, w->is_favorite ? CLR_HEART_RED : CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSmall);
        DrawTextW(hdc, meta_w, -1, &rcMeta, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

        {
            HPEN hDiv = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
            HPEN hPrev = (HPEN)SelectObject(hdc, hDiv);
            MoveToEx(hdc, xL, divY, NULL);
            LineTo(hdc, xR, divY);
            SelectObject(hdc, hPrev);
            DeleteObject(hDiv);
        }

        SetTextColor(hdc, CLR_PRIMARY_DARK);
        SelectObject(hdc, g_fontSmall);
        TextOutW(hdc, xL, divY + S(12), L"【中文解釋】", 6);

        SetTextColor(hdc, CLR_TEXT_MAIN);
        SelectObject(hdc, g_fontSub);
        DrawTextW(hdc, cht_w, -1, &rcCht, DT_LEFT | DT_WORDBREAK);

        SetTextColor(hdc, CLR_PRIMARY_DARK);
        SelectObject(hdc, g_fontSmall);
        TextOutW(hdc, xL, divY + S(114), L"【多益商用例句】", 8);

        SetTextColor(hdc, CLR_TEXT_MAIN);
        SelectObject(hdc, g_fontNormal);
        DrawTextW(hdc, ex_w, -1, &rcEx, DT_LEFT | DT_WORDBREAK);
    }

    SelectObject(hdc, hOldFont);
}

/* 繪製 10 題回合進度條 (於三種測驗模式上方共用) */
static void PaintRoundProgressBar(HDC hdc) {
    wchar_t left_txt[64];
    wchar_t pct_txt[32];
    RECT rcLeft, rcPct, rcBar;
    int bar_w, fill_w, pct;
    HBRUSH hTrack, hFill, hOldB;
    HPEN hNullPen, hOldP;
    HFONT hOldFont;

    rcLeft = g_rcProgressRow;
    rcLeft.right = g_rcProgressBar.left - S(8);

    rcPct = g_rcProgressRow;
    rcPct.left = g_rcProgressBar.right + S(8);

    rcBar = g_rcProgressBar;
    bar_w = rcBar.right - rcBar.left;
    pct   = (g_round_answered * 100) / ROUND_TOTAL_QUESTIONS;
    if (pct > 100) pct = 100;
    fill_w = (bar_w * g_round_answered) / ROUND_TOTAL_QUESTIONS;
    if (fill_w > bar_w) fill_w = bar_w;

    swprintf(left_txt, 64, L"第 %d / %d 題", g_round_index, ROUND_TOTAL_QUESTIONS);
    swprintf(pct_txt, 32, L"%d%%", pct);

    SetBkMode(hdc, TRANSPARENT);
    hOldFont = (HFONT)SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, CLR_TEXT_MUTED);
    DrawTextW(hdc, left_txt, -1, &rcLeft, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawTextW(hdc, pct_txt,  -1, &rcPct,  DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    /* 進度條底槽與已完成區塊 */
    hNullPen = (HPEN)GetStockObject(NULL_PEN);
    hTrack   = CreateSolidBrush(RGB(226, 232, 240));
    hFill    = CreateSolidBrush((g_round_answered >= ROUND_TOTAL_QUESTIONS) ? CLR_SUCCESS : CLR_PRIMARY);
    hOldP    = (HPEN)SelectObject(hdc, hNullPen);
    hOldB    = (HBRUSH)SelectObject(hdc, hTrack);
    RoundRect(hdc, rcBar.left, rcBar.top, rcBar.right + 1, rcBar.bottom + 1, S(10), S(10));

    if (fill_w > 0) {
        if (fill_w < S(12)) fill_w = S(12);
        if (fill_w > bar_w) fill_w = bar_w;
        SelectObject(hdc, hFill);
        RoundRect(hdc, rcBar.left, rcBar.top, rcBar.left + fill_w + 1, rcBar.bottom + 1, S(10), S(10));
    }

    SelectObject(hdc, hOldB);
    SelectObject(hdc, hOldP);
    DeleteObject(hTrack);
    DeleteObject(hFill);
    SelectObject(hdc, hOldFont);
}

/* 繪製 10 題回合結束後的成績結算頁 */
static void PaintRoundSummaryPage(HDC hdc) {
    const wchar_t* mode_name = L"英文選中文";
    const wchar_t* comment   = L"";
    wchar_t score_w[64];
    wchar_t metric_val[3][64];
    const wchar_t* metric_lbl[3] = { L"答對題數", L"答錯題數", L"本回合正確率" };
    COLORREF metric_clr[3]       = { CLR_SUCCESS, CLR_ERROR, CLR_PRIMARY };
    COLORREF score_clr;
    int score_pct = (g_round_correct * 100) / ROUND_TOTAL_QUESTIONS;
    int inPad     = S(28);
    int cardL     = g_rcMainCard.left + inPad;
    int cardR     = g_rcMainCard.right - inPad;
    int cardW     = cardR - cardL;
    int topY      = g_rcProgressRow.bottom + S(14);
    int boxGap    = S(16);
    int boxW      = (cardW - 2 * boxGap) / 3;
    int boxY, boxH, i;
    HFONT hOldFont;

    if (g_current_page == PAGE_CHOICE_CHT_ENG) {
        mode_name = L"中文選英文";
    } else if (g_current_page == PAGE_SPELLING) {
        mode_name = L"中文拼英文";
    }

    if (score_pct >= 80) {
        score_clr = CLR_SUCCESS;
        comment   = L"表現非常優秀！多益高分實力穩步累積中！";
    } else if (score_pct >= 60) {
        score_clr = CLR_PRIMARY;
        comment   = L"表現不錯！把答錯的單字加入愛心再複習一次會更熟！";
    } else {
        score_clr = CLR_ERROR;
        comment   = L"別氣餒！建議點擊上方「本次錯題」複習不熟單字後再挑戰一次！";
    }

    SetBkMode(hdc, TRANSPARENT);
    hOldFont = (HFONT)SelectObject(hdc, g_fontSub);
    SetTextColor(hdc, CLR_HEADER_BG);
    TextOutW(hdc, g_quiz_title_x, g_quiz_title_y, L"【成績結算】", 6);

    /* 100% 滿格進度條 */
    PaintRoundProgressBar(hdc);

    /* 分數大標題與評語 */
    {
        RECT rcScore = { cardL, topY, cardR, topY + S(44) };
        RECT rcCmt   = { cardL, topY + S(46), cardR, topY + S(74) };
        swprintf(score_w, 64, L"%s：%d 分（%d / %d）",
                 mode_name, score_pct, g_round_correct, ROUND_TOTAL_QUESTIONS);
        SetTextColor(hdc, score_clr);
        SelectObject(hdc, g_fontTitle);
        DrawTextW(hdc, score_w, -1, &rcScore, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontNormal);
        DrawTextW(hdc, comment, -1, &rcCmt, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    /* 三格統計指標卡片 (答對 / 答錯 / 正確率) */
    swprintf(metric_val[0], 64, L"%d 題", g_round_correct);
    swprintf(metric_val[1], 64, L"%d 題", g_round_wrong);
    swprintf(metric_val[2], 64, L"%d%%", score_pct);

    boxY = topY + S(84);
    boxH = S(82);
    for (i = 0; i < 3; ++i) {
        RECT rcBox = { cardL + i * (boxW + boxGap), boxY, cardL + i * (boxW + boxGap) + boxW, boxY + boxH };
        RECT rcLbl = { rcBox.left, rcBox.top + S(12), rcBox.right, rcBox.top + S(34) };
        RECT rcVal = { rcBox.left, rcBox.top + S(36), rcBox.right, rcBox.bottom - S(10) };
        HBRUSH hSub = CreateSolidBrush(CLR_SUBCARD_BG);
        HPEN   hPen = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
        HBRUSH hOldB = (HBRUSH)SelectObject(hdc, hSub);
        HPEN   hOldP = (HPEN)SelectObject(hdc, hPen);

        RoundRect(hdc, rcBox.left, rcBox.top, rcBox.right, rcBox.bottom, S(10), S(10));
        SelectObject(hdc, hOldB);
        SelectObject(hdc, hOldP);
        DeleteObject(hSub);
        DeleteObject(hPen);

        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSmall);
        DrawTextW(hdc, metric_lbl[i], -1, &rcLbl, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SetTextColor(hdc, metric_clr[i]);
        SelectObject(hdc, g_fontTitle);
        DrawTextW(hdc, metric_val[i], -1, &rcVal, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    /* 本回合錯題摘要框 */
    {
        RECT rcWrongBox = { cardL, boxY + boxH + S(16), cardR, g_rcMainCard.bottom - S(82) };
        HBRUSH hSub = CreateSolidBrush(CLR_SUBCARD_BG);
        HPEN   hPen = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
        HBRUSH hOldB = (HBRUSH)SelectObject(hdc, hSub);
        HPEN   hOldP = (HPEN)SelectObject(hdc, hPen);

        if (rcWrongBox.bottom > rcWrongBox.top + S(36)) {
            RECT rcTxt = { rcWrongBox.left + S(16), rcWrongBox.top + S(10), rcWrongBox.right - S(16), rcWrongBox.bottom - S(10) };
            RoundRect(hdc, rcWrongBox.left, rcWrongBox.top, rcWrongBox.right, rcWrongBox.bottom, S(10), S(10));
            SelectObject(hdc, hOldB);
            SelectObject(hdc, hOldP);

            if (g_round_wrong_count == 0) {
                SetTextColor(hdc, CLR_SUCCESS);
                SelectObject(hdc, g_fontSub);
                DrawTextW(hdc, L"\x2714 本回合 10 題全部答對，沒有錯題！", -1, &rcTxt, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            } else {
                wchar_t wrong_buf[1024];
                size_t off = (size_t)swprintf(wrong_buf, 1024, L"本回合答錯單字（共 %d 字）：", g_round_wrong_count);
                for (i = 0; i < g_round_wrong_count && off < 920; ++i) {
                    int idx = g_round_wrong_indices[i];
                    if (idx >= 0 && idx < g_vocab.count) {
                        wchar_t eng_w[MAX_ENG_LEN];
                        wchar_t cht_w[MAX_CHT_LEN];
                        Utf8ToWide(g_vocab.words[idx].english, eng_w, MAX_ENG_LEN);
                        Utf8ToWide(g_vocab.words[idx].chinese, cht_w, MAX_CHT_LEN);
                        off += (size_t)swprintf(wrong_buf + off, 1024 - off,
                                                L"%s%s（%s）", (i == 0 ? L"\n" : L"、"), eng_w, cht_w);
                    }
                }
                SetTextColor(hdc, CLR_TEXT_MAIN);
                SelectObject(hdc, g_fontSmall);
                DrawTextW(hdc, wrong_buf, -1, &rcTxt, DT_LEFT | DT_WORDBREAK);
            }
        } else {
            SelectObject(hdc, hOldB);
            SelectObject(hdc, hOldP);
        }
        DeleteObject(hSub);
        DeleteObject(hPen);
    }

    SelectObject(hdc, hOldFont);
}

/* 繪製功能 2 & 3：四選一測驗題目卡片與作答回饋區 */
static void PaintChoiceQuizPage(HDC hdc) {
    const wchar_t* mode_title = (g_current_page == PAGE_CHOICE_CHT_ENG)
        ? L"【中選英】"
        : L"【英選中】";
    HFONT hOldFont;

    if (g_round_finished) {
        PaintRoundSummaryPage(hdc);
        return;
    }

    hOldFont = (HFONT)SelectObject(hdc, g_fontSub);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, CLR_HEADER_BG);
    TextOutW(hdc, g_quiz_title_x, g_quiz_title_y, mode_title, (int)wcslen(mode_title));

    if (!g_choice_has_q) {
        RECT rcEmpty = {
            g_rcMainCard.left + S(40),
            g_rcPromptBox.top + S(40),
            g_rcMainCard.right - S(40),
            g_rcMainCard.bottom - S(40)
        };
        const wchar_t* empty_msg = g_quiz_only_wrong
            ? L"目前還沒有答錯過的單字，無法從錯題池抽題！\n\n請先取消勾選「只考錯過的」，做完測驗累積錯題後即可專門複習。"
            : L"目前「不太會的單字」清單為空，無法從最愛抽題！\n\n請先取消勾選「只考最愛」，或在單字庫點擊 ♡ 加入單字。";
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSub);
        DrawTextW(hdc, empty_msg, -1, &rcEmpty, DT_CENTER | DT_WORDBREAK);
        SelectObject(hdc, hOldFont);
        return;
    }

    PaintRoundProgressBar(hdc);

    {
        RECT rcBox = g_rcPromptBox;
        RECT rcTxt = { rcBox.left + S(132), rcBox.top + S(12), rcBox.right - S(132), rcBox.bottom - S(12) };
        HBRUSH hBox = CreateSolidBrush(CLR_SUBCARD_BG);
        HPEN   hPen = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
        HBRUSH hOldB = (HBRUSH)SelectObject(hdc, hBox);
        HPEN   hOldP = (HPEN)SelectObject(hdc, hPen);
        wchar_t prompt_w[256];

        RoundRect(hdc, rcBox.left, rcBox.top, rcBox.right, rcBox.bottom, S(12), S(12));
        SelectObject(hdc, hOldB);
        SelectObject(hdc, hOldP);
        DeleteObject(hBox);
        DeleteObject(hPen);

        Utf8ToWide(g_choice_q.prompt_text, prompt_w, 256);
        SetTextColor(hdc, CLR_HEADER_BG);
        SelectObject(hdc, g_fontTitle);
        DrawTextW(hdc, prompt_w, -1, &rcTxt, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    if (g_choice_answered && g_choice_q.target_word_index >= 0 && g_choice_q.target_word_index < g_vocab.count) {
        const VocabWord* w = &g_vocab.words[g_choice_q.target_word_index];
        wchar_t eng_w[MAX_ENG_LEN];
        wchar_t cht_w[MAX_CHT_LEN];
        wchar_t ex_w[MAX_EX_LEN];
        wchar_t fb_w[320];
        wchar_t ex_line[MAX_EX_LEN + 32];

        Utf8ToWide(w->english, eng_w, MAX_ENG_LEN);
        Utf8ToWide(w->chinese, cht_w, MAX_CHT_LEN);
        Utf8ToWide(w->example, ex_w,  MAX_EX_LEN);

        if (g_choice_last_correct) {
            swprintf(fb_w, 320, L"\x2714 答對了！ %s — %s", eng_w, cht_w);
            SetTextColor(hdc, CLR_SUCCESS);
        } else {
            swprintf(fb_w, 320, L"\x2718 答錯了！正解：%s — %s（可點右上角 \x2661 加入不太會）", eng_w, cht_w);
            SetTextColor(hdc, CLR_ERROR);
        }
        SelectObject(hdc, g_fontSub);
        DrawTextW(hdc, fb_w, -1, &g_rcFeedback, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

        swprintf(ex_line, MAX_EX_LEN + 32, L"例句：%s", ex_w);
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSmall);
        DrawTextW(hdc, ex_line, -1, &g_rcExample, DT_LEFT | DT_WORDBREAK);
    } else {
        RECT rcTip = g_rcFeedback;
        rcTip.bottom = g_rcExample.bottom;
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSmall);
        DrawTextW(hdc, L"請點選或按鍵盤 1~4 / A~D 作答，作答後按 Enter 進入下一題；不熟的單字可點右上角「\x2661 加入不太會」！",
            -1, &rcTip, DT_LEFT | DT_WORDBREAK);
    }

    SelectObject(hdc, hOldFont);
}

/* 繪製功能 4：看中文拼出英文測驗卡片、三階段遮罩提示與回饋區 */
static void PaintSpellingQuizPage(HDC hdc) {
    HFONT hOldFont;

    if (g_round_finished) {
        PaintRoundSummaryPage(hdc);
        return;
    }

    hOldFont = (HFONT)SelectObject(hdc, g_fontSub);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, CLR_HEADER_BG);
    TextOutW(hdc, g_quiz_title_x, g_quiz_title_y, L"【中拼英】", 5);

    if (!g_spell_has_q) {
        RECT rcEmpty = {
            g_rcMainCard.left + S(40),
            g_rcPromptBox.top + S(40),
            g_rcMainCard.right - S(40),
            g_rcMainCard.bottom - S(40)
        };
        const wchar_t* empty_msg = g_quiz_only_wrong
            ? L"目前還沒有答錯過的單字，無法從錯題池抽題！\n\n請先取消勾選「只考錯過的」，做完測驗累積錯題後即可專門複習。"
            : L"目前「不太會的單字」清單為空，無法從最愛抽題！\n\n請先取消勾選「只考最愛」，或在單字庫點擊 ♡ 加入單字。";
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSub);
        DrawTextW(hdc, empty_msg, -1, &rcEmpty, DT_CENTER | DT_WORDBREAK);
        SelectObject(hdc, hOldFont);
        return;
    }

    PaintRoundProgressBar(hdc);

    {
        RECT rcBox    = g_rcPromptBox;
        int  midY     = (rcBox.top + rcBox.bottom) / 2;
        RECT rcPrompt = { rcBox.left + S(132), rcBox.top + S(10), rcBox.right - S(132), midY + S(2) };
        RECT rcHint   = { rcBox.left + S(20), midY + S(4), rcBox.right - S(20), rcBox.bottom - S(10) };
        HBRUSH hBox   = CreateSolidBrush(CLR_SUBCARD_BG);
        HPEN   hPen   = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
        HBRUSH hOldB  = (HBRUSH)SelectObject(hdc, hBox);
        HPEN   hOldP  = (HPEN)SelectObject(hdc, hPen);
        wchar_t cht_w[MAX_CHT_LEN];
        wchar_t pos_w[MAX_POS_LEN];
        wchar_t prompt_w[256];
        wchar_t hint_w[MAX_ENG_LEN * 2];

        RoundRect(hdc, rcBox.left, rcBox.top, rcBox.right, rcBox.bottom, S(12), S(12));
        SelectObject(hdc, hOldB);
        SelectObject(hdc, hOldP);
        DeleteObject(hBox);
        DeleteObject(hPen);

        Utf8ToWide(g_spell_q.prompt_chinese, cht_w, MAX_CHT_LEN);
        Utf8ToWide(g_spell_q.prompt_pos,     pos_w, MAX_POS_LEN);
        swprintf(prompt_w, 256, L"%s  (%s)", cht_w, pos_w);

        SetTextColor(hdc, CLR_HEADER_BG);
        SelectObject(hdc, g_fontTitle);
        DrawTextW(hdc, prompt_w, -1, &rcPrompt, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        Utf8ToWide(g_spell_q.hint_masked, hint_w, MAX_ENG_LEN * 2);
        SetTextColor(hdc, CLR_PRIMARY);
        SelectObject(hdc, g_fontMono);
        DrawTextW(hdc, hint_w, -1, &rcHint, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    if (g_spell_answered && g_spell_q.target_word_index >= 0 && g_spell_q.target_word_index < g_vocab.count) {
        const VocabWord* w = &g_vocab.words[g_spell_q.target_word_index];
        wchar_t eng_w[MAX_ENG_LEN];
        wchar_t ex_w[MAX_EX_LEN];
        wchar_t fb_w[320];
        wchar_t ex_line[MAX_EX_LEN + 32];

        Utf8ToWide(w->english, eng_w, MAX_ENG_LEN);
        Utf8ToWide(w->example, ex_w,  MAX_EX_LEN);

        if (g_spell_last_correct) {
            swprintf(fb_w, 320, L"\x2714 拼字完全正確！答案就是 %s（按 Enter 進入下一題）", eng_w);
            SetTextColor(hdc, CLR_SUCCESS);
        } else {
            swprintf(fb_w, 320, L"\x2718 拼錯了！正確拼法：%s（可點右上角 \x2661 加入不太會）", eng_w);
            SetTextColor(hdc, CLR_ERROR);
        }
        SelectObject(hdc, g_fontSub);
        DrawTextW(hdc, fb_w, -1, &g_rcFeedback, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

        swprintf(ex_line, MAX_EX_LEN + 32, L"例句：%s", ex_w);
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSmall);
        DrawTextW(hdc, ex_line, -1, &g_rcExample, DT_LEFT | DT_WORDBREAK);
    } else {
        RECT rcTip = g_rcFeedback;
        rcTip.bottom = g_rcExample.bottom;
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSmall);
        DrawTextW(hdc,
            L"請在上方輸入英文單字（不分大小寫），按下 Enter 或「送出答案」即可批改。\n想不出來可點「顯示字母提示」（共三階段提示），或點擊右上角「\x2661 加入不太會」！",
            -1, &rcTip, DT_LEFT | DT_WORDBREAK);
    }

    SelectObject(hdc, hOldFont);
}

/* 繪製頂部標題列、中央內容卡片與對應分頁內容 (於雙緩衝 memDC 上繪製) */
static void PaintMainWindow(HWND hwnd, HDC hdc) {
    RECT rcClient;
    HPEN hBorderPen, hOldPen;
    HBRUSH hOldBrush;
    HFONT hOldFont;

    GetClientRect(hwnd, &rcClient);

    /* 0. 底色背景 */
    FillRect(hdc, &rcClient, g_brushBg);

    /* 1. 頂部深藍標題列 */
    FillRect(hdc, &g_rcHeader, g_brushHdr);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    hOldFont = (HFONT)SelectObject(hdc, g_fontHeader);
    {
        const wchar_t* title = L"TOEIC 多益單字練習 APP";
        TextOutW(hdc, S(24), S(16), title, (int)wcslen(title));
    }

    /* 2. 中央內容白底卡片外框 */
    hBorderPen = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
    hOldPen    = (HPEN)SelectObject(hdc, hBorderPen);
    hOldBrush  = (HBRUSH)SelectObject(hdc, g_brushCard);
    RoundRect(hdc, g_rcMainCard.left, g_rcMainCard.top, g_rcMainCard.right, g_rcMainCard.bottom, S(12), S(12));
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBorderPen);

    /* 3. 依目前頁面繪製內容 */
    switch (g_current_page) {
    case PAGE_VOCAB:
        PaintWordDetailCard(hdc, g_vocab_selected_word,
            g_vocab_only_favorites
                ? L"目前沒有符合的「不太會的單字」。\n\n提示：在單字庫或測驗題目右上角點擊 ♡ 即可加入！"
                : L"找不到符合搜尋條件的單字，請嘗試其他關鍵字。");
        break;
    case PAGE_WRONG_REVIEW:
        PaintWordDetailCard(hdc, g_wrong_selected_word,
            L"太棒了！目前還沒有答錯的單字。\n\n測驗過程中答錯的單字會自動收錄到這裡，方便複習例句與聽發音！");
        break;
    case PAGE_CHOICE_ENG_CHT:
    case PAGE_CHOICE_CHT_ENG:
        PaintChoiceQuizPage(hdc);
        break;
    case PAGE_SPELLING:
        PaintSpellingQuizPage(hdc);
        break;
    }

    SelectObject(hdc, hOldFont);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        g_dpi = QueryWindowDpi(hwnd);
        InitGdiResources();
        CreateLayoutControls(hwnd);
        return 0;

    case WM_SIZE:
        LayoutControls(hwnd);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO* mmi = (MINMAXINFO*)lParam;
        mmi->ptMinTrackSize.x = S(MIN_WIN_WIDTH);
        mmi->ptMinTrackSize.y = S(MIN_WIN_HEIGHT);
        return 0;
    }

    case 0x02E0: /* WM_DPICHANGED：拖移至不同縮放比例螢幕時即時重建銳利字型 */
        g_dpi = HIWORD(wParam);
        if (g_dpi < 96) g_dpi = 96;
        CreateScaledFonts();
        ApplyFontsToControls();
        {
            const RECT* prc = (const RECT*)lParam;
            if (prc) {
                SetWindowPos(hwnd, NULL,
                    prc->left, prc->top,
                    prc->right - prc->left, prc->bottom - prc->top,
                    SWP_NOZORDER | SWP_NOACTIVATE);
            }
        }
        LayoutControls(hwnd);
        InvalidateRect(hwnd, NULL, TRUE);
        return 0;

    case WM_ERASEBKGND:
        return 1; /* 已使用雙緩衝繪製，抑制閃爍 */

    case WM_COMMAND: {
        UINT id   = LOWORD(wParam);
        UINT code = HIWORD(wParam);

        if (id == ID_VOCAB_SEARCH && code == EN_CHANGE) {
            RefreshVocabList(hwnd, g_vocab_selected_word);
            return 0;
        }

        if (id == ID_VOCAB_LIST && code == LBN_SELCHANGE) {
            int sel = (int)SendMessageW(g_hVocabList, LB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < g_vocab_visible_count) {
                g_vocab_selected_word = g_vocab_indices[sel];
                if (g_hVocabHeart) {
                    ShowWindow(g_hVocabHeart, SW_SHOW);
                    InvalidateRect(g_hVocabHeart, NULL, TRUE);
                }
                if (g_hVocabSpeak) {
                    ShowWindow(g_hVocabSpeak, SW_SHOW);
                    InvalidateRect(g_hVocabSpeak, NULL, TRUE);
                }
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }

        if (id == ID_WRONG_LIST && code == LBN_SELCHANGE) {
            int sel = (int)SendMessageW(g_hWrongList, LB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < g_stats.wrong_word_count) {
                g_wrong_selected_word = g_stats.wrong_word_indices[sel];
                if (g_hWrongHeart) {
                    ShowWindow(g_hWrongHeart, SW_SHOW);
                    InvalidateRect(g_hWrongHeart, NULL, TRUE);
                }
                if (g_hWrongSpeak) {
                    ShowWindow(g_hWrongSpeak, SW_SHOW);
                    InvalidateRect(g_hWrongSpeak, NULL, TRUE);
                }
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }

        if (id >= ID_CHOICE_OPT_0 && id <= ID_CHOICE_OPT_3) {
            if (g_choice_has_q && !g_choice_answered) {
                int i;
                int opt = (int)(id - ID_CHOICE_OPT_0);
                g_choice_selected     = opt;
                g_choice_answered     = 1;
                g_choice_last_correct = QuizChoice_CheckAnswer(&g_choice_q, opt);
                QuizStats_Record(&g_stats, g_choice_q.target_word_index, g_choice_last_correct);
                QuizStats_Save(&g_stats, &g_vocab, g_stats_path);
                RecordRoundResult(g_choice_q.target_word_index, g_choice_last_correct);

                for (i = 0; i < CHOICE_COUNT; ++i) {
                    InvalidateRect(g_hChoiceOpts[i], NULL, TRUE);
                }
                /* 中選英作答完畢後解鎖發音按鈕，讓使用者可聆聽正解單字發音 */
                UpdateChoiceSpeakButton();
                InvalidateRect(g_hStatsWrong, NULL, TRUE);
                UpdateHeaderAndStatus();
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }

        switch (id) {
        case ID_NAV_VOCAB:      SwitchPage(hwnd, PAGE_VOCAB, 0); return 0;
        case ID_NAV_FAVORITES:  SwitchPage(hwnd, PAGE_VOCAB, 1); return 0;
        case ID_NAV_ENG_CHT:    SwitchPage(hwnd, PAGE_CHOICE_ENG_CHT, 0); return 0;
        case ID_NAV_CHT_ENG:    SwitchPage(hwnd, PAGE_CHOICE_CHT_ENG, 0); return 0;
        case ID_NAV_SPELLING:   SwitchPage(hwnd, PAGE_SPELLING, 0); return 0;

        case ID_VOCAB_CLEAR:
            if (g_hVocabSearch) {
                SetWindowTextW(g_hVocabSearch, L"");
            }
            return 0;

        case ID_VOCAB_SORT:
            g_vocab_sort_mode = (g_vocab_sort_mode == SORT_BY_ID) ? SORT_BY_ALPHA_AZ : SORT_BY_ID;
            SetWindowTextW(g_hVocabSort,
                (g_vocab_sort_mode == SORT_BY_ALPHA_AZ) ? L"排序：A-Z 字母" : L"排序：預設編號");
            InvalidateRect(g_hVocabSort, NULL, TRUE);
            RefreshVocabList(hwnd, g_vocab_selected_word);
            return 0;

        case ID_VOCAB_HEART:
            if (g_vocab_selected_word >= 0 && g_vocab_selected_word < g_vocab.count) {
                Favorite_Toggle(&g_vocab, g_vocab_selected_word);
                RefreshVocabList(hwnd, g_vocab_selected_word);
            }
            return 0;

        case ID_VOCAB_SPEAK:
            if (g_vocab_selected_word >= 0 && g_vocab_selected_word < g_vocab.count) {
                SpeakEnglishWord(g_vocab.words[g_vocab_selected_word].english);
            }
            return 0;

        case ID_CHOICE_SPEAK:
            if (CanSpeakCurrentChoice() &&
                g_choice_q.target_word_index >= 0 &&
                g_choice_q.target_word_index < g_vocab.count) {
                SpeakEnglishWord(g_vocab.words[g_choice_q.target_word_index].english);
            }
            return 0;

        case ID_QUIZ_HEART: {
            int w_idx = GetCurrentQuizWordIndex();
            if (w_idx >= 0 && w_idx < g_vocab.count) {
                Favorite_Toggle(&g_vocab, w_idx);
                InvalidateRect(g_hQuizHeart, NULL, TRUE);
                UpdateHeaderAndStatus();
            }
            return 0;
        }

        case ID_QUIZ_ONLY_FAV:
            g_quiz_only_favorites = !g_quiz_only_favorites;
            if (g_quiz_only_favorites) {
                g_quiz_only_wrong = 0; /* 與「只考錯過的」互斥，避免範圍混淆 */
            }
            InvalidateRect(g_hQuizOnlyFav,   NULL, TRUE);
            InvalidateRect(g_hQuizOnlyWrong, NULL, TRUE);
            ResetRoundState();
            if (g_current_page == PAGE_CHOICE_ENG_CHT || g_current_page == PAGE_CHOICE_CHT_ENG) {
                LoadNextChoiceQuestion(hwnd);
            } else if (g_current_page == PAGE_SPELLING) {
                LoadNextSpellQuestion(hwnd);
            }
            return 0;

        case ID_QUIZ_ONLY_WRONG:
            g_quiz_only_wrong = !g_quiz_only_wrong;
            if (g_quiz_only_wrong) {
                g_quiz_only_favorites = 0; /* 與「只考最愛」互斥 */
            }
            InvalidateRect(g_hQuizOnlyFav,   NULL, TRUE);
            InvalidateRect(g_hQuizOnlyWrong, NULL, TRUE);
            ResetRoundState();
            if (g_current_page == PAGE_CHOICE_ENG_CHT || g_current_page == PAGE_CHOICE_CHT_ENG) {
                LoadNextChoiceQuestion(hwnd);
            } else if (g_current_page == PAGE_SPELLING) {
                LoadNextSpellQuestion(hwnd);
            }
            return 0;

        case ID_STATS_RESET:
            QuizStats_Reset(&g_stats);
            QuizStats_Save(&g_stats, &g_vocab, g_stats_path);
            InvalidateRect(g_hStatsWrong, NULL, TRUE);
            UpdateHeaderAndStatus();
            if (g_quiz_only_wrong) {
                ResetRoundState();
                if (g_current_page == PAGE_CHOICE_ENG_CHT || g_current_page == PAGE_CHOICE_CHT_ENG) {
                    LoadNextChoiceQuestion(hwnd);
                } else if (g_current_page == PAGE_SPELLING) {
                    LoadNextSpellQuestion(hwnd);
                }
            }
            return 0;

        case ID_STATS_WRONG:
            if (g_current_page != PAGE_WRONG_REVIEW) {
                g_wrong_return_page = g_current_page;
            }
            SwitchPage(hwnd, PAGE_WRONG_REVIEW, 0);
            return 0;

        case ID_WRONG_BACK:
            SwitchPage(hwnd, g_wrong_return_page, 0);
            return 0;

        case ID_WRONG_SPEAK:
            if (g_wrong_selected_word >= 0 && g_wrong_selected_word < g_vocab.count) {
                SpeakEnglishWord(g_vocab.words[g_wrong_selected_word].english);
            }
            return 0;

        case ID_WRONG_HEART:
            if (g_wrong_selected_word >= 0 && g_wrong_selected_word < g_vocab.count) {
                Favorite_Toggle(&g_vocab, g_wrong_selected_word);
                RefreshWrongReviewList(hwnd, g_wrong_selected_word);
            }
            return 0;

        case ID_SPELL_HINT:
            if (g_spell_has_q && !g_spell_answered) {
                QuizSpell_NextHint(&g_vocab, &g_spell_q);
                InvalidateRect(hwnd, NULL, FALSE);
                SetFocus(g_hSpellInput);
            }
            return 0;

        case ID_SPELL_SUBMIT:
            SubmitSpellAnswer(hwnd);
            InvalidateRect(g_hStatsWrong, NULL, TRUE);
            return 0;

        case ID_SPELL_SPEAK:
            if (g_spell_has_q &&
                g_spell_q.target_word_index >= 0 &&
                g_spell_q.target_word_index < g_vocab.count) {
                SpeakEnglishWord(g_vocab.words[g_spell_q.target_word_index].english);
                SetFocus(g_hSpellInput);
            }
            return 0;

        case ID_QUIZ_NEXT:
            if (g_round_answered >= ROUND_TOTAL_QUESTIONS) {
                EnterRoundSummaryPage(hwnd);
                return 0;
            }
            if (g_current_page == PAGE_CHOICE_ENG_CHT || g_current_page == PAGE_CHOICE_CHT_ENG) {
                if (g_choice_answered && g_round_index < ROUND_TOTAL_QUESTIONS) {
                    g_round_index++;
                }
                LoadNextChoiceQuestion(hwnd);
            } else if (g_current_page == PAGE_SPELLING) {
                if (g_spell_answered && g_round_index < ROUND_TOTAL_QUESTIONS) {
                    g_round_index++;
                }
                LoadNextSpellQuestion(hwnd);
            }
            return 0;

        case ID_ROUND_RESTART:
            ResetRoundState();
            if (g_current_page == PAGE_CHOICE_ENG_CHT || g_current_page == PAGE_CHOICE_CHT_ENG) {
                LoadNextChoiceQuestion(hwnd);
            } else if (g_current_page == PAGE_SPELLING) {
                LoadNextSpellQuestion(hwnd);
            }
            return 0;

        case ID_ROUND_TO_VOCAB:
            SwitchPage(hwnd, PAGE_VOCAB, 0);
            return 0;
        }
        break;
    }

    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT* dis = (const DRAWITEMSTRUCT*)lParam;
        if (dis && dis->CtlType == ODT_BUTTON) {
            DrawOwnerButton(dis);
            return TRUE;
        }
        break;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        HWND hCtrl    = (HWND)lParam;
        if (hCtrl == g_hVocabSearchLbl || hCtrl == g_hVocabCount || hCtrl == g_hWrongCount) {
            SetTextColor(hdcStatic, CLR_TEXT_MUTED);
            SetBkColor(hdcStatic, CLR_CARD_BG);
            return (INT_PTR)g_brushCard;
        }
        SetTextColor(hdcStatic, CLR_TEXT_MUTED);
        SetBkColor(hdcStatic, CLR_BG_MAIN);
        return (INT_PTR)g_brushBg;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        int w, h;
        GetClientRect(hwnd, &rc);
        w = rc.right - rc.left;
        h = rc.bottom - rc.top;
        if (w > 0 && h > 0) {
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
            HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);
            PaintMainWindow(hwnd, memDC);
            BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
            SelectObject(memDC, oldBmp);
            DeleteObject(memBmp);
            DeleteDC(memDC);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        CleanupTtsVoice();
        CleanupGdiResources();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

/*
 * 選擇題鍵盤快捷作答處理 (功能 2 英選中 & 功能 3 中選英)
 * - 未作答時：按 1~4 (含九宮格數字鍵) 或 A~D 直接選擇對應選項
 * - 已作答時：按 Enter 進入下一題
 * - 防呆：只在選擇題頁生效，且焦點在搜尋框或拼字輸入框時絕不攔截打字
 * 回傳 1 代表此按鍵已由快捷鍵處理，回傳 0 代表交由原本視窗訊息繼續處理
 */
static int HandleChoiceKeyboardShortcut(HWND hwnd, WPARAM key, LPARAM lParam) {
    HWND hFocus;
    int opt = -1;

    /* 僅在「英文選中文」與「中文選英文」且目前有題目、尚未進入結算頁時啟用 */
    if (g_current_page != PAGE_CHOICE_ENG_CHT && g_current_page != PAGE_CHOICE_CHT_ENG) {
        return 0;
    }
    if (!g_choice_has_q || g_round_finished) {
        return 0;
    }

    /* 焦點在任何文字輸入框 (搜尋框 / 拼字輸入框) 時不攔截，避免干擾打字 */
    hFocus = GetFocus();
    if (hFocus == g_hVocabSearch || hFocus == g_hSpellInput) {
        return 0;
    }

    /* 忽略 Ctrl / Alt 組合鍵與長按自動連發 (bit 30) */
    if ((GetKeyState(VK_CONTROL) & 0x8000) || (GetKeyState(VK_MENU) & 0x8000)) {
        return 0;
    }
    if ((lParam & 0x40000000) != 0) {
        return 0;
    }

    /* 作答完畢後：按 Enter 跳下一題 */
    if (key == VK_RETURN) {
        if (g_choice_answered) {
            SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(ID_QUIZ_NEXT, BN_CLICKED), 0);
            return 1;
        }
        return 0;
    }

    /* 尚未作答時：按 1~4 或 A~D 選取對應答案 (0 ~ 3) */
    if (!g_choice_answered) {
        switch (key) {
        case '1': case VK_NUMPAD1: case 'A': opt = 0; break;
        case '2': case VK_NUMPAD2: case 'B': opt = 1; break;
        case '3': case VK_NUMPAD3: case 'C': opt = 2; break;
        case '4': case VK_NUMPAD4: case 'D': opt = 3; break;
        default: break;
        }
        if (opt >= 0) {
            SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(ID_CHOICE_OPT_0 + opt, BN_CLICKED), 0);
            return 1;
        }
    }

    return 0;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR lpCmdLine, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"ToeicAppWindowClass";
    WNDCLASSW wc;
    HWND hwnd;
    MSG msg;
    int screen_w, screen_h, init_w, init_h, pos_x, pos_y;

    (void)hPrevInstance;
    (void)lpCmdLine;

    /* 第一時間啟用 Per-Monitor V2 HiDPI 感知，確保高解析度螢幕文字完全銳利 */
    EnableHiDpiAwareness();
    g_dpi = QueryWindowDpi(NULL);

    /* 初始化 COM，供 Windows SAPI 英文語音朗讀使用 */
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    if (Favorite_LoadFromJson(&g_vocab, "data/toeic_words.json") <= 0) {
        MessageBoxW(
            NULL,
            L"無法載入多益單字題庫（data/toeic_words.json）！\n\n"
            L"可能原因：\n"
            L"1. 找不到 data/toeic_words.json 題庫檔案\n"
            L"2. 題庫檔案為空或 JSON 格式損壞\n\n"
            L"請確認題庫檔案存在且格式正確後再重新啟動程式。",
            L"題庫載入失敗",
            MB_OK | MB_ICONERROR
        );
        CoUninitialize();
        return 1;
    }
    BuildSiblingFilePath(g_vocab.file_path, "stats.txt", g_stats_path, sizeof(g_stats_path));
    QuizChoice_Init();
    /* 啟動時從同資料夾的 stats.txt 讀回最高連對與歷史錯題 (不存在時會自動重置為 0) */
    QuizStats_Load(&g_stats, &g_vocab, g_stats_path);

    ZeroMemory(&wc, sizeof(wc));
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;

    RegisterClassW(&wc);

    screen_w = GetSystemMetrics(SM_CXSCREEN);
    screen_h = GetSystemMetrics(SM_CYSCREEN);
    init_w   = S(BASE_WIN_WIDTH);
    init_h   = S(BASE_WIN_HEIGHT);
    if (init_w > screen_w - 60) init_w = screen_w - 60;
    if (init_h > screen_h - 80) init_h = screen_h - 80;
    pos_x = (screen_w - init_w) / 2;
    pos_y = (screen_h - init_h) / 2;
    if (pos_x < 0) pos_x = 0;
    if (pos_y < 0) pos_y = 0;

    hwnd = CreateWindowExW(
        0, CLASS_NAME, L"TOEIC 多益單字練習 APP",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        pos_x, pos_y, init_w, init_h,
        NULL, NULL, hInstance, NULL
    );

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        /* 全域快捷鍵：任意焦點下按 F11 切換全螢幕，Esc 退出全螢幕 */
        if (msg.message == WM_KEYDOWN) {
            if (msg.wParam == VK_F11) {
                ToggleFullscreen(hwnd);
                continue;
            }
            if (msg.wParam == VK_ESCAPE && g_is_fullscreen) {
                ToggleFullscreen(hwnd);
                continue;
            }
            if (HandleChoiceKeyboardShortcut(hwnd, msg.wParam, msg.lParam)) {
                continue;
            }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CoUninitialize();
    return (int)msg.wParam;
}
