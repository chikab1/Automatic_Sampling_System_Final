#include "main.h"
#include <lvgl.h>

void switch_barrel_icon_async(void *param)  //切换桶
{
    int p = (int)(intptr_t)param;
    int barrel_id = (p >> 16) & 0xFFFF;
    int state     = p & 0xFFFF;

    const lv_img_dsc_t *img = NULL;
    switch (state) {
        case 0: img = &img_barrel_empty; break;
        case 1: img = &img_barrel_ing;   break;
        case 2: img = &img_barrel_full;  break;
    }

    lv_obj_t *barrel = NULL;
    switch (barrel_id) {
        case 1: barrel = objects.barrel_1; break;
        case 2: barrel = objects.barrel_2; break;
        case 3: barrel = objects.barrel_3; break;
        case 4: barrel = objects.barrel_4; break;
        case 5: barrel = objects.barrel_5; break;
        case 6: barrel = objects.barrel_6; break;
    }

    if (barrel && img) {
        lv_img_set_src(barrel, img);   // 直接切换，不淡入
    }
}

void ui_set_main_label_state(void *text_ptr) 
{
    const char *text = (const char *)text_ptr;
    lv_label_set_text(objects.main_label, text);
    free(text_ptr);  // 释放动态分配的字符串内存
}

void ui_set_main_label(void *state)
{
    const char *text = (const char *)state;
    lv_label_set_text(objects.test_label, text);
    // 如果 'state' 是局部变量，不应该调用 free(state)
    free(state);  // 删除这个 free() 调用
}

// 延迟隐藏 label 的回调
void hide_phonenum_label_cb(lv_timer_t * timer)
{
    lv_obj_t *label = (lv_obj_t *)lv_timer_get_user_data(timer);
    lv_obj_add_flag(label, LV_OBJ_FLAG_HIDDEN);
    lv_timer_del(timer);
}

// 显示提示信息
void show_phonenum_msg(const char * msg, bool success)
{
    // 设置文本
    lv_label_set_text(objects.phonenum_label, msg);

    // 改颜色（可选，成功绿色 / 失败红色）
    if (success) {
        lv_obj_set_style_text_color(objects.phonenum_label, lv_color_hex(0x00AA00), 0);
    } else {
        lv_obj_set_style_text_color(objects.phonenum_label, lv_color_hex(0xFF0000), 0);
    }

    // 显示出来
    lv_obj_clear_flag(objects.phonenum_label, LV_OBJ_FLAG_HIDDEN);

    // 延迟 1000ms 后隐藏
    lv_timer_t * t = lv_timer_create(hide_phonenum_label_cb, 1000, objects.phonenum_label);
    lv_timer_set_repeat_count(t, 1);  // 只执行一次
}


// ==== UI 更新回调（异步执行，保证线程安全） ====
void show_sim_error_async(void *unused)
{
    show_phonenum_msg("未插入SIM卡", false);
}

void show_format_error_async(void *unused)
{
    show_phonenum_msg("请注意号码格式", false);
}

void show_send_done_async(void *unused)
{
    show_phonenum_msg("发送成功！", true);
}

void show_send_fail_async(void *unused)
{
    show_phonenum_msg("发送失败", false);
}