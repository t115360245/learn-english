#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <string.h>
#include "favorite.h"

/*
 * [Master 初始骨架預設檔 - 由組長於 feat/ui-and-favorite 分支完整實作 cJSON 讀寫與愛心收藏]
 * 先提供 6 筆預設測試單字，讓組員 A、組員 B 在各自開發分支測試時即有基礎資料可用。
 */

int Favorite_LoadFromJson(VocabList* list, const char* filepath) {
    static const VocabWord kFallbackWords[6] = {
        { 1, "accommodate", "v.",   "容納；配合；提供住宿", "The hall can accommodate 500 guests.", 1 },
        { 2, "agenda",      "n.",   "議程；待辦事項",       "Please review the meeting agenda.",    0 },
        { 3, "allocate",    "v.",   "分配；撥出（經費）",   "Allocate more funds to research.",     1 },
        { 4, "budget",      "n.",   "預算",                 "Within the approved budget.",          0 },
        { 5, "eligible",    "adj.", "有資格的；符合條件的", "Staff are eligible for benefits.",     1 },
        { 6, "negotiate",   "v.",   "談判；協商；議價",     "Negotiate a better wholesale rate.",   0 }
    };
    int i;
    if (!list) return 0;
    memset(list, 0, sizeof(VocabList));
    if (filepath) {
        strncpy(list->file_path, filepath, sizeof(list->file_path) - 1);
    }
    for (i = 0; i < 6; ++i) {
        list->words[i] = kFallbackWords[i];
    }
    list->count = 6;
    return list->count;
}

int Favorite_SaveToJson(const VocabList* list) {
    (void)list;
    /* 待組長於分支實作 cJSON 序列化寫檔 */
    return 1;
}

int Favorite_Toggle(VocabList* list, int word_index) {
    if (!list || word_index < 0 || word_index >= list->count) return -1;
    list->words[word_index].is_favorite = !list->words[word_index].is_favorite;
    return list->words[word_index].is_favorite;
}

int Favorite_Set(VocabList* list, int word_index, int fav_state) {
    if (!list || word_index < 0 || word_index >= list->count) return 0;
    list->words[word_index].is_favorite = (fav_state != 0) ? 1 : 0;
    return 1;
}

int Favorite_Count(const VocabList* list) {
    int i, count = 0;
    if (!list) return 0;
    for (i = 0; i < list->count; ++i) {
        if (list->words[i].is_favorite) count++;
    }
    return count;
}
