#ifndef QUIZ_CHOICE_H
#define QUIZ_CHOICE_H

#include "common.h"

/*
 * [組員 A 負責模組二]
 * 負責「功能 2：用英文選中文」與「功能 3：中文選英文」四選一隨機出題與洗牌邏輯。
 */

typedef struct {
    QuizMode mode;                              /* QUIZ_MODE_ENG_TO_CHT 或 QUIZ_MODE_CHT_TO_ENG */
    int      target_word_index;                 /* 正解單字在 VocabList 中的 index (供右上角愛心使用) */
    int      option_word_indices[CHOICE_COUNT]; /* 4 個選項各自對應的單字 index */
    int      correct_option;                    /* 正確答案的選項索引 (0 ~ 3) */
    char     prompt_text[256];                  /* 題目文字 */
    char     option_texts[CHOICE_COUNT][256];   /* 4 個選項按鈕顯示文字 */
} ChoiceQuestion;

/* 初始化亂數種子 */
void QuizChoice_Init(void);

/*
 * 產生一題四選一選擇題
 * - only_favorites: 1 代表題目只從「不太會的單字(愛心)」抽出 (干擾選項優先同詞性、不足由全題庫補齊)；0 代表從全題庫抽題
 * - avoid_word_index: 上一題單字 index，盡量避免連續重複 (-1 代表不限制)
 * - 成功產生回傳 1，若總題庫不足 4 字或無可用的愛心單字則回傳 0
 */
int QuizChoice_Generate(
    const VocabList* list,
    QuizMode         mode,
    int              only_favorites,
    int              avoid_word_index,
    ChoiceQuestion*  out_question
);

/*
 * 從指定的單字索引池 (pool) 抽出正解，產生一題四選一選擇題 (例如「只考錯過的單字」)
 * - pool / pool_count: 正解候選單字於 VocabList 中的索引陣列與數量；若為空或無有效索引則回傳 0
 * - 干擾選項仍從全題庫挑選 (優先同詞性，不足時由全題庫補齊)，且各選項中英文皆不重複
 * - avoid_word_index: 上一題單字 index，盡量避免連續重複 (-1 代表不限制)
 */
int QuizChoice_GenerateFromPool(
    const VocabList* list,
    QuizMode         mode,
    const int*       pool,
    int              pool_count,
    int              avoid_word_index,
    ChoiceQuestion*  out_question
);

/* 檢查玩家選的選項 (0 ~ 3) 是否為正確答案，正確回傳 1，錯誤回傳 0 */
int QuizChoice_CheckAnswer(
    const ChoiceQuestion* question,
    int                   selected_option
);

#endif /* QUIZ_CHOICE_H */
