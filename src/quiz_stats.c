#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <string.h>
#include "quiz_stats.h"

/*
 * [Master 初始骨架預設檔 - 待組員 B 於 feat/spelling-quiz 分支實作]
 */

void QuizStats_Reset(QuizStats* stats) {
    if (!stats) return;
    memset(stats, 0, sizeof(QuizStats));
}

void QuizStats_Record(QuizStats* stats, int word_index, int is_correct) {
    (void)word_index;
    if (!stats) return;
    stats->total_answered++;
    if (is_correct) {
        stats->correct_count++;
    } else {
        stats->wrong_count++;
    }
}

double QuizStats_GetAccuracy(const QuizStats* stats) {
    if (!stats || stats->total_answered <= 0) return 0.0;
    return (double)stats->correct_count * 100.0 / (double)stats->total_answered;
}

void QuizStats_FormatSummary(const QuizStats* stats, char* out_buf, int buf_size) {
    if (!stats || !out_buf || buf_size <= 0) return;
    snprintf(out_buf, (size_t)buf_size, "已作答: %d | 答對: %d",
             stats->total_answered, stats->correct_count);
}
