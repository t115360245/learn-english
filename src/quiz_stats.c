#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <string.h>
#include "quiz_stats.h"

/*
 * [組員 B - 測驗計分、最高連對紀錄與錯題回顧統計模組]
 * 涵蓋課堂技術：
 * - Struct 指標操作 (QuizStats*)
 * - 陣列線性搜尋去重複 (wrong_word_indices[] 錯題清單收集)
 * - 浮點數運算與防除以零保護 (正確率百分比計算)
 * - UTF-8 字串格式化 (snprintf 狀態列摘要輸出)
 */

/* 初始化 / 重置統計結構體所有欄位為 0 */
void QuizStats_Reset(QuizStats* stats) {
    if (!stats) {
        return;
    }
    memset(stats, 0, sizeof(QuizStats));
}

/*
 * 記錄一題作答結果：
 * - 答對 (is_correct != 0)：答對數與目前連對加 1，破紀錄則更新最高連對。
 * - 答錯 (is_correct == 0)：答錯數加 1、目前連對歸零，並以不重複方式收集錯題索引。
 */
void QuizStats_Record(QuizStats* stats, int word_index, int is_correct) {
    int already_recorded = 0;
    int i;

    if (!stats) {
        return;
    }

    stats->total_answered++;

    if (is_correct != 0) {
        stats->correct_count++;
        stats->current_streak++;
        if (stats->current_streak > stats->best_streak) {
            stats->best_streak = stats->current_streak;
        }
    } else {
        stats->wrong_count++;
        stats->current_streak = 0;

        /* 僅記錄有效且尚未出現在錯題清單中的單字索引 */
        if (word_index >= 0 && stats->wrong_word_count < MAX_WRONG_HISTORY) {
            for (i = 0; i < stats->wrong_word_count; i++) {
                if (stats->wrong_word_indices[i] == word_index) {
                    already_recorded = 1;
                    break;
                }
            }
            if (!already_recorded) {
                stats->wrong_word_indices[stats->wrong_word_count++] = word_index;
            }
        }
    }
}

/*
 * 計算正確率百分比 (0.0 ~ 100.0)
 * 未作答或指標為 NULL 時回傳 0.0，避免除以零錯誤。
 */
double QuizStats_GetAccuracy(const QuizStats* stats) {
    if (!stats || stats->total_answered <= 0) {
        return 0.0;
    }
    return ((double)stats->correct_count * 100.0) / (double)stats->total_answered;
}

/*
 * 格式化輸出 UTF-8 統計摘要字串
 * 格式："作答: %d 題 | 答對: %d | 答錯: %d | 正確率: %.1f%% | 連對: %d (最高 %d)"
 */
void QuizStats_FormatSummary(const QuizStats* stats, char* out_buf, int buf_size) {
    double accuracy = 0.0;

    if (!stats || !out_buf || buf_size <= 0) {
        return;
    }

    accuracy = QuizStats_GetAccuracy(stats);
    snprintf(
        out_buf,
        (size_t)buf_size,
        "作答: %d 題 | 答對: %d | 答錯: %d | 正確率: %.1f%% | 連對: %d (最高 %d)",
        stats->total_answered,
        stats->correct_count,
        stats->wrong_count,
        accuracy,
        stats->current_streak,
        stats->best_streak
    );
}
