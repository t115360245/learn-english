#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <string.h>
#include "quiz_choice.h"

/*
 * [Master 初始骨架預設檔 - 待組員 A 於 feat/vocab-and-choice 分支實作]
 */

void QuizChoice_Init(void) {
    /* 待組員 A 實作 srand 初始化 */
}

int QuizChoice_Generate(
    const VocabList* list,
    QuizMode         mode,
    int              only_favorites,
    int              avoid_word_index,
    ChoiceQuestion*  out_question
) {
    int i;
    (void)only_favorites;
    (void)avoid_word_index;
    if (!list || list->count < CHOICE_COUNT || !out_question) return 0;

    memset(out_question, 0, sizeof(ChoiceQuestion));
    out_question->mode = mode;
    out_question->target_word_index = 0;
    out_question->correct_option = 0;
    snprintf(out_question->prompt_text, sizeof(out_question->prompt_text),
             "[待實作] %s", list->words[0].english);
    for (i = 0; i < CHOICE_COUNT; ++i) {
        out_question->option_word_indices[i] = i;
        snprintf(out_question->option_texts[i], sizeof(out_question->option_texts[i]),
                 "%s", list->words[i].chinese);
    }
    return 1;
}

int QuizChoice_CheckAnswer(
    const ChoiceQuestion* question,
    int                   selected_option
) {
    if (!question) return 0;
    return (selected_option == question->correct_option) ? 1 : 0;
}
