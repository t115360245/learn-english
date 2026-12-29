# TOEIC 多益單字練習 APP (C 語言期末專題)

使用 **C 語言** 搭配 **Win32 API 圖形化介面** 與 **cJSON 函式庫** 開發的多益核心單字練習應用程式。

## 核心功能
1. **單字庫瀏覽**：檢視多益單字、詞性、中文解釋與商用例句，支援關鍵字搜尋、A-Z 遞迴快速排序（QuickSort）及切換「全部單字 / ♥ 不太會的單字」。
2. **英文選中文**：四選一隨機測驗（看英文單字選出正確中文意思）。
3. **中文選英文**：四選一隨機測驗（看中文解釋選出正確英文單字）。
4. **中文拼出英文**：看中文與詞性拼出英文單字，提供分段字母遮罩提示與不分大小寫智慧比對。
5. **右上角愛心收藏（♥ 不太會的單字）**：於任一測驗題目右上角點擊愛心圖示，即可將單字加入或移出「不太會的單字」清單，並將收藏單字編號獨立寫入 `data/favorites.txt`（透過暫存檔安全取代原檔，避免覆寫損壞 `data/toeic_words.json` 原始題庫）。

## 模組分工與專案架構
| 角色 | 開發分支 | 負責檔案 | 功能職責 |
| :--- | :--- | :--- | :--- |
| **組長** | `feat/ui-and-favorite` | `src/main.c`<br>`src/favorite.c`<br>`include/favorite.h` | Win32 API 視窗介面、頁面切換、右上角愛心按鈕互動、`cJSON` 題庫讀取與 `favorites.txt` 最愛持久化存檔 |
| **組員 A** | `feat/vocab-and-choice` | `src/vocab_bank.c`<br>`src/quiz_choice.c`<br>`include/vocab_bank.h`<br>`include/quiz_choice.h` | 功能 1 單字庫篩選/搜尋/遞迴 QuickSort 排序/二分搜尋；功能 2 英選中 & 功能 3 中選英四選一洗牌出題 |
| **組員 B** | `feat/spelling-quiz` | `src/quiz_spell.c`<br>`src/quiz_stats.c`<br>`include/quiz_spell.h`<br>`include/quiz_stats.h` | 功能 4 看中文拼英文、分段提示遮罩、字串清理與不分大小寫比對；作答計分與錯題統計模組 |

## 編譯與執行方式 (Visual Studio 2022)
1. 點擊兩下開啟 `ToeicApp.sln`。
2. 上方組態選擇 `Debug` / `x64`。
3. 按下 **F5**（或 `Ctrl + F5`）即可編譯並啟動視窗程式。

## 單字庫資料來源與授權聲明
本專案 `data/toeic_words.json` 共收錄 **6,730 筆**多益分級單字（含繁體中文釋義、中英雙語例句，並結合 CEFR-J A1～C2 能力等級標註，可於搜尋框輸入 `B1`、`B2`、`C1`、`T600` 等進行篩選）：
* [syusuke520/phrase-ledger-toeic-words](https://github.com/syusuke520/phrase-ledger-toeic-words)（CC BY-SA 4.0，詞表基礎源自 NGSL / TSL / BSL / NAWL）
* [openlanguageprofiles/olp-en-cefrj](https://github.com/openlanguageprofiles/olp-en-cefrj)（CEFR-J Vocabulary Profile v1.5 by Tono Laboratory, TUFS & Octanove Vocabulary Profile C1/C2 v1.0, CC BY-SA 4.0）
