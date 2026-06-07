#include "main.h"
#include <lvgl.h>
#include "actions.h"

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
    }

    if (barrel && img) {
        lv_img_set_src(barrel, img);   // 直接切换，不淡入
    }
}

void ui_set_main_label_state(void *text_ptr) 
{
    const char *text = (const char *)text_ptr;
    lv_label_set_text(objects.main_label_1, text);
    lv_obj_set_style_text_color(objects.main_label_1, lv_color_hex(0xFF0000), LV_PART_MAIN | LV_STATE_DEFAULT);
    free(text_ptr);  // 释放动态分配的字符串内存
}

void ui_set_main_label(void *state)
{
    const char *text = (const char *)state;
    lv_label_set_text(objects.test_label, text);
    lv_obj_set_style_text_color(objects.test_label, lv_color_hex(0xFF0000), LV_PART_MAIN | LV_STATE_DEFAULT);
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

// UI 回调：恢复按钮颜色和点击状态
void ui_enable_buttons_callback(void * data)
{
    // 定义颜色
    lv_color_t color_red = lv_color_hex(0xFFA500);  // 选中
    lv_color_t color_blue = lv_color_hex(0x2196f3); // 待机

    // 1. 首先，把所有按钮的 Disabled 状态和 Clickable 标志复位
    // 这样它们就都变成了“正常可点击”的状态，灰色也会褪去
    lv_obj_clear_state(objects.btn_bucket_1, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_bucket_2, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_bucket_3, LV_STATE_DISABLED);

    lv_obj_clear_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_sample_motor_stop, LV_STATE_DISABLED);

    lv_obj_add_flag(objects.btn_bucket_1, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(objects.btn_bucket_2, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(objects.btn_bucket_3, LV_OBJ_FLAG_CLICKABLE);

    // 2. 根据当前停在哪个桶，刷新颜色
    if (target_manual_bucket == 1) {
        lv_obj_set_style_bg_color(objects.btn_bucket_1, color_red, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(objects.btn_bucket_2, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(objects.btn_bucket_3, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    else if (target_manual_bucket == 2) {
        lv_obj_set_style_bg_color(objects.btn_bucket_1, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(objects.btn_bucket_2, color_red, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(objects.btn_bucket_3, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    else if (target_manual_bucket == 3) {
        lv_obj_set_style_bg_color(objects.btn_bucket_1, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(objects.btn_bucket_2, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(objects.btn_bucket_3, color_red, LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    // 3. 解锁“取桶”按钮
    lv_obj_clear_state(objects.btn_takebucket_1, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_takebucket_2, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_takebucket_3, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_start_all, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_auto_start, LV_STATE_DISABLED);
}

void ui_restore_take_buttons_callback(void * data)
{
    // 1. 定义颜色 (Material Blue)
    lv_color_t color_blue = lv_color_hex(0x2196f3); 

    // --- A. 恢复当前页面的“取桶”按钮 ---
    lv_obj_add_flag(objects.btn_takebucket_1, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(objects.btn_takebucket_2, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(objects.btn_takebucket_3, LV_OBJ_FLAG_CLICKABLE);
    
    lv_obj_set_style_bg_color(objects.btn_takebucket_1, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(objects.btn_takebucket_2, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(objects.btn_takebucket_3, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_set_style_bg_color(objects.btn_bucket_1, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(objects.btn_bucket_2, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(objects.btn_bucket_3, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);

    // --- B. 恢复“班次取样”页面的启停按钮 ---
    lv_obj_clear_state(objects.btn_start_all, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_stop_all, LV_STATE_DISABLED);

    // --- C. 恢复“单桶取样”页面的启停按钮 ---
    lv_obj_clear_state(objects.btn_auto_start, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_auto_stop, LV_STATE_DISABLED);

    // --- D. 恢复“手动页面”的桶选择按钮 ---
    // 注意：这里只恢复可点击性，不要改颜色（因为它们有选中状态）
    lv_obj_clear_state(objects.btn_bucket_1, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_bucket_2, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_bucket_3, LV_STATE_DISABLED);

    // --- E. 恢复“手动页面”的电机操作按钮 ---
    lv_obj_clear_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_sample_motor_stop, LV_STATE_DISABLED);

    // printf(">> 系统按钮互斥锁已解除\n");
}

// UI回调：班次取样结束/停止后，恢复按钮状态
void ui_reset_shift_buttons_callback(void * data)
{
    // 1. 恢复“开始取样”按钮为蓝色，并恢复可点击
    lv_obj_set_style_bg_color(objects.btn_start_all, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_flag(objects.btn_start_all, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_state(objects.btn_auto_start, LV_STATE_DISABLED);

    // 2. 解锁“取桶”按钮
    lv_obj_clear_state(objects.btn_takebucket_1, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_takebucket_2, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_takebucket_3, LV_STATE_DISABLED);

    // 3. 解锁手动页面按钮
    lv_obj_clear_state(objects.btn_bucket_1, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_bucket_2, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_bucket_3, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_sample_motor_stop, LV_STATE_DISABLED);

    // printf(">> UI: 班次取样按钮已复位\n");
}

// UI回调：单桶自动取样结束/停止后，恢复按钮状态
void ui_reset_auto_buttons_callback(void * data)
{
    // 1. 恢复“开始”按钮为蓝色，并恢复可点击
    lv_obj_set_style_bg_color(objects.btn_auto_start, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_flag(objects.btn_auto_start, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_state(objects.btn_start_all, LV_STATE_DISABLED);

    // 2. 解锁“取桶”按钮
    lv_obj_clear_state(objects.btn_takebucket_1, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_takebucket_2, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_takebucket_3, LV_STATE_DISABLED);

    lv_obj_clear_state(objects.btn_start_all, LV_STATE_DISABLED);

    // 3. 解锁手动页面按钮
    lv_obj_clear_state(objects.btn_bucket_1, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_bucket_2, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_bucket_3, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_sample_motor_stop, LV_STATE_DISABLED);

    // printf(">> UI: 单桶取样按钮已复位\n");
}