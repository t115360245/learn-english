#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <string.h>
#include "vocab_bank.h"

/*
 * [Master 初始骨架預設檔 - 待組員 A 於 feat/vocab-and-choice 分支實作]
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

void VocabBank_FormatRow(
    const VocabWord* word,
    char*            out_buf,
    int              buf_size
) {
    if (!word || !out_buf || buf_size <= 0) return;
    snprintf(out_buf, (size_t)buf_size, "%s (%s) %s",
             word->english, word->pos, word->chinese);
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
