#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "favorite.h"
#include "cJSON.h"

/*
 * [組長負責模組] src/favorite.c
 * 課堂技術應用：檔案讀寫 (fopen/fread/fgets/fprintf/fclose)、動態記憶體指標 (malloc/free)、Struct 結構指標操作
 * 課外延伸技術：cJSON 函式庫 (唯讀解析 JSON 格式之多益單字庫)；愛心收藏則獨立存於同資料夾之 favorites.txt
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
 * 依據題庫檔案路徑組出同一資料夾下的 favorites.txt 與暫存檔路徑
 * 例如 "data/toeic_words.json" -> "data/favorites.txt" 與 "data/favorites.txt.tmp"
 */
static int build_favorites_paths(
    const char* json_path,
    char*       fav_path,
    size_t      fav_size,
    char*       tmp_path,
    size_t      tmp_size
) {
    const char* last_fwd;
    const char* last_bwd;
    const char* last_sep;
    size_t dir_len = 0;
    int n1, n2;

    if (!json_path || json_path[0] == '\0' || !fav_path || fav_size == 0) {
        return 0;
    }

    last_fwd = strrchr(json_path, '/');
    last_bwd = strrchr(json_path, '\\');
    last_sep = last_fwd;
    if (last_bwd && (!last_sep || last_bwd > last_sep)) {
        last_sep = last_bwd;
    }

    if (last_sep) {
        dir_len = (size_t)(last_sep - json_path + 1);
    }

    if (dir_len + strlen("favorites.txt") >= fav_size) {
        return 0;
    }
    n1 = snprintf(fav_path, fav_size, "%.*sfavorites.txt", (int)dir_len, json_path);
    if (n1 < 0 || (size_t)n1 >= fav_size) {
        return 0;
    }

    if (tmp_path && tmp_size > 0) {
        n2 = snprintf(tmp_path, tmp_size, "%s.tmp", fav_path);
        if (n2 < 0 || (size_t)n2 >= tmp_size) {
            return 0;
        }
    }
    return 1;
}

/* UTF-8 路徑開啟檔案輔助 (支援含中文路徑之資料夾) */
static FILE* open_utf8_file(const char* path_utf8, const wchar_t* mode_w) {
    wchar_t path_w[MAX_PATH];
    if (!path_utf8 || !mode_w) return NULL;
    if (MultiByteToWideChar(CP_UTF8, 0, path_utf8, -1, path_w, MAX_PATH) <= 0) {
        return NULL;
    }
    return _wfopen(path_w, mode_w);
}

/* 若同資料夾存在 favorites.txt，則以其中的單字 id (一行一個) 覆蓋收藏狀態 */
static void load_favorites_override(VocabList* list) {
    char fav_path[260];
    FILE* fp;
    char line[64];
    int i;

    if (!list || !build_favorites_paths(list->file_path, fav_path, sizeof(fav_path), NULL, 0)) {
        return;
    }

    fp = open_utf8_file(fav_path, L"rb");
    if (!fp) {
        /* 尚無 favorites.txt：沿用 JSON 題庫內的預設 is_favorite */
        return;
    }

    /* 有 favorites.txt 時完全以該檔為準，先將全部單字重置為未收藏 */
    for (i = 0; i < list->count; ++i) {
        list->words[i].is_favorite = 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        char* endptr = NULL;
        long fav_id = strtol(line, &endptr, 10);
        if (endptr == line || fav_id <= 0) {
            continue;
        }

        /* 優先以 id-1 索引 O(1) 快速比對，若編號不連續再線性搜尋 */
        if (fav_id <= list->count && list->words[fav_id - 1].id == (int)fav_id) {
            list->words[fav_id - 1].is_favorite = 1;
        } else {
            for (i = 0; i < list->count; ++i) {
                if (list->words[i].id == (int)fav_id) {
                    list->words[i].is_favorite = 1;
                    break;
                }
            }
        }
    }

    fclose(fp);
}

/*
 * 從 JSON 檔案載入多益單字庫，並同步讀取同資料夾下的 favorites.txt (若存在)
 * 1. 使用標準 C 檔案讀寫 (fopen / fseek / ftell / fread) 讀取完整 UTF-8 JSON 文字
 * 2. 使用課外套件 cJSON_Parse 解析陣列與各單字欄位至 VocabList 結構體陣列
 * 3. 若同資料夾存在 favorites.txt 則以其收藏 id 為準；否則沿用 JSON 內的 is_favorite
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

    /* 若存在獨立收藏檔 favorites.txt，以其內容覆蓋收藏標記 */
    if (list->count > 0) {
        load_favorites_override(list);
    }
    return list->count;
}

/*
 * 將目前所有已收藏單字的 id 寫入與題庫同資料夾的 favorites.txt (一行一個 id)
 * 先寫入暫存檔 favorites.txt.tmp，確認寫入成功後再以 MoveFileExW 原子取代原檔，避免當機損壞題庫或舊檔。
 * (保留原函式名稱以維持既有呼叫端相容性，不再覆寫 toeic_words.json)
 */
int Favorite_SaveToJson(const VocabList* list) {
    char fav_path[260];
    char tmp_path[268];
    wchar_t fav_w[MAX_PATH];
    wchar_t tmp_w[MAX_PATH];
    FILE* fp;
    int i;
    int write_ok = 1;

    if (!list || list->file_path[0] == '\0') return 0;
    if (!build_favorites_paths(list->file_path, fav_path, sizeof(fav_path), tmp_path, sizeof(tmp_path))) {
        return 0;
    }
    if (MultiByteToWideChar(CP_UTF8, 0, fav_path, -1, fav_w, MAX_PATH) <= 0 ||
        MultiByteToWideChar(CP_UTF8, 0, tmp_path, -1, tmp_w, MAX_PATH) <= 0) {
        return 0;
    }

    fp = _wfopen(tmp_w, L"wb");
    if (!fp) return 0;

    for (i = 0; i < list->count; ++i) {
        if (list->words[i].is_favorite != 0) {
            if (fprintf(fp, "%d\n", list->words[i].id) < 0) {
                write_ok = 0;
                break;
            }
        }
    }

    if (write_ok && fflush(fp) != 0) {
        write_ok = 0;
    }
    if (ferror(fp)) {
        write_ok = 0;
    }
    if (fclose(fp) != 0) {
        write_ok = 0;
    }

    if (!write_ok) {
        DeleteFileW(tmp_w);
        return 0;
    }

    /* 暫存檔寫入完整後，原子取代原本的 favorites.txt */
    if (!MoveFileExW(tmp_w, fav_w, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp_w);
        return 0;
    }

    return 1;
}

/*
 * 切換指定單字的愛心狀態 (0 <-> 1) 並自動寫入 favorites.txt
 * 對應功能 5：於測驗題目右上角點擊愛心加入/移除「不太會的單字」
 */
int Favorite_Toggle(VocabList* list, int word_index) {
    if (!list || word_index < 0 || word_index >= list->count) return -1;
    list->words[word_index].is_favorite = !list->words[word_index].is_favorite;
    Favorite_SaveToJson(list);
    return list->words[word_index].is_favorite;
}

/* 明確設定指定單字的愛心狀態並寫入 favorites.txt */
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
