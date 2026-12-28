#ifndef QUIZ_STATS_H
#define QUIZ_STATS_H

#include "common.h"

/*
 * [組員 B 負責模組二]
 * 負責測驗作答計分、連續答對紀錄、正確率計算與錯題清單彙整。
 */

#define MAX_WRONG_HISTORY 50

typedef struct {
    int total_answered;                         /* 累積作答題數 */
    int correct_count;                          /* 累積答對題數 */
    int wrong_count;                            /* 累積答錯題數 */
    int current_streak;                         /* 目前連勝 (連續答對) */
    int best_streak;                            /* 最高連勝紀錄 */
    int wrong_word_indices[MAX_WRONG_HISTORY];  /* 答錯過的單字 index (不重複紀錄) */
    int wrong_word_count;                       /* 答錯的不重複單字數 */
} QuizStats;

/* 初始化 / 重置統計資料 */
void QuizStats_Reset(QuizStats* stats);

/* 記錄一題作答結果 (is_correct: 1 為答對, 0 為答錯) */
void QuizStats_Record(QuizStats* stats, int word_index, int is_correct);

/* 取得答對率百分比 (0.0 ~ 100.0) */
double QuizStats_GetAccuracy(const QuizStats* stats);

/* 格式化統計狀態列文字，例如 "作答: 5 題 | 答對: 4 | 正確率: 80.0% | 連對: 2" */
void QuizStats_FormatSummary(const QuizStats* stats, char* out_buf, int buf_size);

#endif /* QUIZ_STATS_H */
