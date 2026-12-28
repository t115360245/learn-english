#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <windows.h>
#include <stdio.h>
#include "common.h"
#include "favorite.h"
#include "vocab_bank.h"
#include "quiz_choice.h"
#include "quiz_spell.h"
#include "quiz_stats.h"

/*
 * [Master 初始骨架預設檔 - 由組長於 feat/ui-and-favorite 分支建構完整 Win32 GUI 與愛心按鈕]
 */

static VocabList g_vocab;

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        wchar_t info[256];
        swprintf(info, 256,
            L"多益單字練習 APP - Master 專案基礎骨架已就緒 (預設測試單字: %d 筆)",
            g_vocab.count);
        TextOutW(hdc, 30, 40, info, (int)wcslen(info));
        TextOutW(hdc, 30, 75, L"請組長、組員 A、組員 B 各自切換至專屬 feature branch 進行模組開發！", 37);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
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

    (void)hPrevInstance;
    (void)lpCmdLine;

    Favorite_LoadFromJson(&g_vocab, "data/toeic_words.json");
    QuizChoice_Init();

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    hwnd = CreateWindowExW(
        0, CLASS_NAME, L"TOEIC 多益單字練習 APP",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 820, 560,
        NULL, NULL, hInstance, NULL
    );

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
