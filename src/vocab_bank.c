#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <string.h>
#include "vocab_bank.h"

/*
 * [組員 A 負責模組一] src/vocab_bank.c
 * 功能 1：單字庫瀏覽、愛心最愛篩選、中英文關鍵字搜尋、A-Z 遞迴快速排序 (QuickSort) 與二分搜尋
 * 課堂技術應用：Struct 結構指標操作、陣列 (Array)、迴圈 (for/while)、字串處理、遞迴 (QuickSort)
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
 * 不分大小寫字串比較 (A-Z 排序與二分搜尋共用)
 * 回傳值：< 0 表示 a < b；0 表示相等；> 0 表示 a > b
 */
static int compare_case_insensitive(const char* a, const char* b) {
    while (*a != '\0' && *b != '\0') {
        unsigned char ca = ascii_tolower((unsigned char)*a);
        unsigned char cb = ascii_tolower((unsigned char)*b);
        if (ca != cb) {
            return (int)ca - (int)cb;
        }
        a++;
        b++;
    }
    return (int)ascii_tolower((unsigned char)*a) - (int)ascii_tolower((unsigned char)*b);
}

/*
 * 透過指標交換兩個整數索引值 (QuickSort 分割步驟使用)
 * 課堂技術：指標傳址呼叫 (Call by Address)
 */
static void swap_int(int* a, int* b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

/*
 * 遞迴快速排序 (Recursive QuickSort)
 * 演算法原理：分治法 (Divide and Conquer)
 * 1. 取區間中央元素的英文單字作為基準值 (pivot)，避免已排序資料退化為 O(n^2)
 * 2. 利用雙指標 i、j 由兩端往中間掃描，將小於 pivot 的索引移至左側，大於 pivot 的移至右側
 * 3. 遞迴排序左子陣列 [left .. j] 與右子陣列 [i .. right]
 * 時間複雜度：平均 O(n log n)，最差 O(n^2)
 */
static void quicksort_vocab_indices(
    const VocabList* list,
    int              indices[],
    int              left,
    int              right
) {
    int i, j;
    int pivot_idx;
    const char* pivot_english;

    /* 遞迴終止條件：區間元素少於 2 個時不需再排序 */
    if (!list || !indices || left >= right) return;

    i = left;
    j = right;
    pivot_idx = indices[left + (right - left) / 2];
    pivot_english = list->words[pivot_idx].english;

    while (i <= j) {
        while (compare_case_insensitive(list->words[indices[i]].english, pivot_english) < 0) {
            i++;
        }
        while (compare_case_insensitive(list->words[indices[j]].english, pivot_english) > 0) {
            j--;
        }
        if (i <= j) {
            swap_int(&indices[i], &indices[j]);
            i++;
            j--;
        }
    }

    if (left < j) {
        quicksort_vocab_indices(list, indices, left, j);
    }
    if (i < right) {
        quicksort_vocab_indices(list, indices, i, right);
    }
}

/*
 * 依篩選條件、搜尋關鍵字與排序模式查詢單字庫
 * 課堂技術：Struct 結構指標 (const VocabList*)、陣列 (out_indices[])、for 迴圈、字串比對、遞迴 QuickSort
 * - 篩選模式：FILTER_ALL (全部單字) 或 FILTER_FAVORITES (僅愛心收藏 is_favorite != 0)
 * - 關鍵字搜尋：去除前後空白後，英文單字採不分大小寫子字串比對，中文解釋與詞性採 strstr 比對
 * - 排序模式：SORT_BY_ALPHA_AZ 會呼叫遞迴 QuickSort 依英文單字 A-Z 不分大小寫排序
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

    /* 步驟 4：若指定 A-Z 排序且結果超過 1 筆，執行遞迴快速排序 (QuickSort) */
    if (sort_mode == SORT_BY_ALPHA_AZ && out_count > 1) {
        quicksort_vocab_indices(list, out_indices, 0, out_count - 1);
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

/*
 * 二分搜尋法 (Binary Search)：在已按英文字母 A-Z 排序的索引陣列中精確尋找目標英文單字
 * 課堂技術：Struct 結構指標 (const VocabList*)、陣列 (sorted_indices[])、while 迴圈
 * 演算法說明：
 * 1. 前提：sorted_indices[0 .. count-1] 須已依英文單字 A-Z 排序完成
 * 2. 每次取搜尋區間中央位置 mid = left + (right - left) / 2 (避免整數溢位)
 * 3. 以不分大小寫方式比較 list->words[sorted_indices[mid]].english 與 target_english
 *    - 相等：回傳該單字在 VocabList 中的原始索引 word_idx
 *    - 中央字較小：排除左半部，left = mid + 1
 *    - 中央字較大：排除右半部，right = mid - 1
 * 4. 找不到則回傳 -1
 * 時間複雜度：O(log n)
 */
int VocabBank_BinarySearchExact(
    const VocabList* list,
    const int        sorted_indices[],
    int              count,
    const char*      target_english
) {
    int left, right;

    /* 防呆檢查：避免空指標、空陣列或空字串 */
    if (!list || !sorted_indices || count <= 0 || !target_english || target_english[0] == '\0') {
        return -1;
    }

    left = 0;
    right = count - 1;

    while (left <= right) {
        int mid = left + (right - left) / 2;
        int word_idx = sorted_indices[mid];
        int cmp;

        if (word_idx < 0 || word_idx >= list->count) {
            return -1;
        }

        cmp = compare_case_insensitive(list->words[word_idx].english, target_english);
        if (cmp == 0) {
            return word_idx;
        } else if (cmp < 0) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }

    return -1;
}
