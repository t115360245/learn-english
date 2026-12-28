#ifndef COMMON_H
#define COMMON_H

#define MAX_WORDS       8000
#define MAX_ENG_LEN     64
#define MAX_POS_LEN     36
#define MAX_CHT_LEN     128
#define MAX_EX_LEN      384
#define CHOICE_COUNT    4

/* 多益單字資料結構 (課堂技術：Struct 結構體) */
typedef struct {
    int  id;                        /* 單字編號 */
    char english[MAX_ENG_LEN];      /* 英文單字 (UTF-8) */
    char pos[MAX_POS_LEN];          /* 詞性，例如 "n.", "v.", "adj." */
    char chinese[MAX_CHT_LEN];      /* 中文解釋 (UTF-8) */
    char example[MAX_EX_LEN];       /* 多益商用例句 (UTF-8) */
    int  is_favorite;               /* 不太會的單字標記 (1: 已加入最愛, 0: 未加入) */
} VocabWord;

/* 單字庫管理容器 (課堂技術：Struct + Array) */
typedef struct {
    VocabWord words[MAX_WORDS];
    int       count;
    char      file_path[260];       /* JSON 題庫路徑，供愛心變更時即時寫回 */
} VocabList;

/* 測驗模式列舉 */
typedef enum {
    QUIZ_MODE_ENG_TO_CHT = 0,       /* 功能 2：英文選中文 */
    QUIZ_MODE_CHT_TO_ENG = 1,       /* 功能 3：中文選英文 */
    QUIZ_MODE_SPELLING   = 2        /* 功能 4：看中文拼出英文 */
} QuizMode;

#endif /* COMMON_H */
