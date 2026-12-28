#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "favorite.h"
#include "cJSON.h"

/*
 * [組長負責模組] src/favorite.c
 * 課堂技術應用：檔案讀寫 (fopen/fread/fwrite/fclose)、動態記憶體指標 (malloc/free)、Struct 結構指標操作
 * 課外延伸技術：cJSON 函式庫 (解析與序列化 JSON 格式之多益單字庫與愛心收藏狀態)
 */

/* 安全複製 cJSON 字串欄位至目標字元陣列 */
static void copy_json_string(const cJSON* obj, const char* key, char* dest, size_t dest_size) {
    const cJSON* item;
    if (!dest || dest_size == 0) return;
    dest[0] = '\0';
    if (!obj || !key) return;

    item = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (cJSON_IsString(item) && item->valuestring != NULL) {
        strncpy(dest, item->valuestring, dest_size - 1);
        dest[dest_size - 1] = '\0';
    }
}

/*
 * 自動定位 JSON 題庫路徑：
 * 支援從專案根目錄 (Visual Studio F5) 或 x64/Debug 輸出目錄直接開啟執行檔。
 */
static FILE* open_json_with_fallback(const char* filepath, char* resolved_path, size_t resolved_size) {
    const char* candidates[4];
    char fallback_parent[260];
    char fallback_grandparent[260];
    int i, candidate_count = 0;

    if (filepath && filepath[0] != '\0') {
        candidates[candidate_count++] = filepath;
        snprintf(fallback_parent, sizeof(fallback_parent), "../%s", filepath);
        candidates[candidate_count++] = fallback_parent;
        snprintf(fallback_grandparent, sizeof(fallback_grandparent), "../../%s", filepath);
        candidates[candidate_count++] = fallback_grandparent;
    } else {
        candidates[candidate_count++] = "data/toeic_words.json";
        candidates[candidate_count++] = "../data/toeic_words.json";
        candidates[candidate_count++] = "../../data/toeic_words.json";
    }

    for (i = 0; i < candidate_count; ++i) {
        FILE* fp = fopen(candidates[i], "rb");
        if (fp != NULL) {
            if (resolved_path && resolved_size > 0) {
                strncpy(resolved_path, candidates[i], resolved_size - 1);
                resolved_path[resolved_size - 1] = '\0';
            }
            return fp;
        }
    }
    return NULL;
}

/*
 * 從 JSON 檔案載入多益單字庫
 * 1. 使用標準 C 檔案讀寫 (fopen / fseek / ftell / fread) 讀取完整 UTF-8 JSON 文字
 * 2. 使用課外套件 cJSON_Parse 解析陣列與各單字欄位至 VocabList 結構體陣列
 */
int Favorite_LoadFromJson(VocabList* list, const char* filepath) {
    FILE* fp;
    long file_size;
    char* buffer;
    const char* json_text;
    size_t bytes_read;
    cJSON* root;
    const cJSON* item;

    if (!list) return 0;
    memset(list, 0, sizeof(VocabList));

    fp = open_json_with_fallback(filepath, list->file_path, sizeof(list->file_path));
    if (!fp) {
        if (filepath) {
            strncpy(list->file_path, filepath, sizeof(list->file_path) - 1);
        }
        return 0;
    }

    /* 計算檔案位元組長度並配置動態緩衝區 (Pointer + malloc) */
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }
    file_size = ftell(fp);
    if (file_size <= 0) {
        fclose(fp);
        return 0;
    }
    rewind(fp);

    buffer = (char*)malloc((size_t)file_size + 1);
    if (!buffer) {
        fclose(fp);
        return 0;
    }

    bytes_read = fread(buffer, 1, (size_t)file_size, fp);
    fclose(fp);
    buffer[bytes_read] = '\0';

    /* 若檔案開頭含 UTF-8 BOM (EF BB BF) 則自動跳過 */
    json_text = buffer;
    if (bytes_read >= 3 &&
        (unsigned char)buffer[0] == 0xEF &&
        (unsigned char)buffer[1] == 0xBB &&
        (unsigned char)buffer[2] == 0xBF) {
        json_text = buffer + 3;
    }

    /* 呼叫 cJSON 解析 JSON 陣列 */
    root = cJSON_Parse(json_text);
    free(buffer);
    if (!root || !cJSON_IsArray(root)) {
        if (root) cJSON_Delete(root);
        return 0;
    }

    /* 逐筆走訪 JSON 陣列元素並填入 VocabWord 結構 */
    cJSON_ArrayForEach(item, root) {
        VocabWord* w;
        const cJSON* id_node;
        const cJSON* fav_node;

        if (!cJSON_IsObject(item)) continue;
        if (list->count >= MAX_WORDS) break;

        w = &list->words[list->count];
        memset(w, 0, sizeof(VocabWord));

        id_node = cJSON_GetObjectItemCaseSensitive(item, "id");
        w->id = cJSON_IsNumber(id_node) ? id_node->valueint : (list->count + 1);

        copy_json_string(item, "english", w->english, sizeof(w->english));
        copy_json_string(item, "pos",     w->pos,     sizeof(w->pos));
        copy_json_string(item, "chinese", w->chinese, sizeof(w->chinese));
        copy_json_string(item, "example", w->example, sizeof(w->example));

        fav_node = cJSON_GetObjectItemCaseSensitive(item, "is_favorite");
        if (cJSON_IsBool(fav_node)) {
            w->is_favorite = cJSON_IsTrue(fav_node) ? 1 : 0;
        } else if (cJSON_IsNumber(fav_node)) {
            w->is_favorite = (fav_node->valueint != 0) ? 1 : 0;
        } else {
            w->is_favorite = 0;
        }

        if (w->english[0] != '\0') {
            list->count++;
        }
    }

    cJSON_Delete(root);
    return list->count;
}

/*
 * 將目前單字庫 (包含最新的 is_favorite 愛心狀態) 透過 cJSON 序列化並寫回 JSON 檔案
 */
int Favorite_SaveToJson(const VocabList* list) {
    cJSON* root;
    char* json_str;
    FILE* fp;
    size_t len;
    size_t written;
    int i;

    if (!list || list->file_path[0] == '\0') return 0;

    root = cJSON_CreateArray();
    if (!root) return 0;

    for (i = 0; i < list->count; ++i) {
        const VocabWord* w = &list->words[i];
        cJSON* item = cJSON_CreateObject();
        if (!item) {
            cJSON_Delete(root);
            return 0;
        }
        cJSON_AddNumberToObject(item, "id",          w->id);
        cJSON_AddStringToObject(item, "english",     w->english);
        cJSON_AddStringToObject(item, "pos",         w->pos);
        cJSON_AddStringToObject(item, "chinese",     w->chinese);
        cJSON_AddStringToObject(item, "example",     w->example);
        cJSON_AddNumberToObject(item, "is_favorite", w->is_favorite ? 1 : 0);
        cJSON_AddItemToArray(root, item);
    }

    json_str = cJSON_Print(root);
    cJSON_Delete(root);
    if (!json_str) return 0;

    fp = fopen(list->file_path, "wb");
    if (!fp) {
        cJSON_free(json_str);
        return 0;
    }

    len = strlen(json_str);
    written = fwrite(json_str, 1, len, fp);
    if (written == len) {
        fputc('\n', fp);
    }
    fclose(fp);
    cJSON_free(json_str);

    return (written == len) ? 1 : 0;
}

/*
 * 切換指定單字的愛心狀態 (0 <-> 1) 並自動寫回 JSON 檔案
 * 對應功能 5：於測驗題目右上角點擊愛心加入/移除「不太會的單字」
 */
int Favorite_Toggle(VocabList* list, int word_index) {
    if (!list || word_index < 0 || word_index >= list->count) return -1;
    list->words[word_index].is_favorite = !list->words[word_index].is_favorite;
    Favorite_SaveToJson(list);
    return list->words[word_index].is_favorite;
}

/* 明確設定指定單字的愛心狀態並寫回 JSON 檔案 */
int Favorite_Set(VocabList* list, int word_index, int fav_state) {
    if (!list || word_index < 0 || word_index >= list->count) return 0;
    list->words[word_index].is_favorite = (fav_state != 0) ? 1 : 0;
    return Favorite_SaveToJson(list);
}

int Favorite_Count(const VocabList* list) {
    int i, count = 0;
    if (!list) return 0;
    for (i = 0; i < list->count; ++i) {
        if (list->words[i].is_favorite != 0) {
            count++;
        }
    }
    return count;
}
