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

/* 判斷是否為需原樣保留的分隔字元（空白與連字號不以底線遮蔽） */
static int IsDisplayPassthroughChar(char c) {
    return (c == ' ' || c == '-');
}

/*
 * 依據提示等級判斷第 index 個字元是否應揭露：
 * - level 0：全部遮蔽為底線
 * - level 1：顯示字首字母（單字總長度 >= 4 時同時顯示字尾）
 * - level 2：顯示字首、字尾以及所有偶數索引 (index % 2 == 0) 字母
 */
static int ShouldRevealChar(int index, int len, int hint_level) {
    switch (hint_level) {
        case 0:
            return 0;
        case 1:
            return (index == 0 || (len >= 4 && index == len - 1));
        case 2:
        default:
            return (index == 0 || index == len - 1 || (index % 2 == 0));
    }
}

/*
 * 依據提示等級產生遮罩提示字串（課堂技術：函式模組化、switch-case 狀態切換）
 * 連字號 '-' 與空白 ' ' 會原樣顯示且不計入字母數量，提升使用者輸入體驗。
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
        if (i > 0 && pos < buf_size - 1) {
            out_buf[pos++] = ' ';
        }
        if (pos >= buf_size - 1) {
            break;
        }

        if (IsDisplayPassthroughChar(word[i])) {
            /* 連字號 '-' 與空白原樣顯示，不以底線遮蔽、不計入字母數 */
            out_buf[pos++] = word[i];
        } else {
            out_buf[pos++] = ShouldRevealChar(i, len, hint_level) ? word[i] : '_';
            letter_count++;
        }
    }
    out_buf[pos] = '\0';

    /* 附加字數提示資訊，並確保不超過緩衝區上限 */
    if (pos < buf_size - 1) {
        snprintf(out_buf + pos, (size_t)(buf_size - pos), "  (%d 字母)", letter_count);
    }
}

/*
 * 共用輔助函式：從候選索引陣列 candidates 中隨機挑選一題並填入 out_question
 * （若候選數 > 1 且有指定 avoid_word_index，盡量避免連續重複）
 */
static int GenerateFromCandidates(
    const VocabList* list,
    const int*       candidates,
    int              candidate_count,
    int              avoid_word_index,
    SpellQuestion*   out_question
) {
    int selected_index = -1;
    int i;

    if (!list || !candidates || !out_question || candidate_count <= 0 || list->count <= 0) {
        return 0;
    }

    /* 首次呼叫時初始化亂數種子 */
    if (!s_rng_initialized) {
        srand((unsigned int)time(NULL));
        s_rng_initialized = 1;
    }

    /* 若候選池大於 1 題且有指定需避開的上一題，避免連續抽到同一個單字 */
    if (candidate_count > 1 && avoid_word_index >= 0) {
        int filtered[MAX_WORDS];
        int filtered_count = 0;
        for (i = 0; i < candidate_count && filtered_count < MAX_WORDS; i++) {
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

int QuizSpell_Generate(
    const VocabList* list,
    int              only_favorites,
    int              avoid_word_index,
    SpellQuestion*   out_question
) {
    int candidates[MAX_WORDS];
    int candidate_count = 0;
    int i;

    /* 參數合法性檢查 */
    if (!list || !out_question || list->count <= 0) {
        return 0;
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

    return GenerateFromCandidates(list, candidates, candidate_count, avoid_word_index, out_question);
}

/*
 * 只從指定的 pool 索引陣列中隨機產生一題拼字題，並盡量避開 avoid_word_index。
 * 若 pool 為空或裡面沒有任何合法的單字庫索引，回傳 0。
 */
int QuizSpell_GenerateFromPool(
    const VocabList* list,
    const int*       pool,
    int              pool_count,
    int              avoid_word_index,
    SpellQuestion*   out_question
) {
    int candidates[MAX_WORDS];
    int candidate_count = 0;
    int i;

    /* 參數合法性檢查 */
    if (!list || !pool || !out_question || pool_count <= 0 || list->count <= 0) {
        return 0;
    }

    /* 只保留在合法範圍 [0, list->count - 1] 內的單字索引 */
    for (i = 0; i < pool_count && candidate_count < MAX_WORDS; i++) {
        int idx = pool[i];
        if (idx >= 0 && idx < list->count) {
            candidates[candidate_count++] = idx;
        }
    }

    if (candidate_count <= 0) {
        return 0;
    }

    return GenerateFromCandidates(list, candidates, candidate_count, avoid_word_index, out_question);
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

/* 比較去空白後的輸入字串與英文單字是否完全相符（不分大小寫） */
static int EqualsTrimmedCaseInsensitive(const char* input_start, size_t input_len, const char* word) {
    size_t i;

    if (!input_start || !word || strlen(word) != input_len) {
        return 0;
    }
    for (i = 0; i < input_len; i++) {
        if (tolower((unsigned char)input_start[i]) != tolower((unsigned char)word[i])) {
            return 0;
        }
    }
    return 1;
}

/*
 * 取得 pos 欄位中「|」前面的基礎詞性範圍（例如 "n. | B1" -> "n."），
 * 自動略過前後空白字元。
 */
static void GetBasePosSlice(const char* pos, const char** out_start, size_t* out_len) {
    const char* start = pos;
    const char* end = NULL;

    *out_start = pos;
    *out_len = 0;
    if (!pos) {
        return;
    }

    while (*start != '\0' && IsTrimWhitespace(*start)) {
        start++;
    }

    end = start;
    while (*end != '\0' && *end != '|') {
        end++;
    }
    while (end > start && IsTrimWhitespace(*(end - 1))) {
        end--;
    }

    *out_start = start;
    *out_len = (size_t)(end - start);
}

/* 比較兩個單字的基礎詞性（「|」前面的部分）是否相同 */
static int IsSameBasePos(const char* pos_a, const char* pos_b) {
    const char* start_a = NULL;
    const char* start_b = NULL;
    size_t len_a = 0;
    size_t len_b = 0;
    size_t i;

    GetBasePosSlice(pos_a, &start_a, &len_a);
    GetBasePosSlice(pos_b, &start_b, &len_b);

    if (len_a != len_b) {
        return 0;
    }
    for (i = 0; i < len_a; i++) {
        if (tolower((unsigned char)start_a[i]) != tolower((unsigned char)start_b[i])) {
            return 0;
        }
    }
    return 1;
}

/*
 * 驗證使用者拼字答案（字元指標前後去空白 + tolower 不分大小寫比對）
 * 若輸入單字等於題目正解，或存在於題庫中且中文與基礎詞性（「|」前）皆相同，即回傳 1。
 */
int QuizSpell_CheckAnswer(
    const VocabList*     list,
    const SpellQuestion* question,
    const char*          user_input
) {
    const char* start = NULL;
    const char* end = NULL;
    const VocabWord* target = NULL;
    size_t trimmed_len = 0;
    int i;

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
    target = &list->words[question->target_word_index];

    /* 先比對原題目正解（最常見情況，可立即回傳） */
    if (EqualsTrimmedCaseInsensitive(start, trimmed_len, target->english)) {
        return 1;
    }

    /* 若不同於抽中單字，掃描題庫檢查是否為中文與基礎詞性皆相同的同義字 */
    for (i = 0; i < list->count; i++) {
        const VocabWord* word = &list->words[i];
        if (EqualsTrimmedCaseInsensitive(start, trimmed_len, word->english) &&
            strcmp(word->chinese, target->chinese) == 0 &&
            IsSameBasePos(word->pos, target->pos)) {
            return 1;
        }
    }

    return 0;
}
