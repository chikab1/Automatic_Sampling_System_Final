#ifndef UI_HELPER_H
#define UI_HELPER_H

#ifdef __cplusplus
extern "C" {
#endif


void switch_barrel_icon_async(void *param);
void ui_set_main_label(void *state);
void ui_set_main_label_state(void *text_ptr);
void hide_phonenum_label_cb(lv_timer_t * timer);
void show_phonenum_msg(const char * msg, bool success);
void show_sim_error_async(void *unused);
void show_format_error_async(void *unused);
void show_send_done_async(void *unused);
void show_send_fail_async(void *unused);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif // UI_HELPER_H
