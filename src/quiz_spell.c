#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <ctype.h>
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

/*
 * 依據提示等級產生遮罩提示字串（課堂技術：switch-case 狀態切換）
 * - level 0：全底線加字數，例如 "_ _ _ _ _ _  (6 字母)"
 * - level 1：顯示字首字母（長度 >= 4 時同時顯示字尾），例如 "b _ _ _ _ t  (6 字母)"
 * - level 2：顯示字首、字尾以及所有偶數索引 (i % 2 == 0) 字母，例如 "b _ d _ e t  (6 字母)"
 */
static void BuildMaskedHint(const char* word, int hint_level, char* out_buf, int buf_size) {
    int len = 0;
    int pos = 0;
    int letter_count = 0;
    int i;

    if (!word || !out_buf || buf_size <= 0) {
        return;
    }

    len = (int)strlen(word);
    for (i = 0; i < len && pos < buf_size - 1; i++) {
        int show_char = 0;

        if (i > 0 && pos < buf_size - 1) {
            out_buf[pos++] = ' ';
        }
        if (pos >= buf_size - 1) {
            break;
        }

        switch (hint_level) {
            case 0:
                show_char = 0;
                break;
            case 1:
                if (i == 0 || (len >= 4 && i == len - 1)) {
                    show_char = 1;
                }
                break;
            case 2:
            default:
                if (i == 0 || i == len - 1 || (i % 2 == 0)) {
                    show_char = 1;
                }
                break;
        }

        out_buf[pos++] = show_char ? word[i] : '_';
        letter_count++;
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
    BuildMaskedHint(
        list->words[selected_index].english,
        0,
        out_question->hint_masked,
        (int)sizeof(out_question->hint_masked)
    );

    return 1;
}

/*
 * 推進拼字提示等級 (0 -> 1 -> 2，達等級 2 後維持在 2)
 * 使用 switch-case 控制狀態切換並更新 inout_question->hint_masked。
 */
void QuizSpell_NextHint(
    const VocabList* list,
    SpellQuestion*   inout_question
) {
    const char* target_word = NULL;

    if (!list || !inout_question) {
        return;
    }
    if (inout_question->target_word_index < 0 || inout_question->target_word_index >= list->count) {
        return;
    }

    /* 狀態機切換提示等級：0 -> 1 -> 2，達上限 2 後保持不變 */
    switch (inout_question->hint_level) {
        case 0:
            inout_question->hint_level = 1;
            break;
        case 1:
            inout_question->hint_level = 2;
            break;
        case 2:
        default:
            inout_question->hint_level = 2;
            break;
    }

    target_word = list->words[inout_question->target_word_index].english;
    BuildMaskedHint(
        target_word,
        inout_question->hint_level,
        inout_question->hint_masked,
        (int)sizeof(inout_question->hint_masked)
    );
}

/* 判斷是否為需略過的空白字元 */
static int IsTrimWhitespace(char c) {
    return (c == ' ' || c == '\t' || c == '\r' || c == '\n');
}

/*
 * 驗證使用者拼字答案（字元指標前後去空白 + tolower 不分大小寫精確比對）
 * 相符回傳 1，不符或輸入無效回傳 0。
 */
int QuizSpell_CheckAnswer(
    const VocabList*     list,
    const SpellQuestion* question,
    const char*          user_input
) {
    const char* start = NULL;
    const char* end = NULL;
    const char* target = NULL;
    size_t trimmed_len = 0;
    size_t target_len = 0;
    size_t i;

    /* 參數與索引範圍合法性檢查 */
    if (!list || !question || !user_input) {
        return 0;
    }
    if (question->target_word_index < 0 || question->target_word_index >= list->count) {
        return 0;
    }

    /* 略過開頭空白字元 (' ', '\t', '\r', '\n') */
    start = user_input;
    while (*start != '\0' && IsTrimWhitespace(*start)) {
        start++;
    }

    /* 若清理開頭後已到字串結尾，代表輸入全為空白 */
    if (*start == '\0') {
        return 0;
    }

    /* 從字串結尾往前略過結尾空白字元 */
    end = start + strlen(start);
    while (end > start && IsTrimWhitespace(*(end - 1))) {
        end--;
    }

    trimmed_len = (size_t)(end - start);
    target = list->words[question->target_word_index].english;
    target_len = strlen(target);

    /* 長度不同直接判定不符（避免前綴誤判） */
    if (trimmed_len != target_len) {
        return 0;
    }

    /* 逐字元轉小寫進行不分大小寫精確比對 */
    for (i = 0; i < trimmed_len; i++) {
        if (tolower((unsigned char)start[i]) != tolower((unsigned char)target[i])) {
            return 0;
        }
    }

    return 1;
}
