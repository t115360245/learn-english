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

/* 檢查整數陣列前 count 筆中是否已存在指定索引 value (避免重複選項) */
static int contains_index(const int arr[], int count, int value) {
    int i;
    for (i = 0; i < count; ++i) {
        if (arr[i] == value) {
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
 */
int QuizChoice_Generate(
    const VocabList* list,
    QuizMode         mode,
    int              only_favorites,
    int              avoid_word_index,
    ChoiceQuestion*  out_question
) {
    int target_idx;
    int filled = 0;
    int i;

    (void)only_favorites;
    (void)avoid_word_index;

    /* 防呆檢查：單字庫至少需有 CHOICE_COUNT (4) 個單字才能組成四選一 */
    if (!list || !out_question || list->count < CHOICE_COUNT) {
        return 0;
    }
    if (mode != QUIZ_MODE_ENG_TO_CHT && mode != QUIZ_MODE_CHT_TO_ENG) {
        return 0;
    }

    QuizChoice_Init();
    memset(out_question, 0, sizeof(ChoiceQuestion));
    out_question->mode = mode;

    /* 步驟 1：從全題庫隨機選出正解單字索引 */
    target_idx = rand() % list->count;
    out_question->target_word_index = target_idx;

    /* 步驟 2：先放入正解索引，再從全題庫隨機挑出 3 個互不重複的干擾選項 */
    out_question->option_word_indices[filled++] = target_idx;
    while (filled < CHOICE_COUNT) {
        int cand = rand() % list->count;
        if (!contains_index(out_question->option_word_indices, filled, cand)) {
            out_question->option_word_indices[filled++] = cand;
        }
    }

    /* 步驟 3：使用 Fisher-Yates 洗牌演算法打亂 4 個選項順序 */
    fisher_yates_shuffle(out_question->option_word_indices, CHOICE_COUNT);

    /* 步驟 4：找出洗牌後正解所在位置 (0 ~ 3) 並填入題目與各選項文字 */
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
