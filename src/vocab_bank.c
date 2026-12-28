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

/*
 * 將 ASCII 大寫字母轉為小寫 (避免 UTF-8 中文字元負值位元組傳入 tolower 觸發除錯斷言)
 */
static unsigned char ascii_tolower(unsigned char c) {
    if (c >= 'A' && c <= 'Z') {
        return (unsigned char)(c + ('a' - 'A'));
    }
    return c;
}

/*
 * 判斷是否為 ASCII 空白字元 (空白、Tab、換行符號)
 */
static int is_ascii_space(unsigned char c) {
    return (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f');
}

/*
 * 去除關鍵字前後空白字元，將結果安全存入 out_buf，並回傳清理後的字串長度
 * 課堂技術：字元陣列、指標操作與 while 迴圈
 */
static size_t trim_keyword(const char* src, char* out_buf, size_t out_size) {
    const char* start;
    const char* end;
    size_t len;

    if (!out_buf || out_size == 0) return 0;
    out_buf[0] = '\0';
    if (!src) return 0;

    start = src;
    while (*start != '\0' && is_ascii_space((unsigned char)*start)) {
        start++;
    }

    if (*start == '\0') {
        return 0;
    }

    end = start + strlen(start);
    while (end > start && is_ascii_space((unsigned char)*(end - 1))) {
        end--;
    }

    len = (size_t)(end - start);
    if (len >= out_size) {
        len = out_size - 1;
    }
    memcpy(out_buf, start, len);
    out_buf[len] = '\0';
    return len;
}

/*
 * 不分大小寫子字串搜尋 (用於英文單字搜尋)
 * 演算法：逐一檢查 haystack 各起始位置是否與 needle 完全相符 (ASCII 忽略大小寫)
 * 找到回傳 1，找不到回傳 0
 */
static int contains_case_insensitive(const char* haystack, const char* needle) {
    size_t h_len, n_len;
    size_t i, j;

    if (!haystack || !needle) return 0;
    n_len = strlen(needle);
    if (n_len == 0) return 1;

    h_len = strlen(haystack);
    if (n_len > h_len) return 0;

    for (i = 0; i <= h_len - n_len; ++i) {
        int matched = 1;
        for (j = 0; j < n_len; ++j) {
            if (ascii_tolower((unsigned char)haystack[i + j]) !=
                ascii_tolower((unsigned char)needle[j])) {
                matched = 0;
                break;
            }
        }
        if (matched) return 1;
    }
    return 0;
}

/*
 * 依篩選條件、搜尋關鍵字與排序模式查詢單字庫
 * 課堂技術：Struct 結構指標 (const VocabList*)、陣列 (out_indices[])、for 迴圈、字串比對
 * - 篩選模式：FILTER_ALL (全部單字) 或 FILTER_FAVORITES (僅愛心收藏 is_favorite != 0)
 * - 關鍵字搜尋：去除前後空白後，英文單字採不分大小寫子字串比對，中文解釋與詞性採 strstr 比對
 * - 注意：SORT_BY_ALPHA_AZ 遞迴快速排序 (QuickSort) 將於第二段落實作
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
    char trimmed_kw[256];
    size_t kw_len;

    (void)sort_mode; /* 第二段落實作 SORT_BY_ALPHA_AZ 遞迴 QuickSort */

    /* 防呆檢查：避免空指標存取或輸出陣列長度無效 */
    if (!list || !out_indices || max_out <= 0) return 0;

    kw_len = trim_keyword(keyword, trimmed_kw, sizeof(trimmed_kw));

    for (i = 0; i < list->count && out_count < max_out; ++i) {
        const VocabWord* word = &list->words[i];

        /* 步驟 1：依愛心收藏模式篩選 */
        if (filter_mode == FILTER_FAVORITES && word->is_favorite == 0) {
            continue;
        }

        /* 步驟 2：若關鍵字非空，比對英文 (不分大小寫)、中文解釋與詞性 */
        if (kw_len > 0) {
            int match_eng = contains_case_insensitive(word->english, trimmed_kw);
            int match_cht = (strstr(word->chinese, trimmed_kw) != NULL);
            int match_pos = (strstr(word->pos, trimmed_kw) != NULL);
            if (!match_eng && !match_cht && !match_pos) {
                continue;
            }
        }

        /* 步驟 3：將符合條件的單字陣列索引寫入輸出陣列 */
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
