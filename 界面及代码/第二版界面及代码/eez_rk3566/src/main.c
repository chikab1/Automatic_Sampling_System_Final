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
float get_driver_temperature();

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
    if (gpio_init(&dir_gpio, "gpiochip3", 6) < 0) sample_motor_status = false;      // GPIO3_A5
    if (gpio_init(&en_gpio, "gpiochip3", 7) < 0) sample_motor_status = false;       // GPIO3_A6
    int fd = open_serial(serial_device, 9600);
    if(fd >= 0) rotate_motor_status = true;
    else rotate_motor_status = false;
    close_serial(fd); 

    // I2C_Init();

    lv_init();
    printf("LVGL 初始化完成\n"); 
    hal_init(1024, 768);
    ui_init();
    printf("UI 初始化完成\n");

    // manual_timer_init();
    /*      线程开启        */
    // 创建 I2C 读取线程
    pthread_t temp_thread;
    pthread_create(&temp_thread, NULL, i2c_thread_func, NULL);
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

void *i2c_thread_func(void *arg)    // 【修改】实际上现在是DS18B20驱动读取线程
{
    (void)arg;
    static bool alert_sent = false; // 是否已经发送过高温预警

    while (1) {
        // 1. 从内核驱动文件读取温度
        float current_temp = get_driver_temperature();

        // 2. 判断读取是否有效 (驱动里出错我们设为了 -999.0)
        // DS18B20 工作范围通常 > -55度，所以大于 -100 认为有效
        if (current_temp > -100.0f) {
            g_temperature = current_temp;
            g_temp_valid = true;
            
            // --- 保留你原来的报警逻辑 ---
            if (warning_tem != 0 && warning_tem_status)
            {
                const char* phone_in = get_var_phonenum();
                
                // 触发高温预警
                if (g_temperature > warning_tem && !alert_sent) {
                    char msg[128];
                    snprintf(msg, sizeof(msg),
                             "温度预警，温度高于设定的%.1f℃，当前温度为%.1f℃",
                             warning_tem, g_temperature);
                    // 假设 send_sms_async 是你外部定义的函数，这里直接调用
                    send_sms_async(phone_in, msg);
                    alert_sent = true;            // 标记已发送
                } 
                // 温度恢复正常
                else if (g_temperature <= warning_tem && alert_sent) {
                    char msg[128];
                    snprintf(msg, sizeof(msg),
                             "温度已恢复，当前温度%.1f℃，低于设定的%.1f℃",
                             g_temperature, warning_tem);
                    send_sms_async(phone_in, msg);
                    alert_sent = false;           // 重置标志
                }
            }
            // -------------------------

        } else {
            // 读取失败 (驱动未加载或传感器断开)
            g_temp_valid = false;
            // 可以在这里打印调试信息，比如 printf("读取温度失败，请检查驱动\n");
        }

        sleep(1); // 每1s读取一次，驱动读取文件不耗CPU，这很安全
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
            sleep(1); // 每1s检测一次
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

    // ================= 1. 准备数据 (所有页面通用的数据) =================
    struct tm local;
    pthread_mutex_lock(&time_mutex);
    local = g_time;
    pthread_mutex_unlock(&time_mutex);

    // ================= 2. 处理多页面标签切换 (随页面变化) =================
    
    // 获取当前页面 ID
    int page = judge_page(lv_screen_active());

    // 定义目标指针
    lv_obj_t *target_date = NULL;
    lv_obj_t *target_time = NULL;
    lv_obj_t *target_rotate_status = NULL;
    lv_obj_t *target_temp = NULL;

    // 根据页面 ID 选择要更新的一组标签
    if (page != SCREEN_ID_NONE) {
        switch (page) {
            case 1: // 1
                target_date = objects.date_1;
                target_time = objects.time_1;
                target_rotate_status = objects.rotate_motor_status_1;
                target_temp = objects.temperature_1;
                break;
            case 2: // 2
                target_date = objects.date_2;
                target_time = objects.time_2;
                target_rotate_status = objects.rotate_motor_status_2;
                target_temp = objects.temperature_2;
                break;
            case 3: // 3
                target_date = objects.date_3;
                target_time = objects.time_3;
                target_rotate_status = objects.rotate_motor_status_3;
                target_temp = objects.temperature_3;
                break;
            case 4: // 4
                target_date = objects.date_4;
                target_time = objects.time_4;
                target_rotate_status = objects.rotate_motor_status_4;
                target_temp = objects.temperature_4;
                break;
            // case SCREEN_ID_PARAMETER_SETTINGS_PAGE: // 6
            //     target_date = objects.date_6;
            //     target_time = objects.time_6;
            //     target_rotate_status = objects.rotate_motor_status_6;
            //     target_temp = objects.temperature_6;
            //     break;
            // case SCREEN_ID_WARNING_PAGE: // 7
            //     target_date = objects.date_7;
            //     target_time = objects.time_7;
            //     target_rotate_status = objects.rotate_motor_status_7;
            //     target_temp = objects.temperature_7;
            //     break;
        }
    }

    // --- 执行标签更新 (仅当指针有效时) ---
    
    if (target_date) {
        char date_buf[32];
        snprintf(date_buf, sizeof(date_buf), "%04d . %02d . %02d", 
                 local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
        lv_label_set_text(target_date, date_buf);
    }

    if (target_time) {
        char time_buf[16];
        snprintf(time_buf, sizeof(time_buf), "%02d : %02d", local.tm_hour, local.tm_min);
        lv_label_set_text(target_time, time_buf);
    }

    if (target_rotate_status) {
        if (rotate_motor_status) {
            lv_obj_set_style_text_color(target_rotate_status, lv_color_hex(0xFFFFFF), 0);
            lv_label_set_text(target_rotate_status, "已就绪");
        } else {
            lv_obj_set_style_text_color(target_rotate_status, lv_color_hex(0xFF0000), 0);
            lv_label_set_text(target_rotate_status, "故障");
        }
    }

    if (target_temp) {
        if (g_temp_valid && g_temperature > 0) {
            char temp_buf[16];
            snprintf(temp_buf, sizeof(temp_buf), "%.1f℃", g_temperature);
            lv_label_set_text(target_temp, temp_buf);
            lv_obj_set_style_text_color(target_temp, lv_color_hex(0xFFFFFF), 0);
        } else {
            lv_label_set_text(target_temp, "error");
            lv_obj_set_style_text_color(target_temp, lv_color_hex(0xFF0000), 0);
        }
    }

}

void lvgl_data_init(void)
{
// 定义旋转电机对象列表
    lv_obj_t *rotate_objs[] = {
        objects.rotate_motor_status_1,
        objects.rotate_motor_status_2,
        objects.rotate_motor_status_3,
        objects.rotate_motor_status_4,
        NULL // 结束标记
    };

    // 定义采样电机对象列表
    lv_obj_t *sample_objs[] = {
        objects.sample_motor_status_1,
        objects.sample_motor_status_2,
        objects.sample_motor_status_3,
        objects.sample_motor_status_4,
        NULL // 结束标记
    };

    // --- 处理旋转电机 ---
    if(rotate_motor_status == false) // 故障
    {
        for(int i = 0; rotate_objs[i] != NULL; i++) {
            if(rotate_objs[i] != NULL) { // 双重保险，防止空指针
                lv_obj_set_style_text_color(rotate_objs[i], lv_color_hex(0xFF0000), 0); // 红色
                lv_label_set_text(rotate_objs[i], "故障");
            }
        }
    }
    else // 正常 (初始化为白色"已就绪")
    {
        for(int i = 0; rotate_objs[i] != NULL; i++) {
            if(rotate_objs[i] != NULL) {
                lv_obj_set_style_text_color(rotate_objs[i], lv_color_hex(0xFFFFFF), 0); // 白色
                lv_label_set_text(rotate_objs[i], "已就绪");
            }
        }
    }

    // --- 处理采样电机 ---
    if(sample_motor_status == false) // 故障
    {
        for(int i = 0; sample_objs[i] != NULL; i++) {
            if(sample_objs[i] != NULL) {
                lv_obj_set_style_text_color(sample_objs[i], lv_color_hex(0xFF0000), 0);
                lv_label_set_text(sample_objs[i], "故障");
            }
        }
    }
    else // 正常
    {
        for(int i = 0; sample_objs[i] != NULL; i++) {
            if(sample_objs[i] != NULL) {
                lv_obj_set_style_text_color(sample_objs[i], lv_color_hex(0xFFFFFF), 0);
                lv_label_set_text(sample_objs[i], "已就绪");
            }
        }
    }

    //读取shift页面上一次保存的数据
    load_shift_data(
        &input_start_time_hour,&input_start_time_min,
        &shift_duration_hour_1,&shift_duration_min_1,
        &shift_duration_hour_2,&shift_duration_min_2,
        &shift_duration_hour_3,&shift_duration_min_3,
        &sample_times_1, &sample_times_2, &sample_times_3,
        &sample_motor_cw_seconds_1, &sample_motor_ccw_seconds_1, 
        unit_motor_cw_seconds_1, unit_motor_ccw_seconds_1,
        &sample_motor_stop_seconds_1, unit_motor_stop_seconds_1
    );

    set_var_input_start_time_hour(input_start_time_hour);   set_var_input_start_time_min(input_start_time_min);
    set_var_shift_duration_hour_1(shift_duration_hour_1);   set_var_shift_duration_min_1(shift_duration_min_1);
    set_var_shift_duration_hour_2(shift_duration_hour_2);   set_var_shift_duration_min_2(shift_duration_min_2);
    set_var_shift_duration_hour_3(shift_duration_hour_3);   set_var_shift_duration_min_3(shift_duration_min_3);
    set_var_sample_times_1(sample_times_1);
    set_var_sample_times_2(sample_times_2);
    set_var_sample_times_3(sample_times_3);
    set_var_sample_motor_ccw_seconds_1(sample_motor_ccw_seconds_1);
    set_var_sample_motor_stop_seconds_1(sample_motor_stop_seconds_1);
    set_var_sample_motor_cw_seconds_1(sample_motor_cw_seconds_1);
    set_var_unit_motor_ccw_seconds_1(unit_motor_ccw_seconds_1);
    set_var_unit_motor_stop_seconds_1(unit_motor_stop_seconds_1);
    set_var_unit_motor_cw_seconds_1(unit_motor_cw_seconds_1);


    // 读取 sample 页面上一次保存的数据
    load_sample_data(
        &unit_bucket_number,
        &auto_start_hour, &auto_start_min,
        &auto_shift_duration_hour,  &auto_shift_duration_min,
        &auto_sample_time,
        &sample_motor_cw_seconds_2, &sample_motor_ccw_seconds_2,
        unit_motor_cw_seconds_2, unit_motor_ccw_seconds_2,
        &sample_motor_stop_seconds_2, unit_motor_stop_seconds_2
    );

    set_var_unit_bucket_number(unit_bucket_number);
    set_var_auto_start_hour(auto_start_hour);                           set_var_auto_start_min(auto_start_min);
    set_var_auto_shift_duration_hour(auto_shift_duration_hour);         set_var_auto_shift_duration_min(auto_shift_duration_min);
    set_var_auto_sample_time(auto_sample_time);
    set_var_sample_motor_ccw_seconds_2(sample_motor_ccw_seconds_2);     set_var_unit_motor_ccw_seconds_2(unit_motor_ccw_seconds_2);
    set_var_sample_motor_cw_seconds_2(sample_motor_cw_seconds_2);       set_var_unit_motor_cw_seconds_2(unit_motor_cw_seconds_2);
    set_var_sample_motor_stop_seconds_2(sample_motor_stop_seconds_2);   set_var_unit_motor_stop_seconds_2(unit_motor_stop_seconds_2);
    //读取communicate页面上一次保存的数据
    load_communicate_data(address,gateway,dns,phonenum,&warning_tem,100);
    set_var_address(address);
    set_var_dns(dns);
    set_var_gateway(gateway);
    set_var_phonenum(phonenum);
    set_var_warning_tem(warning_tem);

    if(warning_tem != 0)    warning_tem_status = true;

    lv_obj_add_flag(objects.tabview, LV_OBJ_FLAG_HIDDEN);   // 隐藏 Tabview
    uint32_t tab_count = lv_tabview_get_tab_count(objects.tabview);

    for(uint32_t i = 0; i < tab_count; i++) {
        lv_tabview_set_act(objects.tabview, i, LV_ANIM_OFF); // 强制创建页面
    }

    lv_tabview_set_act(objects.tabview, 0, LV_ANIM_OFF);    // 切回默认页
    lv_obj_clear_flag(objects.tabview, LV_OBJ_FLAG_HIDDEN); // 显示 Tabview

    load_logs_from_file(restore_log_cb);    // 恢复采样日志
}

void restore_log_cb(const char *msg)
{
    // 1. 检查是否属于【手动操作】
    // 关键词："[手动]" 或者 以前的旧日志可能有 "手动"、"旋转至"
    if (strstr(msg, "[手动]") || strstr(msg, "手动")) 
    {
        add_log_label_only(objects.manual_sampling_container, msg);
    }
    // 2. 检查是否属于【班次取样】
    // 关键词："[班次]" 或者 "第" (比如"第 1 班")
    else if (strstr(msg, "[班次]") || strstr(msg, "班")) 
    {
        add_log_label_only(objects.shift_sampling_container, msg);
    }
    // 3. 检查是否属于【单桶取样】
    // 关键词："[单桶]" 或者 "单桶"
    else if (strstr(msg, "[单桶]")) 
    {
        add_log_label_only(objects.bucket_sampling_container, msg);
    }
    // 4. 如果实在识别不出来，可以选择丢弃，或者默认放到某一个里
    else 
    {
        // 默认放到手动里，或者是系统日志
        // add_log_label_only(objects.manual_sampling_container, msg);
    }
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
    lv_scr_load(objects.shift_sampling_page);
    lvgl_data_init();  // 主界面加载后初始化数据
    lv_timer_del(t);    // 删除当前定时器
}

// 读取内核驱动层温度信息
float get_driver_temperature() 
{
    FILE *fp;
    char path[] = "/sys/kernel/ds18b20_temp";
    char buf[32];
    float temp = -999.0f; // 默认错误值

    // 打开内核驱动创建的文件
    fp = fopen(path, "r");
    if (fp == NULL) {
        return temp; // 返回错误值
    }

    // 读取一行字符串
    if (fgets(buf, sizeof(buf), fp) != NULL) {
        // 将字符串转换为浮点数
        temp = strtof(buf, NULL);
    }

    fclose(fp);
    return temp;
}
