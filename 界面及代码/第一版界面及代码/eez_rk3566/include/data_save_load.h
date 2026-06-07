#ifndef DATA_SAVE_LOAD_H
#define DATA_SAVE_LOAD_H

#include <stdint.h>
#include <stddef.h>
#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

#define filepath "/home/cat/eez_rk3566/data.json"
#define LOG_FILE_PATH "/home/cat/eez_rk3566/logs.txt"

// #define TEMP_POINTS 72
// extern int temp_data[TEMP_POINTS];            // 声明全局数组
// extern lv_chart_series_t *temp_series;       // chart 序列
// extern lv_obj_t *label_info;                 // 显示当前温度的 Label

#define MAX_LOG_COUNT 100
#define DATA_POINTS_PER_DAY 72

// shift_page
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
);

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
);

// sample_page
void save_sample_data(
    int32_t motor_stop_seconds,
    int32_t motor_cw_seconds,
    int32_t motor_ccw_seconds,
    const char *unit_motor_cw_seconds,
    const char *unit_motor_ccw_seconds,
    const char *unit_motor_stop_seconds
);

void load_sample_data(
    int32_t *motor_stop_seconds,
    int32_t *motor_cw_seconds,
    int32_t *motor_ccw_seconds,
    char *unit_motor_cw_seconds,
    char *unit_motor_ccw_seconds,
    char *unit_motor_stop_seconds
);

// communicate_page
void save_communicate_data(const char *address, const char *gateway, const char *dns, const char *phonenum, int32_t warning_tem);
void load_communicate_data(char *address, char *gateway, char *dns, char *phonenum, int32_t *warning_tem, size_t max_len);

// test_page
void save_test_data(int32_t rotational_speed, int32_t rotational_radius);
void load_test_data(int32_t *rotational_speed, int32_t *rotational_radius);

//  保存历史记录
void save_logs_to_file(const char *msg);
void load_logs_from_file(void (*add_fn)(const char *msg));

// 保存测试页面
void save_test_params(int32_t ccw_time, int32_t wait_time_1, int32_t cw_time, int32_t wait_time_2, int32_t sample_time);
void load_test_params(
    int32_t *ccw_time, int32_t *wait_time_1, int32_t *cw_time,
    int32_t *wait_time_2, int32_t *sample_time);

//  保存时间
void save_last_time();
void load_last_time(char *last_time_str, size_t max_len);


#ifdef __cplusplus
}
#endif

#endif
