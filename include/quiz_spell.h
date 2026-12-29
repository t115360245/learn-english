#ifndef QUIZ_SPELL_H
#define QUIZ_SPELL_H

#include "common.h"

/*
 * [組員 B 負責模組一]
 * 負責「功能 4：看中文拼出英文」之抽題、分段字母遮罩提示與不分大小寫拼字比對。
 */

typedef struct {
    int  target_word_index;             /* 正解單字在 VocabList 中的 index (供右上角愛心使用) */
    char prompt_chinese[MAX_CHT_LEN];   /* 題目：中文解釋 */
    char prompt_pos[MAX_POS_LEN];       /* 詞性提示 */
    char hint_masked[MAX_ENG_LEN];      /* 字母提示字串，如 "_ _ _ _ _ (5)" 或 "a _ _ _ e (5)" */
    int  hint_level;                    /* 提示等級 (0: 僅底線與字數, 1: 顯示首尾字母, 2: 顯示偶數位置字母) */
} SpellQuestion;

/*
 * 產生一題看中文拼英文題目
 * - only_favorites: 1 代表只從「不太會的單字(愛心)」抽題，0 代表全題庫抽題
 * - avoid_word_index: 避免與上一題重複 (-1 代表不限制)
 * - 成功回傳 1，無可用單字回傳 0
 */
int QuizSpell_Generate(
    const VocabList* list,
    int              only_favorites,
    int              avoid_word_index,
    SpellQuestion*   out_question
);

/*
 * 只從指定的 pool 索引陣列中產生一題看中文拼英文題目
 * - avoid_word_index: 避免與上一題重複 (-1 代表不限制)
 * - pool 為空或無合法索引回傳 0，成功回傳 1
 */
int QuizSpell_GenerateFromPool(
    const VocabList* list,
    const int*       pool,
    int              pool_count,
    int              avoid_word_index,
    SpellQuestion*   out_question
);

/* 提升一級提示並更新 inout_question->hint_masked */
void QuizSpell_NextHint(
    const VocabList* list,
    SpellQuestion*   inout_question
);

/*
 * 驗證使用者輸入的英文單字是否正確
 * 需自動忽略前後空白字元，並進行不分大小寫 (case-insensitive) 比對。
 * 正確回傳 1，錯誤回傳 0。
 */
int QuizSpell_CheckAnswer(
    const VocabList*     list,
    const SpellQuestion* question,
    const char*          user_input
);

#endif /* QUIZ_SPELL_H */
