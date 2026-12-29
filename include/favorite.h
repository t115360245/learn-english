#ifndef FAVORITE_H
#define FAVORITE_H

#include "common.h"

/*
 * [組長負責模組]
 * 負責利用 cJSON 與標準檔案讀寫載入多益單字庫，
 * 並管理「功能 5：右上角愛心加入/移除不太會的單字」與獨立檔案 (favorites.txt) 持久化存檔。
 */

/* 從 JSON 檔案載入單字庫 (若同資料夾有 favorites.txt 則以其為準)，成功回傳單字數，失敗回傳 0 */
int Favorite_LoadFromJson(VocabList* list, const char* filepath);

/* 將目前已收藏的單字 id 獨立存至同資料夾的 favorites.txt (暫存檔安全取代，不改動 JSON 題庫)，成功回傳 1，失敗回傳 0 */
int Favorite_SaveToJson(const VocabList* list);

/* 切換指定單字 (word_index) 的愛心狀態並自動存檔，回傳切換後的狀態 (1 或 0)，失敗回傳 -1 */
int Favorite_Toggle(VocabList* list, int word_index);

/* 設定指定單字的愛心狀態 (fav_state: 1 或 0) 並自動存檔，成功回傳 1，失敗回傳 0 */
int Favorite_Set(VocabList* list, int word_index, int fav_state);

/* 計算目前已加入「不太會的單字 (愛心)」的總數 */
int Favorite_Count(const VocabList* list);

#endif /* FAVORITE_H */
