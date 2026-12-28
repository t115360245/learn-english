#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "quiz_spell.h"

/*
 * [組員 B - 功能 4：看中文拼出英文模組]
 * 涵蓋課堂技術：
 * - Struct 指標操作與陣列 (VocabList / SpellQuestion / 候選題庫索引陣列)
 * - 迴圈與條件篩選 (愛心最愛單字過濾、避免連續重複抽題)
 * - 字元指標與字串處理 (初始底線與字數提示格式化)
 */

/* 靜態旗標：確保亂數種子僅在首次抽題時初始化一次 */
static int s_rng_initialized = 0;

/* 產生等級 0 的初始全底線字數提示，例如 "_ _ _ _ _ _  (6 字母)" */
static void BuildInitialUnderscoreHint(const char* word, char* out_buf, int buf_size) {
    int len = 0;
    int pos = 0;
    int letter_count = 0;
    int i;

    if (!word || !out_buf || buf_size <= 0) {
        return;
    }

    len = (int)strlen(word);
    for (i = 0; i < len && pos < buf_size - 1; i++) {
        if (i > 0 && pos < buf_size - 1) {
            out_buf[pos++] = ' ';
        }
        if (pos < buf_size - 1) {
            if (word[i] == ' ' || word[i] == '-') {
                out_buf[pos++] = word[i];
            } else {
                out_buf[pos++] = '_';
                letter_count++;
            }
        }
    }
    out_buf[pos] = '\0';

    /* 附加字數提示資訊，並確保不超過緩衝區上限 */
    if (pos < buf_size - 1) {
        snprintf(out_buf + pos, (size_t)(buf_size - pos), "  (%d 字母)", letter_count);
    }
}

int QuizSpell_Generate(
    const VocabList* list,
    int              only_favorites,
    int              avoid_word_index,
    SpellQuestion*   out_question
) {
    int candidates[MAX_WORDS];
    int candidate_count = 0;
    int selected_index = -1;
    int i;

    /* 參數合法性檢查 */
    if (!list || !out_question || list->count <= 0) {
        return 0;
    }

    /* 首次呼叫時初始化亂數種子 */
    if (!s_rng_initialized) {
        srand((unsigned int)time(NULL));
        s_rng_initialized = 1;
    }

    /* 依據愛心篩選條件建立候選單字索引陣列 */
    for (i = 0; i < list->count && candidate_count < MAX_WORDS; i++) {
        if (only_favorites && list->words[i].is_favorite == 0) {
            continue;
        }
        candidates[candidate_count++] = i;
    }

    /* 若篩選後無可用單字，回傳 0 通知呼叫端 */
    if (candidate_count <= 0) {
        return 0;
    }

    /* 若候選池大於 1 題且有指定需避開的上一題，避免連續抽到同一個單字 */
    if (candidate_count > 1 && avoid_word_index >= 0) {
        int filtered[MAX_WORDS];
        int filtered_count = 0;
        for (i = 0; i < candidate_count; i++) {
            if (candidates[i] != avoid_word_index) {
                filtered[filtered_count++] = candidates[i];
            }
        }
        if (filtered_count > 0) {
            selected_index = filtered[rand() % filtered_count];
        } else {
            selected_index = candidates[rand() % candidate_count];
        }
    } else {
        selected_index = candidates[rand() % candidate_count];
    }

    /* 清空並填入題目結構體欄位 */
    memset(out_question, 0, sizeof(SpellQuestion));
    out_question->target_word_index = selected_index;
    strncpy(out_question->prompt_chinese, list->words[selected_index].chinese, sizeof(out_question->prompt_chinese) - 1);
    out_question->prompt_chinese[sizeof(out_question->prompt_chinese) - 1] = '\0';
    strncpy(out_question->prompt_pos, list->words[selected_index].pos, sizeof(out_question->prompt_pos) - 1);
    out_question->prompt_pos[sizeof(out_question->prompt_pos) - 1] = '\0';
    out_question->hint_level = 0;

    /* 產生等級 0 的初始底線提示字串 */
    BuildInitialUnderscoreHint(
        list->words[selected_index].english,
        out_question->hint_masked,
        (int)sizeof(out_question->hint_masked)
    );

    return 1;
}

void QuizSpell_NextHint(
    const VocabList* list,
    SpellQuestion*   inout_question
) {
    (void)list;
    (void)inout_question;
}

int QuizSpell_CheckAnswer(
    const VocabList*     list,
    const SpellQuestion* question,
    const char*          user_input
) {
    if (!list || !question || !user_input) return 0;
    return (strcmp(list->words[question->target_word_index].english, user_input) == 0) ? 1 : 0;
}
