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

extern int32_t start_time_1;
extern int32_t start_time_2;
extern int32_t start_time_3;
extern int32_t stop_time_1;
extern int32_t stop_time_2;
extern int32_t stop_time_3;
extern int32_t sample_times_1;
extern int32_t sample_times_2;
extern int32_t sample_times_3;
extern int32_t sample_motor_ccw_seconds;
extern int32_t sample_motor_cw_seconds;
extern int32_t sample_motor_stop_seconds;
extern int32_t rotational_speed;
extern int32_t rotational_radius;
extern char address[100];
extern char gateway[100];
extern char dns[100];
extern char phonenum[100];
extern int32_t warning_tem;
extern char unit_motor_ccw_seconds[100];
extern char unit_motor_cw_seconds[100];
extern char unit_motor_stop_seconds[100];
extern int32_t test_ccw_time;
extern int32_t test_wait_time_1;
extern int32_t test_cw_time;
extern int32_t test_wait_time_2;
extern int32_t test_sample_time;
extern int32_t sample_motor_ccw_seconds_1;
extern int32_t sample_motor_cw_seconds_1;
extern int32_t sample_motor_stop_seconds_1;
extern char unit_motor_ccw_seconds_1[100];
extern char unit_motor_cw_seconds_1[100];
extern char unit_motor_stop_seconds_1[100];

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
