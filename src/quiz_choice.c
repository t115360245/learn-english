#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "quiz_choice.h"

/*
 * [組員 A 負責模組二] src/quiz_choice.c
 * 功能 2：英文選中文四選一隨機測驗
 * 功能 3：中文選英文四選一隨機測驗
 * 課堂技術應用：Struct 結構指標、陣列 (Array)、迴圈 (for/while)、字串處理、亂數 (srand/rand)、Fisher-Yates 洗牌演算法
 */

/* 靜態旗標：確保亂數種子只會初始化一次 */
static int g_seeded = 0;

/* 將 ASCII 大寫字母轉為小寫，避免 UTF-8 負值位元組傳入 tolower 觸發除錯斷言 */
static unsigned char ascii_tolower(unsigned char c) {
    if (c >= 'A' && c <= 'Z') {
        return (unsigned char)(c + ('a' - 'A'));
    }
    return c;
}

/* 判斷是否為 ASCII 空白字元 */
static int is_ascii_space(unsigned char c) {
    return (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f');
}

/* 不分大小寫比較兩個 ASCII 字串是否完全相同 */
static int equals_case_insensitive(const char* a, const char* b) {
    if (!a || !b) return 0;
    while (*a != '\0' && *b != '\0') {
        if (ascii_tolower((unsigned char)*a) != ascii_tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return (*a == '\0' && *b == '\0') ? 1 : 0;
}

/*
 * 從 pos 欄位萃取出「|」前面的純詞性，並去除前後空白
 * 範例："n. | B1" -> "n."；"  adj.  | C1" -> "adj."；"v." -> "v."
 */
static void extract_base_pos(const char* pos, char* out_buf, size_t out_size) {
    const char* start;
    const char* end;
    const char* pipe_ptr;
    size_t len;

    if (!out_buf || out_size == 0) return;
    out_buf[0] = '\0';
    if (!pos || pos[0] == '\0') return;

    /* 只取「|」前面的區段；若沒有「|」則取整個字串 */
    pipe_ptr = strchr(pos, '|');
    start = pos;
    end = pipe_ptr ? pipe_ptr : (pos + strlen(pos));

    /* 去除開頭與結尾的空白字元 */
    while (start < end && is_ascii_space((unsigned char)*start)) {
        start++;
    }
    while (end > start && is_ascii_space((unsigned char)*(end - 1))) {
        end--;
    }

    len = (size_t)(end - start);
    if (len >= out_size) {
        len = out_size - 1;
    }
    memcpy(out_buf, start, len);
    out_buf[len] = '\0';
}

/* 比對兩個單字的基礎詞性 (「|」之前、忽略前後空白與大小寫) 是否相同 */
static int has_same_base_pos(const char* pos_a, const char* pos_b) {
    char base_a[MAX_POS_LEN];
    char base_b[MAX_POS_LEN];

    extract_base_pos(pos_a, base_a, sizeof(base_a));
    extract_base_pos(pos_b, base_b, sizeof(base_b));

    /* 若任一方沒有詞性資料，不視為同詞性 */
    if (base_a[0] == '\0' || base_b[0] == '\0') {
        return 0;
    }
    return equals_case_insensitive(base_a, base_b);
}

/* 檢查整數陣列前 count 筆中是否已包含 target */
static int array_contains_int(const int arr[], int count, int target) {
    int i;
    for (i = 0; i < count; ++i) {
        if (arr[i] == target) {
            return 1;
        }
    }
    return 0;
}

/*
 * 檢查候選單字是否與已選取的前 count 個選項重複
 * 同時檢查索引、中文解釋與英文單字（不分大小寫）是否重複
 */
static int conflicts_with_selected(
    const VocabList* list,
    const int        arr[],
    int              count,
    int              cand_idx
) {
    const VocabWord* cand = &list->words[cand_idx];
    int i;
    for (i = 0; i < count; ++i) {
        const VocabWord* chosen = &list->words[arr[i]];
        if (arr[i] == cand_idx) {
            return 1;
        }
        if (strcmp(chosen->chinese, cand->chinese) == 0) {
            return 1;
        }
        if (equals_case_insensitive(chosen->english, cand->english)) {
            return 1;
        }
    }
    return 0;
}

/*
 * Fisher-Yates 洗牌演算法 (Shuffle)
 * 演算法說明：由陣列尾端往前走訪，每次在 [0 .. i] 區間隨機挑選位置 j 與 arr[i] 交換，
 * 可確保所有排列出現機率完全均等，時間複雜度 O(n)。
 */
static void fisher_yates_shuffle(int arr[], int n) {
    int i;
    for (i = n - 1; i > 0; --i) {
        int j = rand() % (i + 1);
        int temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }
}

/*
 * 初始化亂數種子 (以靜態旗標 g_seeded 保護，只執行一次)
 */
void QuizChoice_Init(void) {
    if (!g_seeded) {
        srand((unsigned int)time(NULL));
        g_seeded = 1;
    }
}

/*
 * 共用四選一出題核心：從指定索引池 (pool) 抽出正解，並從全題庫補齊 3 個干擾選項
 * 1. 先過濾出合法且不重複的 pool 索引 (0 <= idx < word_count)，避免越界與重複加權
 * 2. 隨機抽出正解索引；若候選大於 1 筆則盡量避開 avoid_word_index
 * 3. 補齊 3 個干擾選項時「優先挑選與正解同詞性者」，同詞性不夠再從全題庫補齊，
 *    且每一輪皆透過 conflicts_with_selected 確保中英文都不重複、無可用項目即回傳 0 避免無窮迴圈
 */
int QuizChoice_GenerateFromPool(
    const VocabList* list,
    QuizMode         mode,
    const int*       pool,
    int              pool_count,
    int              avoid_word_index,
    ChoiceQuestion*  out_question
) {
    int valid_pool[MAX_WORDS];
    int valid_count = 0;
    int word_count;
    int target_idx;
    int filled = 0;
    int i;

    /* 防呆檢查：檢查 NULL、模式合法性、pool 非空與題庫數量邊界 */
    if (!list || !out_question || !pool || pool_count <= 0) {
        return 0;
    }
    if (mode != QUIZ_MODE_ENG_TO_CHT && mode != QUIZ_MODE_CHT_TO_ENG) {
        return 0;
    }

    word_count = list->count;
    if (word_count > MAX_WORDS) {
        word_count = MAX_WORDS;
    }
    if (word_count < CHOICE_COUNT) {
        return 0;
    }

    /* 步驟 1：過濾 pool 中合法範圍且不重複的單字索引 */
    for (i = 0; i < pool_count && valid_count < MAX_WORDS; ++i) {
        int idx = pool[i];
        if (idx >= 0 && idx < word_count && !array_contains_int(valid_pool, valid_count, idx)) {
            valid_pool[valid_count++] = idx;
        }
    }
    if (valid_count == 0) {
        return 0;
    }

    QuizChoice_Init();
    memset(out_question, 0, sizeof(ChoiceQuestion));
    out_question->mode = mode;

    /* 步驟 2：隨機抽出正解單字索引；若有效候選 > 1 筆則盡量避開上一題 avoid_word_index */
    if (valid_count > 1 && avoid_word_index >= 0) {
        int filtered[MAX_WORDS];
        int filtered_count = 0;
        for (i = 0; i < valid_count; ++i) {
            if (valid_pool[i] != avoid_word_index) {
                filtered[filtered_count++] = valid_pool[i];
            }
        }
        if (filtered_count > 0) {
            target_idx = filtered[rand() % filtered_count];
        } else {
            target_idx = valid_pool[rand() % valid_count];
        }
    } else {
        target_idx = valid_pool[rand() % valid_count];
    }
    out_question->target_word_index = target_idx;

    /* 步驟 3：放入正解後，優先挑同詞性的不重複干擾選項；同詞性不足時再從全題庫補齊 */
    out_question->option_word_indices[filled++] = target_idx;
    while (filled < CHOICE_COUNT) {
        int distractors[MAX_WORDS];
        int distractor_count = 0;

        /* 第一輪：從全題庫找「與正解同詞性」且不重複的單字 */
        for (i = 0; i < word_count && distractor_count < MAX_WORDS; ++i) {
            if (has_same_base_pos(list->words[target_idx].pos, list->words[i].pos) &&
                !conflicts_with_selected(list, out_question->option_word_indices, filled, i)) {
                distractors[distractor_count++] = i;
            }
        }

        /* 第二輪：若同詞性單字已不足，改從全題庫找任意不重複單字補齊 */
        if (distractor_count == 0) {
            for (i = 0; i < word_count && distractor_count < MAX_WORDS; ++i) {
                if (!conflicts_with_selected(list, out_question->option_word_indices, filled, i)) {
                    distractors[distractor_count++] = i;
                }
            }
        }

        /* 若全題庫已找不到足夠的不重複選項，直接回傳 0 避免無窮迴圈 */
        if (distractor_count == 0) {
            return 0;
        }
        out_question->option_word_indices[filled++] = distractors[rand() % distractor_count];
    }

    /* 步驟 4：使用 Fisher-Yates 洗牌演算法打亂 4 個選項順序 */
    fisher_yates_shuffle(out_question->option_word_indices, CHOICE_COUNT);

    /* 步驟 5：找出洗牌後正解所在位置 (0 ~ 3) 並填入題目與各選項文字 */
    if (mode == QUIZ_MODE_ENG_TO_CHT) {
        snprintf(out_question->prompt_text, sizeof(out_question->prompt_text),
                 "%s  (%s)", list->words[target_idx].english, list->words[target_idx].pos);
    } else {
        snprintf(out_question->prompt_text, sizeof(out_question->prompt_text),
                 "%s  (%s)", list->words[target_idx].chinese, list->words[target_idx].pos);
    }

    out_question->correct_option = 0;
    for (i = 0; i < CHOICE_COUNT; ++i) {
        int w_idx = out_question->option_word_indices[i];
        if (w_idx == target_idx) {
            out_question->correct_option = i;
        }
        if (mode == QUIZ_MODE_ENG_TO_CHT) {
            snprintf(out_question->option_texts[i], sizeof(out_question->option_texts[i]),
                     "%s", list->words[w_idx].chinese);
        } else {
            snprintf(out_question->option_texts[i], sizeof(out_question->option_texts[i]),
                     "%s", list->words[w_idx].english);
        }
    }

    return 1;
}

/*
 * 產生一題四選一選擇題 (支援英文選中文 / 中文選英文)
 * 建立正解候選池後，直接呼叫 QuizChoice_GenerateFromPool 共用出題與同詞性干擾項邏輯。
 */
int QuizChoice_Generate(
    const VocabList* list,
    QuizMode         mode,
    int              only_favorites,
    int              avoid_word_index,
    ChoiceQuestion*  out_question
) {
    int candidates[MAX_WORDS];
    int candidate_count = 0;
    int word_count;
    int i;

    if (!list || !out_question) {
        return 0;
    }

    word_count = list->count;
    if (word_count > MAX_WORDS) {
        word_count = MAX_WORDS;
    }
    if (word_count < CHOICE_COUNT) {
        return 0;
    }

    /* 建立正解候選索引池 (依 only_favorites 決定是否僅限愛心單字) */
    for (i = 0; i < word_count && candidate_count < MAX_WORDS; ++i) {
        if (!only_favorites || list->words[i].is_favorite != 0) {
            candidates[candidate_count++] = i;
        }
    }
    if (candidate_count == 0) {
        return 0;
    }

    return QuizChoice_GenerateFromPool(
        list,
        mode,
        candidates,
        candidate_count,
        avoid_word_index,
        out_question
    );
}

/*
 * 驗證玩家選擇的選項索引 (0 ~ 3) 是否等於正確答案索引
 */
int QuizChoice_CheckAnswer(
    const ChoiceQuestion* question,
    int                   selected_option
) {
    if (!question || selected_option < 0 || selected_option >= CHOICE_COUNT) {
        return 0;
    }
    return (selected_option == question->correct_option) ? 1 : 0;
}
