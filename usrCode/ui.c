/**
 * @file ui.c
 * @brief 翻译应用UI界面实现
 * @date 2024
 */

#include "ui.h"
#include "tencent_translate.h"
#include "lvgl/src/libs/freetype/lv_freetype.h"
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <stdbool.h>
#include <time.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/* 全局UI对象 */
static lv_obj_t *main_screen = NULL;
static lv_obj_t *input_textarea = NULL;
static lv_obj_t *output_textarea = NULL;
static lv_obj_t *translate_btn = NULL;
static lv_obj_t *clear_btn = NULL;
static lv_obj_t *source_lang_dropdown = NULL;
static lv_obj_t *target_lang_dropdown = NULL;
static lv_obj_t *loading_spinner = NULL;
static lv_obj_t *status_label = NULL;
static bool last_status_is_error = true;
static lv_obj_t *title_bar = NULL;
static lv_obj_t *lang_container = NULL;
static lv_obj_t *input_container = NULL;
static lv_obj_t *output_container = NULL;
static lv_obj_t *history_container = NULL;
static lv_obj_t *history_list = NULL;
static lv_obj_t *btn_container = NULL;
static lv_obj_t *theme_switch = NULL;
static lv_obj_t *swap_btn = NULL;
static lv_obj_t *keyboard = NULL;
static lv_obj_t *sidebar = NULL;
static lv_obj_t *home_page = NULL;
static lv_obj_t *history_page = NULL;
static lv_obj_t *content_area = NULL;
static lv_obj_t *home_btn = NULL;
static lv_obj_t *history_btn = NULL;

/* FreeType 字体 */
static lv_ft_info_t simkai_font_info_14 = {0};
static lv_ft_info_t simkai_font_info_16 = {0};
static lv_ft_info_t simkai_font_info_20 = {0};
static lv_ft_info_t simkai_font_info_12 = {0};

/* 语言列表 */
static const char *lang_options = "中文\n英语\n日语\n韩语\n法语\n德语\n西班牙语\n俄语\n意大利语\n葡萄牙语";
static const char *lang_codes[] = {"zh", "en", "ja", "ko", "fr", "de", "es", "ru", "it", "pt"};
static const int lang_count = 10;

/* 当前选择的语言索引 */
static int source_lang_index = 0;  /* 默认中文 */
static int target_lang_index = 1;  /* 默认英语 */

/* 主题配置 */
typedef struct {
    lv_color_t bg_main;
    lv_color_t bg_grad;
    lv_color_t card_bg;
    lv_color_t border;
    lv_color_t primary;
    lv_color_t primary_pressed;
    lv_color_t text_primary;
    lv_color_t text_secondary;
    lv_color_t status_success;
    lv_color_t status_error;
} theme_palette_t;

#define LV_COLOR_HEX_CONST(rgb) LV_COLOR_MAKE(((rgb) >> 16) & 0xFF, ((rgb) >> 8) & 0xFF, (rgb) & 0xFF)

static const theme_palette_t theme_light = {
    .bg_main = LV_COLOR_HEX_CONST(0xf5f5f5),
    .bg_grad = LV_COLOR_HEX_CONST(0xe8e8e8),
    .card_bg = LV_COLOR_HEX_CONST(0xffffff),
    .border = LV_COLOR_HEX_CONST(0xe0e0e0),
    .primary = LV_COLOR_HEX_CONST(0x007AFF),
    .primary_pressed = LV_COLOR_HEX_CONST(0x0051D5),
    .text_primary = LV_COLOR_HEX_CONST(0x333333),
    .text_secondary = LV_COLOR_HEX_CONST(0x666666),
    .status_success = LV_COLOR_HEX_CONST(0x34C759),
    .status_error = LV_COLOR_HEX_CONST(0xFF3B30)
};

static const theme_palette_t theme_dark = {
    .bg_main = LV_COLOR_HEX_CONST(0x1c1c1e),
    .bg_grad = LV_COLOR_HEX_CONST(0x2c2c2e),
    .card_bg = LV_COLOR_HEX_CONST(0x2c2c2e),
    .border = LV_COLOR_HEX_CONST(0x3a3a3c),
    .primary = LV_COLOR_HEX_CONST(0x0a84ff),
    .primary_pressed = LV_COLOR_HEX_CONST(0x0060df),
    .text_primary = LV_COLOR_HEX_CONST(0xffffff),
    .text_secondary = LV_COLOR_HEX_CONST(0xb0b0b0),
    .status_success = LV_COLOR_HEX_CONST(0x30d158),
    .status_error = LV_COLOR_HEX_CONST(0xff453a)
};

static const theme_palette_t *current_theme = &theme_light;
static bool is_dark_theme = false;

/* 翻译状态 */
static int is_translating = 0;  /* 是否正在翻译 */
static pthread_t translate_thread = 0;  /* 翻译线程 */

/* 翻译结果结构（用于线程间传递） */
typedef struct {
    char *translated_text;
    char *error_msg;
    char *source_text;
    char source_lang[4];
    char target_lang[4];
    bool success;
    int has_result;
} translate_result_data_t;

static translate_result_data_t thread_result = {0};

#define HISTORY_MAX 10
typedef struct {
    char *source_text;
    char *translated_text;
    char source_lang[4];
    char target_lang[4];
    char timestamp[32];
} history_entry_t;

static history_entry_t history_entries[HISTORY_MAX];
static int history_count = 0;

typedef struct {
    char *text;
    char source_lang[4];
    char target_lang[4];
} translate_task_t;

static void apply_theme(void);
static void refresh_history_list(void);
static void add_history_entry(const char *source_text, const char *translated_text,
                              const char *source_lang, const char *target_lang);
static void history_item_event_cb(lv_event_t *e);
static void save_history_to_csv(void);
static void load_history_from_csv(void);
static void csv_escape_string(const char *input, char *output, size_t output_size);
static void input_textarea_event_cb(lv_event_t *e);
static void menu_btn_event_cb(lv_event_t *e);
static void show_home_page(void);
static void show_history_page(void);
static void theme_switch_event_cb(lv_event_t *e);
static void show_status_message(const char *msg, lv_color_t color);
static void ui_set_success_message(const char *msg);
static int find_lang_index(const char *code);
static void update_language_dropdowns(void);

static int find_lang_index(const char *code)
{
    for (int i = 0; i < lang_count; i++) {
        if (strcmp(lang_codes[i], code) == 0) {
            return i;
        }
    }
    return 0;
}

static void update_language_dropdowns(void)
{
    if (source_lang_dropdown) {
        lv_dropdown_set_selected(source_lang_dropdown, source_lang_index);
    }
    if (target_lang_dropdown) {
        lv_dropdown_set_selected(target_lang_dropdown, target_lang_index);
    }
}

/**
 * @brief 交换语言
 */
static void swap_languages(void)
{
    int temp = source_lang_index;
    source_lang_index = target_lang_index;
    target_lang_index = temp;
    update_language_dropdowns();
}

/**
 * @brief 交换按钮事件回调
 */
static void swap_btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        swap_languages();
    }
}

/**
 * @brief 源语言下拉菜单事件回调
 */
static void source_lang_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_VALUE_CHANGED) {
        source_lang_index = lv_dropdown_get_selected(source_lang_dropdown);
    }
}

/**
 * @brief 目标语言下拉菜单事件回调
 */
static void target_lang_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_VALUE_CHANGED) {
        target_lang_index = lv_dropdown_get_selected(target_lang_dropdown);
    }
}

/**
 * @brief 输入文本框事件回调（用于显示/隐藏键盘）
 */
static void input_textarea_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *ta = lv_event_get_target(e);
    
    if (!keyboard) return;
    
    if (code == LV_EVENT_FOCUSED) {
        /* 当输入框获得焦点时，显示键盘并关联到输入框 */
        lv_keyboard_set_textarea(keyboard, ta);
        lv_obj_clear_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    }
    else if (code == LV_EVENT_DEFOCUSED) {
        /* 当输入框失去焦点时，隐藏键盘 */
        lv_keyboard_set_textarea(keyboard, NULL);
        lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    }
    else if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        /* 当点击键盘的确定或取消按钮时，隐藏键盘 */
        lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_state(ta, LV_STATE_FOCUSED);
    }
}

static void theme_switch_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED) return;
    bool checked = lv_obj_has_state(theme_switch, LV_STATE_CHECKED);
    is_dark_theme = checked;
    current_theme = checked ? &theme_dark : &theme_light;
    apply_theme();
}

/* 定时器变量 */
static lv_timer_t *update_timer = NULL;

static void show_status_message(const char *msg, lv_color_t color)
{
    if (!status_label) return;
    if (msg && strlen(msg) > 0) {
        lv_label_set_text(status_label, msg);
        lv_obj_set_style_text_color(status_label, color, 0);
        lv_obj_clear_flag(status_label, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_label_set_text(status_label, "");
        lv_obj_add_flag(status_label, LV_OBJ_FLAG_HIDDEN);
    }
}

static void ui_set_success_message(const char *msg)
{
    last_status_is_error = false;
    show_status_message(msg, current_theme->status_success);
}

/**
 * @brief 更新UI定时器回调（在主线程中执行）
 */
static void update_ui_timer_cb(lv_timer_t *timer)
{
    if (thread_result.has_result) {
        /* 更新UI */
        if (thread_result.translated_text) {
            ui_set_output_text(thread_result.translated_text);
            ui_set_success_message("翻译完成");
            if (thread_result.source_text) {
                add_history_entry(thread_result.source_text, thread_result.translated_text,
                                  thread_result.source_lang, thread_result.target_lang);
            }
            free(thread_result.translated_text);
            thread_result.translated_text = NULL;
        } else if (thread_result.error_msg) {
            ui_set_output_text("");
            ui_set_error_message(thread_result.error_msg);
            free(thread_result.error_msg);
            thread_result.error_msg = NULL;
        }

        if (thread_result.source_text) {
            free(thread_result.source_text);
            thread_result.source_text = NULL;
        }
        
        thread_result.has_result = 0;
        is_translating = 0;
        ui_show_loading(false);
        
        /* 停止定时器 */
        if (update_timer) {
            lv_timer_del(update_timer);
            update_timer = NULL;
        }
    }
}

/**
 * @brief 翻译线程函数
 */
static void* translate_thread_func(void *arg)
{
    translate_task_t *task = (translate_task_t *)arg;
    if (!task) {
        return NULL;
    }

    translate_result_t result;
    int ret = tencent_translate_text(task->text, task->source_lang, task->target_lang, &result);

    /* 清理旧数据 */
    if (thread_result.translated_text) {
        free(thread_result.translated_text);
        thread_result.translated_text = NULL;
    }
    if (thread_result.error_msg) {
        free(thread_result.error_msg);
        thread_result.error_msg = NULL;
    }
    if (thread_result.source_text) {
        free(thread_result.source_text);
        thread_result.source_text = NULL;
    }

    /* 将结果保存到线程安全的结构中 */
    if (ret == 0 && result.translated_text) {
        thread_result.translated_text = strdup(result.translated_text);
        thread_result.error_msg = NULL;
        thread_result.success = true;
    } else {
        thread_result.translated_text = NULL;
        thread_result.success = false;
        if (result.error_msg) {
            char error_buf[256] = {0};
            snprintf(error_buf, sizeof(error_buf), "翻译失败: %s", result.error_msg);
            thread_result.error_msg = strdup(error_buf);
        } else {
            thread_result.error_msg = strdup("翻译失败: 未知错误");
        }
    }

    thread_result.source_text = strdup(task->text);
    strncpy(thread_result.source_lang, task->source_lang, sizeof(thread_result.source_lang) - 1);
    thread_result.source_lang[sizeof(thread_result.source_lang) - 1] = '\0';
    strncpy(thread_result.target_lang, task->target_lang, sizeof(thread_result.target_lang) - 1);
    thread_result.target_lang[sizeof(thread_result.target_lang) - 1] = '\0';
    thread_result.has_result = 1;

    tencent_translate_free_result(&result);

    free(task->text);
    free(task);

    return NULL;
}

static void free_history_entry(history_entry_t *entry)
{
    if (!entry) return;
    if (entry->source_text) {
        free(entry->source_text);
        entry->source_text = NULL;
    }
    if (entry->translated_text) {
        free(entry->translated_text);
        entry->translated_text = NULL;
    }
}

static void refresh_history_list(void)
{
    if (!history_list) return;
    lv_obj_clean(history_list);

    if (history_count == 0) {
        lv_obj_t *placeholder = lv_label_create(history_list);
        lv_label_set_text(placeholder, "暂无翻译记录");
        if (simkai_font_info_14.font) {
            lv_obj_set_style_text_font(placeholder, simkai_font_info_14.font, 0);
        } else {
            lv_obj_set_style_text_font(placeholder, &lv_font_montserrat_14, 0);
        }
        lv_obj_set_style_text_color(placeholder, current_theme->text_secondary, 0);
        return;
    }

    for (int i = 0; i < history_count; i++) {
        history_entry_t *entry = &history_entries[i];
        char line[128] = {0};
        snprintf(line, sizeof(line), "%s → %s | %s", entry->source_lang, entry->target_lang, entry->timestamp);
        lv_obj_t *btn = lv_list_add_btn(history_list, LV_SYMBOL_FILE, line);
        lv_obj_add_event_cb(btn, history_item_event_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        /* 为列表项的标签设置字体 */
        uint32_t child_cnt = lv_obj_get_child_cnt(btn);
        for (uint32_t j = 0; j < child_cnt; j++) {
            lv_obj_t *child = lv_obj_get_child(btn, j);
            if (lv_obj_check_type(child, &lv_label_class)) {
                if (simkai_font_info_14.font) {
                    lv_obj_set_style_text_font(child, simkai_font_info_14.font, 0);
                } else {
                    lv_obj_set_style_text_font(child, &lv_font_montserrat_14, 0);
                }
                break;
            }
        }
    }
}

static void add_history_entry(const char *source_text, const char *translated_text,
                              const char *source_lang, const char *target_lang)
{
    if (!source_text || !translated_text || strlen(source_text) == 0 || strlen(translated_text) == 0) {
        return;
    }

    if (history_count == HISTORY_MAX) {
        free_history_entry(&history_entries[HISTORY_MAX - 1]);
        history_count--;
    }

    for (int i = history_count; i > 0; --i) {
        history_entries[i] = history_entries[i - 1];
    }

    history_entry_t *entry = &history_entries[0];
    memset(entry, 0, sizeof(history_entry_t));
    entry->source_text = strdup(source_text);
    entry->translated_text = strdup(translated_text);
    strncpy(entry->source_lang, source_lang, sizeof(entry->source_lang) - 1);
    strncpy(entry->target_lang, target_lang, sizeof(entry->target_lang) - 1);

    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    if (tm_info) {
        strftime(entry->timestamp, sizeof(entry->timestamp), "%H:%M:%S", tm_info);
    } else {
        strncpy(entry->timestamp, "--:--", sizeof(entry->timestamp) - 1);
    }

    history_count++;
    refresh_history_list();
    
    /* 保存到CSV文件 */
    save_history_to_csv();
}

/**
 * @brief CSV字符串转义（处理逗号、引号、换行符）
 */
static void csv_escape_string(const char *input, char *output, size_t output_size)
{
    if (!input || !output || output_size == 0) {
        if (output && output_size > 0) {
            output[0] = '\0';
        }
        return;
    }
    
    size_t len = strlen(input);
    size_t out_idx = 0;
    bool need_quote = false;
    
    /* 检查是否需要引号（包含逗号、引号、换行符） */
    for (size_t i = 0; i < len; i++) {
        if (input[i] == ',' || input[i] == '"' || input[i] == '\n' || input[i] == '\r') {
            need_quote = true;
            break;
        }
    }
    
    if (need_quote && out_idx < output_size - 1) {
        output[out_idx++] = '"';
    }
    
    for (size_t i = 0; i < len && out_idx < output_size - 1; i++) {
        if (input[i] == '"') {
            /* 转义引号：双引号 */
            if (out_idx < output_size - 2) {
                output[out_idx++] = '"';
                output[out_idx++] = '"';
            }
        } else {
            output[out_idx++] = input[i];
        }
    }
    
    if (need_quote && out_idx < output_size - 1) {
        output[out_idx++] = '"';
    }
    
    output[out_idx] = '\0';
}

/**
 * @brief 保存翻译历史到CSV文件
 */
static void save_history_to_csv(void)
{
    const char *csv_file = "data/history.csv";
    
    /* 确保data目录存在 */
    struct stat st = {0};
    if (stat("data", &st) == -1) {
        mkdir("data", 0755);
    }
    
    FILE *fp = fopen(csv_file, "w");
    if (!fp) {
        printf("无法创建CSV文件: %s\n", csv_file);
        return;
    }
    
    /* 写入CSV头部 */
    fprintf(fp, "timestamp,source_lang,target_lang,source_text,translated_text\n");
    
    /* 写入所有历史记录 */
    for (int i = 0; i < history_count; i++) {
        history_entry_t *entry = &history_entries[i];
        if (!entry->source_text || !entry->translated_text) {
            continue;
        }
        
        char escaped_source[2048] = {0};
        char escaped_translated[2048] = {0};
        
        csv_escape_string(entry->source_text, escaped_source, sizeof(escaped_source));
        csv_escape_string(entry->translated_text, escaped_translated, sizeof(escaped_translated));
        
        fprintf(fp, "%s,%s,%s,%s,%s\n",
                entry->timestamp,
                entry->source_lang,
                entry->target_lang,
                escaped_source,
                escaped_translated);
    }
    
    fclose(fp);
}

/**
 * @brief 从CSV文件加载翻译历史
 */
static void load_history_from_csv(void)
{
    const char *csv_file = "data/history.csv";
    
    FILE *fp = fopen(csv_file, "r");
    if (!fp) {
        /* 文件不存在，这是正常的（首次运行） */
        return;
    }
    
    char line[4096] = {0};
    
    /* 跳过CSV头部 */
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return;
    }
    
    /* 读取所有记录 */
    history_count = 0;
    while (fgets(line, sizeof(line), fp) != NULL && history_count < HISTORY_MAX) {
        /* 移除换行符 */
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
        }
        if (len > 1 && line[len - 2] == '\r') {
            line[len - 2] = '\0';
        }
        
        if (strlen(line) == 0) {
            continue;
        }
        
        history_entry_t *entry = &history_entries[history_count];
        memset(entry, 0, sizeof(history_entry_t));
        
        /* 解析CSV行 */
        char *p = line;
        char *fields[5] = {NULL, NULL, NULL, NULL, NULL};
        int field_idx = 0;
        bool in_quotes = false;
        char *field_start = p;
        
        while (*p && field_idx < 5) {
            if (*p == '"') {
                in_quotes = !in_quotes;
            } else if (*p == ',' && !in_quotes) {
                *p = '\0';
                fields[field_idx++] = field_start;
                field_start = p + 1;
            }
            p++;
        }
        if (field_idx < 5) {
            fields[field_idx++] = field_start;
        }
        
        if (field_idx >= 5) {
            /* 解析字段 */
            strncpy(entry->timestamp, fields[0], sizeof(entry->timestamp) - 1);
            strncpy(entry->source_lang, fields[1], sizeof(entry->source_lang) - 1);
            strncpy(entry->target_lang, fields[2], sizeof(entry->target_lang) - 1);
            
            /* 处理转义的字符串 */
            char *source = fields[3];
            char *translated = fields[4];
            
            /* 移除引号（如果有） */
            if (source[0] == '"' && source[strlen(source) - 1] == '"') {
                source[strlen(source) - 1] = '\0';
                source++;
            }
            if (translated[0] == '"' && translated[strlen(translated) - 1] == '"') {
                translated[strlen(translated) - 1] = '\0';
                translated++;
            }
            
            /* 处理双引号转义 */
            char unescaped_source[2048] = {0};
            char unescaped_translated[2048] = {0};
            size_t src_idx = 0, trg_idx = 0;
            
            for (size_t i = 0; source[i] && src_idx < sizeof(unescaped_source) - 1; i++) {
                if (source[i] == '"' && source[i + 1] == '"') {
                    unescaped_source[src_idx++] = '"';
                    i++; /* 跳过第二个引号 */
                } else {
                    unescaped_source[src_idx++] = source[i];
                }
            }
            
            for (size_t i = 0; translated[i] && trg_idx < sizeof(unescaped_translated) - 1; i++) {
                if (translated[i] == '"' && translated[i + 1] == '"') {
                    unescaped_translated[trg_idx++] = '"';
                    i++; /* 跳过第二个引号 */
                } else {
                    unescaped_translated[trg_idx++] = translated[i];
                }
            }
            
            entry->source_text = strdup(unescaped_source);
            entry->translated_text = strdup(unescaped_translated);
            
            history_count++;
        }
    }
    
    fclose(fp);
}

static void history_item_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    intptr_t idx = (intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= history_count) return;
    history_entry_t *entry = &history_entries[idx];
    if (!entry->source_text || !entry->translated_text) return;
    lv_textarea_set_text(input_textarea, entry->source_text);
    lv_textarea_set_text(output_textarea, entry->translated_text);
    source_lang_index = find_lang_index(entry->source_lang);
    target_lang_index = find_lang_index(entry->target_lang);
    update_language_dropdowns();
    ui_set_success_message("已加载历史记录");
}

/**
 * @brief 执行翻译
 */
static void perform_translation(void)
{
    const char *input_text = ui_get_input_text();
    
    /* 输入验证 */
    if (!input_text || strlen(input_text) == 0) {
        ui_set_error_message("请输入要翻译的文本");
        return;
    }
    
    if (strlen(input_text) > 2000) {
        ui_set_error_message("文本过长，请限制在2000字符以内");
        return;
    }
    
    /* 检查是否正在翻译 */
    if (is_translating) {
        ui_set_error_message("翻译正在进行中，请稍候...");
        return;
    }
    
    /* 检查源语言和目标语言是否相同 */
    if (source_lang_index == target_lang_index) {
        ui_set_error_message("源语言和目标语言不能相同");
        return;
    }
    
    /* 显示加载动画 */
    is_translating = 1;
    ui_show_loading(true);
    ui_set_error_message("");
    lv_textarea_set_text(output_textarea, "");
    
    /* 创建翻译任务 */
    translate_task_t *task = malloc(sizeof(translate_task_t));
    if (task) {
        memset(task, 0, sizeof(translate_task_t));
        task->text = strdup(input_text);
        strncpy(task->source_lang, lang_codes[source_lang_index], sizeof(task->source_lang) - 1);
        strncpy(task->target_lang, lang_codes[target_lang_index], sizeof(task->target_lang) - 1);
    }

    if (task && task->text) {
        if (translate_thread != 0) {
            pthread_join(translate_thread, NULL);
        }
        
        /* 清理之前的结果 */
        if (thread_result.translated_text) {
            free(thread_result.translated_text);
            thread_result.translated_text = NULL;
        }
        if (thread_result.error_msg) {
            free(thread_result.error_msg);
            thread_result.error_msg = NULL;
        }
        thread_result.has_result = 0;
        
        /* 创建定时器用于在主线程中更新UI */
        if (update_timer) {
            lv_timer_del(update_timer);
        }
        update_timer = lv_timer_create(update_ui_timer_cb, 100, NULL);  /* 每100ms检查一次 */
        
        /* 创建翻译线程 */
        int ret = pthread_create(&translate_thread, NULL, translate_thread_func, task);
        if (ret != 0) {
            free(task->text);
            free(task);
            is_translating = 0;
            ui_show_loading(false);
            ui_set_error_message("创建翻译线程失败");
            if (update_timer) {
                lv_timer_del(update_timer);
                update_timer = NULL;
            }
        }
    } else {
        if (task) {
            if (task->text) free(task->text);
            free(task);
        }
        is_translating = 0;
        ui_show_loading(false);
        ui_set_error_message("内存分配失败");
    }
}

/**
 * @brief 翻译按钮事件回调
 */
static void translate_btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        perform_translation();
    }
}

/**
 * @brief 清除按钮事件回调
 */
static void clear_btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        lv_textarea_set_text(input_textarea, "");
        lv_textarea_set_text(output_textarea, "");
        ui_set_error_message("");
        ui_show_loading(false);
    }
}

/**
 * @brief 菜单按钮事件回调
 */
static void menu_btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        lv_obj_t *btn = lv_event_get_target(e);
        if (btn == home_btn) {
            show_home_page();
        } else if (btn == history_btn) {
            show_history_page();
        }
    }
}

/**
 * @brief 显示首页
 */
static void show_home_page(void)
{
    if (!home_page || !history_page) return;
    
    lv_obj_clear_flag(home_page, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(history_page, LV_OBJ_FLAG_HIDDEN);
    
    /* 更新按钮状态 */
    if (home_btn) {
        lv_obj_add_state(home_btn, LV_STATE_CHECKED);
        lv_obj_set_style_bg_color(home_btn, lv_color_hex(0x007AFF), 0);
    }
    if (history_btn) {
        lv_obj_clear_state(history_btn, LV_STATE_CHECKED);
        lv_obj_set_style_bg_color(history_btn, lv_color_hex(0xffffff), 0);
    }
}

/**
 * @brief 显示翻译历史页面
 */
static void show_history_page(void)
{
    if (!home_page || !history_page) return;
    
    lv_obj_add_flag(home_page, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(history_page, LV_OBJ_FLAG_HIDDEN);
    
    /* 更新按钮状态 */
    if (home_btn) {
        lv_obj_clear_state(home_btn, LV_STATE_CHECKED);
        lv_obj_set_style_bg_color(home_btn, lv_color_hex(0xffffff), 0);
    }
    if (history_btn) {
        lv_obj_add_state(history_btn, LV_STATE_CHECKED);
        lv_obj_set_style_bg_color(history_btn, lv_color_hex(0x007AFF), 0);
    }
}

/**
 * @brief 创建主界面
 */
void ui_create_main_screen(void)
{
    /* 创建主屏幕 */
    main_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(main_screen, lv_color_hex(0xf5f5f5), 0);
    lv_obj_set_style_bg_grad_color(main_screen, lv_color_hex(0xe8e8e8), 0);
    lv_obj_set_style_bg_grad_dir(main_screen, LV_GRAD_DIR_VER, 0);
    lv_scr_load(main_screen);

    /* 创建侧边栏 */
    sidebar = lv_obj_create(main_screen);
    lv_obj_set_size(sidebar, 150, 480);
    lv_obj_align(sidebar, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_set_style_bg_color(sidebar, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_border_color(sidebar, lv_color_hex(0xe0e0e0), 0);
    lv_obj_set_style_border_width(sidebar, 1, 0);
    lv_obj_set_style_border_side(sidebar, LV_BORDER_SIDE_RIGHT, 0);
    lv_obj_set_style_radius(sidebar, 0, 0);
    lv_obj_set_style_pad_all(sidebar, 10, 0);
    lv_obj_clear_flag(sidebar, LV_OBJ_FLAG_SCROLLABLE);

    /* 创建首页按钮 */
    home_btn = lv_btn_create(sidebar);
    lv_obj_set_size(home_btn, 130, 50);
    lv_obj_align(home_btn, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_style_bg_color(home_btn, lv_color_hex(0x007AFF), 0);
    lv_obj_set_style_radius(home_btn, 8, 0);
    lv_obj_add_state(home_btn, LV_STATE_CHECKED);
    lv_obj_add_event_cb(home_btn, menu_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *home_label = lv_label_create(home_btn);
    lv_label_set_text(home_label, "首页");
    if (simkai_font_info_16.font) {
        lv_obj_set_style_text_font(home_label, simkai_font_info_16.font, 0);
    } else {
        lv_obj_set_style_text_font(home_label, &lv_font_montserrat_16, 0);
    }
    //lv_obj_set_style_text_color(home_label, lv_color_white(), 0);
    lv_obj_set_style_text_color(home_label, lv_color_hex(0x333333), 0);
    lv_obj_center(home_label);

    /* 创建翻译历史按钮 */
    history_btn = lv_btn_create(sidebar);
    lv_obj_set_size(history_btn, 130, 50);
    lv_obj_align(history_btn, LV_ALIGN_TOP_MID, 0, 80);
    lv_obj_set_style_bg_color(history_btn, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_radius(history_btn, 8, 0);
    lv_obj_add_event_cb(history_btn, menu_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *history_btn_label = lv_label_create(history_btn);
    lv_label_set_text(history_btn_label, "翻译历史");
    if (simkai_font_info_16.font) {
        lv_obj_set_style_text_font(history_btn_label, simkai_font_info_16.font, 0);
    } else {
        lv_obj_set_style_text_font(history_btn_label, &lv_font_montserrat_16, 0);
    }
    lv_obj_set_style_text_color(history_btn_label, lv_color_hex(0x333333), 0);
    lv_obj_center(history_btn_label);

    /* 创建内容区域 */
    content_area = lv_obj_create(main_screen);
    lv_obj_set_size(content_area, 650, 480);
    lv_obj_align(content_area, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_opa(content_area, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(content_area, 0, 0);
    lv_obj_set_style_pad_all(content_area, 0, 0);
    lv_obj_clear_flag(content_area, LV_OBJ_FLAG_SCROLLABLE);

    /* 创建首页页面 */
    home_page = lv_obj_create(content_area);
    lv_obj_set_size(home_page, 650, 480);
    lv_obj_align(home_page, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_opa(home_page, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(home_page, 0, 0);
    lv_obj_set_style_pad_all(home_page, 0, 0);
    lv_obj_clear_flag(home_page, LV_OBJ_FLAG_SCROLLABLE);

    /* 创建翻译历史页面 */
    history_page = lv_obj_create(content_area);
    lv_obj_set_size(history_page, 650, 480);
    lv_obj_align(history_page, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_opa(history_page, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(history_page, 0, 0);
    lv_obj_set_style_pad_all(history_page, 0, 0);
    lv_obj_clear_flag(history_page, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(history_page, LV_OBJ_FLAG_HIDDEN);  /* 初始隐藏 */

    /* 创建标题栏背景 */
    lv_obj_t *title_bar = lv_obj_create(home_page);
    lv_obj_set_size(title_bar, 630, 50);
    lv_obj_align(title_bar, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(title_bar, lv_color_hex(0x007AFF), 0);
    lv_obj_set_style_border_width(title_bar, 0, 0);
    lv_obj_set_style_radius(title_bar, 0, 0);
    lv_obj_clear_flag(title_bar, LV_OBJ_FLAG_SCROLLABLE);

    /* 创建标题 */
    lv_obj_t *title = lv_label_create(title_bar);
    lv_label_set_text(title, "翻译应用");
    if (simkai_font_info_20.font) {
        lv_obj_set_style_text_font(title, simkai_font_info_20.font, 0);
    } else {
        lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    }
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_center(title);

    theme_switch = lv_switch_create(title_bar);
    if (is_dark_theme) {
        lv_obj_add_state(theme_switch, LV_STATE_CHECKED);
    }
    lv_obj_align(theme_switch, LV_ALIGN_RIGHT_MID, -10, 0);
    lv_obj_add_event_cb(theme_switch, theme_switch_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    /* 创建语言选择区域 */
    lv_obj_t *lang_container = lv_obj_create(home_page);
    lv_obj_set_size(lang_container, 630, 50);
    lv_obj_align(lang_container, LV_ALIGN_TOP_MID, 0, 60);
    lv_obj_set_style_bg_color(lang_container, lv_color_white(), 0);
    lv_obj_set_style_border_color(lang_container, lv_color_hex(0xe0e0e0), 0);
    lv_obj_set_style_border_width(lang_container, 1, 0);
    lv_obj_set_style_radius(lang_container, 8, 0);
    lv_obj_set_style_pad_all(lang_container, 10, 0);
    lv_obj_clear_flag(lang_container, LV_OBJ_FLAG_SCROLLABLE);

    /* 源语言标签 */
    lv_obj_t *source_label = lv_label_create(lang_container);
    lv_label_set_text(source_label, "源语言:");
    if (simkai_font_info_14.font) {
        lv_obj_set_style_text_font(source_label, simkai_font_info_14.font, 0);
    } else {
        lv_obj_set_style_text_font(source_label, &lv_font_montserrat_14, 0);
    }
    lv_obj_align(source_label, LV_ALIGN_LEFT_MID, 10, 0);

    /* 源语言下拉菜单 */
    source_lang_dropdown = lv_dropdown_create(lang_container);
    lv_dropdown_set_options(source_lang_dropdown, lang_options);
    lv_dropdown_set_selected(source_lang_dropdown, source_lang_index);
    lv_obj_set_size(source_lang_dropdown, 150, 35);
    lv_obj_align(source_lang_dropdown, LV_ALIGN_LEFT_MID, 80, 0);
    lv_obj_set_style_bg_color(source_lang_dropdown, lv_color_white(), 0);
    lv_obj_set_style_border_color(source_lang_dropdown, lv_color_hex(0x007AFF), 0);
    lv_obj_set_style_border_width(source_lang_dropdown, 2, 0);
    lv_obj_set_style_radius(source_lang_dropdown, 5, 0);
    if (simkai_font_info_14.font) {
        lv_obj_set_style_text_font(source_lang_dropdown, simkai_font_info_14.font, 0);
    } else {
        lv_obj_set_style_text_font(source_lang_dropdown, &lv_font_montserrat_14, 0);
    }
    lv_obj_add_event_cb(source_lang_dropdown, source_lang_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    
    /* 设置下拉列表的字体 - 需要先打开下拉菜单来创建列表 */
    lv_dropdown_open(source_lang_dropdown);
    lv_obj_t *source_list = lv_dropdown_get_list(source_lang_dropdown);
    if (source_list) {
        if (simkai_font_info_14.font) {
            lv_obj_set_style_text_font(source_list, simkai_font_info_14.font, 0);
        } else {
            lv_obj_set_style_text_font(source_list, &lv_font_montserrat_14, 0);
        }
    }
    lv_dropdown_close(source_lang_dropdown);

    /* 交换按钮图标（箭头） */
    swap_btn = lv_btn_create(lang_container);
    lv_obj_set_size(swap_btn, 40, 35);
    lv_obj_align(swap_btn, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(swap_btn, lv_color_hex(0x007AFF), 0);
    lv_obj_set_style_bg_color(swap_btn, lv_color_hex(0x0051D5), LV_STATE_PRESSED);
    lv_obj_set_style_radius(swap_btn, 5, 0);
    lv_obj_add_event_cb(swap_btn, swap_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *swap_label = lv_label_create(swap_btn);
    lv_label_set_text(swap_label, LV_SYMBOL_SHUFFLE);
    lv_obj_set_style_text_color(swap_label, lv_color_white(), 0);
    lv_obj_center(swap_label);

    /* 目标语言标签 */
    lv_obj_t *target_label = lv_label_create(lang_container);
    lv_label_set_text(target_label, "目标语言:");
    if (simkai_font_info_14.font) {
        lv_obj_set_style_text_font(target_label, simkai_font_info_14.font, 0);
    } else {
        lv_obj_set_style_text_font(target_label, &lv_font_montserrat_14, 0);
    }
    lv_obj_align(target_label, LV_ALIGN_RIGHT_MID, -160, 0);

    /* 目标语言下拉菜单 */
    target_lang_dropdown = lv_dropdown_create(lang_container);
    lv_dropdown_set_options(target_lang_dropdown, lang_options);
    lv_dropdown_set_selected(target_lang_dropdown, target_lang_index);
    lv_obj_set_size(target_lang_dropdown, 150, 35);
    lv_obj_align(target_lang_dropdown, LV_ALIGN_RIGHT_MID, -10, 0);
    lv_obj_set_style_bg_color(target_lang_dropdown, lv_color_white(), 0);
    lv_obj_set_style_border_color(target_lang_dropdown, lv_color_hex(0x007AFF), 0);
    lv_obj_set_style_border_width(target_lang_dropdown, 2, 0);
    lv_obj_set_style_radius(target_lang_dropdown, 5, 0);
    if (simkai_font_info_14.font) {
        lv_obj_set_style_text_font(target_lang_dropdown, simkai_font_info_14.font, 0);
    } else {
        lv_obj_set_style_text_font(target_lang_dropdown, &lv_font_montserrat_14, 0);
    }
    lv_obj_add_event_cb(target_lang_dropdown, target_lang_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    
    /* 设置下拉列表的字体 - 需要先打开下拉菜单来创建列表 */
    lv_dropdown_open(target_lang_dropdown);
    lv_obj_t *target_list = lv_dropdown_get_list(target_lang_dropdown);
    if (target_list) {
        if (simkai_font_info_14.font) {
            lv_obj_set_style_text_font(target_list, simkai_font_info_14.font, 0);
        } else {
            lv_obj_set_style_text_font(target_list, &lv_font_montserrat_14, 0);
        }
    }
    lv_dropdown_close(target_lang_dropdown);

    /* 创建输入区域容器 */
    input_container = lv_obj_create(home_page);
    lv_obj_set_size(input_container, 630, 140);
    lv_obj_align(input_container, LV_ALIGN_TOP_MID, 0, 120);
    lv_obj_set_style_bg_color(input_container, lv_color_white(), 0);
    lv_obj_set_style_border_color(input_container, lv_color_hex(0xe0e0e0), 0);
    lv_obj_set_style_border_width(input_container, 1, 0);
    lv_obj_set_style_radius(input_container, 8, 0);
    lv_obj_set_style_pad_all(input_container, 10, 0);
    lv_obj_clear_flag(input_container, LV_OBJ_FLAG_SCROLLABLE);

    /* 创建输入标签 */
    lv_obj_t *input_label = lv_label_create(input_container);
    lv_label_set_text(input_label, "输入文本");
    if (simkai_font_info_16.font) {
        lv_obj_set_style_text_font(input_label, simkai_font_info_16.font, 0);
    } else {
        lv_obj_set_style_text_font(input_label, &lv_font_montserrat_16, 0);
    }
    lv_obj_set_style_text_color(input_label, lv_color_hex(0x333333), 0);
    lv_obj_align(input_label, LV_ALIGN_TOP_LEFT, 5, 5);

    /* 创建输入文本框 */
    input_textarea = lv_textarea_create(input_container);
    lv_obj_set_size(input_textarea, 610, 90);
    lv_obj_align(input_textarea, LV_ALIGN_BOTTOM_MID, 0, -5);
    lv_textarea_set_placeholder_text(input_textarea, "请输入要翻译的文本...");
    lv_obj_set_style_bg_color(input_textarea, lv_color_hex(0xfafafa), 0);
    lv_obj_set_style_border_color(input_textarea, lv_color_hex(0xd0d0d0), 0);
    lv_obj_set_style_border_width(input_textarea, 1, 0);
    lv_obj_set_style_radius(input_textarea, 5, 0);
    lv_obj_set_style_pad_all(input_textarea, 10, 0);
    if (simkai_font_info_14.font) {
        lv_obj_set_style_text_font(input_textarea, simkai_font_info_14.font, 0);
    } else {
        lv_obj_set_style_text_font(input_textarea, &lv_font_montserrat_14, 0);
    }
    /* 为输入文本框添加事件回调，用于显示/隐藏键盘 */
    lv_obj_add_event_cb(input_textarea, input_textarea_event_cb, LV_EVENT_ALL, NULL);

    /* 创建输出区域容器 */
    output_container = lv_obj_create(home_page);
    lv_obj_set_size(output_container, 630, 120);
    lv_obj_align(output_container, LV_ALIGN_TOP_MID, 0, 270);
    lv_obj_set_style_bg_color(output_container, lv_color_white(), 0);
    lv_obj_set_style_border_color(output_container, lv_color_hex(0xe0e0e0), 0);
    lv_obj_set_style_border_width(output_container, 1, 0);
    lv_obj_set_style_radius(output_container, 8, 0);
    lv_obj_set_style_pad_all(output_container, 10, 0);
    lv_obj_clear_flag(output_container, LV_OBJ_FLAG_SCROLLABLE);

    /* 创建输出标签 */
    lv_obj_t *output_label = lv_label_create(output_container);
    lv_label_set_text(output_label, "翻译结果");
    if (simkai_font_info_16.font) {
        lv_obj_set_style_text_font(output_label, simkai_font_info_16.font, 0);
    } else {
        lv_obj_set_style_text_font(output_label, &lv_font_montserrat_16, 0);
    }
    lv_obj_set_style_text_color(output_label, lv_color_hex(0x333333), 0);
    lv_obj_align(output_label, LV_ALIGN_TOP_LEFT, 5, 5);

    /* 创建输出文本框 */
    output_textarea = lv_textarea_create(output_container);
    lv_obj_set_size(output_textarea, 610, 100);
    lv_obj_align(output_textarea, LV_ALIGN_BOTTOM_MID, 0, -5);
    lv_textarea_set_placeholder_text(output_textarea, "翻译结果将显示在这里...");
    lv_textarea_set_text(output_textarea, "");
    lv_textarea_set_cursor_click_pos(output_textarea, false);
    lv_obj_set_style_bg_color(output_textarea, lv_color_hex(0xf5f5f5), 0);
    lv_obj_set_style_border_color(output_textarea, lv_color_hex(0xd0d0d0), 0);
    lv_obj_set_style_border_width(output_textarea, 1, 0);
    lv_obj_set_style_radius(output_textarea, 5, 0);
    lv_obj_set_style_pad_all(output_textarea, 10, 0);
    if (simkai_font_info_14.font) {
        lv_obj_set_style_text_font(output_textarea, simkai_font_info_14.font, 0);
    } else {
        lv_obj_set_style_text_font(output_textarea, &lv_font_montserrat_14, 0);
    }
    lv_obj_clear_flag(output_textarea, LV_OBJ_FLAG_CLICKABLE); /* 只读 */

    /* 历史记录容器 - 移到翻译历史页面 */
    history_container = lv_obj_create(history_page);
    lv_obj_set_size(history_container, 630, 450);
    lv_obj_align(history_container, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_style_border_width(history_container, 1, 0);
    lv_obj_set_style_radius(history_container, 8, 0);
    lv_obj_set_style_pad_all(history_container, 10, 0);
    lv_obj_clear_flag(history_container, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *history_label = lv_label_create(history_container);
    lv_label_set_text(history_label, "翻译历史");
    if (simkai_font_info_16.font) {
        lv_obj_set_style_text_font(history_label, simkai_font_info_16.font, 0);
    } else {
        lv_obj_set_style_text_font(history_label, &lv_font_montserrat_16, 0);
    }
    lv_obj_align(history_label, LV_ALIGN_TOP_LEFT, 0, 0);

    history_list = lv_list_create(history_container);
    lv_obj_set_size(history_list, 610, 400);
    lv_obj_align(history_list, LV_ALIGN_BOTTOM_MID, 0, 0);
    refresh_history_list();

    /* 创建状态提示标签（初始隐藏） */
    status_label = lv_label_create(home_page);
    lv_label_set_text(status_label, "");
    if (simkai_font_info_12.font) {
        lv_obj_set_style_text_font(status_label, simkai_font_info_12.font, 0);
    } else {
        lv_obj_set_style_text_font(status_label, &lv_font_montserrat_12, 0);
    }
    lv_obj_align(status_label, LV_ALIGN_BOTTOM_MID, 0, -80);
    lv_obj_add_flag(status_label, LV_OBJ_FLAG_HIDDEN);

    /* 创建加载动画（初始隐藏） */
    loading_spinner = lv_spinner_create(home_page, 1000, 60);
    lv_obj_set_size(loading_spinner, 40, 40);
    lv_obj_align(loading_spinner, LV_ALIGN_BOTTOM_MID, 0, -80);
    lv_obj_add_flag(loading_spinner, LV_OBJ_FLAG_HIDDEN);

    /* 创建按钮容器 */
    btn_container = lv_obj_create(home_page);
    lv_obj_set_size(btn_container, 630, 60);
    lv_obj_align(btn_container, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_set_style_bg_opa(btn_container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn_container, 0, 0);
    lv_obj_clear_flag(btn_container, LV_OBJ_FLAG_SCROLLABLE);

    /* 创建翻译按钮 */
    translate_btn = lv_btn_create(btn_container);
    lv_obj_set_size(translate_btn, 180, 45);
    lv_obj_align(translate_btn, LV_ALIGN_LEFT_MID, 100, 0);
    lv_obj_add_event_cb(translate_btn, translate_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_style_bg_color(translate_btn, lv_color_hex(0x007AFF), 0);
    lv_obj_set_style_bg_color(translate_btn, lv_color_hex(0x0051D5), LV_STATE_PRESSED);
    lv_obj_set_style_radius(translate_btn, 8, 0);
    lv_obj_set_style_shadow_width(translate_btn, 5, 0);
    lv_obj_set_style_shadow_color(translate_btn, lv_color_hex(0x007AFF), 0);
    lv_obj_set_style_shadow_opa(translate_btn, LV_OPA_30, 0);
    
    lv_obj_t *translate_label = lv_label_create(translate_btn);
    lv_label_set_text(translate_label, "翻译");
    if (simkai_font_info_16.font) {
        lv_obj_set_style_text_font(translate_label, simkai_font_info_16.font, 0);
    } else {
        lv_obj_set_style_text_font(translate_label, &lv_font_montserrat_16, 0);
    }
    lv_obj_center(translate_label);
    lv_obj_set_style_text_color(translate_label, lv_color_white(), 0);

    /* 创建清除按钮 */
    clear_btn = lv_btn_create(btn_container);
    lv_obj_set_size(clear_btn, 180, 45);
    lv_obj_align(clear_btn, LV_ALIGN_RIGHT_MID, -100, 0);
    lv_obj_add_event_cb(clear_btn, clear_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_style_bg_color(clear_btn, lv_color_hex(0x8E8E93), 0);
    lv_obj_set_style_bg_color(clear_btn, lv_color_hex(0x6E6E73), LV_STATE_PRESSED);
    lv_obj_set_style_radius(clear_btn, 8, 0);
    lv_obj_set_style_shadow_width(clear_btn, 5, 0);
    lv_obj_set_style_shadow_color(clear_btn, lv_color_hex(0x8E8E93), 0);
    lv_obj_set_style_shadow_opa(clear_btn, LV_OPA_20, 0);
    
    lv_obj_t *clear_label = lv_label_create(clear_btn);
    lv_label_set_text(clear_label, "清除");
    if (simkai_font_info_16.font) {
        lv_obj_set_style_text_font(clear_label, simkai_font_info_16.font, 0);
    } else {
        lv_obj_set_style_text_font(clear_label, &lv_font_montserrat_16, 0);
    }
    lv_obj_center(clear_label);
    lv_obj_set_style_text_color(clear_label, lv_color_white(), 0);

    /* 创建键盘 */
#if LV_USE_KEYBOARD
    keyboard = lv_keyboard_create(home_page);
    lv_obj_set_size(keyboard, 630, 200);
    lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    /* 初始隐藏键盘 */
    lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    /* 设置键盘字体 */
    if (simkai_font_info_14.font) {
        lv_obj_set_style_text_font(keyboard, simkai_font_info_14.font, 0);
    } else {
        lv_obj_set_style_text_font(keyboard, &lv_font_montserrat_14, 0);
    }
#endif
}

/**
 * @brief 获取源语言代码
 */
const char* ui_get_source_lang(void)
{
    if (source_lang_index >= 0 && source_lang_index < lang_count) {
        return lang_codes[source_lang_index];
    }
    return "zh";  /* 默认中文 */
}

/**
 * @brief 获取目标语言代码
 */
const char* ui_get_target_lang(void)
{
    if (target_lang_index >= 0 && target_lang_index < lang_count) {
        return lang_codes[target_lang_index];
    }
    return "en";  /* 默认英语 */
}

/**
 * @brief 获取输入文本
 */
const char* ui_get_input_text(void)
{
    return lv_textarea_get_text(input_textarea);
}

/**
 * @brief 设置输出文本（翻译结果）
 */
void ui_set_output_text(const char *text)
{
    if (text) {
        lv_textarea_set_text(output_textarea, text);
    } else {
        lv_textarea_set_text(output_textarea, "");
    }
    /* 隐藏错误提示和加载动画 */
    if (status_label) lv_obj_add_flag(status_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(loading_spinner, LV_OBJ_FLAG_HIDDEN);
}

/**
 * @brief 设置错误提示信息
 */
void ui_set_error_message(const char *error_msg)
{
    last_status_is_error = true;
    show_status_message(error_msg, current_theme->status_error);
    /* 隐藏加载动画 */
    lv_obj_add_flag(loading_spinner, LV_OBJ_FLAG_HIDDEN);
}

/**
 * @brief 显示加载状态
 */
void ui_show_loading(bool show)
{
    if (show) {
        lv_obj_clear_flag(loading_spinner, LV_OBJ_FLAG_HIDDEN);
        if (status_label) lv_obj_add_flag(status_label, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(loading_spinner, LV_OBJ_FLAG_HIDDEN);
    }
}

/**
 * @brief 初始化FreeType字体
 */
static void init_fonts(void)
{
#if LV_USE_FREETYPE
    /* 初始化 FreeType 库 */
    if (!lv_freetype_init(0, 0, 0)) {
        printf("FreeType 初始化失败\n");
        return;
    }

    /* 加载 simkai.ttf 字体 - 12px */
    simkai_font_info_12.name = "img/simkai.ttf";
    simkai_font_info_12.weight = 12;
    simkai_font_info_12.style = FT_FONT_STYLE_NORMAL;
    simkai_font_info_12.mem = NULL;
    if (!lv_ft_font_init(&simkai_font_info_12)) {
        printf("加载 simkai 12px 字体失败\n");
    }

    /* 加载 simkai.ttf 字体 - 14px */
    simkai_font_info_14.name = "img/simkai.ttf";
    simkai_font_info_14.weight = 14;
    simkai_font_info_14.style = FT_FONT_STYLE_NORMAL;
    simkai_font_info_14.mem = NULL;
    if (!lv_ft_font_init(&simkai_font_info_14)) {
        printf("加载 simkai 14px 字体失败\n");
    }

    /* 加载 simkai.ttf 字体 - 16px */
    simkai_font_info_16.name = "img/simkai.ttf";
    simkai_font_info_16.weight = 16;
    simkai_font_info_16.style = FT_FONT_STYLE_NORMAL;
    simkai_font_info_16.mem = NULL;
    if (!lv_ft_font_init(&simkai_font_info_16)) {
        printf("加载 simkai 16px 字体失败\n");
    }

    /* 加载 simkai.ttf 字体 - 20px */
    simkai_font_info_20.name = "img/simkai.ttf";
    simkai_font_info_20.weight = 20;
    simkai_font_info_20.style = FT_FONT_STYLE_NORMAL;
    simkai_font_info_20.mem = NULL;
    if (!lv_ft_font_init(&simkai_font_info_20)) {
        printf("加载 simkai 20px 字体失败\n");
    }
#endif
}

/**
 * @brief 初始化UI界面
 */
void ui_init(void)
{
    /* 初始化字体 */
    init_fonts();
    
    /* 初始化翻译模块 */
    tencent_translate_init();
    
    /* 从CSV文件加载翻译历史 */
    load_history_from_csv();
    
    /* 创建UI界面 */
    ui_create_main_screen();

    /* 应用默认主题 */
    apply_theme();
    
    /* 默认显示首页 */
    show_home_page();
}

static void apply_theme(void)
{
    if (!current_theme) return;

    if (main_screen) {
        lv_obj_set_style_bg_color(main_screen, current_theme->bg_main, 0);
        lv_obj_set_style_bg_grad_color(main_screen, current_theme->bg_grad, 0);
        lv_obj_set_style_bg_grad_dir(main_screen, LV_GRAD_DIR_VER, 0);
    }

    if (title_bar) {
        lv_obj_set_style_bg_color(title_bar, current_theme->primary, 0);
    }

    lv_obj_t *cards[] = {lang_container, input_container, output_container, history_container, btn_container};
    const size_t card_count = sizeof(cards) / sizeof(cards[0]);
    for (size_t i = 0; i < card_count; i++) {
        if (!cards[i]) continue;
        lv_obj_set_style_bg_color(cards[i], current_theme->card_bg, 0);
        lv_obj_set_style_border_color(cards[i], current_theme->border, 0);
    }

    if (translate_btn) {
        lv_obj_set_style_bg_color(translate_btn, current_theme->primary, 0);
        lv_obj_set_style_bg_color(translate_btn, current_theme->primary_pressed, LV_STATE_PRESSED);
    }

    if (clear_btn) {
        lv_obj_set_style_bg_color(clear_btn, current_theme->border, 0);
    }

    if (swap_btn) {
        lv_obj_set_style_bg_color(swap_btn, current_theme->primary, 0);
        lv_obj_set_style_bg_color(swap_btn, current_theme->primary_pressed, LV_STATE_PRESSED);
    }

    if (source_lang_dropdown) {
        lv_obj_set_style_border_color(source_lang_dropdown, current_theme->primary, 0);
    }
    if (target_lang_dropdown) {
        lv_obj_set_style_border_color(target_lang_dropdown, current_theme->primary, 0);
    }

    if (history_list) {
        lv_obj_set_style_bg_color(history_list, current_theme->card_bg, 0);
    }

    if (status_label && !lv_obj_has_flag(status_label, LV_OBJ_FLAG_HIDDEN)) {
        lv_color_t color = last_status_is_error ? current_theme->status_error : current_theme->status_success;
        lv_obj_set_style_text_color(status_label, color, 0);
    }

    refresh_history_list();
}

