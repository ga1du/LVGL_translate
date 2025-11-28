/**
 * @file ui.h
 * @brief 翻译应用UI界面头文件
 * @date 2024
 */

#ifndef UI_H
#define UI_H

#include "lvgl/lvgl.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 初始化UI界面
 * 创建主界面布局和所有UI组件
 */
void ui_init(void);

/**
 * @brief 创建主界面
 * 包含输入框、输出框、按钮等组件
 */
void ui_create_main_screen(void);

/**
 * @brief 获取源语言代码
 * @return 源语言代码字符串（如 "zh", "en"）
 */
const char* ui_get_source_lang(void);

/**
 * @brief 获取目标语言代码
 * @return 目标语言代码字符串（如 "zh", "en"）
 */
const char* ui_get_target_lang(void);

/**
 * @brief 获取输入文本
 * @return 输入文本内容
 */
const char* ui_get_input_text(void);

/**
 * @brief 设置输出文本（翻译结果）
 * @param text 翻译结果文本
 */
void ui_set_output_text(const char *text);

/**
 * @brief 设置错误提示信息
 * @param error_msg 错误信息
 */
void ui_set_error_message(const char *error_msg);

/**
 * @brief 显示加载状态
 * @param show 是否显示加载动画
 */
void ui_show_loading(bool show);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*UI_H*/

