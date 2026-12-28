#ifndef VOCAB_BANK_H
#define VOCAB_BANK_H

#include "common.h"

/*
 * [組員 A 負責模組一]
 * 負責「功能 1：直接看單字的單字庫」之篩選、關鍵字搜尋、遞迴快速排序 (QuickSort) 與二分搜尋。
 */

typedef enum {
    FILTER_ALL       = 0,   /* 顯示全部單字 */
    FILTER_FAVORITES = 1    /* 只顯示「不太會的單字 (愛心收藏)」 */
} VocabFilterMode;

typedef enum {
    SORT_BY_ID       = 0,   /* 依單字編號排序 */
    SORT_BY_ALPHA_AZ = 1    /* 依英文字母 A-Z 排序 (遞迴 QuickSort) */
} VocabSortMode;

/*
 * 依篩選條件、搜尋關鍵字 (英文或中文子字串，NULL 或空字串代表不過濾) 與排序模式查詢單字。
 * 將符合單字於 list->words 中的陣列索引寫入 out_indices，並回傳符合筆數。
 */
int VocabBank_Query(
    const VocabList* list,
    VocabFilterMode  filter_mode,
    const char*      keyword,
    VocabSortMode    sort_mode,
    int              out_indices[],
    int              max_out
);

/* 將單字格式化為單字庫清單顯示列，例如 "[♥] negotiate (v.) 協商；談判" */
void VocabBank_FormatRow(
    const VocabWord* word,
    char*            out_buf,
    int              buf_size
);

/* 在已按 A-Z 排序的索引陣列中使用二分搜尋法精確尋找英文單字，回傳其在 VocabList 的 index，找不到回傳 -1 */
int VocabBank_BinarySearchExact(
    const VocabList* list,
    const int        sorted_indices[],
    int              count,
    const char*      target_english
);

#endif /* VOCAB_BANK_H */
