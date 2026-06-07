#ifndef EEZ_LVGL_UI_EVENTS_H
#define EEZ_LVGL_UI_EVENTS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

extern void action_save_setting_func(lv_event_t * e);
extern void action_btn_auto_take_cw(lv_event_t * e);
extern void action_user_shutdown_reboot(lv_event_t * e);
extern void action_btn_sample_motor(lv_event_t * e);
extern void action_btn_factory_reset(lv_event_t * e);
extern void action_back_page(lv_event_t * e);
extern void action_msg_send(lv_event_t * e);
extern void action_take_bucket(lv_event_t * e);
extern void action_change_bucket(lv_event_t * e);


#define SCREEN_ID_NONE 0
extern volatile int target_manual_bucket;

int judge_page(lv_obj_t *obj);
void add_log_to_container(lv_obj_t * container, const char *message);
void add_log_label_only(lv_obj_t * container, const char *full_msg);
void manual_timer_init(void);

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_EVENTS_H*/