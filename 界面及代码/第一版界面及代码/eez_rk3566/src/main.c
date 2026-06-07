#include "main.h"
#include "ui.h"
#include <time.h>

static lv_obj_t * temp_chart;
static lv_chart_series_t * temp_series;

float g_temperature = 0.0f;   // 线程更新温度
bool g_temp_valid = false;     // 是否有效

static lv_display_t * hal_init(int32_t w, int32_t h);
void one_shot_show_main_cb(lv_timer_t * t);
void check_time_and_update_cb(lv_timer_t *timer);
void *i2c_thread_func(void *arg);
void *time_thread_func(void *arg);
void *serial_check_thread(void *arg);
void update_time_cb(lv_timer_t *timer);
void lvgl_data_init(void);
void show_startup_screen(void);
void init_temp_chart(void);

const char *serial_device = "/dev/ttyMOTOR";  // 定义旋转电机设备

bool sample_motor_status = true;
bool rotate_motor_status = true;
bool warning_tem_status = false;

float temp = 0.0f;

int main() 
{
    setenv("SDL_VIDEODRIVER", "x11", 1);           // 使用 X11 显示驱动
    setenv("SDL_RENDER_DRIVER", "opengles", 1);     // 使用 OpenGL ES 渲染

    /*            检测设备是否故障                  */
    if (gpio_init(&dir_gpio, "gpiochip3", 5) < 0) sample_motor_status = false;      // GPIO3_A5
    if (gpio_init(&en_gpio, "gpiochip3", 6) < 0) sample_motor_status = false;       // GPIO3_A6
    int fd = open_serial(serial_device, 9600);
    if(fd >= 0) rotate_motor_status = true;
    else rotate_motor_status = false;
    close_serial(fd); 


    I2C_Init();

    lv_init();
    printf("LVGL 初始化完成\n"); 
    hal_init(1024, 768);
    ui_init();
    printf("UI 初始化完成\n");

    manual_timer_init();
    /*      线程开启        */
    // 创建 I2C 读取线程
    pthread_t i2c_thread;
    pthread_create(&i2c_thread, NULL, i2c_thread_func, NULL);
    // 创建时间线程
    pthread_t time_thread;
    pthread_create(&time_thread, NULL, time_thread_func, NULL);
    // 创建旋转电机状态检测线程
    pthread_t tid;
    pthread_create(&tid, NULL, serial_check_thread, NULL);
    /*                     */

    show_startup_screen();  // 显示加载动画界面


    while (1) 
    {
        lv_timer_handler();
        usleep(5000);
        ui_tick();
    }

    return 0;
}


/**
 * Initialize the Hardware Abstraction Layer (HAL) for the LVGL graphics
 * library using DRM/KMS (Direct Rendering Manager / Kernel Mode Setting)
 */
static lv_display_t * hal_init(int32_t w, int32_t h)
{

  lv_group_set_default(lv_group_create());

  lv_display_t * disp = lv_sdl_window_create(w, h);

  lv_indev_t * mouse = lv_sdl_mouse_create();
  lv_indev_set_group(mouse, lv_group_get_default());
  lv_indev_set_display(mouse, disp);
  lv_display_set_default(disp);

  // LV_IMAGE_DECLARE(mouse_cursor_icon); /*Declare the image file.*/
  // lv_obj_t * cursor_obj;
  // cursor_obj = lv_image_create(lv_screen_active()); /*Create an image object for the cursor */
  // lv_image_set_src(cursor_obj, &mouse_cursor_icon);           /*Set the image source*/
  // lv_indev_set_cursor(mouse, cursor_obj);             /*Connect the image  object to the driver*/

// 打开键鼠
//   lv_indev_t * mousewheel = lv_sdl_mousewheel_create();
//   lv_indev_set_display(mousewheel, disp);
//   lv_indev_set_group(mousewheel, lv_group_get_default());

//   lv_indev_t * kb = lv_sdl_keyboard_create();
//   lv_indev_set_display(kb, disp);
//   lv_indev_set_group(kb, lv_group_get_default());

  return disp;
}

void *i2c_thread_func(void *arg)    //I2C读取线程
{
    (void)arg;
    static bool alert_sent = false; // 是否已经发送过高温预警
    while (1) {
        if (i2c_ok) {
            float temp;
            if (I2C_Read_Temperature(&temp) == 0) {
                g_temperature = temp;
                g_temp_valid = true;
                
                if (warning_tem != 0 && warning_tem_status)
                {
                    const char* phone_in = get_var_phonenum();
                    if (g_temperature > warning_tem && !alert_sent) {
                        // 温度高于设定值，发送预警短信
                        char msg[128];
                        snprintf(msg, sizeof(msg),
                                 "温度预警，温度高于设定的%.1f℃，当前温度为%.1f℃",
                                 warning_tem, g_temperature);
                        send_sms_async(phone_in, msg);
                        alert_sent = true;            // 标记已发送
                    } else if (g_temperature <= warning_tem && alert_sent) {
                        // 温度恢复，发送恢复短信
                        char msg[128];
                        snprintf(msg, sizeof(msg),
                                 "温度已恢复，当前温度%.1f℃，低于设定的%.1f℃",
                                 g_temperature, warning_tem);
                        send_sms_async(phone_in, msg);
                        alert_sent = false;           // 重置标志
                    }
                }

            } else {
                g_temp_valid = false;
            }
        } else {
            g_temp_valid = false;
        }

        usleep(500 * 1000); // 每500ms读取一次
    }
    return NULL;
}

void *time_thread_func(void *arg)   //时间更新线程
{
    (void)arg;
    while (1) {
        time_t now = time(NULL);
        struct tm local;
        localtime_r(&now, &local);

        pthread_mutex_lock(&time_mutex);
        g_time = local;
        pthread_mutex_unlock(&time_mutex);

        sleep(1);  // 每秒更新时间
    }
    return NULL;
}

void *serial_check_thread(void *arg)    //旋转电机状态检测线程
{
    (void)arg;
    while (1) {
        // 只有在状态为 false 的时候才检测
        if (!rotate_motor_status) {
            int fd = open_serial(serial_device, 9600);
            if (fd >= 0) {
                rotate_motor_status = true;
                close_serial(fd);
            } else {
                rotate_motor_status = false;
            }
            usleep(500 * 1000); // 每500ms检测一次
        } else {
            // 已就绪，不检测，避免频繁开关串口
            sleep(1);
        }
    }
    return NULL;
}

void update_time_cb(lv_timer_t *timer)
{
    (void)timer;

    // 获取线程更新时间
    struct tm local;
    pthread_mutex_lock(&time_mutex);
    local = g_time;
    pthread_mutex_unlock(&time_mutex);

    // 更新时间标签
    char date_buf[32];
    snprintf(date_buf, sizeof(date_buf), "%04d . %02d . %02d", 
             local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
    lv_label_set_text(objects.date, date_buf);

    char time_buf[16];
    snprintf(time_buf, sizeof(time_buf), "%02d : %02d", local.tm_hour, local.tm_min);
    lv_label_set_text(objects.time, time_buf);
    
    if (rotate_motor_status)    //检测旋转电机状态
    {
        lv_obj_set_style_text_color(objects.rotate_motor_status, lv_color_hex(0xFFFFFF), 0); // 白色
        lv_label_set_text(objects.rotate_motor_status, "已就绪");
    } else {
        lv_obj_set_style_text_color(objects.rotate_motor_status, lv_color_hex(0xFF0000), 0); // 红色
        lv_label_set_text(objects.rotate_motor_status, "故障");
    }

    // 温度标签
    if (g_temp_valid && g_temperature > 0) 
    {
        char temp_buf[16];
        snprintf(temp_buf, sizeof(temp_buf), "%.1f℃", g_temperature);
        lv_label_set_text(objects.temperature, temp_buf);
        lv_obj_set_style_text_color(objects.temperature, lv_color_hex(0xFFFFFF), 0); // 白色

        // ==== 每2分钟更新一次 chart ====
        if (local.tm_min % 2 == 0 && local.tm_min != last_chart_min) 
        {
            last_chart_min = local.tm_min;

            // 计算索引：一天 720 个点
            int index = (local.tm_hour * 60 + local.tm_min) / 2;  // 0~719
            if (temp_series) {
                lv_chart_set_value_by_id(objects.tem_chart, temp_series, index, (int)(g_temperature * 10));
                lv_chart_refresh(objects.tem_chart);
            }
        }
    }
    else 
    {
        lv_label_set_text(objects.temperature, "error");
        lv_obj_set_style_text_color(objects.temperature, lv_color_hex(0xFF0000), 0); // 红色
    }

}


void lvgl_data_init(void)
{
    //确定电机状态
    if(sample_motor_status == false)    //采样电机故障
    {
        lv_obj_set_style_text_color(objects.sample_motor_status, lv_color_hex(0xFF0000), 0);
        lv_label_set_text(objects.sample_motor_status,"故障");
    }
    if(rotate_motor_status == false)    //旋转电机故障
    {
        lv_obj_set_style_text_color(objects.rotate_motor_status, lv_color_hex(0xFF0000), 0);
        lv_label_set_text(objects.rotate_motor_status,"故障");
    }
    //读取shift页面上一次保存的数据
    load_shift_data(&start_time_1, &start_time_2, &start_time_3, &stop_time_1, &stop_time_2, &stop_time_3, &sample_times_1, &sample_times_2, &sample_times_3,
    &sample_motor_ccw_seconds_1,&sample_motor_cw_seconds_1,&sample_motor_stop_seconds_1,&unit_motor_cw_seconds_1,&unit_motor_ccw_seconds_1,&unit_motor_stop_seconds_1);
    set_var_start_time_1(start_time_1);
    set_var_start_time_2(start_time_2);
    set_var_start_time_3(start_time_3);
    set_var_stop_time_1(stop_time_1);
    set_var_stop_time_2(stop_time_2);
    set_var_stop_time_3(stop_time_3);
    set_var_sample_times_1(sample_times_1);
    set_var_sample_times_2(sample_times_2);
    set_var_sample_times_3(sample_times_3);
    set_var_sample_motor_ccw_seconds_1(sample_motor_ccw_seconds_1);
    set_var_sample_motor_cw_seconds_1(sample_motor_cw_seconds_1);
    set_var_sample_motor_stop_seconds_1(sample_motor_stop_seconds_1);
    set_var_unit_motor_ccw_seconds_1(unit_motor_ccw_seconds_1);
    set_var_unit_motor_cw_seconds_1(unit_motor_cw_seconds_1);
    set_var_unit_motor_stop_seconds_1(unit_motor_stop_seconds_1);

    //读取sample页面上一次保存的数据
    load_sample_data(&sample_motor_stop_seconds,&sample_motor_cw_seconds,&sample_motor_ccw_seconds,&unit_motor_cw_seconds,&unit_motor_ccw_seconds,&unit_motor_stop_seconds);
    set_var_sample_motor_ccw_seconds(sample_motor_ccw_seconds);
    set_var_sample_motor_cw_seconds(sample_motor_cw_seconds);
    set_var_sample_motor_stop_seconds(sample_motor_stop_seconds);
    set_var_unit_motor_ccw_seconds(unit_motor_ccw_seconds);
    set_var_unit_motor_cw_seconds(unit_motor_cw_seconds);
    set_var_unit_motor_stop_seconds(unit_motor_stop_seconds);
    //读取communicate页面上一次保存的数据
    load_communicate_data(&address,&gateway,&dns,&phonenum,&warning_tem,100);
    set_var_address(address);
    set_var_dns(dns);
    set_var_gateway(gateway);
    set_var_phonenum(phonenum);
    set_var_warning_tem(warning_tem);

    if(warning_tem != 0)    warning_tem_status = true;
    //读取motor_test页面上一次保存的数据
    load_test_data(&rotational_speed,&rotational_radius);
    set_var_rotational_speed(rotational_speed);
    set_var_rotational_radius(rotational_radius);

    //读取测试界面上一次保存的数据
    load_test_params(&test_ccw_time,&test_wait_time_1,&test_cw_time,&test_wait_time_2,&test_sample_time);
    set_var_test_ccw_time(test_ccw_time);
    set_var_test_wait_time_1(test_wait_time_1);
    set_var_test_cw_time(test_cw_time);
    set_var_test_wait_time_2(test_wait_time_2);
    set_var_test_sample_time(test_sample_time);

    lv_obj_add_flag(objects.tabview, LV_OBJ_FLAG_HIDDEN);   // 隐藏 Tabview
    uint32_t tab_count = lv_tabview_get_tab_count(objects.tabview);

    for(uint32_t i = 0; i < tab_count; i++) {
        lv_tabview_set_act(objects.tabview, i, LV_ANIM_OFF); // 强制创建页面
    }

    lv_tabview_set_act(objects.tabview, 0, LV_ANIM_OFF);    // 切回默认页
    lv_obj_clear_flag(objects.tabview, LV_OBJ_FLAG_HIDDEN); // 显示 Tabview

    init_temp_chart();

    load_logs_from_file(restore_log_cb);    // 恢复采样日志
}

void restore_log_cb(const char *msg)
{
    add_log_label_only(objects.sampling_frequency_container, msg);
}

void show_startup_screen(void)
{
    lv_obj_t * scr = lv_obj_create(NULL);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // 背景图片
    lv_obj_t * bg = lv_img_create(scr);
    lv_obj_set_pos(bg, 0, 0);
    lv_obj_set_size(bg, 1024, 768);
    lv_img_set_src(bg, &img_background3);

    // Logo 文字
    lv_obj_t * logo = lv_label_create(scr);
    lv_label_set_text(logo, "AI煤灰自动取样系统 starting...");
    lv_obj_set_style_text_color(logo, lv_color_white(), 0);
    lv_obj_set_style_text_font(logo, &ui_font_36, 0);
    lv_obj_align(logo, LV_ALIGN_TOP_MID, 0, 60);

    // 公司logo
    lv_obj_t * company_logo = lv_img_create(scr);
    lv_img_set_src(company_logo, &img_bigcompany_logo);
    lv_obj_align(company_logo, LV_ALIGN_CENTER, 0, 0);

    // 加载到屏幕
    lv_scr_load(scr);

    // 创建定时器
    lv_timer_create(check_time_and_update_cb, 2000, NULL); 
}

void check_time_and_update_cb(lv_timer_t *timer) 
{
    (void) timer;

    // 获取 last_time（可以是保存的时间戳，或者第一次启动时的时间）
    // char last_time_str[20];
    // load_last_time(last_time_str, sizeof(last_time_str));

    // // 当前时间
    // time_t rawtime;
    // struct tm * timeinfo;
    // char current_time_str[20];

    // time(&rawtime);
    // timeinfo = localtime(&rawtime);
    // strftime(current_time_str, sizeof(current_time_str), "%Y.%m.%d %H:%M", timeinfo);

    // // 如果当前时间比 last_time 晚，启动定时器进入主界面
    // if (strcmp(current_time_str, last_time_str) > 0) 
    // {


        lv_timer_create(one_shot_show_main_cb, 5000, NULL); // 启动进入主界面的定时器
        save_last_time();   // 保存这次进入系统的时间
        lv_timer_create(update_time_cb, 1000, NULL);  // 每秒更新时间显示
        lv_timer_del(timer);    // 删除当前定时器
    // }
}

// 定时器回调（3秒后执行）
void one_shot_show_main_cb(lv_timer_t * t)
{
    lv_scr_load(objects.main_page);
    lvgl_data_init();  // 主界面加载后初始化数据
    lv_timer_del(t);    // 删除当前定时器
}

void init_temp_chart(void)
{
    if (!objects.tem_chart) return;

    // 设置 chart 类型为折线图
    lv_chart_set_type(objects.tem_chart, LV_CHART_TYPE_LINE);

    // 点数，每2分钟一个点，720点
    lv_chart_set_point_count(objects.tem_chart, 720);

    // Y轴范围 20~90℃ (乘10保留一位小数)
    lv_chart_set_range(objects.tem_chart, LV_CHART_AXIS_PRIMARY_Y, 200, 900);

    // 添加温度曲线
    if (!temp_series) {
        temp_series = lv_chart_add_series(objects.tem_chart, lv_palette_main(LV_PALETTE_BLUE), LV_CHART_AXIS_PRIMARY_Y);
    }

    // 初始化为无效点
    int point_count = lv_chart_get_point_count(objects.tem_chart);
    for (int i = 0; i < point_count; i++) {
        lv_chart_set_value_by_id(objects.tem_chart, temp_series, i, LV_CHART_POINT_NONE);
    }

    lv_obj_t *parent = lv_obj_get_parent(objects.tem_chart);

    // chart 内部绘图区域高度
    lv_coord_t chart_h   = lv_obj_get_height(objects.tem_chart);
    lv_coord_t pad_top    = lv_obj_get_style_pad_top(objects.tem_chart, 0);
    lv_coord_t pad_bottom = lv_obj_get_style_pad_bottom(objects.tem_chart, 0);
    lv_coord_t chart_inner_h = chart_h - pad_top - pad_bottom;

    // X轴时间刻度 0h, 6h, 12h, 18h, 24h
    lv_coord_t chart_w = lv_obj_get_width(objects.tem_chart);
    for (int i = 0; i <= 4; i++) {
        const char *txt = i == 0 ? "0:00" : i == 1 ? "6:00" : i == 2 ? "12:00" : i == 3 ? "18:00" : "24:00";
        lv_obj_t *label = lv_label_create(parent);
        lv_label_set_text(label, txt);
        // 横向坐标从左到右，纵向在 chart 底部对齐
        lv_obj_align(label, LV_ALIGN_TOP_LEFT,
                     73 + i * chart_w / 4,
                     pad_top + chart_inner_h);
    }

    // Y轴温度刻度 20~90℃ 每10℃一个
    for (int i = 0; i <= 7; i++) {
        int temp = 20 + i * 10; // 20,30,...,90
        lv_obj_t *label = lv_label_create(parent);
        lv_label_set_text_fmt(label, "%d", temp);
        lv_coord_t y = pad_top + chart_inner_h * (90 - temp) / (90 - 20);
        lv_obj_align(label, LV_ALIGN_TOP_LEFT, 73 - 40, y);
    }

    // 刷新 chart
    lv_chart_refresh(objects.tem_chart);
}
