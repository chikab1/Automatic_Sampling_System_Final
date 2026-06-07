#include "data_save_load.h"
#include "main.h"
#include <cjson/cJSON.h>

extern objects_t objects;

// int temp_data[TEMP_POINTS] = {0};            // 定义全局数组
// lv_chart_series_t *temp_series = NULL;
// lv_obj_t *label_info = NULL;

void save_shift_data(
    int32_t input_start_time_hour, int32_t input_start_time_min,
    int32_t shift_duration_hour_1, int32_t shift_duration_min_1,
    int32_t shift_duration_hour_2, int32_t shift_duration_min_2,
    int32_t shift_duration_hour_3, int32_t shift_duration_min_3,
    int32_t sample_times_1,
    int32_t sample_times_2,
    int32_t sample_times_3,
    int32_t motor_cw_seconds_1,
    int32_t motor_ccw_seconds_1,
    const char *unit_motor_cw_seconds_1,
    const char *unit_motor_ccw_seconds_1,
    int32_t motor_stop_seconds_1,
    const char *unit_motor_stop_seconds_1
)
{
    FILE *fp = fopen(filepath, "r");
    char *file_content = NULL;
    long filesize = 0;
    cJSON *root = NULL;

    if (fp) {
        fseek(fp, 0, SEEK_END);
        filesize = ftell(fp);
        fseek(fp, 0, SEEK_SET);

        if (filesize > 0) {
            file_content = (char *)malloc(filesize + 1);
            if (file_content) {
                fread(file_content, 1, filesize, fp);
                file_content[filesize] = '\0';
            }
        }
        fclose(fp);

        if (file_content) {
            root = cJSON_Parse(file_content);
            free(file_content);
        }
    }

    if (!root) {
        root = cJSON_CreateObject();
    }

    cJSON *last_data = cJSON_GetObjectItem(root, "last_data");
    if (!last_data) {
        last_data = cJSON_CreateObject();
        cJSON_AddItemToObject(root, "last_data", last_data);
    }

    // ================== 输入开始时间 (基准) ==================
    if (cJSON_GetObjectItem(last_data, "input_start_time_hour")) cJSON_ReplaceItemInObject(last_data, "input_start_time_hour", cJSON_CreateNumber(input_start_time_hour));
    else cJSON_AddNumberToObject(last_data, "input_start_time_hour", input_start_time_hour);

    if (cJSON_GetObjectItem(last_data, "input_start_time_min")) cJSON_ReplaceItemInObject(last_data, "input_start_time_min", cJSON_CreateNumber(input_start_time_min));
    else cJSON_AddNumberToObject(last_data, "input_start_time_min", input_start_time_min);

    // ================== 班次 1 时长 ==================
    if (cJSON_GetObjectItem(last_data, "shift_duration_hour_1")) cJSON_ReplaceItemInObject(last_data, "shift_duration_hour_1", cJSON_CreateNumber(shift_duration_hour_1));
    else cJSON_AddNumberToObject(last_data, "shift_duration_hour_1", shift_duration_hour_1);

    if (cJSON_GetObjectItem(last_data, "shift_duration_min_1")) cJSON_ReplaceItemInObject(last_data, "shift_duration_min_1", cJSON_CreateNumber(shift_duration_min_1));
    else cJSON_AddNumberToObject(last_data, "shift_duration_min_1", shift_duration_min_1);

    // ================== 班次 2 时长 ==================
    if (cJSON_GetObjectItem(last_data, "shift_duration_hour_2")) cJSON_ReplaceItemInObject(last_data, "shift_duration_hour_2", cJSON_CreateNumber(shift_duration_hour_2));
    else cJSON_AddNumberToObject(last_data, "shift_duration_hour_2", shift_duration_hour_2);

    if (cJSON_GetObjectItem(last_data, "shift_duration_min_2")) cJSON_ReplaceItemInObject(last_data, "shift_duration_min_2", cJSON_CreateNumber(shift_duration_min_2));
    else cJSON_AddNumberToObject(last_data, "shift_duration_min_2", shift_duration_min_2);

    // ================== 班次 3 时长 ==================
    if (cJSON_GetObjectItem(last_data, "shift_duration_hour_3")) cJSON_ReplaceItemInObject(last_data, "shift_duration_hour_3", cJSON_CreateNumber(shift_duration_hour_3));
    else cJSON_AddNumberToObject(last_data, "shift_duration_hour_3", shift_duration_hour_3);

    if (cJSON_GetObjectItem(last_data, "shift_duration_min_3")) cJSON_ReplaceItemInObject(last_data, "shift_duration_min_3", cJSON_CreateNumber(shift_duration_min_3));
    else cJSON_AddNumberToObject(last_data, "shift_duration_min_3", shift_duration_min_3);

    // ================== 取样次数 ==================
    if (cJSON_GetObjectItem(last_data, "sample_times_1")) cJSON_ReplaceItemInObject(last_data, "sample_times_1", cJSON_CreateNumber(sample_times_1));
    else cJSON_AddNumberToObject(last_data, "sample_times_1", sample_times_1);

    if (cJSON_GetObjectItem(last_data, "sample_times_2")) cJSON_ReplaceItemInObject(last_data, "sample_times_2", cJSON_CreateNumber(sample_times_2));
    else cJSON_AddNumberToObject(last_data, "sample_times_2", sample_times_2);

    if (cJSON_GetObjectItem(last_data, "sample_times_3")) cJSON_ReplaceItemInObject(last_data, "sample_times_3", cJSON_CreateNumber(sample_times_3));
    else cJSON_AddNumberToObject(last_data, "sample_times_3", sample_times_3);

    // ================== 电机参数 (正反转) ==================
    if (cJSON_GetObjectItem(last_data, "motor_cw_seconds_1")) cJSON_ReplaceItemInObject(last_data, "motor_cw_seconds_1", cJSON_CreateNumber(motor_cw_seconds_1));
    else cJSON_AddNumberToObject(last_data, "motor_cw_seconds_1", motor_cw_seconds_1);

    if (cJSON_GetObjectItem(last_data, "motor_ccw_seconds_1")) cJSON_ReplaceItemInObject(last_data, "motor_ccw_seconds_1", cJSON_CreateNumber(motor_ccw_seconds_1));
    else cJSON_AddNumberToObject(last_data, "motor_ccw_seconds_1", motor_ccw_seconds_1);

    if (cJSON_GetObjectItem(last_data, "unit_motor_cw_seconds_1")) cJSON_ReplaceItemInObject(last_data, "unit_motor_cw_seconds_1", cJSON_CreateString(unit_motor_cw_seconds_1));
    else cJSON_AddStringToObject(last_data, "unit_motor_cw_seconds_1", unit_motor_cw_seconds_1);

    if (cJSON_GetObjectItem(last_data, "unit_motor_ccw_seconds_1")) cJSON_ReplaceItemInObject(last_data, "unit_motor_ccw_seconds_1", cJSON_CreateString(unit_motor_ccw_seconds_1));
    else cJSON_AddStringToObject(last_data, "unit_motor_ccw_seconds_1", unit_motor_ccw_seconds_1);

    // ================== 电机参数 (停止) ==================
    if (cJSON_GetObjectItem(last_data, "motor_stop_seconds_1")) cJSON_ReplaceItemInObject(last_data, "motor_stop_seconds_1", cJSON_CreateNumber(motor_stop_seconds_1));
    else cJSON_AddNumberToObject(last_data, "motor_stop_seconds_1", motor_stop_seconds_1);

    if (cJSON_GetObjectItem(last_data, "unit_motor_stop_seconds_1")) cJSON_ReplaceItemInObject(last_data, "unit_motor_stop_seconds_1", cJSON_CreateString(unit_motor_stop_seconds_1));
    else cJSON_AddStringToObject(last_data, "unit_motor_stop_seconds_1", unit_motor_stop_seconds_1);


    char *json_str = cJSON_Print(root);
    fp = fopen(filepath, "w");
    if (fp) {
        fputs(json_str, fp);
        fclose(fp);
    } else {
        perror("无法写入文件");
    }

    if (json_str) free(json_str); // 释放 json 字符串内存
    cJSON_Delete(root);
}

void load_shift_data(
    int32_t *input_start_time_hour, int32_t *input_start_time_min,
    int32_t *shift_duration_hour_1, int32_t *shift_duration_min_1,
    int32_t *shift_duration_hour_2, int32_t *shift_duration_min_2,
    int32_t *shift_duration_hour_3, int32_t *shift_duration_min_3,
    int32_t *sample_times_1,
    int32_t *sample_times_2,
    int32_t *sample_times_3,
    int32_t *motor_cw_seconds_1,
    int32_t *motor_ccw_seconds_1,
    char *unit_motor_cw_seconds_1,
    char *unit_motor_ccw_seconds_1,
    int32_t *motor_stop_seconds_1,
    char *unit_motor_stop_seconds_1
)
{
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        // perror("无法打开文件");
        return;
    }

    fseek(fp, 0, SEEK_END);
    long length = ftell(fp);
    rewind(fp);

    char *data = (char *)malloc(length + 1);
    if (!data) {
        perror("内存分配失败");
        fclose(fp);
        return;
    }

    fread(data, 1, length, fp);
    data[length] = '\0';
    fclose(fp);

    cJSON *root = cJSON_Parse(data);
    free(data);
    if (!root) {
        fprintf(stderr, "JSON解析失败\n");
        return;
    }

    cJSON *last_data = cJSON_GetObjectItem(root, "last_data");
    if (!last_data) {
        fprintf(stderr, "找不到last_data对象\n");
        cJSON_Delete(root);
        return;
    }

    cJSON *item;

    // ================== 输入开始时间 (基准) ==================
    item = cJSON_GetObjectItem(last_data, "input_start_time_hour");
    if(input_start_time_hour) *input_start_time_hour = cJSON_IsNumber(item) ? item->valueint : 2; // 默认 2点
    
    item = cJSON_GetObjectItem(last_data, "input_start_time_min");
    if(input_start_time_min) *input_start_time_min = cJSON_IsNumber(item) ? item->valueint : 1; // 默认 1分

    // ================== 班次 1 时长 ==================
    item = cJSON_GetObjectItem(last_data, "shift_duration_hour_1");
    if(shift_duration_hour_1) *shift_duration_hour_1 = cJSON_IsNumber(item) ? item->valueint : 9; // 默认 9小时
    
    item = cJSON_GetObjectItem(last_data, "shift_duration_min_1");
    if(shift_duration_min_1) *shift_duration_min_1 = cJSON_IsNumber(item) ? item->valueint : 0; // 默认 0分

    // ================== 班次 2 时长 ==================
    item = cJSON_GetObjectItem(last_data, "shift_duration_hour_2");
    if(shift_duration_hour_2) *shift_duration_hour_2 = cJSON_IsNumber(item) ? item->valueint : 9; // 默认 9小时
    
    item = cJSON_GetObjectItem(last_data, "shift_duration_min_2");
    if(shift_duration_min_2) *shift_duration_min_2 = cJSON_IsNumber(item) ? item->valueint : 1; // 默认 1分

    // ================== 班次 3 时长 ==================
    item = cJSON_GetObjectItem(last_data, "shift_duration_hour_3");
    if(shift_duration_hour_3) *shift_duration_hour_3 = cJSON_IsNumber(item) ? item->valueint : 17; // 默认 17小时
    
    item = cJSON_GetObjectItem(last_data, "shift_duration_min_3");
    if(shift_duration_min_3) *shift_duration_min_3 = cJSON_IsNumber(item) ? item->valueint : 0; // 默认 0分


    // ================== 其他参数 (取样次数、电机设置) ==================
    item = cJSON_GetObjectItem(last_data, "sample_times_1");
    if(sample_times_1) *sample_times_1 = cJSON_IsNumber(item) ? item->valueint : 20; // 默认 20

    item = cJSON_GetObjectItem(last_data, "sample_times_2");
    if(sample_times_2) *sample_times_2 = cJSON_IsNumber(item) ? item->valueint : 20;

    item = cJSON_GetObjectItem(last_data, "sample_times_3");
    if(sample_times_3) *sample_times_3 = cJSON_IsNumber(item) ? item->valueint : 20;

    item = cJSON_GetObjectItem(last_data, "motor_cw_seconds_1");
    if(motor_cw_seconds_1) *motor_cw_seconds_1 = cJSON_IsNumber(item) ? item->valueint : 7; // 默认 7

    item = cJSON_GetObjectItem(last_data, "motor_ccw_seconds_1");
    if(motor_ccw_seconds_1) *motor_ccw_seconds_1 = cJSON_IsNumber(item) ? item->valueint : 3; // 默认 3
    
    item = cJSON_GetObjectItem(last_data, "motor_stop_seconds_1");
    if(motor_stop_seconds_1) *motor_stop_seconds_1 = cJSON_IsNumber(item) ? item->valueint : 10; // 默认 10

    item = cJSON_GetObjectItem(last_data, "unit_motor_cw_seconds_1");
    if(unit_motor_cw_seconds_1) strcpy(unit_motor_cw_seconds_1, cJSON_IsString(item) ? item->valuestring : "m");

    item = cJSON_GetObjectItem(last_data, "unit_motor_ccw_seconds_1");
    if(unit_motor_ccw_seconds_1) strcpy(unit_motor_ccw_seconds_1, cJSON_IsString(item) ? item->valuestring : "m");
    
    item = cJSON_GetObjectItem(last_data, "unit_motor_stop_seconds_1");
    if(unit_motor_stop_seconds_1) strcpy(unit_motor_stop_seconds_1, cJSON_IsString(item) ? item->valuestring : "s");

    cJSON_Delete(root);
}

void save_sample_data(
    int32_t unit_bucket_number_selection,
    int32_t auto_start_hour, int32_t auto_start_min,
    int32_t auto_shift_duration_hour,  int32_t auto_shift_duration_min,
    int32_t auto_sample_time,
    int32_t motor_cw_seconds_2,
    int32_t motor_ccw_seconds_2,
    const char *unit_motor_cw_seconds_2,
    const char *unit_motor_ccw_seconds_2,
    int32_t motor_stop_seconds_2,
    const char *unit_motor_stop_seconds_2
) 
{
    FILE *fp = fopen(filepath, "r");
    char *file_content = NULL;
    long filesize = 0;
    cJSON *root = NULL;

    if (fp) {
        fseek(fp, 0, SEEK_END);
        filesize = ftell(fp);
        fseek(fp, 0, SEEK_SET);

        if (filesize > 0) {
            file_content = (char *)malloc(filesize + 1);
            if (file_content) {
                fread(file_content, 1, filesize, fp);
                file_content[filesize] = '\0';
            }
        }
        fclose(fp);

        if (file_content) {
            root = cJSON_Parse(file_content);
            free(file_content);
        }
    }

    if (!root) {
        root = cJSON_CreateObject();
    }

    cJSON *last_data = cJSON_GetObjectItem(root, "last_data");
    if (!last_data) {
        last_data = cJSON_CreateObject();
        cJSON_AddItemToObject(root, "last_data", last_data);
    }
    
    // unit_bucket_number_selection
    if (cJSON_GetObjectItem(last_data, "unit_bucket_number_selection"))
        cJSON_ReplaceItemInObject(last_data, "unit_bucket_number_selection", cJSON_CreateNumber(unit_bucket_number_selection));
    else
        cJSON_AddNumberToObject(last_data, "unit_bucket_number_selection", unit_bucket_number_selection);

    // --- 保存开始时间 ---
    if (cJSON_GetObjectItem(last_data, "auto_start_hour"))
        cJSON_ReplaceItemInObject(last_data, "auto_start_hour", cJSON_CreateNumber(auto_start_hour));
    else
        cJSON_AddNumberToObject(last_data, "auto_start_hour", auto_start_hour);

    if (cJSON_GetObjectItem(last_data, "auto_start_min"))
        cJSON_ReplaceItemInObject(last_data, "auto_start_min", cJSON_CreateNumber(auto_start_min));
    else
        cJSON_AddNumberToObject(last_data, "auto_start_min", auto_start_min);

    // --- 保存取样时长 (auto_shift_duration) ---
    if (cJSON_GetObjectItem(last_data, "auto_shift_duration_hour"))
        cJSON_ReplaceItemInObject(last_data, "auto_shift_duration_hour", cJSON_CreateNumber(auto_shift_duration_hour));
    else
        cJSON_AddNumberToObject(last_data, "auto_shift_duration_hour", auto_shift_duration_hour);

    if (cJSON_GetObjectItem(last_data, "auto_shift_duration_min"))
        cJSON_ReplaceItemInObject(last_data, "auto_shift_duration_min", cJSON_CreateNumber(auto_shift_duration_min));
    else
        cJSON_AddNumberToObject(last_data, "auto_shift_duration_min", auto_shift_duration_min);


    // auto_sample_time
    if (cJSON_GetObjectItem(last_data, "auto_sample_time"))
        cJSON_ReplaceItemInObject(last_data, "auto_sample_time", cJSON_CreateNumber(auto_sample_time));
    else
        cJSON_AddNumberToObject(last_data, "auto_sample_time", auto_sample_time);

    // motor_cw_seconds_2
    if (cJSON_GetObjectItem(last_data, "motor_cw_seconds_2"))
        cJSON_ReplaceItemInObject(last_data, "motor_cw_seconds_2", cJSON_CreateNumber(motor_cw_seconds_2));
    else
        cJSON_AddNumberToObject(last_data, "motor_cw_seconds_2", motor_cw_seconds_2);

    // motor_ccw_seconds_2
    if (cJSON_GetObjectItem(last_data, "motor_ccw_seconds_2"))
        cJSON_ReplaceItemInObject(last_data, "motor_ccw_seconds_2", cJSON_CreateNumber(motor_ccw_seconds_2));
    else
        cJSON_AddNumberToObject(last_data, "motor_ccw_seconds_2", motor_ccw_seconds_2);

    // unit_motor_cw_seconds_2
    if (cJSON_GetObjectItem(last_data, "unit_motor_cw_seconds_2"))
        cJSON_ReplaceItemInObject(last_data, "unit_motor_cw_seconds_2", cJSON_CreateString(unit_motor_cw_seconds_2));
    else
        cJSON_AddStringToObject(last_data, "unit_motor_cw_seconds_2", unit_motor_cw_seconds_2);

    // unit_motor_ccw_seconds_2
    if (cJSON_GetObjectItem(last_data, "unit_motor_ccw_seconds_2"))
        cJSON_ReplaceItemInObject(last_data, "unit_motor_ccw_seconds_2", cJSON_CreateString(unit_motor_ccw_seconds_2));
    else
        cJSON_AddStringToObject(last_data, "unit_motor_ccw_seconds_2", unit_motor_ccw_seconds_2);

    // motor_stop_seconds_2
    if (cJSON_GetObjectItem(last_data, "motor_stop_seconds_2"))
        cJSON_ReplaceItemInObject(last_data, "motor_stop_seconds_2", cJSON_CreateNumber(motor_stop_seconds_2));
    else
        cJSON_AddNumberToObject(last_data, "motor_stop_seconds_2", motor_stop_seconds_2);

    // unit_motor_stop_seconds_2
    if (cJSON_GetObjectItem(last_data, "unit_motor_stop_seconds_2"))
        cJSON_ReplaceItemInObject(last_data, "unit_motor_stop_seconds_2", cJSON_CreateString(unit_motor_stop_seconds_2));
    else
        cJSON_AddStringToObject(last_data, "unit_motor_stop_seconds_2", unit_motor_stop_seconds_2);

    // 写入文件
    char *json_str = cJSON_Print(root);
    fp = fopen(filepath, "w");
    if (fp) {
        fputs(json_str, fp);
        fclose(fp);
    } else {
        perror("无法写入文件");
    }

    if (json_str) free(json_str);
    cJSON_Delete(root);
}

void load_sample_data(
    int32_t *unit_bucket_number_selection,
    int32_t *auto_start_hour, int32_t *auto_start_min,
    int32_t *auto_shift_duration_hour,  int32_t *auto_shift_duration_min,
    int32_t *auto_sample_time,
    int32_t *motor_cw_seconds_2,
    int32_t *motor_ccw_seconds_2,
    char *unit_motor_cw_seconds_2,
    char *unit_motor_ccw_seconds_2,
    int32_t *motor_stop_seconds_2,
    char *unit_motor_stop_seconds_2
)
{
    FILE *fp = fopen(filepath, "r");
    if (!fp) return;

    fseek(fp, 0, SEEK_END);
    long length = ftell(fp);
    rewind(fp);

    if (length <= 0) { fclose(fp); return; }

    char *data = (char *)malloc(length + 1);
    if (!data) {
        perror("内存分配失败");
        fclose(fp);
        return;
    }

    fread(data, 1, length, fp);
    data[length] = '\0';
    fclose(fp);

    cJSON *root = cJSON_Parse(data);
    free(data);
    
    if (!root) return;

    cJSON *last_data = cJSON_GetObjectItem(root, "last_data");
    if (!last_data) {
        cJSON_Delete(root);
        return;
    }

    cJSON *item;

    item = cJSON_GetObjectItem(last_data, "unit_bucket_number_selection");
    if (unit_bucket_number_selection) *unit_bucket_number_selection = cJSON_IsNumber(item) ? item->valueint : 1;

    // --- 读取开始时间 (兼容旧版本逻辑) ---
    item = cJSON_GetObjectItem(last_data, "auto_start_hour");
    if (item) {
        if (auto_start_hour) *auto_start_hour = item->valueint;
        
        item = cJSON_GetObjectItem(last_data, "auto_start_min");
        if (auto_start_min) *auto_start_min = cJSON_IsNumber(item) ? item->valueint : 8; // 默认 8分
    } else {
        // 尝试读旧版 auto_start_time
        item = cJSON_GetObjectItem(last_data, "auto_start_time");
        if (item) {
            if (auto_start_hour) *auto_start_hour = item->valueint;
            if (auto_start_min)  *auto_start_min = 8;
        } else {
            if (auto_start_hour) *auto_start_hour = 0; // 默认 0点
            if (auto_start_min)  *auto_start_min = 8;  // 默认 8分
        }
    }

    // --- 读取取样时长 (auto_shift_duration) ---
    item = cJSON_GetObjectItem(last_data, "auto_shift_duration_hour");
    if (item) {
        if (auto_shift_duration_hour) *auto_shift_duration_hour = item->valueint;
        
        item = cJSON_GetObjectItem(last_data, "auto_shift_duration_min");
        if (auto_shift_duration_min) *auto_shift_duration_min = cJSON_IsNumber(item) ? item->valueint : 45; // 默认 45分
    } else {
        // 如果读不到新的 duration，给个默认值
        if (auto_shift_duration_hour) *auto_shift_duration_hour = 1; // 默认 1小时
        if (auto_shift_duration_min)  *auto_shift_duration_min = 45; // 默认 45分
    }


    item = cJSON_GetObjectItem(last_data, "auto_sample_time");
    if (auto_sample_time) *auto_sample_time = cJSON_IsNumber(item) ? item->valueint : 5; // 默认 5次

    item = cJSON_GetObjectItem(last_data, "motor_cw_seconds_2");
    if (motor_cw_seconds_2) *motor_cw_seconds_2 = cJSON_IsNumber(item) ? item->valueint : 1; // 默认 1

    item = cJSON_GetObjectItem(last_data, "motor_ccw_seconds_2");
    if (motor_ccw_seconds_2) *motor_ccw_seconds_2 = cJSON_IsNumber(item) ? item->valueint : 1; // 默认 1

    item = cJSON_GetObjectItem(last_data, "unit_motor_cw_seconds_2");
    if (unit_motor_cw_seconds_2) {
        if (cJSON_IsString(item) && (item->valuestring != NULL)) strcpy(unit_motor_cw_seconds_2, item->valuestring);
        else strcpy(unit_motor_cw_seconds_2, "m");
    }

    item = cJSON_GetObjectItem(last_data, "unit_motor_ccw_seconds_2");
    if (unit_motor_ccw_seconds_2) {
        if (cJSON_IsString(item) && (item->valuestring != NULL)) strcpy(unit_motor_ccw_seconds_2, item->valuestring);
        else strcpy(unit_motor_ccw_seconds_2, "m");
    }

    item = cJSON_GetObjectItem(last_data, "motor_stop_seconds_2");
    if (motor_stop_seconds_2) *motor_stop_seconds_2 = cJSON_IsNumber(item) ? item->valueint : 10;

    item = cJSON_GetObjectItem(last_data, "unit_motor_stop_seconds_2");
    if (unit_motor_stop_seconds_2) {
        if (cJSON_IsString(item) && (item->valuestring != NULL)) strcpy(unit_motor_stop_seconds_2, item->valuestring);
        else strcpy(unit_motor_stop_seconds_2, "s");
    }

    cJSON_Delete(root);
}

void save_communicate_data(const char *address, const char *gateway, const char *dns, const char *phonenum, int32_t warning_tem)
{
    FILE *fp = fopen(filepath, "r");
    cJSON *root = NULL;

    if (fp) {
        fseek(fp, 0, SEEK_END);
        long length = ftell(fp);
        rewind(fp);

        char *data = (char *)malloc(length + 1);
        if (data) {
            fread(data, 1, length, fp);
            data[length] = '\0';
            root = cJSON_Parse(data);
            free(data);
        }
        fclose(fp);
    }

    if (!root) {
        root = cJSON_CreateObject();
    }

    cJSON *last_data = cJSON_GetObjectItem(root, "last_data");
    if (!last_data) {
        last_data = cJSON_CreateObject();
        cJSON_AddItemToObject(root, "last_data", last_data);
    }

    // 添加或更新字段
    cJSON_ReplaceItemInObject(last_data, "address", cJSON_CreateString(address));
    cJSON_ReplaceItemInObject(last_data, "gateway", cJSON_CreateString(gateway));
    cJSON_ReplaceItemInObject(last_data, "dns", cJSON_CreateString(dns));
    cJSON_ReplaceItemInObject(last_data, "phonenum", cJSON_CreateString(phonenum));
    cJSON_ReplaceItemInObject(last_data, "warning_tem", cJSON_CreateNumber(warning_tem));

    // 写回 JSON 文件
    char *json_str = cJSON_Print(root);
    fp = fopen(filepath, "w");
    if (fp) {
        fputs(json_str, fp);
        fclose(fp);
    } else {
        perror("无法写入文件");
    }

    free(json_str);
    cJSON_Delete(root);
}

void load_communicate_data(char *address, char *gateway, char *dns, char *phonenum, int32_t *warning_tem, size_t max_len)
{
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        perror("无法打开文件");
        return;
    }

    fseek(fp, 0, SEEK_END);
    long length = ftell(fp);
    rewind(fp);

    char *data = (char *)malloc(length + 1);
    if (!data) {
        perror("内存分配失败");
        fclose(fp);
        return;
    }

    fread(data, 1, length, fp);
    data[length] = '\0';
    fclose(fp);

    cJSON *root = cJSON_Parse(data);
    free(data);
    if (!root) {
        fprintf(stderr, "JSON 解析失败\n");
        return;
    }

    cJSON *last_data = cJSON_GetObjectItem(root, "last_data");
    if (!last_data) {
        fprintf(stderr, "找不到 last_data 对象\n");
        cJSON_Delete(root);
        return;
    }

    cJSON *addr_item = cJSON_GetObjectItem(last_data, "address");
    cJSON *gate_item = cJSON_GetObjectItem(last_data, "gateway");
    cJSON *dns_item  = cJSON_GetObjectItem(last_data, "dns");
    cJSON *phone_item = cJSON_GetObjectItem(last_data, "phonenum");
    cJSON *warn_item = cJSON_GetObjectItem(last_data, "warning_tem");

    if (addr_item && cJSON_IsString(addr_item)) {
        strncpy(address, addr_item->valuestring, max_len - 1);
        address[max_len - 1] = '\0';
    }

    if (gate_item && cJSON_IsString(gate_item)) {
        strncpy(gateway, gate_item->valuestring, max_len - 1);
        gateway[max_len - 1] = '\0';
    }

    if (dns_item && cJSON_IsString(dns_item)) {
        strncpy(dns, dns_item->valuestring, max_len - 1);
        dns[max_len - 1] = '\0';
    }

    if (phone_item && cJSON_IsString(phone_item)) {
        strncpy(phonenum, phone_item->valuestring, max_len - 1);
        phonenum[max_len - 1] = '\0';
    }

    if (warn_item && cJSON_IsNumber(warn_item)) {
        *warning_tem = warn_item->valueint;
    }

    cJSON_Delete(root);
}

void save_last_time() 
{
    // 获取当前时间并格式化为字符串
    time_t rawtime;
    struct tm *timeinfo;
    char last_time_str[20];
    
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    strftime(last_time_str, sizeof(last_time_str), "%Y.%m.%d %H:%M", timeinfo);

    FILE *fp = fopen(filepath, "r");
    cJSON *root = NULL;

    if (fp) {
        fseek(fp, 0, SEEK_END);
        long length = ftell(fp);
        rewind(fp);

        char *data = (char *)malloc(length + 1);
        if (data) {
            fread(data, 1, length, fp);
            data[length] = '\0';
            root = cJSON_Parse(data);
            free(data);
        }
        fclose(fp);
    }

    if (!root) {
        root = cJSON_CreateObject();
    }

    // 更新 last_time
    cJSON_ReplaceItemInObject(root, "last_time", cJSON_CreateString(last_time_str));

    char *json_str = cJSON_Print(root);
    fp = fopen(filepath, "w");
    if (fp && json_str) {
        fputs(json_str, fp);
        fclose(fp);
    } else {
        perror("无法写入文件");
    }

    free(json_str);
    cJSON_Delete(root);
}

void load_last_time(char *last_time_str, size_t max_len) 
{
    if (!last_time_str || max_len <= 0) return;

    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        perror("无法打开文件");
        return;
    }

    fseek(fp, 0, SEEK_END);
    long length = ftell(fp);
    rewind(fp);

    char *data = (char *)malloc(length + 1);
    if (!data) {
        perror("内存分配失败");
        fclose(fp);
        return;
    }

    fread(data, 1, length, fp);
    data[length] = '\0';
    fclose(fp);

    cJSON *root = cJSON_Parse(data);
    free(data);
    if (!root) {
        fprintf(stderr, "JSON解析失败\n");
        return;
    }

    cJSON *last_time_item = cJSON_GetObjectItem(root, "last_time");
    if (cJSON_IsString(last_time_item) && last_time_item->valuestring) {
        strncpy(last_time_str, last_time_item->valuestring, max_len - 1);
        last_time_str[max_len - 1] = '\0';  // 确保字符串以 '\0' 结尾
    } else {
        fprintf(stderr, "last_time 字段不存在或不是字符串\n");
    }

    cJSON_Delete(root);
}

// 保存日志到文件
void save_logs_to_file(const char *msg)
{
    FILE *fp = fopen(LOG_FILE_PATH, "r");
    if (!fp) {
        // 如果文件不存在，直接新建写
        fp = fopen(LOG_FILE_PATH, "w");
        if (fp) {
            fprintf(fp, "%s\n", msg);
            fclose(fp);
        }
        return;
    }

    // 读取现有所有行
    char **lines = malloc(sizeof(char *) * MAX_LOG_COUNT);
    int count = 0;
    char buffer[512];
    while (fgets(buffer, sizeof(buffer), fp)) {
        buffer[strcspn(buffer, "\r\n")] = 0;  // 去除换行
        lines[count] = strdup(buffer);
        count++;
        if (count >= MAX_LOG_COUNT) break;  // 不会读多于100行
    }
    fclose(fp);

    // 如果已达到最大，则去掉最旧的一条
    if (count >= MAX_LOG_COUNT) {
        free(lines[0]);
        for (int i = 1; i < count; i++) {
            lines[i - 1] = lines[i];
        }
        count--;
    }

    // 把新的一条加到末尾
    lines[count] = strdup(msg);
    count++;

    // 重新写回文件
    fp = fopen(LOG_FILE_PATH, "w");
    if (fp) {
        for (int i = 0; i < count; i++) {
            fprintf(fp, "%s\n", lines[i]);
            free(lines[i]);
        }
        fclose(fp);
    }

    free(lines);
}

// 从文件加载日志
void load_logs_from_file(void (*add_fn)(const char *msg))
{
    printf("正在加载日志...\n");
    FILE *fp = fopen(LOG_FILE_PATH, "r");
    if (!fp) {
        printf("无法打开日志文件\n");
        return;
    }

    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
        }
        printf("恢复日志: %s\n", line);
        add_fn(line);
    }

    fclose(fp);
}

