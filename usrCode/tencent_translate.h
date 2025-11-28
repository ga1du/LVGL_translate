/**
 * @file tencent_translate.h
 * @brief 腾讯云机器翻译API接口头文件
 * @date 2024
 * 
 * 基于腾讯云API签名v3实现机器翻译功能
 * 参考: usrCode/Json/sample.c
 */

#ifndef TENCENT_TRANSLATE_H
#define TENCENT_TRANSLATE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 翻译结果结构体 */
typedef struct {
    char *translated_text;  /* 翻译后的文本 */
    char *source_lang;      /* 源语言 */
    char *target_lang;       /* 目标语言 */
    int error_code;         /* 错误码，0表示成功 */
    char *error_msg;        /* 错误信息 */
} translate_result_t;

/**
 * @brief 初始化翻译模块
 * @return 0成功，-1失败
 */
int tencent_translate_init(void);

/**
 * @brief 清理翻译模块资源
 */
void tencent_translate_cleanup(void);

/**
 * @brief 执行文本翻译
 * @param source_text 源文本
 * @param source_lang 源语言代码（如：zh, en, ja等）
 * @param target_lang 目标语言代码（如：zh, en, ja等）
 * @param result 翻译结果结构体指针（需要调用者释放translated_text和error_msg）
 * @return 0成功，-1失败
 * 
 * @note 使用环境变量获取密钥：
 *       TENCENTCLOUD_SECRET_ID
 *       TENCENTCLOUD_SECRET_KEY
 */
int tencent_translate_text(const char *source_text, 
                          const char *source_lang, 
                          const char *target_lang,
                          translate_result_t *result);

/**
 * @brief 释放翻译结果内存
 * @param result 翻译结果结构体指针
 */
void tencent_translate_free_result(translate_result_t *result);

/**
 * @brief 设置日志级别
 * @param level 日志级别: 0=无日志, 1=错误, 2=信息, 3=调试
 */
void tencent_translate_set_log_level(int level);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*TENCENT_TRANSLATE_H*/

