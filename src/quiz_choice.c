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
 * 課堂技術應用：Struct 結構指標、陣列 (Array)、迴圈 (for/while)、亂數 (srand/rand)、Fisher-Yates 洗牌演算法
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

/* 不分大小寫比較兩個英文單字是否相同 */
static int equals_case_insensitive(const char* a, const char* b) {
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
 * 產生一題四選一選擇題 (支援英文選中文 / 中文選英文)
 * 課堂技術：Struct 結構指標、陣列、while/for 迴圈、亂數抽題與 Fisher-Yates 洗牌
 * - only_favorites != 0：正解僅從愛心單字 (is_favorite != 0) 抽出，若無愛心單字回傳 0；
 *   干擾選項仍從全題庫 (0 ~ list->count - 1) 補齊，確保只有 1 個愛心單字也能湊滿四選一。
 * - avoid_word_index >= 0 且候選池大於 1 筆時，排除上一題單字，避免連續重複抽題。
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
    int target_idx;
    int filled = 0;
    int i;

    /* 防呆檢查：單字庫至少需有 CHOICE_COUNT (4) 個單字才能組成四選一 */
    if (!list || !out_question || list->count < CHOICE_COUNT) {
        return 0;
    }
    if (mode != QUIZ_MODE_ENG_TO_CHT && mode != QUIZ_MODE_CHT_TO_ENG) {
        return 0;
    }

    /* 步驟 1：建立正解候選索引池 (依 only_favorites 決定是否僅限愛心單字) */
    for (i = 0; i < list->count && candidate_count < MAX_WORDS; ++i) {
        if (!only_favorites || list->words[i].is_favorite != 0) {
            candidates[candidate_count++] = i;
        }
    }
    if (candidate_count == 0) {
        return 0;
    }

    QuizChoice_Init();
    memset(out_question, 0, sizeof(ChoiceQuestion));
    out_question->mode = mode;

    /* 步驟 2：隨機抽出正解單字索引；若候選池 > 1 筆則避免連續抽到 avoid_word_index */
    if (candidate_count > 1 && avoid_word_index >= 0) {
        int filtered[MAX_WORDS];
        int filtered_count = 0;
        for (i = 0; i < candidate_count; ++i) {
            if (candidates[i] != avoid_word_index) {
                filtered[filtered_count++] = candidates[i];
            }
        }
        if (filtered_count > 0) {
            target_idx = filtered[rand() % filtered_count];
        } else {
            target_idx = candidates[rand() % candidate_count];
        }
    } else {
        target_idx = candidates[rand() % candidate_count];
    }
    out_question->target_word_index = target_idx;

    /* 步驟 3：先放入正解索引，再從不重複候選池補齊 3 個干擾選項 (保證中文與英文皆彼此不同) */
    out_question->option_word_indices[filled++] = target_idx;
    while (filled < CHOICE_COUNT) {
        int distractors[MAX_WORDS];
        int distractor_count = 0;
        for (i = 0; i < list->count && distractor_count < MAX_WORDS; ++i) {
            if (!conflicts_with_selected(list, out_question->option_word_indices, filled, i)) {
                distractors[distractor_count++] = i;
            }
        }
        /* 若題庫中已無足夠的不重複選項，直接回傳 0 避免無窮迴圈 */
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
