#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <string.h>
#include "quiz_spell.h"

/*
 * [Master 初始骨架預設檔 - 待組員 B 於 feat/spelling-quiz 分支實作]
 */

int QuizSpell_Generate(
    const VocabList* list,
    int              only_favorites,
    int              avoid_word_index,
    SpellQuestion*   out_question
) {
    (void)only_favorites;
    (void)avoid_word_index;
    if (!list || list->count <= 0 || !out_question) return 0;

    memset(out_question, 0, sizeof(SpellQuestion));
    out_question->target_word_index = 0;
    strncpy(out_question->prompt_chinese, list->words[0].chinese, sizeof(out_question->prompt_chinese) - 1);
    strncpy(out_question->prompt_pos, list->words[0].pos, sizeof(out_question->prompt_pos) - 1);
    strncpy(out_question->hint_masked, "[待實作提示]", sizeof(out_question->hint_masked) - 1);
    out_question->hint_level = 0;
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
