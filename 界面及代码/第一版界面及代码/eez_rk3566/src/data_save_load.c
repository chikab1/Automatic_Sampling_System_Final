#include "data_save_load.h"
#include "main.h"
#include <cjson/cJSON.h>

extern objects_t objects;

// int temp_data[TEMP_POINTS] = {0};            // 定义全局数组
// lv_chart_series_t *temp_series = NULL;
// lv_obj_t *label_info = NULL;

void add_log_to_container_1(const char *message) 
{
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char time_buf[32];
    strftime(time_buf, sizeof(time_buf), "[%Y.%m.%d %H:%M] ", tm_info);

    char full_msg[256];
    snprintf(full_msg, sizeof(full_msg), "%s%s", time_buf, message);

    // 创建新的 label
    lv_obj_t *label = lv_label_create(objects.sampling_frequency_container);
    lv_label_set_text(label, full_msg);
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(label, lv_obj_get_width(objects.sampling_frequency_container));
    lv_obj_set_style_text_font(label, &ui_font_24, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_margin_bottom(label, 5, LV_PART_MAIN | LV_STATE_DEFAULT);

    // ⚠️ 将 label 移动到最前面（顶部）
    lv_obj_move_to_index(label, 0);

    // 限制最大日志数为 100（删除最后一个，即最旧的）
    uint32_t count = lv_obj_get_child_cnt(objects.sampling_frequency_container);
    if (count > 100) {
        lv_obj_t *last = lv_obj_get_child(objects.sampling_frequency_container, count - 1);
        lv_obj_del(last);
    }

    // 滚动到顶部显示最新日志
    lv_obj_scroll_to_y(objects.sampling_frequency_container, 0, LV_ANIM_OFF);
}

void save_shift_data(
    int32_t start_time_1,
    int32_t start_time_2,
    int32_t start_time_3,
    int32_t stop_time_1,
    int32_t stop_time_2,
    int32_t stop_time_3,
    int32_t sample_times_1,
    int32_t sample_times_2,
    int32_t sample_times_3,
    int32_t motor_cw_seconds_1,
    int32_t motor_ccw_seconds_1,
    int32_t motor_stop_seconds_1,
    const char *unit_motor_cw_seconds_1,
    const char *unit_motor_ccw_seconds_1,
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

        file_content = (char *)malloc(filesize + 1);
        if (file_content) {
            fread(file_content, 1, filesize, fp);
            file_content[filesize] = '\0';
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

    cJSON_ReplaceItemInObject(last_data, "start_time_1", cJSON_CreateNumber(start_time_1));
    cJSON_ReplaceItemInObject(last_data, "start_time_2", cJSON_CreateNumber(start_time_2));
    cJSON_ReplaceItemInObject(last_data, "start_time_3", cJSON_CreateNumber(start_time_3));

    cJSON_ReplaceItemInObject(last_data, "stop_time_1", cJSON_CreateNumber(stop_time_1));
    cJSON_ReplaceItemInObject(last_data, "stop_time_2", cJSON_CreateNumber(stop_time_2));
    cJSON_ReplaceItemInObject(last_data, "stop_time_3", cJSON_CreateNumber(stop_time_3));

    cJSON_ReplaceItemInObject(last_data, "sample_times_1", cJSON_CreateNumber(sample_times_1));
    cJSON_ReplaceItemInObject(last_data, "sample_times_2", cJSON_CreateNumber(sample_times_2));
    cJSON_ReplaceItemInObject(last_data, "sample_times_3", cJSON_CreateNumber(sample_times_3));

    cJSON_ReplaceItemInObject(last_data, "motor_cw_seconds_1", cJSON_CreateNumber(motor_cw_seconds_1));
    cJSON_ReplaceItemInObject(last_data, "motor_ccw_seconds_1", cJSON_CreateNumber(motor_ccw_seconds_1));
    cJSON_ReplaceItemInObject(last_data, "motor_stop_seconds_1", cJSON_CreateNumber(motor_stop_seconds_1));

    cJSON_ReplaceItemInObject(last_data, "unit_motor_cw_seconds_1", cJSON_CreateString(unit_motor_cw_seconds_1));
    cJSON_ReplaceItemInObject(last_data, "unit_motor_ccw_seconds_1", cJSON_CreateString(unit_motor_ccw_seconds_1));
    cJSON_ReplaceItemInObject(last_data, "unit_motor_stop_seconds_1", cJSON_CreateString(unit_motor_stop_seconds_1));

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

void load_shift_data(
    int32_t *start_time_1,
    int32_t *start_time_2,
    int32_t *start_time_3,
    int32_t *stop_time_1,
    int32_t *stop_time_2,
    int32_t *stop_time_3,
    int32_t *sample_times_1,
    int32_t *sample_times_2,
    int32_t *sample_times_3,
    int32_t *motor_cw_seconds_1,
    int32_t *motor_ccw_seconds_1,
    int32_t *motor_stop_seconds_1,
    char *unit_motor_cw_seconds_1,
    char *unit_motor_ccw_seconds_1,
    char *unit_motor_stop_seconds_1
)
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

    item = cJSON_GetObjectItem(last_data, "start_time_1");
    *start_time_1 = cJSON_IsNumber(item) ? item->valueint : 0;

    item = cJSON_GetObjectItem(last_data, "start_time_2");
    *start_time_2 = cJSON_IsNumber(item) ? item->valueint : 0;

    item = cJSON_GetObjectItem(last_data, "start_time_3");
    *start_time_3 = cJSON_IsNumber(item) ? item->valueint : 0;

    item = cJSON_GetObjectItem(last_data, "stop_time_1");
    *stop_time_1 = cJSON_IsNumber(item) ? item->valueint : 0;

    item = cJSON_GetObjectItem(last_data, "stop_time_2");
    *stop_time_2 = cJSON_IsNumber(item) ? item->valueint : 0;

    item = cJSON_GetObjectItem(last_data, "stop_time_3");
    *stop_time_3 = cJSON_IsNumber(item) ? item->valueint : 0;

    item = cJSON_GetObjectItem(last_data, "sample_times_1");
    *sample_times_1 = cJSON_IsNumber(item) ? item->valueint : 0;

    item = cJSON_GetObjectItem(last_data, "sample_times_2");
    *sample_times_2 = cJSON_IsNumber(item) ? item->valueint : 0;

    item = cJSON_GetObjectItem(last_data, "sample_times_3");
    *sample_times_3 = cJSON_IsNumber(item) ? item->valueint : 0;

    item = cJSON_GetObjectItem(last_data, "motor_cw_seconds_1");
    *motor_cw_seconds_1 = cJSON_IsNumber(item) ? item->valueint : 0;

    item = cJSON_GetObjectItem(last_data, "motor_ccw_seconds_1");
    *motor_ccw_seconds_1 = cJSON_IsNumber(item) ? item->valueint : 0;

    item = cJSON_GetObjectItem(last_data, "motor_stop_seconds_1");
    *motor_stop_seconds_1 = cJSON_IsNumber(item) ? item->valueint : 0;

    item = cJSON_GetObjectItem(last_data, "unit_motor_cw_seconds_1");
    strcpy(unit_motor_cw_seconds_1, cJSON_IsString(item) ? item->valuestring : "s");

    item = cJSON_GetObjectItem(last_data, "unit_motor_ccw_seconds_1");
    strcpy(unit_motor_ccw_seconds_1, cJSON_IsString(item) ? item->valuestring : "s");

    item = cJSON_GetObjectItem(last_data, "unit_motor_stop_seconds_1");
    strcpy(unit_motor_stop_seconds_1, cJSON_IsString(item) ? item->valuestring : "s");

    cJSON_Delete(root);
}



void save_sample_data(
    int32_t motor_stop_seconds,
    int32_t motor_cw_seconds,
    int32_t motor_ccw_seconds,
    const char *unit_motor_cw_seconds,
    const char *unit_motor_ccw_seconds,
    const char *unit_motor_stop_seconds
) 
{
    FILE *fp = fopen(filepath, "r");
    cJSON *root = NULL;
    if (fp) {
        fseek(fp, 0, SEEK_END);
        long length = ftell(fp);
        rewind(fp);

        char *data = (char *)malloc(length + 1);
        fread(data, 1, length, fp);
        data[length] = '\0';
        fclose(fp);

        root = cJSON_Parse(data);
        free(data);
    }

    if (!root) {
        root = cJSON_CreateObject();
    }

    cJSON *last_data = cJSON_GetObjectItem(root, "last_data");
    if (!last_data) {
        last_data = cJSON_CreateObject();
        cJSON_AddItemToObject(root, "last_data", last_data);
    }

    // 保存 motor 相关数据
    cJSON_ReplaceItemInObject(last_data, "motor_cw_seconds", cJSON_CreateNumber(motor_cw_seconds));
    cJSON_ReplaceItemInObject(last_data, "motor_ccw_seconds", cJSON_CreateNumber(motor_ccw_seconds));
    cJSON_ReplaceItemInObject(last_data, "motor_stop_seconds", cJSON_CreateNumber(motor_stop_seconds));

    // 保存单位相关数据
    cJSON_ReplaceItemInObject(last_data, "unit_motor_cw_seconds", cJSON_CreateString(unit_motor_cw_seconds));
    cJSON_ReplaceItemInObject(last_data, "unit_motor_ccw_seconds", cJSON_CreateString(unit_motor_ccw_seconds));
    cJSON_ReplaceItemInObject(last_data, "unit_motor_stop_seconds", cJSON_CreateString(unit_motor_stop_seconds));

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

void load_sample_data(
    int32_t *motor_stop_seconds,
    int32_t *motor_cw_seconds,
    int32_t *motor_ccw_seconds,
    char *unit_motor_cw_seconds,
    char *unit_motor_ccw_seconds,
    char *unit_motor_stop_seconds
) 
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

    // 读取 motor 相关数据
    item = cJSON_GetObjectItem(last_data, "motor_stop_seconds");
    if (cJSON_IsNumber(item)) {
        *motor_stop_seconds = item->valueint;
    } else {
        *motor_stop_seconds = 0; // 或者设置默认值
    }

    item = cJSON_GetObjectItem(last_data, "motor_cw_seconds");
    if (cJSON_IsNumber(item)) {
        *motor_cw_seconds = item->valueint;
    } else {
        *motor_cw_seconds = 0;
    }

    item = cJSON_GetObjectItem(last_data, "motor_ccw_seconds");
    if (cJSON_IsNumber(item)) {
        *motor_ccw_seconds = item->valueint;
    } else {
        *motor_ccw_seconds = 0;
    }

    // 读取单位相关数据
    item = cJSON_GetObjectItem(last_data, "unit_motor_cw_seconds");
    if (cJSON_IsString(item)) {
        strcpy(unit_motor_cw_seconds, item->valuestring);
    } else {
        strcpy(unit_motor_cw_seconds, "s"); // 默认单位为秒
    }

    item = cJSON_GetObjectItem(last_data, "unit_motor_ccw_seconds");
    if (cJSON_IsString(item)) {
        strcpy(unit_motor_ccw_seconds, item->valuestring);
    } else {
        strcpy(unit_motor_ccw_seconds, "s"); // 默认单位为秒
    }

    item = cJSON_GetObjectItem(last_data, "unit_motor_stop_seconds");
    if (cJSON_IsString(item)) {
        strcpy(unit_motor_stop_seconds, item->valuestring);
    } else {
        strcpy(unit_motor_stop_seconds, "s"); // 默认单位为秒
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

void save_test_data(int32_t rotational_speed, int32_t rotational_radius) 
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

    // 更新 rotational_speed
    if (cJSON_HasObjectItem(last_data, "rotational_speed")) {
        cJSON_ReplaceItemInObject(last_data, "rotational_speed", cJSON_CreateNumber(rotational_speed));
    } else {
        cJSON_AddNumberToObject(last_data, "rotational_speed", rotational_speed);
    }

    // 更新 rotational_radius
    if (cJSON_HasObjectItem(last_data, "rotational_radius")) {
        cJSON_ReplaceItemInObject(last_data, "rotational_radius", cJSON_CreateNumber(rotational_radius));
    } else {
        cJSON_AddNumberToObject(last_data, "rotational_radius", rotational_radius);
    }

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

void load_test_data(int32_t *rotational_speed, int32_t *rotational_radius) 
{
    if (!rotational_speed || !rotational_radius) return;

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

    cJSON *last_data = cJSON_GetObjectItem(root, "last_data");
    if (!last_data) {
        fprintf(stderr, "未找到 last_data\n");
        cJSON_Delete(root);
        return;
    }

    cJSON *speed_item = cJSON_GetObjectItem(last_data, "rotational_speed");
    if (cJSON_IsNumber(speed_item)) {
        *rotational_speed = (int32_t)(speed_item->valuedouble);
    } else {
        fprintf(stderr, "rotational_speed 字段不存在或不是数字\n");
    }

    cJSON *radius_item = cJSON_GetObjectItem(last_data, "rotational_radius");
    if (cJSON_IsNumber(radius_item)) {
        *rotational_radius = (int32_t)(radius_item->valuedouble);
    } else {
        fprintf(stderr, "rotational_radius 字段不存在或不是数字\n");
    }

    cJSON_Delete(root);
}

void save_test_params(int32_t ccw_time, int32_t wait_time_1, int32_t cw_time, int32_t wait_time_2, int32_t sample_time)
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

    // 更新 5 个字段
    cJSON_ReplaceItemInObject(last_data, "test_ccw_time", cJSON_CreateNumber(ccw_time));
    cJSON_ReplaceItemInObject(last_data, "test_wait_time_1", cJSON_CreateNumber(wait_time_1));
    cJSON_ReplaceItemInObject(last_data, "test_cw_time", cJSON_CreateNumber(cw_time));
    cJSON_ReplaceItemInObject(last_data, "test_wait_time_2", cJSON_CreateNumber(wait_time_2));
    cJSON_ReplaceItemInObject(last_data, "test_sample_time", cJSON_CreateNumber(sample_time));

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

void load_test_params(
    int32_t *ccw_time, int32_t *wait_time_1, int32_t *cw_time,
    int32_t *wait_time_2, int32_t *sample_time)
{
    if (!ccw_time || !wait_time_1 || !cw_time || !wait_time_2 || !sample_time) {
        fprintf(stderr, "传入的指针无效\n");
        return;
    }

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

    cJSON *last_data = cJSON_GetObjectItem(root, "last_data");
    if (!last_data) {
        fprintf(stderr, "未找到 last_data\n");
        cJSON_Delete(root);
        return;
    }

    cJSON *item;

    item = cJSON_GetObjectItem(last_data, "test_ccw_time");
    *ccw_time = cJSON_IsNumber(item) ? (int32_t)item->valuedouble : 0;

    item = cJSON_GetObjectItem(last_data, "test_wait_time_1");
    *wait_time_1 = cJSON_IsNumber(item) ? (int32_t)item->valuedouble : 0;

    item = cJSON_GetObjectItem(last_data, "test_cw_time");
    *cw_time = cJSON_IsNumber(item) ? (int32_t)item->valuedouble : 0;

    item = cJSON_GetObjectItem(last_data, "test_wait_time_2");
    *wait_time_2 = cJSON_IsNumber(item) ? (int32_t)item->valuedouble : 0;

    item = cJSON_GetObjectItem(last_data, "test_sample_time");
    *sample_time = cJSON_IsNumber(item) ? (int32_t)item->valuedouble : 0;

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

