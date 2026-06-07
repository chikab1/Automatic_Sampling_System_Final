#ifndef MAIN_H
#define MAIN_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include <string.h>
#include <time.h>
#include <lvgl.h>
#include <stdbool.h>
#include <unistd.h>

#include "screens.h"
#include "vars.h"
#include "images.h"
#include "fonts.h"
#include "actions.h"
#include "screens.h"

#include "ui_handle.h"
#include "data_save_load.h"
#include "gpio.h"
#include "uart.h"
#include "i2c.h"
#include "msg_send.h"

#include <SDL2/SDL.h>

extern int32_t shift_duration_hour_1;
extern int32_t shift_duration_min_1;
extern int32_t shift_duration_hour_2;
extern int32_t shift_duration_min_2;
extern int32_t shift_duration_hour_3;
extern int32_t shift_duration_min_3;
extern int32_t input_start_time_hour;
extern int32_t input_start_time_min;
extern int32_t sample_times_1;
extern int32_t sample_times_2;
extern int32_t sample_times_3;
extern char address[100];
extern char gateway[100];
extern char dns[100];
extern char phonenum[100];
extern int32_t warning_tem;
extern int32_t auto_start_hour;
extern int32_t auto_start_min;
extern int32_t auto_shitf_duration_hour;
extern int32_t auto_shitf_duration_min;
extern int32_t sample_motor_ccw_seconds_1;
extern int32_t sample_motor_stop_seconds_1;
extern int32_t sample_motor_cw_seconds_1;
extern int32_t sample_motor_cw_seconds_2;
extern int32_t sample_motor_stop_seconds_2;
extern int32_t sample_motor_ccw_seconds_2;
extern char unit_motor_ccw_seconds_1[100];
extern char unit_motor_stop_seconds_1[100];
extern char unit_motor_cw_seconds_1[100];
extern char unit_motor_cw_seconds_2[100];
extern char unit_motor_stop_seconds_2[100];
extern char unit_motor_ccw_seconds_2[100];
extern int32_t unit_bucket_number;
extern int32_t unit_bucket_number_1;
extern int32_t auto_start_hour;
extern int32_t auto_start_min;
extern int32_t auto_shift_duration_hour;
extern int32_t auto_shift_duration_min;
extern int32_t auto_sample_time;

extern bool warning_tem_status;
extern const char *serial_device;
extern bool i2c_ok;
extern float g_temperature;   // 线程更新温度
extern bool g_temp_valid;     // 是否有效
static int last_chart_min = -1;  // 记录上一次更新到chart的分钟数

// 时间全局变量，LVGL定时器读取
static struct tm g_time;
static pthread_mutex_t time_mutex = PTHREAD_MUTEX_INITIALIZER;

void restore_log_cb(const char *msg);


#endif /* MAIN_H */
