#include "vars.h"
#include "screens.h"
#include "lvgl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


int32_t sample_times_1;
int32_t sample_times_2;
int32_t sample_times_3;
int32_t tem;
char address[100] = { 0 };
char gateway[100] = { 0 };
char dns[100] = { 0 };
char phonenum[100] = { 0 };
int32_t warning_tem;

int32_t sample_motor_ccw_seconds_1;
int32_t sample_motor_cw_seconds_1;
char unit_motor_cw_seconds_1[100] = { 0 };
char unit_motor_stop_seconds_1[100] = { 0 };
char unit_motor_ccw_seconds_1[100] = { 0 };

char unit_motor_cw_seconds_2[100] = { 0 };
char unit_motor_stop_seconds_2[100] = { 0 };
char unit_motor_ccw_seconds_2[100] = { 0 };

int32_t get_var_tem() 
{
    return tem;
}

void set_var_tem(int32_t value) 
{
    tem = value;
}

const char *get_var_address() 
{
    return address;
}

void set_var_address(const char *value) 
{
    strncpy(address, value, sizeof(address) / sizeof(char));
    address[sizeof(address) / sizeof(char) - 1] = 0;
}

const char *get_var_dns() 
{
    return dns;
}

void set_var_dns(const char *value) 
{
    strncpy(dns, value, sizeof(dns) / sizeof(char));
    dns[sizeof(dns) / sizeof(char) - 1] = 0;
}

const char *get_var_gateway() 
{
    return gateway;
}

void set_var_gateway(const char *value) 
{
    strncpy(gateway, value, sizeof(gateway) / sizeof(char));
    gateway[sizeof(gateway) / sizeof(char) - 1] = 0;
}

const char *get_var_phonenum() {
    return phonenum;
}

void set_var_phonenum(const char *value) {
    strncpy(phonenum, value, sizeof(phonenum) / sizeof(char));
    phonenum[sizeof(phonenum) / sizeof(char) - 1] = 0;
}

int32_t get_var_warning_tem() {
    return warning_tem;
}

void set_var_warning_tem(int32_t value) {
    warning_tem = value;
}

int32_t get_var_sample_motor_ccw_seconds_1() {
    return sample_motor_ccw_seconds_1;
}

void set_var_sample_motor_ccw_seconds_1(int32_t value) {
    sample_motor_ccw_seconds_1 = value;
}

int32_t get_var_sample_motor_cw_seconds_1() {
    return sample_motor_cw_seconds_1;
}

void set_var_sample_motor_cw_seconds_1(int32_t value) {
    sample_motor_cw_seconds_1 = value;
}

const char *get_var_unit_motor_ccw_seconds_1() {
    lv_dropdown_get_selected_str(objects.unit_motor_ccw_seconds_1, unit_motor_ccw_seconds_1, sizeof(unit_motor_ccw_seconds_1));
    return unit_motor_ccw_seconds_1;
}

void set_var_unit_motor_ccw_seconds_1(const char *value) {
    int selected_index = -1;

    if (strcmp(value, "m") == 0) {
        selected_index = 0;  // 对应 "m"
    } else if (strcmp(value, "h") == 0) {
        selected_index = 1;  // 对应 "h"
    }

    // 如果找到了匹配的选项索引，就更新 dropdown 控件
    if (selected_index >= 0) {
        lv_dropdown_set_selected(objects.unit_motor_ccw_seconds_1, selected_index);
    } else {
        printf("无效的值: %s\n", value);  // 如果 value 不是 "s", "m", 或 "h"
    }
}

const char *get_var_unit_motor_ccw_seconds_2() {
    lv_dropdown_get_selected_str(objects.unit_motor_ccw_seconds_2, unit_motor_ccw_seconds_2, sizeof(unit_motor_ccw_seconds_2));
    return unit_motor_ccw_seconds_2;
}

void set_var_unit_motor_ccw_seconds_2(const char *value) {
    int selected_index = -1;

    if (strcmp(value, "m") == 0) {
        selected_index = 0;  // 对应 "m"
    } else if (strcmp(value, "h") == 0) {
        selected_index = 1;  // 对应 "h"
    }

    // 如果找到了匹配的选项索引，就更新 dropdown 控件
    if (selected_index >= 0) {
        lv_dropdown_set_selected(objects.unit_motor_ccw_seconds_2, selected_index);
    } else {
        printf("无效的值: %s\n", value);  // 如果 value 不是 "s", "m", 或 "h"
    }
}

const char *get_var_unit_motor_stop_seconds_1() {
    lv_dropdown_get_selected_str(objects.unit_motor_stop_seconds_1, unit_motor_stop_seconds_1, sizeof(unit_motor_stop_seconds_1));
    return unit_motor_stop_seconds_1;
}

void set_var_unit_motor_stop_seconds_1(const char *value) {
    int selected_index = -1;

    if (strcmp(value, "s") == 0) {
        selected_index = 0;  // 对应 "s"
    } else if (strcmp(value, "m") == 0) {
        selected_index = 1;  // 对应 "m"
    }

    // 如果找到了匹配的选项索引，就更新 dropdown 控件
    if (selected_index >= 0) {
        lv_dropdown_set_selected(objects.unit_motor_stop_seconds_1, selected_index);
    } else {
        printf("无效的值: %s\n", value);  // 如果 value 不是 "s", "m", 或 "h"
    }
}

const char *get_var_unit_motor_stop_seconds_2() {
    lv_dropdown_get_selected_str(objects.unit_motor_stop_seconds_2, unit_motor_stop_seconds_2, sizeof(unit_motor_stop_seconds_2));
    return unit_motor_stop_seconds_2;
}

void set_var_unit_motor_stop_seconds_2(const char *value) {
    int selected_index = -1;

    if (strcmp(value, "s") == 0) {
        selected_index = 0;  // 对应 "s"
    } else if (strcmp(value, "m") == 0) {
        selected_index = 1;  // 对应 "m"
    }

    // 如果找到了匹配的选项索引，就更新 dropdown 控件
    if (selected_index >= 0) {
        lv_dropdown_set_selected(objects.unit_motor_stop_seconds_2, selected_index);
    } else {
        printf("无效的值: %s\n", value);  // 如果 value 不是 "s", "m", 或 "h"
    }
}

const char *get_var_unit_motor_cw_seconds_1() {
    lv_dropdown_get_selected_str(objects.unit_motor_cw_seconds_1, unit_motor_cw_seconds_1, sizeof(unit_motor_cw_seconds_1));
    return unit_motor_cw_seconds_1;
}

void set_var_unit_motor_cw_seconds_1(const char *value) {
    int selected_index = -1;

    if (strcmp(value, "m") == 0) {
        selected_index = 0;  // 对应 "m"
    } else if (strcmp(value, "h") == 0) {
        selected_index = 1;  // 对应 "h"
    }

    // 如果找到了匹配的选项索引，就更新 dropdown 控件
    if (selected_index >= 0) {
        lv_dropdown_set_selected(objects.unit_motor_cw_seconds_1, selected_index);
    } else {
        printf("无效的值: %s\n", value);  // 如果 value 不是 "s", "m", 或 "h"
    }
}

const char *get_var_unit_motor_cw_seconds_2() {
    lv_dropdown_get_selected_str(objects.unit_motor_cw_seconds_2, unit_motor_cw_seconds_2, sizeof(unit_motor_cw_seconds_2));
    return unit_motor_cw_seconds_2;
}

void set_var_unit_motor_cw_seconds_2(const char *value) {
    int selected_index = -1;

    if (strcmp(value, "m") == 0) {
        selected_index = 0;  // 对应 "m"
    } else if (strcmp(value, "h") == 0) {
        selected_index = 1;  // 对应 "h"
    }

    // 如果找到了匹配的选项索引，就更新 dropdown 控件
    if (selected_index >= 0) {
        lv_dropdown_set_selected(objects.unit_motor_cw_seconds_2, selected_index);
    } else {
        printf("无效的值: %s\n", value);  // 如果 value 不是 "s", "m", 或 "h"
    }
}

int32_t get_var_sample_times_1() 
{
    return sample_times_1;
}

void set_var_sample_times_1(int32_t value) 
{
    sample_times_1 = value;
}

int32_t get_var_sample_times_2() 
{
    return sample_times_2;
}

void set_var_sample_times_2(int32_t value) 
{
    sample_times_2 = value;
}

int32_t get_var_sample_times_3() 
{
    return sample_times_3;
}

void set_var_sample_times_3(int32_t value) 
{
    sample_times_3 = value;
}


// 桶号选择
int32_t unit_bucket_number = 0;

int32_t get_var_unit_bucket_number() 
{
    char buf[32];
    lv_dropdown_get_selected_str(objects.unit_bucket_number_selection, buf, sizeof(buf));  
    unit_bucket_number = atoi(buf);  
    return unit_bucket_number;
}

void set_var_unit_bucket_number(int32_t value) 
{
    unit_bucket_number = value;

    int selected_index = -1;

    if (value == 1) {
        selected_index = 0;
    } else if (value == 2) {
        selected_index = 1;
    } else if (value == 3) {
        selected_index = 2;
    }
    if (selected_index >= 0) {
        lv_dropdown_set_selected(objects.unit_bucket_number_selection, selected_index);
    } else {
        // printf("无效的 bucket number: %d\n", value);
    }
}

int32_t auto_sample_time;

int32_t get_var_auto_sample_time() {
    return auto_sample_time;
}

void set_var_auto_sample_time(int32_t value) {
    auto_sample_time = value;
}

int32_t sample_motor_ccw_seconds_2;

int32_t get_var_sample_motor_ccw_seconds_2() {
    return sample_motor_ccw_seconds_2;
}

void set_var_sample_motor_ccw_seconds_2(int32_t value) {
    sample_motor_ccw_seconds_2 = value;
}

int32_t sample_motor_cw_seconds_2;

int32_t get_var_sample_motor_cw_seconds_2() {
    return sample_motor_cw_seconds_2;
}

void set_var_sample_motor_cw_seconds_2(int32_t value) {
    sample_motor_cw_seconds_2 = value;
}

int32_t sample_motor_stop_seconds_1;

int32_t get_var_sample_motor_stop_seconds_1() {
    return sample_motor_stop_seconds_1;
}

void set_var_sample_motor_stop_seconds_1(int32_t value) {
    sample_motor_stop_seconds_1 = value;
}

int32_t sample_motor_stop_seconds_2;

int32_t get_var_sample_motor_stop_seconds_2() {
    return sample_motor_stop_seconds_2;
}

void set_var_sample_motor_stop_seconds_2(int32_t value) {
    sample_motor_stop_seconds_2 = value;
}

int32_t shift_duration_hour_1;

int32_t get_var_shift_duration_hour_1() {
    return shift_duration_hour_1;
}

void set_var_shift_duration_hour_1(int32_t value) {
    shift_duration_hour_1 = value;
}

int32_t shift_duration_min_1;

int32_t get_var_shift_duration_min_1() {
    return shift_duration_min_1;
}

void set_var_shift_duration_min_1(int32_t value) {
    shift_duration_min_1 = value;
}

int32_t shift_duration_hour_2;

int32_t get_var_shift_duration_hour_2() {
    return shift_duration_hour_2;
}

void set_var_shift_duration_hour_2(int32_t value) {
    shift_duration_hour_2 = value;
}

int32_t shift_duration_min_2;

int32_t get_var_shift_duration_min_2() {
    return shift_duration_min_2;
}

void set_var_shift_duration_min_2(int32_t value) {
    shift_duration_min_2 = value;
}

int32_t shift_duration_hour_3;

int32_t get_var_shift_duration_hour_3() {
    return shift_duration_hour_3;
}

void set_var_shift_duration_hour_3(int32_t value) {
    shift_duration_hour_3 = value;
}

int32_t shift_duration_min_3;

int32_t get_var_shift_duration_min_3() {
    return shift_duration_min_3;
}

void set_var_shift_duration_min_3(int32_t value) {
    shift_duration_min_3 = value;
}

int32_t input_start_time_hour;

int32_t get_var_input_start_time_hour() {
    return input_start_time_hour;
}

void set_var_input_start_time_hour(int32_t value) {
    input_start_time_hour = value;
}

int32_t input_start_time_min;

int32_t get_var_input_start_time_min() {
    return input_start_time_min;
}

void set_var_input_start_time_min(int32_t value) {
    input_start_time_min = value;
}

int32_t auto_shift_duration_hour;

int32_t get_var_auto_shift_duration_hour() {
    return auto_shift_duration_hour;
}

void set_var_auto_shift_duration_hour(int32_t value) {
    auto_shift_duration_hour = value;
}

int32_t auto_shift_duration_min;

int32_t get_var_auto_shift_duration_min() {
    return auto_shift_duration_min;
}

void set_var_auto_shift_duration_min(int32_t value) {
    auto_shift_duration_min = value;
}

int32_t auto_start_hour;

int32_t get_var_auto_start_hour() {
    return auto_start_hour;
}

void set_var_auto_start_hour(int32_t value) {
    auto_start_hour = value;
}

int32_t auto_start_min;

int32_t get_var_auto_start_min() {
    return auto_start_min;
}

void set_var_auto_start_min(int32_t value) {
    auto_start_min = value;
}

