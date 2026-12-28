#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <string.h>
#include "common.h"
#include "favorite.h"
#include "vocab_bank.h"
#include "quiz_choice.h"
#include "quiz_spell.h"
#include "quiz_stats.h"

/*
 * [組長負責模組] src/main.c
 * 課外延伸技術一：Win32 API / GDI 圖形化視窗介面 (自訂字型、BS_OWNERDRAW 圓角按鈕與愛心繪製、即時搜尋清單)
 * 課堂技術應用：switch-case 頁面與事件狀態機、全域結構管理、指標與陣列
 */

/* 視窗固定尺寸 */
#define APP_WIN_WIDTH   940
#define APP_WIN_HEIGHT  640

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
    ID_VOCAB_HEART
};

/* 應用程式頁面列舉 */
typedef enum {
    PAGE_VOCAB = 0,          /* 功能 1：直接看單字庫 (全部 / 不太會的單字) */
    PAGE_CHOICE_ENG_CHT = 1, /* 功能 2：英文選中文 */
    PAGE_CHOICE_CHT_ENG = 2, /* 功能 3：中文選英文 */
    PAGE_SPELLING       = 3  /* 功能 4：中文拼出英文 */
} AppPage;

/* 全域核心狀態 */
static VocabList     g_vocab;
static QuizStats     g_stats;
static AppPage       g_current_page         = PAGE_VOCAB;
static int           g_vocab_only_favorites = 0;
static VocabSortMode g_vocab_sort_mode      = SORT_BY_ID;
static int           g_vocab_indices[MAX_WORDS];
static int           g_vocab_visible_count  = 0;
static int           g_vocab_selected_word  = -1;

/* GDI 字型與畫刷資源 */
static HFONT  g_fontHeader = NULL;
static HFONT  g_fontTitle  = NULL;
static HFONT  g_fontSub    = NULL;
static HFONT  g_fontNormal = NULL;
static HFONT  g_fontSmall  = NULL;
static HFONT  g_fontHeart  = NULL;
static HBRUSH g_brushBg    = NULL;
static HBRUSH g_brushCard  = NULL;

/* 導覽列與狀態列控制項 */
static HWND g_hNavVocab  = NULL;
static HWND g_hNavEngCht = NULL;
static HWND g_hNavChtEng = NULL;
static HWND g_hNavSpell  = NULL;
static HWND g_hNavFav    = NULL;
static HWND g_hStatus    = NULL;

/* 功能 1：單字庫頁控制項 */
static HWND g_hVocabSearchLbl = NULL;
static HWND g_hVocabSearch    = NULL;
static HWND g_hVocabClear     = NULL;
static HWND g_hVocabSort      = NULL;
static HWND g_hVocabCount     = NULL;
static HWND g_hVocabList      = NULL;
static HWND g_hVocabHeart     = NULL;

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

/* 建立現代化微軟正黑體 GDI 字型與畫刷 */
static void InitGdiResources(void) {
    g_fontHeader = CreateFontW(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_fontTitle = CreateFontW(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_fontSub = CreateFontW(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_fontNormal = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_fontSmall = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_fontHeart = CreateFontW(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Segoe UI Symbol");

    g_brushBg   = CreateSolidBrush(CLR_BG_MAIN);
    g_brushCard = CreateSolidBrush(CLR_CARD_BG);
}

static void CleanupGdiResources(void) {
    if (g_fontHeader) DeleteObject(g_fontHeader);
    if (g_fontTitle)  DeleteObject(g_fontTitle);
    if (g_fontSub)    DeleteObject(g_fontSub);
    if (g_fontNormal) DeleteObject(g_fontNormal);
    if (g_fontSmall)  DeleteObject(g_fontSmall);
    if (g_fontHeart)  DeleteObject(g_fontHeart);
    if (g_brushBg)    DeleteObject(g_brushBg);
    if (g_brushCard)  DeleteObject(g_brushCard);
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
        swprintf(status_text, 256,
            L"  題庫總單字：%d 字   |   \x2665 不太會的單字：%d 字   |   資料檔案：data/toeic_words.json",
            g_vocab.count, fav_count);
        SetWindowTextW(g_hStatus, status_text);
    }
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

    /* 呼叫組員 A 的 VocabBank_Query 進行篩選、關鍵字搜尋與排序 */
    g_vocab_visible_count = VocabBank_Query(
        &g_vocab,
        filter_mode,
        kw_utf8,
        g_vocab_sort_mode,
        g_vocab_indices,
        MAX_WORDS
    );

    SendMessageW(g_hVocabList, LB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_vocab_visible_count; ++i) {
        int word_idx = g_vocab_indices[i];
        char row_utf8[320];
        wchar_t row_wide[320];

        /* 呼叫組員 A 的 VocabBank_FormatRow 格式化顯示列 */
        VocabBank_FormatRow(&g_vocab.words[word_idx], row_utf8, sizeof(row_utf8));
        Utf8ToWide(row_utf8, row_wide, 320);
        SendMessageW(g_hVocabList, LB_ADDSTRING, 0, (LPARAM)row_wide);

        if (word_idx == keep_word_index) {
            new_sel = i;
        }
    }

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

    UpdateHeaderAndStatus();
    InvalidateRect(hwnd, NULL, TRUE);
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

/* 使用 Win32 GDI 自繪圓角現代化按鈕與愛心按鈕 (WM_DRAWITEM) */
static void DrawOwnerButton(const DRAWITEMSTRUCT* dis) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    UINT id = dis->CtlID;
    int is_pressed = (dis->itemState & ODS_SELECTED) != 0;
    int is_active  = IsNavButtonActive(id);
    COLORREF fill_clr    = CLR_CARD_BG;
    COLORREF border_clr  = CLR_CARD_BORDER;
    COLORREF text_clr    = CLR_TEXT_MAIN;
    HBRUSH   parent_bg   = g_brushBg;
    HFONT    use_font    = g_fontNormal;
    HBRUSH hBrush, hOldBrush;
    HPEN hPen, hOldPen;
    HFONT hOldFont;
    wchar_t text[128];

    if (id == ID_VOCAB_HEART) {
        int is_fav = (g_vocab_selected_word >= 0 && g_vocab_selected_word < g_vocab.count)
            ? g_vocab.words[g_vocab_selected_word].is_favorite : 0;
        parent_bg  = CreateSolidBrush(CLR_SUBCARD_BG);
        use_font   = g_fontHeart;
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
    } else if (id == ID_NAV_FAVORITES) {
        GetWindowTextW(dis->hwndItem, text, 128);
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
        GetWindowTextW(dis->hwndItem, text, 128);
        if (is_active) {
            fill_clr   = CLR_PRIMARY;
            border_clr = CLR_PRIMARY_DARK;
            text_clr   = RGB(255, 255, 255);
        }
    } else {
        /* 卡片內部工具按鈕 (清除、排序切換) */
        parent_bg = g_brushCard;
        use_font  = g_fontSmall;
        GetWindowTextW(dis->hwndItem, text, 128);
        if (id == ID_VOCAB_SORT && g_vocab_sort_mode == SORT_BY_ALPHA_AZ) {
            fill_clr   = RGB(239, 246, 255);
            border_clr = CLR_PRIMARY;
            text_clr   = CLR_PRIMARY_DARK;
        }
    }

    if (is_pressed) {
        OffsetRect(&rc, 1, 1);
    }

    FillRect(hdc, &dis->rcItem, parent_bg);
    if (id == ID_VOCAB_HEART) {
        DeleteObject(parent_bg);
    }

    hBrush = CreateSolidBrush(fill_clr);
    hPen   = CreatePen(PS_SOLID, 1, border_clr);
    hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    hOldPen   = (HPEN)SelectObject(hdc, hPen);

    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 10, 10);

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, text_clr);
    hOldFont = (HFONT)SelectObject(hdc, use_font);
    DrawTextW(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, hOldFont);
}

/* 切換應用程式頁面 */
static void SwitchPage(HWND hwnd, AppPage page, int only_fav_vocab) {
    g_current_page = page;
    g_vocab_only_favorites = only_fav_vocab;

    ShowVocabControls(page == PAGE_VOCAB);
    if (page == PAGE_VOCAB) {
        RefreshVocabList(hwnd, g_vocab_selected_word);
    }

    InvalidateRect(g_hNavVocab, NULL, TRUE);
    InvalidateRect(g_hNavEngCht, NULL, TRUE);
    InvalidateRect(g_hNavChtEng, NULL, TRUE);
    InvalidateRect(g_hNavSpell, NULL, TRUE);
    InvalidateRect(g_hNavFav, NULL, TRUE);
    InvalidateRect(hwnd, NULL, TRUE);
}

/* 建立頂部導覽列、功能 1 單字庫控制項與底部狀態列 */
static void CreateLayoutControls(HWND hwnd) {
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
    int y_nav = 68;
    int btn_h = 38;

    /* 頂部 5 顆導覽按鈕 */
    g_hNavVocab = CreateWindowW(L"BUTTON", L"1. 單字庫瀏覽",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        24, y_nav, 155, btn_h, hwnd, (HMENU)(INT_PTR)ID_NAV_VOCAB, hInst, NULL);

    g_hNavEngCht = CreateWindowW(L"BUTTON", L"2. 英文選中文",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        190, y_nav, 155, btn_h, hwnd, (HMENU)(INT_PTR)ID_NAV_ENG_CHT, hInst, NULL);

    g_hNavChtEng = CreateWindowW(L"BUTTON", L"3. 中文選英文",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        356, y_nav, 155, btn_h, hwnd, (HMENU)(INT_PTR)ID_NAV_CHT_ENG, hInst, NULL);

    g_hNavSpell = CreateWindowW(L"BUTTON", L"4. 中文拼英文",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        522, y_nav, 155, btn_h, hwnd, (HMENU)(INT_PTR)ID_NAV_SPELLING, hInst, NULL);

    g_hNavFav = CreateWindowW(L"BUTTON", L"\x2665 不太會的單字 (0)",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        694, y_nav, 206, btn_h, hwnd, (HMENU)(INT_PTR)ID_NAV_FAVORITES, hInst, NULL);

    /* 功能 1：單字庫搜尋列、排序按鈕、清單與右側詳情愛心按鈕 */
    g_hVocabSearchLbl = CreateWindowW(L"STATIC", L"搜尋單字：",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
        42, 138, 76, 28, hwnd, (HMENU)(INT_PTR)ID_VOCAB_SEARCH_LBL, hInst, NULL);
    SendMessageW(g_hVocabSearchLbl, WM_SETFONT, (WPARAM)g_fontSmall, TRUE);

    g_hVocabSearch = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_LEFT | ES_AUTOHSCROLL,
        120, 138, 224, 28, hwnd, (HMENU)(INT_PTR)ID_VOCAB_SEARCH, hInst, NULL);
    SendMessageW(g_hVocabSearch, WM_SETFONT, (WPARAM)g_fontNormal, TRUE);

    g_hVocabClear = CreateWindowW(L"BUTTON", L"清除",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        352, 138, 56, 28, hwnd, (HMENU)(INT_PTR)ID_VOCAB_CLEAR, hInst, NULL);

    g_hVocabSort = CreateWindowW(L"BUTTON", L"排序：預設編號",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        418, 138, 146, 28, hwnd, (HMENU)(INT_PTR)ID_VOCAB_SORT, hInst, NULL);

    g_hVocabCount = CreateWindowW(L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_CENTERIMAGE,
        572, 138, 308, 28, hwnd, (HMENU)(INT_PTR)ID_VOCAB_COUNT, hInst, NULL);
    SendMessageW(g_hVocabCount, WM_SETFONT, (WPARAM)g_fontSmall, TRUE);

    g_hVocabList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
        42, 178, 444, 358, hwnd, (HMENU)(INT_PTR)ID_VOCAB_LIST, hInst, NULL);
    SendMessageW(g_hVocabList, WM_SETFONT, (WPARAM)g_fontNormal, TRUE);

    g_hVocabHeart = CreateWindowW(L"BUTTON", L"\x2661",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        822, 194, 46, 40, hwnd, (HMENU)(INT_PTR)ID_VOCAB_HEART, hInst, NULL);

    /* 底部狀態列 */
    g_hStatus = CreateWindowW(L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
        0, APP_WIN_HEIGHT - 68, APP_WIN_WIDTH, 30, hwnd, (HMENU)(INT_PTR)ID_STATUS_BAR, hInst, NULL);
    SendMessageW(g_hStatus, WM_SETFONT, (WPARAM)g_fontSmall, TRUE);

    RefreshVocabList(hwnd, -1);
}

/* 繪製功能 1 右側的「單字詳情卡片」(含英文、詞性、中文解釋與商用例句) */
static void PaintVocabDetailCard(HDC hdc) {
    RECT rcDetail = { 504, 178, 882, 536 };
    HBRUSH hSubBrush = CreateSolidBrush(CLR_SUBCARD_BG);
    HPEN   hPen      = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hSubBrush);
    HPEN   hOldPen   = (HPEN)SelectObject(hdc, hPen);
    HFONT  hOldFont  = (HFONT)SelectObject(hdc, g_fontNormal);

    RoundRect(hdc, rcDetail.left, rcDetail.top, rcDetail.right, rcDetail.bottom, 12, 12);
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hSubBrush);
    DeleteObject(hPen);

    SetBkMode(hdc, TRANSPARENT);

    if (g_vocab_selected_word < 0 || g_vocab_selected_word >= g_vocab.count) {
        RECT rcEmpty = { 526, 290, 860, 420 };
        const wchar_t* msg = g_vocab_only_favorites
            ? L"目前沒有符合的「不太會的單字」。\n\n提示：在單字庫或測驗題目右上角點擊 ♡ 即可加入！"
            : L"找不到符合搜尋條件的單字，請嘗試其他關鍵字。";
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontNormal);
        DrawTextW(hdc, msg, -1, &rcEmpty, DT_CENTER | DT_WORDBREAK);
        SelectObject(hdc, hOldFont);
        return;
    }

    {
        const VocabWord* w = &g_vocab.words[g_vocab_selected_word];
        wchar_t eng_w[MAX_ENG_LEN];
        wchar_t pos_w[MAX_POS_LEN];
        wchar_t cht_w[MAX_CHT_LEN];
        wchar_t ex_w[MAX_EX_LEN];
        wchar_t meta_w[128];
        RECT rcEng  = { 524, 194, 814, 236 };
        RECT rcMeta = { 524, 240, 862, 266 };
        RECT rcCht  = { 524, 304, 862, 372 };
        RECT rcEx   = { 524, 412, 862, 518 };

        Utf8ToWide(w->english, eng_w, MAX_ENG_LEN);
        Utf8ToWide(w->pos,     pos_w, MAX_POS_LEN);
        Utf8ToWide(w->chinese, cht_w, MAX_CHT_LEN);
        Utf8ToWide(w->example, ex_w,  MAX_EX_LEN);

        /* 英文大標題 */
        SetTextColor(hdc, CLR_HEADER_BG);
        SelectObject(hdc, g_fontTitle);
        DrawTextW(hdc, eng_w, -1, &rcEng, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        /* 詞性 + 最愛狀態標註 */
        swprintf(meta_w, 128, L"詞性：%s   |   %s",
            pos_w,
            w->is_favorite ? L"\x2665 已收錄至不太會的單字" : L"\x2661 尚未收錄最愛");
        SetTextColor(hdc, w->is_favorite ? CLR_HEART_RED : CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSmall);
        DrawTextW(hdc, meta_w, -1, &rcMeta, DT_LEFT | DT_SINGLELINE);

        /* 分隔線 */
        {
            HPEN hDiv = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
            HPEN hPrev = (HPEN)SelectObject(hdc, hDiv);
            MoveToEx(hdc, 524, 272, NULL);
            LineTo(hdc, 862, 272);
            SelectObject(hdc, hPrev);
            DeleteObject(hDiv);
        }

        /* 中文解釋區 */
        SetTextColor(hdc, CLR_PRIMARY_DARK);
        SelectObject(hdc, g_fontSmall);
        TextOutW(hdc, 524, 282, L"【中文解釋】", 6);

        SetTextColor(hdc, CLR_TEXT_MAIN);
        SelectObject(hdc, g_fontSub);
        DrawTextW(hdc, cht_w, -1, &rcCht, DT_LEFT | DT_WORDBREAK);

        /* 多益例句區 */
        SetTextColor(hdc, CLR_PRIMARY_DARK);
        SelectObject(hdc, g_fontSmall);
        TextOutW(hdc, 524, 386, L"【多益商用例句】", 8);

        SetTextColor(hdc, CLR_TEXT_MAIN);
        SelectObject(hdc, g_fontNormal);
        DrawTextW(hdc, ex_w, -1, &rcEx, DT_LEFT | DT_WORDBREAK);
    }

    SelectObject(hdc, hOldFont);
}

/* 繪製頂部標題列、中央內容卡片與對應分頁內容 */
static void PaintMainWindow(HWND hwnd, HDC hdc) {
    RECT rcClient, rcHeader, rcCard;
    HBRUSH hHeaderBrush;
    HPEN hBorderPen, hOldPen;
    HBRUSH hOldBrush;
    HFONT hOldFont;

    GetClientRect(hwnd, &rcClient);

    /* 1. 頂部深藍標題列 */
    rcHeader.left = 0;
    rcHeader.top = 0;
    rcHeader.right = rcClient.right;
    rcHeader.bottom = 54;
    hHeaderBrush = CreateSolidBrush(CLR_HEADER_BG);
    FillRect(hdc, &rcHeader, hHeaderBrush);
    DeleteObject(hHeaderBrush);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    hOldFont = (HFONT)SelectObject(hdc, g_fontHeader);
    TextOutW(hdc, 24, 15, L"TOEIC 多益單字練習 APP", 15);

    SetTextColor(hdc, RGB(191, 219, 254));
    SelectObject(hdc, g_fontSmall);
    TextOutW(hdc, 290, 20, L"C 語言期末專題  |  Win32 GUI + cJSON", 27);

    /* 2. 中央內容白底卡片外框 */
    rcCard.left   = 24;
    rcCard.top    = 120;
    rcCard.right  = rcClient.right - 24;
    rcCard.bottom = rcClient.bottom - 42;

    hBorderPen = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
    hOldPen    = (HPEN)SelectObject(hdc, hBorderPen);
    hOldBrush  = (HBRUSH)SelectObject(hdc, g_brushCard);
    RoundRect(hdc, rcCard.left, rcCard.top, rcCard.right, rcCard.bottom, 12, 12);
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBorderPen);

    /* 3. 依目前頁面繪製內容 */
    if (g_current_page == PAGE_VOCAB) {
        PaintVocabDetailCard(hdc);
    } else {
        const wchar_t* page_hint = L"";
        switch (g_current_page) {
        case PAGE_CHOICE_ENG_CHT:
            page_hint = L"【功能 2】英文選中文測驗介面（將於組長第三段落實作並整合右上角愛心）";
            break;
        case PAGE_CHOICE_CHT_ENG:
            page_hint = L"【功能 3】中文選英文測驗介面（將於組長第三段落實作並整合右上角愛心）";
            break;
        case PAGE_SPELLING:
            page_hint = L"【功能 4】看中文拼出英文介面（將於組長第三段落實作並整合右上角愛心）";
            break;
        default:
            break;
        }
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontNormal);
        TextOutW(hdc, 56, 168, page_hint, (int)wcslen(page_hint));
    }

    SelectObject(hdc, hOldFont);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        InitGdiResources();
        CreateLayoutControls(hwnd);
        return 0;

    case WM_COMMAND: {
        UINT id   = LOWORD(wParam);
        UINT code = HIWORD(wParam);

        /* 搜尋輸入框文字變動時即時篩選 */
        if (id == ID_VOCAB_SEARCH && code == EN_CHANGE) {
            RefreshVocabList(hwnd, g_vocab_selected_word);
            return 0;
        }

        /* 單字庫清單點擊切換目前預覽單字 */
        if (id == ID_VOCAB_LIST && code == LBN_SELCHANGE) {
            int sel = (int)SendMessageW(g_hVocabList, LB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < g_vocab_visible_count) {
                g_vocab_selected_word = g_vocab_indices[sel];
                if (g_hVocabHeart) {
                    ShowWindow(g_hVocabHeart, SW_SHOW);
                    InvalidateRect(g_hVocabHeart, NULL, TRUE);
                }
                InvalidateRect(hwnd, NULL, TRUE);
            }
            return 0;
        }

        switch (id) {
        case ID_NAV_VOCAB:     SwitchPage(hwnd, PAGE_VOCAB, 0); return 0;
        case ID_NAV_FAVORITES: SwitchPage(hwnd, PAGE_VOCAB, 1); return 0;
        case ID_NAV_ENG_CHT:   SwitchPage(hwnd, PAGE_CHOICE_ENG_CHT, 0); return 0;
        case ID_NAV_CHT_ENG:   SwitchPage(hwnd, PAGE_CHOICE_CHT_ENG, 0); return 0;
        case ID_NAV_SPELLING:  SwitchPage(hwnd, PAGE_SPELLING, 0); return 0;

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
        if (hCtrl == g_hVocabSearchLbl || hCtrl == g_hVocabCount) {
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
        PaintMainWindow(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        CleanupGdiResources();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR lpCmdLine, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"ToeicAppWindowClass";
    WNDCLASSW wc;
    HWND hwnd;
    MSG msg;
    int screen_w, screen_h, pos_x, pos_y;

    (void)hPrevInstance;
    (void)lpCmdLine;

    Favorite_LoadFromJson(&g_vocab, "data/toeic_words.json");
    QuizChoice_Init();
    QuizStats_Reset(&g_stats);

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(CLR_BG_MAIN);

    RegisterClassW(&wc);

    screen_w = GetSystemMetrics(SM_CXSCREEN);
    screen_h = GetSystemMetrics(SM_CYSCREEN);
    pos_x = (screen_w - APP_WIN_WIDTH) / 2;
    pos_y = (screen_h - APP_WIN_HEIGHT) / 2;
    if (pos_x < 0) pos_x = 0;
    if (pos_y < 0) pos_y = 0;

    hwnd = CreateWindowExW(
        0, CLASS_NAME, L"TOEIC 多益單字練習 APP",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        pos_x, pos_y, APP_WIN_WIDTH, APP_WIN_HEIGHT,
        NULL, NULL, hInstance, NULL
    );

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    DeleteObject(wc.hbrBackground);
    return (int)msg.wParam;
}
