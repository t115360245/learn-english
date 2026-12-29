#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <stdlib.h>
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

/* 依單字 id 在單字庫中尋找對應的陣列 index；找不到回傳 -1 */
static int FindWordIndexById(const VocabList* list, int word_id) {
    int i;

    if (!list || list->count <= 0) {
        return -1;
    }
    for (i = 0; i < list->count; i++) {
        if (list->words[i].id == word_id) {
            return i;
        }
    }
    return -1;
}

/* 將錯題 index 不重複加入 stats->wrong_word_indices[] */
static void AddWrongIndexUnique(QuizStats* stats, int word_index) {
    int i;

    if (!stats || word_index < 0 || stats->wrong_word_count >= MAX_WRONG_HISTORY) {
        return;
    }
    for (i = 0; i < stats->wrong_word_count; i++) {
        if (stats->wrong_word_indices[i] == word_index) {
            return;
        }
    }
    stats->wrong_word_indices[stats->wrong_word_count++] = word_index;
}

/* 去除一行文字的前後空白與換行字元 */
static char* TrimLine(char* line) {
    size_t len = 0;

    while (*line == ' ' || *line == '\t' || *line == '\r' || *line == '\n') {
        line++;
    }
    len = strlen(line);
    while (len > 0 &&
           (line[len - 1] == ' ' || line[len - 1] == '\t' ||
            line[len - 1] == '\r' || line[len - 1] == '\n')) {
        line[--len] = '\0';
    }
    return line;
}

/* 解析純整數字串；成功回傳 1 並寫入 out_val，否則回傳 0 */
static int ParseStrictInt(const char* str, int* out_val) {
    char* endptr = NULL;
    long val = 0;

    if (!str || str[0] == '\0' || !out_val) {
        return 0;
    }
    val = strtol(str, &endptr, 10);
    if (endptr == str || *endptr != '\0') {
        return 0;
    }
    if (val < -2147483647L || val > 2147483647L) {
        return 0;
    }
    *out_val = (int)val;
    return 1;
}

/*
 * 將最高連對與錯題（存單字 id，不存陣列 index）寫入文字檔。
 * 先寫入 "<path>.tmp" 暫存檔，確認寫入成功後再取代原檔。
 * 檔案格式範例：
 *   best_streak=5
 *   wrong_id=12
 *   wrong_id=45
 * 成功回傳 1，失敗回傳 0。
 */
int QuizStats_Save(const QuizStats* stats, const VocabList* list, const char* path) {
    char tmp_path[300];
    FILE* fp = NULL;
    int written = 0;
    int best = 0;
    int i;

    if (!stats || !list || !path || path[0] == '\0') {
        return 0;
    }

    written = snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);
    if (written <= 0 || (size_t)written >= sizeof(tmp_path)) {
        return 0;
    }

    fp = fopen(tmp_path, "w");
    if (!fp) {
        return 0;
    }

    best = (stats->best_streak > 0) ? stats->best_streak : 0;
    if (fprintf(fp, "best_streak=%d\n", best) < 0) {
        fclose(fp);
        remove(tmp_path);
        return 0;
    }

    for (i = 0; i < stats->wrong_word_count && i < MAX_WRONG_HISTORY; i++) {
        int idx = stats->wrong_word_indices[i];
        if (idx >= 0 && idx < list->count) {
            if (fprintf(fp, "wrong_id=%d\n", list->words[idx].id) < 0) {
                fclose(fp);
                remove(tmp_path);
                return 0;
            }
        }
    }

    if (ferror(fp) || fclose(fp) != 0) {
        remove(tmp_path);
        return 0;
    }

    /* Windows 下 rename 若目標檔已存在會失敗，故先移除原檔再更名 */
    remove(path);
    if (rename(tmp_path, path) != 0) {
        remove(tmp_path);
        return 0;
    }

    return 1;
}

/*
 * 先清空 stats，再從文字檔讀回最高連對與錯題（將 id 轉回 VocabList 的 index）。
 * 若檔案不存在、參數錯誤或內容損壞，安全重置 stats 並回傳 0，不會當掉。
 */
int QuizStats_Load(QuizStats* stats, const VocabList* list, const char* path) {
    char buf[128];
    FILE* fp = NULL;
    int saw_valid = 0;
    int corrupted = 0;

    if (stats) {
        QuizStats_Reset(stats);
    }
    if (!stats || !list || !path || path[0] == '\0') {
        return 0;
    }

    fp = fopen(path, "r");
    if (!fp) {
        return 0;
    }

    while (fgets(buf, (int)sizeof(buf), fp) != NULL) {
        char* line = TrimLine(buf);
        if (line[0] == '\0') {
            continue;
        }

        if (strncmp(line, "best_streak=", 12) == 0) {
            int val = 0;
            if (!ParseStrictInt(line + 12, &val) || val < 0) {
                corrupted = 1;
                break;
            }
            stats->best_streak = val;
            saw_valid = 1;
        } else if (strncmp(line, "wrong_id=", 9) == 0) {
            int word_id = 0;
            int word_idx = -1;
            if (!ParseStrictInt(line + 9, &word_id)) {
                corrupted = 1;
                break;
            }
            word_idx = FindWordIndexById(list, word_id);
            if (word_idx >= 0) {
                AddWrongIndexUnique(stats, word_idx);
            }
            saw_valid = 1;
        } else {
            /* 出現無法辨識的內容，視為檔案損壞 */
            corrupted = 1;
            break;
        }
    }

    fclose(fp);

    if (corrupted || !saw_valid) {
        QuizStats_Reset(stats);
        return 0;
    }

    return 1;
}
