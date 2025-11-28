/**
 * @file tencent_translate.c
 * @brief 腾讯云机器翻译API实现
 * @date 2024
 * 
 * 基于腾讯云API签名v3实现机器翻译功能
 * 参考: usrCode/Json/sample.c
 */

#include "tencent_translate.h"
#include "Json/cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#include <ctype.h>
#include <stdarg.h>
#include <curl/curl.h>
#include "crypto_utils.h"

/* 腾讯云API配置 */
#define TENCENT_SERVICE "tmt"
#define TENCENT_HOST "tmt.tencentcloudapi.com"
#define TENCENT_ACTION "TextTranslate"
#define TENCENT_VERSION "2018-03-21"

/* 日志级别 */
#define LOG_LEVEL_NONE  0
#define LOG_LEVEL_ERROR 1
#define LOG_LEVEL_INFO  2
#define LOG_LEVEL_DEBUG 3

static int log_level = LOG_LEVEL_ERROR;  /* 默认只显示错误 */

/* 前向声明 */
static void log_print(int level, const char *format, ...);

/* 全局变量 */
static int translate_initialized = 0;

/**
 * @brief 日志输出函数
 */
static void log_print(int level, const char *format, ...)
{
    if (level > log_level) {
        return;
    }
    
    const char *level_str = "";
    switch (level) {
        case LOG_LEVEL_ERROR: level_str = "ERROR"; break;
        case LOG_LEVEL_INFO:  level_str = "INFO"; break;
        case LOG_LEVEL_DEBUG: level_str = "DEBUG"; break;
    }
    
    printf("[TRANSLATE-%s] ", level_str);
    
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    
    printf("\n");
}

/**
 * @brief 设置日志级别
 */
void tencent_translate_set_log_level(int level)
{
    log_level = level;
}

/* HTTP响应数据结构 */
struct WriteData {
    char *response;
    size_t size;
};

/**
 * @brief 获取UTC日期字符串
 */
static void get_utc_date(int64_t timestamp, char *utc, int len) {
    struct tm sttime;
    sttime = *gmtime((time_t*)&timestamp);
    strftime(utc, len, "%Y-%m-%d", &sttime);
}

/**
 * @brief 十六进制编码
 */
static void hex_encode(const char* input, int input_len, char* output)
{
    static const char* const lut = "0123456789abcdef";
    char add_out[128] = {0};
    char temp[2] = {0};
    for (size_t i = 0; i < input_len; ++i)
    {
        const unsigned char c = input[i];
        temp[0] = lut[c >> 4];
        strcat(add_out, temp);
        temp[0] = lut[c & 15];
        strcat(add_out, temp);
    }
    strncpy(output, add_out, 128);
}

/**
 * @brief 转换为小写
 */
static void lowercase(const char *src, char *dst) {
    for (int i = 0; src[i]; i++) {
        dst[i] = (char)tolower(src[i]);
    }
    dst[strlen(src)] = '\0';
}

/**
 * @brief HTTP响应写入回调
 */
static size_t write_callback(char *ptr, size_t size, size_t nmemb, void *userdata) {
    size_t totalSize = size * nmemb;
    struct WriteData *data = (struct WriteData *)userdata;
    data->response = realloc(data->response, data->size + totalSize + 1);
    if (data->response == NULL) {
        return 0;
    }
    memcpy(data->response + data->size, ptr, totalSize);
    data->size += totalSize;
    data->response[data->size] = '\0';
    return totalSize;
}

/**
 * @brief 初始化翻译模块
 */
int tencent_translate_init(void)
{
    if (translate_initialized) {
        log_print(LOG_LEVEL_DEBUG, "翻译模块已初始化");
        return 0;
    }
    
    CURLcode res = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (res != CURLE_OK) {
        log_print(LOG_LEVEL_ERROR, "curl初始化失败: %s", curl_easy_strerror(res));
        return -1;
    }
    
    translate_initialized = 1;
    log_print(LOG_LEVEL_INFO, "翻译模块初始化成功");
    return 0;
}

/**
 * @brief 清理翻译模块资源
 */
void tencent_translate_cleanup(void)
{
    if (translate_initialized) {
        curl_global_cleanup();
        translate_initialized = 0;
    }
}

/**
 * @brief 构建JSON请求payload
 */
static char* build_json_payload(const char *source_text, const char *source_lang, const char *target_lang)
{
    cJSON *json = cJSON_CreateObject();
    if (!json) {
        return NULL;
    }
    
    cJSON_AddStringToObject(json, "SourceText", source_text);
    cJSON_AddStringToObject(json, "Source", source_lang);
    cJSON_AddStringToObject(json, "Target", target_lang);
    cJSON *project_id = cJSON_CreateNumber(0);  // 创建数字 0
    cJSON_AddItemToObject(json, "ProjectId", project_id);
    
    char *json_string = cJSON_PrintUnformatted(json);
    cJSON_Delete(json);
    
    return json_string;
}

/**
 * @brief 解析JSON响应
 */
static int parse_json_response(const char *response, translate_result_t *result)
{
    if (!response || !result) {
        return -1;
    }
    
    cJSON *json = cJSON_Parse(response);
    if (!json) {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr) {
            result->error_code = -1;
            result->error_msg = strdup("JSON解析失败");
        }
        return -1;
    }
    
    /* 检查Response字段 */
    cJSON *response_obj = cJSON_GetObjectItemCaseSensitive(json, "Response");
    if (!response_obj) {
        /* 可能直接是Response结构 */
        response_obj = json;
    }
    
    /* 检查错误码 */
    cJSON *error_obj = cJSON_GetObjectItemCaseSensitive(response_obj, "Error");
    if (error_obj) {
        cJSON *code = cJSON_GetObjectItemCaseSensitive(error_obj, "Code");
        cJSON *message = cJSON_GetObjectItemCaseSensitive(error_obj, "Message");
        
        if (code && cJSON_IsString(code)) {
            result->error_code = atoi(cJSON_GetStringValue(code));
        } else if (code && cJSON_IsNumber(code)) {
            result->error_code = (int)cJSON_GetNumberValue(code);
        }
        
        if (message && cJSON_IsString(message)) {
            result->error_msg = strdup(cJSON_GetStringValue(message));
        } else {
            result->error_msg = strdup("未知错误");
        }
        
        cJSON_Delete(json);
        return -1;
    }
    
    /* 获取翻译结果 */
    cJSON *target_text = cJSON_GetObjectItemCaseSensitive(response_obj, "TargetText");
    if (target_text && cJSON_IsString(target_text)) {
        const char *translated = cJSON_GetStringValue(target_text);
        if (translated) {
            result->translated_text = strdup(translated);
        }
    }
    
    /* 获取源语言和目标语言 */
    cJSON *source = cJSON_GetObjectItemCaseSensitive(response_obj, "Source");
    if (source && cJSON_IsString(source)) {
        result->source_lang = strdup(cJSON_GetStringValue(source));
    }
    
    cJSON *target = cJSON_GetObjectItemCaseSensitive(response_obj, "Target");
    if (target && cJSON_IsString(target)) {
        result->target_lang = strdup(cJSON_GetStringValue(target));
    }
    
    result->error_code = 0;
    cJSON_Delete(json);
    return 0;
}

/**
 * @brief 执行文本翻译
 */
int tencent_translate_text(const char *source_text, 
                          const char *source_lang, 
                          const char *target_lang,
                          translate_result_t *result)
{
    if (!translate_initialized) {
        if (tencent_translate_init() != 0) {
            return -1;
        }
    }
    
    if (!source_text || !source_lang || !target_lang || !result) {
        return -1;
    }
    
    /* 检查环境变量 */
    const char *SECRET_ID = getenv("TENCENTCLOUD_SECRET_ID");
    const char *SECRET_KEY = getenv("TENCENTCLOUD_SECRET_KEY");
    
    if (!SECRET_ID || !SECRET_KEY) {
        memset(result, 0, sizeof(translate_result_t));
        result->error_code = -1;
        result->error_msg = strdup("未设置TENCENTCLOUD_SECRET_ID或TENCENTCLOUD_SECRET_KEY环境变量");
        log_print(LOG_LEVEL_ERROR, "未设置API密钥环境变量");
        return -1;
    }
    
    log_print(LOG_LEVEL_DEBUG, "开始翻译: %s -> %s, 文本长度: %zu", source_lang, target_lang, strlen(source_text));
    
    /* 初始化结果结构 */
    memset(result, 0, sizeof(translate_result_t));
    
    /* 构建JSON payload */
    char *payload = build_json_payload(source_text, source_lang, target_lang);
    if (!payload) {
        result->error_code = -1;
        result->error_msg = strdup("构建请求参数失败");
        log_print(LOG_LEVEL_ERROR, "构建JSON payload失败");
        return -1;
    }
    log_print(LOG_LEVEL_DEBUG, "请求payload: %s", payload);
    
    /* 获取时间戳 */
    time_t timestamp = time(NULL);
    char date[20] = {0};
    get_utc_date(timestamp, date, sizeof(date));
    
    /* 步骤 1：拼接规范请求串 */
    const char *http_request_method = "POST";
    const char *canonical_uri = "/";
    const char *canonical_query_string = "";
    char canonical_headers[256] = {"content-type:application/json; charset=utf-8\nhost:"};
    strcat(canonical_headers, TENCENT_HOST);
    strcat(canonical_headers, "\nx-tc-action:");
    char action_lower[64] = {0};
    lowercase(TENCENT_ACTION, action_lower);
    strcat(canonical_headers, action_lower);
    strcat(canonical_headers, "\n");
    const char *signed_headers = "content-type;host;x-tc-action";
    
    char hashed_request_payload[100] = {0};
    sha256_hex(payload, hashed_request_payload);
    
    char canonical_request[1024] = {0};
    snprintf(canonical_request, sizeof(canonical_request), "%s\n%s\n%s\n%s\n%s\n%s", 
             http_request_method, canonical_uri, canonical_query_string, 
             canonical_headers, signed_headers, hashed_request_payload);
    
    /* 步骤 2：拼接待签名字符串 */
    const char *algorithm = "TC3-HMAC-SHA256";
    char request_timestamp[32] = {0};
    snprintf(request_timestamp, sizeof(request_timestamp), "%lld", (long long)timestamp);
    char credential_scope[128] = {0};
    snprintf(credential_scope, sizeof(credential_scope), "%s/%s/tc3_request", date, TENCENT_SERVICE);
    
    char hashed_canonical_request[100] = {0};
    sha256_hex(canonical_request, hashed_canonical_request);
    
    char string_to_sign[512] = {0};
    snprintf(string_to_sign, sizeof(string_to_sign), "%s\n%s\n%s\n%s", 
             algorithm, request_timestamp, credential_scope, hashed_canonical_request);
    
    /* 步骤 3：计算签名 */
    char k_key[128] = {0};
    snprintf(k_key, sizeof(k_key), "%s%s", "TC3", SECRET_KEY);
    
    unsigned char k_date[64] = {0};
    unsigned int output_len = 0;
    hmac_sha256(k_key, strlen(k_key), date, strlen(date), k_date, &output_len);
    
    unsigned char k_service[64] = {0};
    hmac_sha256((const char *)k_date, output_len, TENCENT_SERVICE, strlen(TENCENT_SERVICE), k_service, &output_len);
    
    unsigned char k_signing[64] = {0};
    hmac_sha256((const char *)k_service, output_len, "tc3_request", strlen("tc3_request"), k_signing, &output_len);
    
    unsigned char k_hmac_sha_sign[64] = {0};
    hmac_sha256((const char *)k_signing, output_len, string_to_sign, strlen(string_to_sign), k_hmac_sha_sign, &output_len);
    
    char signature[128] = {0};
    hex_encode((char*)k_hmac_sha_sign, output_len, signature);
    
    /* 步骤 4：拼接 Authorization */
    char authorization[1024] = {0};
    snprintf(authorization, sizeof(authorization), "%s Credential=%s/%s, SignedHeaders=%s, Signature=%s",
             algorithm, SECRET_ID, credential_scope, signed_headers, signature);
    
    /* 步骤 5：构造并发起请求 */
    char url[128] = {0};
    snprintf(url, sizeof(url), "https://%s", TENCENT_HOST);
    
    struct WriteData resData;
    resData.response = NULL;
    resData.size = 0;
    
    CURL *curl = curl_easy_init();
    if (!curl) {
        free(payload);
        result->error_code = -1;
        result->error_msg = strdup("初始化curl失败");
        log_print(LOG_LEVEL_ERROR, "curl初始化失败");
        return -1;
    }
    
    struct curl_slist *headers = NULL;
    char auth_header[1536] = {0};
    snprintf(auth_header, sizeof(auth_header), "Authorization: %s", authorization);
    headers = curl_slist_append(headers, auth_header);
    headers = curl_slist_append(headers, "Content-Type: application/json; charset=utf-8");
    
    char host_header[128] = {0};
    snprintf(host_header, sizeof(host_header), "Host: %s", TENCENT_HOST);
    headers = curl_slist_append(headers, host_header);
    
    char action_header[128] = {0};
    snprintf(action_header, sizeof(action_header), "X-TC-Action: %s", TENCENT_ACTION);
    headers = curl_slist_append(headers, action_header);
    
    char timestamp_header[128] = {0};
    snprintf(timestamp_header, sizeof(timestamp_header), "X-TC-Timestamp: %s", request_timestamp);
    headers = curl_slist_append(headers, timestamp_header);
    
    char version_header[128] = {0};
    snprintf(version_header, sizeof(version_header), "X-TC-Version: %s", TENCENT_VERSION);
    headers = curl_slist_append(headers, version_header);
    
    // char region_header[128] = {0};
    // snprintf(region_header, sizeof(region_header), "X-TC-Region: ");
    // headers = curl_slist_append(headers, region_header);
    headers = curl_slist_append(headers, "X-TC-Region: ap-guangzhou");

    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "POST");
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS, CURLPROTO_HTTPS);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resData);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);  /* 30秒超时 */
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);  /* 10秒连接超时 */
    
    /* 显式指定 CA 证书路径 */
    curl_easy_setopt(curl, CURLOPT_CAINFO, "/gzx/ca.pem");
    
    CURLcode res = curl_easy_perform(curl);
    
    int ret = -1;
    if (res == CURLE_OK) {
        log_print(LOG_LEVEL_DEBUG, "收到服务器响应，长度: %zu", resData.size);
        if (resData.response) {
            log_print(LOG_LEVEL_DEBUG, "响应内容: %s", resData.response);
            /* 解析JSON响应 */
            if (parse_json_response(resData.response, result) == 0) {
                log_print(LOG_LEVEL_INFO, "翻译成功");
                ret = 0;  /* 成功 */
            } else {
                log_print(LOG_LEVEL_ERROR, "解析响应失败: %s", result->error_msg ? result->error_msg : "未知错误");
                ret = -1;
            }
        } else {
            result->error_code = -1;
            result->error_msg = strdup("服务器返回空响应");
            log_print(LOG_LEVEL_ERROR, "服务器返回空响应");
            ret = -1;
        }
    } else {
        result->error_code = -1;
        char error_msg[256] = {0};
        snprintf(error_msg, sizeof(error_msg), "网络请求失败: %s", curl_easy_strerror(res));
        result->error_msg = strdup(error_msg);
        log_print(LOG_LEVEL_ERROR, "网络请求失败: %s", curl_easy_strerror(res));
        ret = -1;
    }
    
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    free(payload);
    if (resData.response) {
        free(resData.response);
    }
    
    return ret;
}

/**
 * @brief 释放翻译结果内存
 */
void tencent_translate_free_result(translate_result_t *result)
{
    if (result) {
        if (result->translated_text) {
            free(result->translated_text);
            result->translated_text = NULL;
        }
        if (result->source_lang) {
            free(result->source_lang);
            result->source_lang = NULL;
        }
        if (result->target_lang) {
            free(result->target_lang);
            result->target_lang = NULL;
        }
        if (result->error_msg) {
            free(result->error_msg);
            result->error_msg = NULL;
        }
    }
}

