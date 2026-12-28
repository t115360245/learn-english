#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <string.h>
#include "vocab_bank.h"

/*
 * [組員 A 負責模組一] src/vocab_bank.c
 * 功能 1：單字庫瀏覽、愛心最愛篩選、中英文關鍵字搜尋、A-Z 遞迴快速排序 (QuickSort) 與二分搜尋
 * 課堂技術應用：Struct 結構指標操作、陣列 (Array)、迴圈 (for/while)、字串處理、遞迴 (QuickSort，第二段落實作)
 */

int VocabBank_Query(
    const VocabList* list,
    VocabFilterMode  filter_mode,
    const char*      keyword,
    VocabSortMode    sort_mode,
    int              out_indices[],
    int              max_out
) {
    int i, out_count = 0;
    (void)filter_mode;
    (void)keyword;
    (void)sort_mode;
    if (!list || !out_indices || max_out <= 0) return 0;
    for (i = 0; i < list->count && out_count < max_out; ++i) {
        out_indices[out_count++] = i;
    }
    return out_count;
}

/*
 * 將單字結構資料格式化為單字庫清單顯示列 (UTF-8 字串)
 * 課堂技術：Struct 結構指標 (const VocabWord*) 與條件判斷
 * - 若 is_favorite != 0，前綴加上實心愛心 "[♥]"
 * - 否則前綴加上空心愛心 "[♡]"
 */
void VocabBank_FormatRow(
    const VocabWord* word,
    char*            out_buf,
    int              buf_size
) {
    const char* heart_icon;

    if (!word || !out_buf || buf_size <= 0) return;

    heart_icon = (word->is_favorite != 0) ? "[♥]" : "[♡]";
    snprintf(out_buf, (size_t)buf_size, "%s %s (%s) %s",
             heart_icon, word->english, word->pos, word->chinese);
}

int VocabBank_BinarySearchExact(
    const VocabList* list,
    const int        sorted_indices[],
    int              count,
    const char*      target_english
) {
    (void)list;
    (void)sorted_indices;
    (void)count;
    (void)target_english;
    return -1;
}
