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
 * 課外延伸技術一：Win32 API / GDI 圖形化視窗介面 (自訂字型、BS_OWNERDRAW 圓角按鈕與愛心按鈕、輸入框子類化)
 * 課外延伸技術二：串接 cJSON (透過 favorite.h 即時將右上角愛心收藏狀態寫回 JSON 檔)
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

    /* 功能 2、3、4、5：測驗共用、選擇題與拼字控制項 */
    ID_QUIZ_ONLY_FAV = 3001,
    ID_STATS_RESET,
    ID_STATS_WRONG,
    ID_QUIZ_HEART,
    ID_QUIZ_NEXT,
    ID_CHOICE_OPT_0,
    ID_CHOICE_OPT_1,
    ID_CHOICE_OPT_2,
    ID_CHOICE_OPT_3,

    /* 功能 4：看中文拼英文控制項 */
    ID_SPELL_INPUT = 4001,
    ID_SPELL_HINT,
    ID_SPELL_SUBMIT
};

/* 應用程式頁面列舉 */
typedef enum {
    PAGE_VOCAB = 0,          /* 功能 1：直接看單字庫 (全部 / 不太會的單字) */
    PAGE_CHOICE_ENG_CHT = 1, /* 功能 2：英文選中文 */
    PAGE_CHOICE_CHT_ENG = 2, /* 功能 3：中文選英文 */
    PAGE_SPELLING       = 3  /* 功能 4：中文拼出英文 */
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
static int            g_quiz_only_favorites  = 0;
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

/* 功能 2、3、4、5：測驗頁控制項 */
static HWND g_hQuizOnlyFav              = NULL;
static HWND g_hStatsReset               = NULL;
static HWND g_hStatsWrong               = NULL;
static HWND g_hQuizHeart                = NULL;
static HWND g_hQuizNext                 = NULL;
static HWND g_hChoiceOpts[CHOICE_COUNT] = { NULL, NULL, NULL, NULL };
static HWND g_hSpellInput               = NULL;
static HWND g_hSpellHint                = NULL;
static HWND g_hSpellSubmit              = NULL;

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

/* 建立現代化微軟正黑體與等寬 GDI 字型與畫刷 */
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
    g_fontHeart = CreateFontW(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_fontMono = CreateFontW(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        FIXED_PITCH | FF_MODERN, L"Consolas");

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
    if (g_fontMono)   DeleteObject(g_fontMono);
    if (g_brushBg)    DeleteObject(g_brushBg);
    if (g_brushCard)  DeleteObject(g_brushCard);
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
                L"  題庫總單字：%d 字   |   \x2665 不太會的單字：%d 字   |   資料檔案：data/toeic_words.json",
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

    g_choice_has_q = QuizChoice_Generate(
        &g_vocab,
        mode,
        g_quiz_only_favorites,
        g_choice_last_word_idx,
        &g_choice_q
    );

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
    } else {
        for (i = 0; i < CHOICE_COUNT; ++i) {
            ShowWindow(g_hChoiceOpts[i], SW_HIDE);
        }
        ShowWindow(g_hQuizHeart, SW_HIDE);
        ShowWindow(g_hQuizNext,  SW_HIDE);
    }

    UpdateHeaderAndStatus();
    InvalidateRect(hwnd, NULL, TRUE);
}

/* 載入下一題「功能 4：看中文拼出英文」 */
static void LoadNextSpellQuestion(HWND hwnd) {
    g_spell_answered     = 0;
    g_spell_last_correct = 0;

    /* 呼叫組員 B 的 QuizSpell_Generate 產生拼字題目 */
    g_spell_has_q = QuizSpell_Generate(
        &g_vocab,
        g_quiz_only_favorites,
        g_spell_last_word_idx,
        &g_spell_q
    );

    if (g_spell_has_q) {
        g_spell_last_word_idx = g_spell_q.target_word_index;
        SetWindowTextW(g_hSpellInput, L"");
        ShowWindow(g_hSpellInput,  SW_SHOW);
        ShowWindow(g_hSpellHint,   SW_SHOW);
        ShowWindow(g_hSpellSubmit, SW_SHOW);
        ShowWindow(g_hQuizHeart,   SW_SHOW);
        ShowWindow(g_hQuizNext,    SW_SHOW);
        InvalidateRect(g_hQuizHeart, NULL, TRUE);
        SetFocus(g_hSpellInput);
    } else {
        ShowWindow(g_hSpellInput,  SW_HIDE);
        ShowWindow(g_hSpellHint,   SW_HIDE);
        ShowWindow(g_hSpellSubmit, SW_HIDE);
        ShowWindow(g_hQuizHeart,   SW_HIDE);
        ShowWindow(g_hQuizNext,    SW_HIDE);
    }

    UpdateHeaderAndStatus();
    InvalidateRect(hwnd, NULL, TRUE);
}

/* 處理功能 4 拼字送出驗證 */
static void SubmitSpellAnswer(HWND hwnd) {
    wchar_t input_w[MAX_ENG_LEN];
    char input_utf8[MAX_ENG_LEN * 2];

    if (!g_spell_has_q || g_spell_answered) return;

    GetWindowTextW(g_hSpellInput, input_w, MAX_ENG_LEN);
    WideToUtf8(input_w, input_utf8, sizeof(input_utf8));

    /* 呼叫組員 B 的 QuizSpell_CheckAnswer 與 QuizStats_Record */
    g_spell_last_correct = QuizSpell_CheckAnswer(&g_vocab, &g_spell_q, input_utf8);
    g_spell_answered     = 1;
    QuizStats_Record(&g_stats, g_spell_q.target_word_index, g_spell_last_correct);

    UpdateHeaderAndStatus();
    InvalidateRect(hwnd, NULL, TRUE);
}

/* 彈出視窗顯示本次測驗錯題清單 (串接組員 B 的 QuizStats.wrong_word_indices) */
static void ShowWrongWordsDialog(HWND hwnd) {
    wchar_t msg[2048];
    int i;
    size_t offset = 0;

    if (g_stats.wrong_word_count <= 0) {
        MessageBoxW(hwnd,
            L"太棒了！本次練習目前還沒有答錯的單字。",
            L"本次錯題回顧", MB_OK | MB_ICONINFORMATION);
        return;
    }

    offset += (size_t)swprintf(msg + offset, 2048 - offset,
        L"本次測驗共答錯 %d 個不重複單字（正確率 %.1f%%）：\n\n",
        g_stats.wrong_word_count, QuizStats_GetAccuracy(&g_stats));

    for (i = 0; i < g_stats.wrong_word_count && offset < 1900; ++i) {
        int idx = g_stats.wrong_word_indices[i];
        if (idx >= 0 && idx < g_vocab.count) {
            wchar_t eng_w[MAX_ENG_LEN];
            wchar_t pos_w[MAX_POS_LEN];
            wchar_t cht_w[MAX_CHT_LEN];
            Utf8ToWide(g_vocab.words[idx].english, eng_w, MAX_ENG_LEN);
            Utf8ToWide(g_vocab.words[idx].pos,     pos_w, MAX_POS_LEN);
            Utf8ToWide(g_vocab.words[idx].chinese, cht_w, MAX_CHT_LEN);
            offset += (size_t)swprintf(msg + offset, 2048 - offset,
                L"%d. %s %s (%s) — %s\n",
                i + 1,
                g_vocab.words[idx].is_favorite ? L"[\x2665]" : L"[\x2661]",
                eng_w, pos_w, cht_w);
        }
    }

    MessageBoxW(hwnd, msg, L"本次測驗錯題回顧", MB_OK | MB_ICONINFORMATION);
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
        return 0; /* 避免輸入框發出系統提示音 */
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

/* 隱藏所有測驗頁專屬控制項 */
static void HideAllQuizControls(void) {
    int i;
    ShowWindow(g_hQuizOnlyFav, SW_HIDE);
    ShowWindow(g_hStatsReset,  SW_HIDE);
    ShowWindow(g_hStatsWrong,  SW_HIDE);
    ShowWindow(g_hQuizHeart,   SW_HIDE);
    ShowWindow(g_hQuizNext,    SW_HIDE);
    for (i = 0; i < CHOICE_COUNT; ++i) {
        ShowWindow(g_hChoiceOpts[i], SW_HIDE);
    }
    ShowWindow(g_hSpellInput,  SW_HIDE);
    ShowWindow(g_hSpellHint,   SW_HIDE);
    ShowWindow(g_hSpellSubmit, SW_HIDE);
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

/* 使用 Win32 GDI 自繪圓角現代化按鈕、選項卡與右上角愛心按鈕 (WM_DRAWITEM) */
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
    UINT     text_align  = DT_CENTER | DT_VCENTER | DT_SINGLELINE;
    int      own_bg      = 0;
    HBRUSH hBrush, hOldBrush;
    HPEN hPen, hOldPen;
    HFONT hOldFont;
    wchar_t text[280];

    text[0] = L'\0';

    if (id == ID_VOCAB_HEART) {
        int is_fav = (g_vocab_selected_word >= 0 && g_vocab_selected_word < g_vocab.count)
            ? g_vocab.words[g_vocab_selected_word].is_favorite : 0;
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
        /* 功能 5：題目右上角愛心 Icon 按鈕 (支援功能 2、3、4) */
        int w_idx  = GetCurrentQuizWordIndex();
        int is_fav = (w_idx >= 0 && w_idx < g_vocab.count) ? g_vocab.words[w_idx].is_favorite : 0;
        parent_bg  = g_brushCard;
        use_font   = g_fontNormal;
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
            wcscpy(text, L"\x2611 只考 \x2665 不太會的單字");
        } else {
            fill_clr   = CLR_SUBCARD_BG;
            border_clr = CLR_CARD_BORDER;
            text_clr   = CLR_TEXT_MAIN;
            wcscpy(text, L"\x2610 只考 \x2665 不太會的單字");
        }
    } else if (id == ID_QUIZ_NEXT) {
        parent_bg  = g_brushCard;
        fill_clr   = CLR_PRIMARY;
        border_clr = CLR_PRIMARY_DARK;
        text_clr   = RGB(255, 255, 255);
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
    } else if (id >= ID_CHOICE_OPT_0 && id <= ID_CHOICE_OPT_3) {
        int opt_idx = (int)(id - ID_CHOICE_OPT_0);
        parent_bg   = g_brushCard;
        text_align  = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS;
        GetWindowTextW(dis->hwndItem, text, 280);
        if (g_choice_answered) {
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
        } else {
            fill_clr   = CLR_CARD_BG;
            border_clr = CLR_CARD_BORDER;
            text_clr   = CLR_TEXT_MAIN;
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

    if (is_pressed) {
        OffsetRect(&rc, 1, 1);
    }

    FillRect(hdc, &dis->rcItem, parent_bg);
    if (own_bg) {
        DeleteObject(parent_bg);
    }

    hBrush = CreateSolidBrush(fill_clr);
    hPen   = CreatePen(PS_SOLID, (id == ID_QUIZ_HEART || (id >= ID_CHOICE_OPT_0 && id <= ID_CHOICE_OPT_3 && g_choice_answered)) ? 2 : 1, border_clr);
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
    if (text_align & DT_LEFT) {
        RECT rcText = rc;
        rcText.left += 10;
        rcText.right -= 10;
        DrawTextW(hdc, text, -1, &rcText, text_align);
    } else {
        DrawTextW(hdc, text, -1, &rc, text_align);
    }
    SelectObject(hdc, hOldFont);
}

/* 切換應用程式頁面 */
static void SwitchPage(HWND hwnd, AppPage page, int only_fav_vocab) {
    g_current_page = page;
    g_vocab_only_favorites = only_fav_vocab;

    ShowVocabControls(page == PAGE_VOCAB);
    HideAllQuizControls();

    if (page == PAGE_VOCAB) {
        RefreshVocabList(hwnd, g_vocab_selected_word);
    } else if (page == PAGE_CHOICE_ENG_CHT || page == PAGE_CHOICE_CHT_ENG) {
        ShowWindow(g_hQuizOnlyFav, SW_SHOW);
        ShowWindow(g_hStatsReset,  SW_SHOW);
        ShowWindow(g_hStatsWrong,  SW_SHOW);
        LoadNextChoiceQuestion(hwnd);
    } else if (page == PAGE_SPELLING) {
        ShowWindow(g_hQuizOnlyFav, SW_SHOW);
        ShowWindow(g_hStatsReset,  SW_SHOW);
        ShowWindow(g_hStatsWrong,  SW_SHOW);
        LoadNextSpellQuestion(hwnd);
    }

    InvalidateRect(g_hNavVocab, NULL, TRUE);
    InvalidateRect(g_hNavEngCht, NULL, TRUE);
    InvalidateRect(g_hNavChtEng, NULL, TRUE);
    InvalidateRect(g_hNavSpell, NULL, TRUE);
    InvalidateRect(g_hNavFav, NULL, TRUE);
    InvalidateRect(hwnd, NULL, TRUE);
}

/* 建立全部頁面控制項 */
static void CreateLayoutControls(HWND hwnd) {
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
    int y_nav = 68;
    int btn_h = 38;
    int i;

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

    /* 功能 2、3、4、5：測驗頁共用工具列 */
    g_hQuizOnlyFav = CreateWindowW(L"BUTTON", L"",
        WS_CHILD | BS_OWNERDRAW,
        244, 136, 186, 36, hwnd, (HMENU)(INT_PTR)ID_QUIZ_ONLY_FAV, hInst, NULL);

    g_hStatsWrong = CreateWindowW(L"BUTTON", L"本次錯題",
        WS_CHILD | BS_OWNERDRAW,
        442, 136, 86, 36, hwnd, (HMENU)(INT_PTR)ID_STATS_WRONG, hInst, NULL);

    g_hStatsReset = CreateWindowW(L"BUTTON", L"重置計分",
        WS_CHILD | BS_OWNERDRAW,
        536, 136, 86, 36, hwnd, (HMENU)(INT_PTR)ID_STATS_RESET, hInst, NULL);

    /* 右上角愛心 Icon 按鈕 (功能 5 核心亮點) */
    g_hQuizHeart = CreateWindowW(L"BUTTON", L"",
        WS_CHILD | BS_OWNERDRAW,
        724, 134, 156, 40, hwnd, (HMENU)(INT_PTR)ID_QUIZ_HEART, hInst, NULL);

    /* 功能 2 & 3：四選一選項按鈕 */
    for (i = 0; i < CHOICE_COUNT; ++i) {
        int col = i % 2;
        int row = i / 2;
        int x = 46 + col * 426;
        int y = 290 + row * 68;
        g_hChoiceOpts[i] = CreateWindowW(L"BUTTON", L"",
            WS_CHILD | BS_OWNERDRAW,
            x, y, 408, 56, hwnd, (HMENU)(INT_PTR)(ID_CHOICE_OPT_0 + i), hInst, NULL);
    }

    /* 功能 4：看中文拼出英文輸入框、提示與送出按鈕 */
    g_hSpellInput = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | ES_LEFT | ES_AUTOHSCROLL,
        46, 336, 420, 42, hwnd, (HMENU)(INT_PTR)ID_SPELL_INPUT, hInst, NULL);
    SendMessageW(g_hSpellInput, WM_SETFONT, (WPARAM)g_fontSub, TRUE);
    g_origSpellEditProc = (WNDPROC)SetWindowLongPtrW(g_hSpellInput, GWLP_WNDPROC, (LONG_PTR)SpellEditSubclassProc);

    g_hSpellHint = CreateWindowW(L"BUTTON", L"顯示字母提示",
        WS_CHILD | BS_OWNERDRAW,
        482, 336, 136, 42, hwnd, (HMENU)(INT_PTR)ID_SPELL_HINT, hInst, NULL);

    g_hSpellSubmit = CreateWindowW(L"BUTTON", L"\x2714 送出答案",
        WS_CHILD | BS_OWNERDRAW,
        632, 336, 136, 42, hwnd, (HMENU)(INT_PTR)ID_SPELL_SUBMIT, hInst, NULL);

    g_hQuizNext = CreateWindowW(L"BUTTON", L"下一題  \x2192",
        WS_CHILD | BS_OWNERDRAW,
        734, 474, 146, 44, hwnd, (HMENU)(INT_PTR)ID_QUIZ_NEXT, hInst, NULL);

    /* 底部狀態列 */
    g_hStatus = CreateWindowW(L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
        0, APP_WIN_HEIGHT - 68, APP_WIN_WIDTH, 30, hwnd, (HMENU)(INT_PTR)ID_STATUS_BAR, hInst, NULL);
    SendMessageW(g_hStatus, WM_SETFONT, (WPARAM)g_fontSmall, TRUE);

    RefreshVocabList(hwnd, -1);
}

/* 繪製功能 1 右側的「單字詳情卡片」 */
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

        SetTextColor(hdc, CLR_HEADER_BG);
        SelectObject(hdc, g_fontTitle);
        DrawTextW(hdc, eng_w, -1, &rcEng, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        swprintf(meta_w, 128, L"詞性：%s   |   %s",
            pos_w,
            w->is_favorite ? L"\x2665 已收錄至不太會的單字" : L"\x2661 尚未收錄最愛");
        SetTextColor(hdc, w->is_favorite ? CLR_HEART_RED : CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSmall);
        DrawTextW(hdc, meta_w, -1, &rcMeta, DT_LEFT | DT_SINGLELINE);

        {
            HPEN hDiv = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
            HPEN hPrev = (HPEN)SelectObject(hdc, hDiv);
            MoveToEx(hdc, 524, 272, NULL);
            LineTo(hdc, 862, 272);
            SelectObject(hdc, hPrev);
            DeleteObject(hDiv);
        }

        SetTextColor(hdc, CLR_PRIMARY_DARK);
        SelectObject(hdc, g_fontSmall);
        TextOutW(hdc, 524, 282, L"【中文解釋】", 6);

        SetTextColor(hdc, CLR_TEXT_MAIN);
        SelectObject(hdc, g_fontSub);
        DrawTextW(hdc, cht_w, -1, &rcCht, DT_LEFT | DT_WORDBREAK);

        SetTextColor(hdc, CLR_PRIMARY_DARK);
        SelectObject(hdc, g_fontSmall);
        TextOutW(hdc, 524, 386, L"【多益商用例句】", 8);

        SetTextColor(hdc, CLR_TEXT_MAIN);
        SelectObject(hdc, g_fontNormal);
        DrawTextW(hdc, ex_w, -1, &rcEx, DT_LEFT | DT_WORDBREAK);
    }

    SelectObject(hdc, hOldFont);
}

/* 繪製功能 2 & 3：四選一測驗題目卡片與作答回饋區 */
static void PaintChoiceQuizPage(HDC hdc) {
    const wchar_t* mode_title = (g_current_page == PAGE_CHOICE_CHT_ENG)
        ? L"【功能 3】中文選英文"
        : L"【功能 2】英文選中文";
    HFONT hOldFont = (HFONT)SelectObject(hdc, g_fontSub);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, CLR_HEADER_BG);
    TextOutW(hdc, 46, 144, mode_title, (int)wcslen(mode_title));

    if (!g_choice_has_q) {
        RECT rcEmpty = { 80, 260, 840, 380 };
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSub);
        DrawTextW(hdc,
            L"目前「不太會的單字」清單為空，無法從最愛抽題！\n\n請先取消勾選「只考不太會的單字」，或在單字庫點擊 ♡ 加入單字。",
            -1, &rcEmpty, DT_CENTER | DT_WORDBREAK);
        SelectObject(hdc, hOldFont);
        return;
    }

    {
        RECT rcPromptBox = { 46, 188, 880, 272 };
        RECT rcPromptTxt = { 66, 200, 860, 262 };
        HBRUSH hBox = CreateSolidBrush(CLR_SUBCARD_BG);
        HPEN   hPen = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
        HBRUSH hOldB = (HBRUSH)SelectObject(hdc, hBox);
        HPEN   hOldP = (HPEN)SelectObject(hdc, hPen);
        wchar_t prompt_w[256];

        RoundRect(hdc, rcPromptBox.left, rcPromptBox.top, rcPromptBox.right, rcPromptBox.bottom, 12, 12);
        SelectObject(hdc, hOldB);
        SelectObject(hdc, hOldP);
        DeleteObject(hBox);
        DeleteObject(hPen);

        Utf8ToWide(g_choice_q.prompt_text, prompt_w, 256);
        SetTextColor(hdc, CLR_HEADER_BG);
        SelectObject(hdc, g_fontTitle);
        DrawTextW(hdc, prompt_w, -1, &rcPromptTxt, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    if (g_choice_answered && g_choice_q.target_word_index >= 0 && g_choice_q.target_word_index < g_vocab.count) {
        const VocabWord* w = &g_vocab.words[g_choice_q.target_word_index];
        wchar_t eng_w[MAX_ENG_LEN];
        wchar_t cht_w[MAX_CHT_LEN];
        wchar_t ex_w[MAX_EX_LEN];
        wchar_t fb_w[320];
        wchar_t ex_line[MAX_EX_LEN + 32];
        RECT rcFb = { 48, 434, 718, 468 };
        RECT rcEx = { 48, 470, 718, 536 };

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
        DrawTextW(hdc, fb_w, -1, &rcFb, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

        swprintf(ex_line, MAX_EX_LEN + 32, L"例句：%s", ex_w);
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSmall);
        DrawTextW(hdc, ex_line, -1, &rcEx, DT_LEFT | DT_WORDBREAK);
    } else {
        RECT rcTip = { 48, 466, 700, 502 };
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSmall);
        DrawTextW(hdc, L"請點選上方 A ~ D 正確答案；遇到不熟的單字，隨時可點擊右上角「\x2661 加入不太會」收藏！",
            -1, &rcTip, DT_LEFT | DT_SINGLELINE);
    }

    SelectObject(hdc, hOldFont);
}

/* 繪製功能 4：看中文拼出英文測驗卡片、三階段遮罩提示與回饋區 */
static void PaintSpellingQuizPage(HDC hdc) {
    HFONT hOldFont = (HFONT)SelectObject(hdc, g_fontSub);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, CLR_HEADER_BG);
    TextOutW(hdc, 46, 144, L"【功能 4】看中文拼英文", 12);

    if (!g_spell_has_q) {
        RECT rcEmpty = { 80, 260, 840, 380 };
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSub);
        DrawTextW(hdc,
            L"目前「不太會的單字」清單為空，無法從最愛抽題！\n\n請先取消勾選「只考不太會的單字」，或在單字庫點擊 ♡ 加入單字。",
            -1, &rcEmpty, DT_CENTER | DT_WORDBREAK);
        SelectObject(hdc, hOldFont);
        return;
    }

    /* 題目與字母提示卡片 */
    {
        RECT rcBox    = { 46, 188, 880, 316 };
        RECT rcPrompt = { 66, 200, 860, 250 };
        RECT rcHint   = { 66, 258, 860, 304 };
        HBRUSH hBox   = CreateSolidBrush(CLR_SUBCARD_BG);
        HPEN   hPen   = CreatePen(PS_SOLID, 1, CLR_CARD_BORDER);
        HBRUSH hOldB  = (HBRUSH)SelectObject(hdc, hBox);
        HPEN   hOldP  = (HPEN)SelectObject(hdc, hPen);
        wchar_t cht_w[MAX_CHT_LEN];
        wchar_t pos_w[MAX_POS_LEN];
        wchar_t prompt_w[256];
        wchar_t hint_w[MAX_ENG_LEN * 2];

        RoundRect(hdc, rcBox.left, rcBox.top, rcBox.right, rcBox.bottom, 12, 12);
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

    /* 拼字回饋與商用例句區 */
    if (g_spell_answered && g_spell_q.target_word_index >= 0 && g_spell_q.target_word_index < g_vocab.count) {
        const VocabWord* w = &g_vocab.words[g_spell_q.target_word_index];
        wchar_t eng_w[MAX_ENG_LEN];
        wchar_t ex_w[MAX_EX_LEN];
        wchar_t fb_w[320];
        wchar_t ex_line[MAX_EX_LEN + 32];
        RECT rcFb = { 48, 408, 718, 444 };
        RECT rcEx = { 48, 452, 718, 530 };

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
        DrawTextW(hdc, fb_w, -1, &rcFb, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

        swprintf(ex_line, MAX_EX_LEN + 32, L"例句：%s", ex_w);
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSmall);
        DrawTextW(hdc, ex_line, -1, &rcEx, DT_LEFT | DT_WORDBREAK);
    } else {
        RECT rcTip = { 48, 412, 718, 480 };
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_fontSmall);
        DrawTextW(hdc,
            L"請在上方輸入英文單字（不分大小寫），按下 Enter 或「送出答案」即可批改。\n想不出來可點「顯示字母提示」（共三階段提示），或點擊右上角「\x2661 加入不太會」！",
            -1, &rcTip, DT_LEFT | DT_WORDBREAK);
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
    switch (g_current_page) {
    case PAGE_VOCAB:
        PaintVocabDetailCard(hdc);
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

        /* 功能 2 & 3：四選一選項按鈕點擊作答 */
        if (id >= ID_CHOICE_OPT_0 && id <= ID_CHOICE_OPT_3) {
            if (g_choice_has_q && !g_choice_answered) {
                int i;
                int opt = (int)(id - ID_CHOICE_OPT_0);
                g_choice_selected     = opt;
                g_choice_answered     = 1;
                g_choice_last_correct = QuizChoice_CheckAnswer(&g_choice_q, opt);
                QuizStats_Record(&g_stats, g_choice_q.target_word_index, g_choice_last_correct);

                for (i = 0; i < CHOICE_COUNT; ++i) {
                    InvalidateRect(g_hChoiceOpts[i], NULL, TRUE);
                }
                InvalidateRect(g_hStatsWrong, NULL, TRUE);
                UpdateHeaderAndStatus();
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

        case ID_QUIZ_HEART: {
            /* 功能 5：於測驗題目中點擊右上角愛心 Icon，即時寫入 JSON 並更新介面 */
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
            InvalidateRect(g_hQuizOnlyFav, NULL, TRUE);
            if (g_current_page == PAGE_CHOICE_ENG_CHT || g_current_page == PAGE_CHOICE_CHT_ENG) {
                LoadNextChoiceQuestion(hwnd);
            } else if (g_current_page == PAGE_SPELLING) {
                LoadNextSpellQuestion(hwnd);
            }
            return 0;

        case ID_STATS_RESET:
            QuizStats_Reset(&g_stats);
            InvalidateRect(g_hStatsWrong, NULL, TRUE);
            UpdateHeaderAndStatus();
            return 0;

        case ID_STATS_WRONG:
            ShowWrongWordsDialog(hwnd);
            return 0;

        case ID_SPELL_HINT:
            if (g_spell_has_q && !g_spell_answered) {
                QuizSpell_NextHint(&g_vocab, &g_spell_q);
                InvalidateRect(hwnd, NULL, TRUE);
                SetFocus(g_hSpellInput);
            }
            return 0;

        case ID_SPELL_SUBMIT:
            SubmitSpellAnswer(hwnd);
            InvalidateRect(g_hStatsWrong, NULL, TRUE);
            return 0;

        case ID_QUIZ_NEXT:
            if (g_current_page == PAGE_CHOICE_ENG_CHT || g_current_page == PAGE_CHOICE_CHT_ENG) {
                LoadNextChoiceQuestion(hwnd);
            } else if (g_current_page == PAGE_SPELLING) {
                LoadNextSpellQuestion(hwnd);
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
