#ifndef EEZ_LVGL_UI_VARS_H
#define EEZ_LVGL_UI_VARS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// enum declarations



// Flow global variables

enum FlowGlobalVariables {
    FLOW_GLOBAL_VARIABLE_NONE
};

// Native global variables

extern int32_t get_var_sample_times_1();
extern void set_var_sample_times_1(int32_t value);
extern int32_t get_var_sample_times_2();
extern void set_var_sample_times_2(int32_t value);
extern int32_t get_var_sample_times_3();
extern void set_var_sample_times_3(int32_t value);
extern int32_t get_var_unit_bucket_number();
extern void set_var_unit_bucket_number(int32_t value);
extern int32_t get_var_auto_start_hour();
extern void set_var_auto_start_hour(int32_t value);
extern int32_t get_var_auto_start_min();
extern void set_var_auto_start_min(int32_t value);
extern int32_t get_var_auto_shift_duration_hour();
extern void set_var_auto_shift_duration_hour(int32_t value);
extern int32_t get_var_auto_shift_duration_min();
extern void set_var_auto_shift_duration_min(int32_t value);
extern int32_t get_var_auto_sample_time();
extern void set_var_auto_sample_time(int32_t value);
extern const char *get_var_address();
extern void set_var_address(const char *value);
extern const char *get_var_gateway();
extern void set_var_gateway(const char *value);
extern const char *get_var_dns();
extern void set_var_dns(const char *value);
extern const char *get_var_phonenum();
extern void set_var_phonenum(const char *value);
extern int32_t get_var_warning_tem();
extern void set_var_warning_tem(int32_t value);
extern int32_t get_var_sample_motor_ccw_seconds_1();
extern void set_var_sample_motor_ccw_seconds_1(int32_t value);
extern int32_t get_var_sample_motor_cw_seconds_1();
extern void set_var_sample_motor_cw_seconds_1(int32_t value);
extern const char *get_var_unit_motor_cw_seconds_1();
extern void set_var_unit_motor_cw_seconds_1(const char *value);
extern const char *get_var_unit_motor_stop_seconds_1();
extern void set_var_unit_motor_stop_seconds_1(const char *value);
extern const char *get_var_unit_motor_ccw_seconds_1();
extern void set_var_unit_motor_ccw_seconds_1(const char *value);
extern int32_t get_var_sample_motor_ccw_seconds_2();
extern void set_var_sample_motor_ccw_seconds_2(int32_t value);
extern int32_t get_var_sample_motor_cw_seconds_2();
extern void set_var_sample_motor_cw_seconds_2(int32_t value);
extern const char *get_var_unit_motor_ccw_seconds_2();
extern void set_var_unit_motor_ccw_seconds_2(const char *value);
extern const char *get_var_unit_motor_stop_seconds_2();
extern void set_var_unit_motor_stop_seconds_2(const char *value);
extern const char *get_var_unit_motor_cw_seconds_2();
extern void set_var_unit_motor_cw_seconds_2(const char *value);
extern int32_t get_var_sample_motor_stop_seconds_1();
extern void set_var_sample_motor_stop_seconds_1(int32_t value);
extern int32_t get_var_sample_motor_stop_seconds_2();
extern void set_var_sample_motor_stop_seconds_2(int32_t value);
extern int32_t get_var_shift_duration_hour_1();
extern void set_var_shift_duration_hour_1(int32_t value);
extern int32_t get_var_shift_duration_min_1();
extern void set_var_shift_duration_min_1(int32_t value);
extern int32_t get_var_shift_duration_hour_2();
extern void set_var_shift_duration_hour_2(int32_t value);
extern int32_t get_var_shift_duration_min_2();
extern void set_var_shift_duration_min_2(int32_t value);
extern int32_t get_var_shift_duration_hour_3();
extern void set_var_shift_duration_hour_3(int32_t value);
extern int32_t get_var_shift_duration_min_3();
extern void set_var_shift_duration_min_3(int32_t value);
extern int32_t get_var_input_start_time_hour();
extern void set_var_input_start_time_hour(int32_t value);
extern int32_t get_var_input_start_time_min();
extern void set_var_input_start_time_min(int32_t value);


#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_VARS_H*/