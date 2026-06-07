#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _groups_t {
    lv_group_t *left_button;
} groups_t;

extern groups_t groups;

void ui_create_groups();

typedef struct _objects_t {
    lv_obj_t *shift_sampling_page;
    lv_obj_t *bucket_sampling_page;
    lv_obj_t *manual_sampling_page;
    lv_obj_t *communicate_setting_page;
    lv_obj_t *historical_record_page;
    lv_obj_t *parameter_settings_page;
    lv_obj_t *warning_page;
    lv_obj_t *obj0;
    lv_obj_t *obj1;
    lv_obj_t *obj2;
    lv_obj_t *obj3;
    lv_obj_t *btn_start_all;
    lv_obj_t *btn_takebucket_1;
    lv_obj_t *btn_stop_all;
    lv_obj_t *btn_paramset;
    lv_obj_t *btn_user_3;
    lv_obj_t *btn_user_reboot;
    lv_obj_t *btn_user_shutdown;
    lv_obj_t *btn_user_confuse_1;
    lv_obj_t *obj4;
    lv_obj_t *obj5;
    lv_obj_t *obj6;
    lv_obj_t *obj7;
    lv_obj_t *input_auto_sampletime;
    lv_obj_t *motor_ccw_seconds_2;
    lv_obj_t *motor_stop_seconds_2;
    lv_obj_t *motor_cw_seconds_2;
    lv_obj_t *auto_start_hour;
    lv_obj_t *auto_start_min;
    lv_obj_t *auto_shitf_duration_hour;
    lv_obj_t *auto_shitf_duration_min;
    lv_obj_t *btn_auto_start;
    lv_obj_t *btn_auto_stop;
    lv_obj_t *btn_takebucket_2;
    lv_obj_t *btn_user_4;
    lv_obj_t *btn_user_reboot_1;
    lv_obj_t *btn_user_shutdown_1;
    lv_obj_t *btn_user_confuse_2;
    lv_obj_t *keyboard_sample_2;
    lv_obj_t *obj8;
    lv_obj_t *obj9;
    lv_obj_t *obj10;
    lv_obj_t *obj11;
    lv_obj_t *btn_sample_motor_cw;
    lv_obj_t *btn_sample_motor_ccw;
    lv_obj_t *btn_sample_motor_stop;
    lv_obj_t *btn_bucket_1;
    lv_obj_t *btn_bucket_2;
    lv_obj_t *btn_bucket_3;
    lv_obj_t *btn_takebucket_3;
    lv_obj_t *btn_user_5;
    lv_obj_t *btn_user_reboot_2;
    lv_obj_t *btn_user_shutdown_2;
    lv_obj_t *btn_user_confuse_3;
    lv_obj_t *b1;
    lv_obj_t *b2;
    lv_obj_t *b4;
    lv_obj_t *b5;
    lv_obj_t *input_address;
    lv_obj_t *input_gateway;
    lv_obj_t *input_dns;
    lv_obj_t *input_phonenum;
    lv_obj_t *input_warning_tem;
    lv_obj_t *btn_factory_reset;
    lv_obj_t *btn_save_communicate_setting;
    lv_obj_t *btn_user_6;
    lv_obj_t *phonenum_test;
    lv_obj_t *tem_msg_test;
    lv_obj_t *keyboard_communication;
    lv_obj_t *obj12;
    lv_obj_t *obj13;
    lv_obj_t *btn_user_reboot_3;
    lv_obj_t *btn_user_shutdown_3;
    lv_obj_t *btn_user_confuse_4;
    lv_obj_t *obj14;
    lv_obj_t *obj15;
    lv_obj_t *obj16;
    lv_obj_t *obj17;
    lv_obj_t *btn_user_7;
    lv_obj_t *btn_user_reboot_4;
    lv_obj_t *btn_user_shutdown_4;
    lv_obj_t *btn_user_confuse_5;
    lv_obj_t *btn_save_shift_setting;
    lv_obj_t *input_sample_times_1;
    lv_obj_t *input_sample_times_2;
    lv_obj_t *input_sample_times_3;
    lv_obj_t *shift_duration_hour_1;
    lv_obj_t *shift_duration_min_1;
    lv_obj_t *shift_duration_hour_2;
    lv_obj_t *shift_duration_min_2;
    lv_obj_t *shift_duration_hour_3;
    lv_obj_t *shift_duration_min_3;
    lv_obj_t *input_start_time_hour;
    lv_obj_t *input_start_time_min;
    lv_obj_t *motor_ccw_seconds_1;
    lv_obj_t *motor_cw_seconds_1;
    lv_obj_t *keyboard_sample_1;
    lv_obj_t *motor_stop_seconds_1;
    lv_obj_t *keyboard_sample_3;
    lv_obj_t *btn_warning_ok;
    lv_obj_t *title_7;
    lv_obj_t *button_left_shift_1;
    lv_obj_t *obj18;
    lv_obj_t *company_logo_8;
    lv_obj_t *barrel_1;
    lv_obj_t *obj19;
    lv_obj_t *barrel_2;
    lv_obj_t *obj20;
    lv_obj_t *barrel_3;
    lv_obj_t *obj21;
    lv_obj_t *main_label_1;
    lv_obj_t *information_1;
    lv_obj_t *obj22;
    lv_obj_t *temperature_1;
    lv_obj_t *obj23;
    lv_obj_t *obj24;
    lv_obj_t *time_1;
    lv_obj_t *date_1;
    lv_obj_t *obj25;
    lv_obj_t *obj26;
    lv_obj_t *sample_motor_status_1;
    lv_obj_t *rotate_motor_status_1;
    lv_obj_t *sr_sure_container_1;
    lv_obj_t *title_4;
    lv_obj_t *button_left_auto;
    lv_obj_t *obj27;
    lv_obj_t *test_label;
    lv_obj_t *input_auto_sampling;
    lv_obj_t *unit_bucket_number_selection;
    lv_obj_t *unit_motor_ccw_seconds_2;
    lv_obj_t *unit_motor_cw_seconds_2;
    lv_obj_t *unit_motor_stop_seconds_2;
    lv_obj_t *obj28;
    lv_obj_t *obj29;
    lv_obj_t *obj30;
    lv_obj_t *obj31;
    lv_obj_t *obj32;
    lv_obj_t *obj33;
    lv_obj_t *obj34;
    lv_obj_t *company_logo_3;
    lv_obj_t *information_2;
    lv_obj_t *obj35;
    lv_obj_t *temperature_2;
    lv_obj_t *obj36;
    lv_obj_t *obj37;
    lv_obj_t *time_2;
    lv_obj_t *date_2;
    lv_obj_t *obj38;
    lv_obj_t *obj39;
    lv_obj_t *sample_motor_status_2;
    lv_obj_t *rotate_motor_status_2;
    lv_obj_t *sr_sure_container_2;
    lv_obj_t *label_successful_1;
    lv_obj_t *title_1;
    lv_obj_t *button_left_test;
    lv_obj_t *obj40;
    lv_obj_t *input_main_test;
    lv_obj_t *obj41;
    lv_obj_t *information_3;
    lv_obj_t *obj42;
    lv_obj_t *temperature_3;
    lv_obj_t *obj43;
    lv_obj_t *obj44;
    lv_obj_t *time_3;
    lv_obj_t *date_3;
    lv_obj_t *obj45;
    lv_obj_t *obj46;
    lv_obj_t *sample_motor_status_3;
    lv_obj_t *rotate_motor_status_3;
    lv_obj_t *sr_sure_container_3;
    lv_obj_t *company_logo_6;
    lv_obj_t *title_3;
    lv_obj_t *button_left_communication;
    lv_obj_t *b3;
    lv_obj_t *obj47;
    lv_obj_t *input_main_communication;
    lv_obj_t *information_4;
    lv_obj_t *obj48;
    lv_obj_t *temperature_4;
    lv_obj_t *obj49;
    lv_obj_t *obj50;
    lv_obj_t *time_4;
    lv_obj_t *date_4;
    lv_obj_t *obj51;
    lv_obj_t *obj52;
    lv_obj_t *sample_motor_status_4;
    lv_obj_t *rotate_motor_status_4;
    lv_obj_t *label_successful_3;
    lv_obj_t *company_logo_4;
    lv_obj_t *phonenum_label;
    lv_obj_t *container_sr_restore;
    lv_obj_t *sr_sure_container_4;
    lv_obj_t *title_6;
    lv_obj_t *button_left_history;
    lv_obj_t *obj53;
    lv_obj_t *tabview;
    lv_obj_t *obj54;
    lv_obj_t *history_record;
    lv_obj_t *obj55;
    lv_obj_t *shift_sampling_container;
    lv_obj_t *bucket_sampling_container;
    lv_obj_t *manual_sampling_container;
    lv_obj_t *obj56;
    lv_obj_t *warning_container;
    lv_obj_t *company_logo_5;
    lv_obj_t *sr_sure_container_5;
    lv_obj_t *title_2;
    lv_obj_t *input_main_shift;
    lv_obj_t *obj57;
    lv_obj_t *obj58;
    lv_obj_t *obj59;
    lv_obj_t *obj60;
    lv_obj_t *obj61;
    lv_obj_t *obj62;
    lv_obj_t *obj63;
    lv_obj_t *obj64;
    lv_obj_t *obj65;
    lv_obj_t *obj66;
    lv_obj_t *obj67;
    lv_obj_t *obj68;
    lv_obj_t *unit_motor_ccw_seconds_1;
    lv_obj_t *unit_motor_cw_seconds_1;
    lv_obj_t *company_logo_2;
    lv_obj_t *unit_motor_stop_seconds_1;
    lv_obj_t *obj69;
    lv_obj_t *title_5;
    lv_obj_t *obj70;
    lv_obj_t *warning_l;
    lv_obj_t *company_logo_7;
} objects_t;

extern objects_t objects;

enum ScreensEnum {
    SCREEN_ID_SHIFT_SAMPLING_PAGE = 1,
    SCREEN_ID_BUCKET_SAMPLING_PAGE = 2,
    SCREEN_ID_MANUAL_SAMPLING_PAGE = 3,
    SCREEN_ID_COMMUNICATE_SETTING_PAGE = 4,
    SCREEN_ID_HISTORICAL_RECORD_PAGE = 5,
    SCREEN_ID_PARAMETER_SETTINGS_PAGE = 6,
    SCREEN_ID_WARNING_PAGE = 7,
};

void create_screen_shift_sampling_page();
void tick_screen_shift_sampling_page();

void create_screen_bucket_sampling_page();
void tick_screen_bucket_sampling_page();

void create_screen_manual_sampling_page();
void tick_screen_manual_sampling_page();

void create_screen_communicate_setting_page();
void tick_screen_communicate_setting_page();

void create_screen_historical_record_page();
void tick_screen_historical_record_page();

void create_screen_parameter_settings_page();
void tick_screen_parameter_settings_page();

void create_screen_warning_page();
void tick_screen_warning_page();

void tick_screen_by_id(enum ScreensEnum screenId);
void tick_screen(int screen_index);

void create_screens();


#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/