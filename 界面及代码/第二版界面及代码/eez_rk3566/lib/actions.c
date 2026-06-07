#include "actions.h"
#include "main.h"

volatile bool motor_thread_stop_flag = true;   //线程标志
bool shift_setting_flag = false;
int32_t sample_motor_flag = 0; // 0电机空闲中 ， 1电机运行中
int32_t rotate_motor_flag =0; // 0电机空闲中 ， 1电机运行中

volatile int target_manual_bucket = 1;

#define BARREL_STATUS_IDLE 0 
#define BARREL_STATUS_ING  1 
#define BARREL_STATUS_FULL 2

motor_status_t status;  // 用来接收电机状态的结构体

void *motor_thread_func(void *arg); // 声明电机线程函数
extern void *motor_schedule_thread_func(void *arg);  // 声明线程函数
void *motor_sample_thread_func(void *arg);

#define SOURCE_SHIFT_PAGE  1
#define SOURCE_BUCKET_PAGE 2
// 全局变量，记录警告来源
static int g_warning_source_id = SOURCE_SHIFT_PAGE;

// 定时器处理函数声明
// static uint32_t manual_time_cw = 0;
// static uint32_t manual_time_ccw = 0;
// static lv_timer_t *manual_timer_cw = NULL;
// static lv_timer_t *manual_timer_ccw = NULL;

#define MAX_SAMPLES 20

// --- 用于记录手动操作开始时间的变量 ---
static struct timeval manual_start_tv; 
static int manual_op_type = 0; // 0:无, 1:取灰(正转), 2:清灰(反转)

// --- 获取当前时间字符串  ---
void get_current_time_str(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(buffer, size, "%H:%M:%S", t);
}

// 更新UI并且保存日志
void add_log_to_container(lv_obj_t * container, const char *message)
{
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char time_buf[32];
    strftime(time_buf, sizeof(time_buf), "[%Y.%m.%d %H:%M] ", tm_info);

    char full_msg[256];
    snprintf(full_msg, sizeof(full_msg), "%s%s", time_buf, message);

    // 创建新的 label
    lv_obj_t *label = lv_label_create(container);
    lv_label_set_text(label, full_msg);
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(label, lv_obj_get_width(container));
    lv_obj_set_style_text_font(label, &ui_font_24, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_margin_bottom(label, 5, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 将 label 移动到最前面（顶部）
    lv_obj_move_to_index(label, 0);

    // 限制最大日志数为 100（删除最后一个，即最旧的）
    uint32_t count = lv_obj_get_child_cnt(container);
    if (count > 500) {
        lv_obj_t *last = lv_obj_get_child(container, count - 1);
        lv_obj_del(last);
    }

    // 滚动到顶部显示最新日志
    lv_obj_scroll_to_y(container, 0, LV_ANIM_OFF);

    // 保存日志到文件
    save_logs_to_file(full_msg);
}

// 单纯只在 UI 上显示，不保存
void add_log_label_only(lv_obj_t * container, const char *full_msg)
{
    lv_obj_t *label = lv_label_create(container);
    lv_label_set_text(label, full_msg);
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(label, lv_obj_get_width(container));
    lv_obj_set_style_text_font(label, &ui_font_24, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_margin_bottom(label, 5, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_move_to_index(label, 0);

    uint32_t count = lv_obj_get_child_cnt(container);
    if (count > 500) {
        lv_obj_t *last = lv_obj_get_child(container, count - 1);
        lv_obj_del(last);
    }

    lv_obj_scroll_to_y(container, 0, LV_ANIM_OFF);
}


//用于判断跳转前是在哪个页面（已修改）
int judge_page(lv_obj_t *obj)
{
    while (obj != NULL) {
        if (obj == objects.shift_sampling_page) {
            return 1; // 1
        } 
        else if (obj == objects.bucket_sampling_page) {
            return 2; // 2
        } 
        else if (obj == objects.manual_sampling_page) {
            return 3; // 3
        } 
        else if (obj == objects.communicate_setting_page) {
            return 4; // 4
        } 
        else if (obj == objects.historical_record_page) {
            return 5; // 5
        } 
        else if (obj == objects.parameter_settings_page) {
            return 6; // 6
        } 
        else if (obj == objects.warning_page) {
            return 7; // 7
        }
        
        obj = lv_obj_get_parent(obj);
    }

    return SCREEN_ID_NONE; // 返回 0
}

//跳转到警告页面
void show_warning_page(const char *msg, int source_id) 
{
    g_warning_source_id = source_id; // 记住来源
    lv_label_set_text(objects.warning_l, msg);
    lv_scr_load(objects.warning_page);
}

/*        读取dropdown里的s m h以后转换为s（已修改）          */
int get_seconds_from_str(const char *unit_str) 
{
    if (unit_str == NULL) return 60; // 默认分钟
    if (strcmp(unit_str, "h") == 0) return 3600;
    if (strcmp(unit_str, "m") == 0) return 60;
    if (strcmp(unit_str, "s") == 0) return 1;
    return 60; // 默认
}

void action_back_page(lv_event_t * e)       // 警告页面返回（已修改）
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_PRESSED)
    {
        // 根据来源 ID 跳回不同的页面
        if (g_warning_source_id == SOURCE_SHIFT_PAGE) {
            lv_screen_load(objects.parameter_settings_page); 
        } 
        else if (g_warning_source_id == SOURCE_BUCKET_PAGE) {
            lv_screen_load(objects.bucket_sampling_page); 
        }
        else {
            // 兜底跳转
            lv_screen_load(objects.parameter_settings_page); 
        }
    }
}

/*                  用于各个页面的保存设置                                          */
void action_save_setting_func(lv_event_t * e) 
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);
    lv_obj_t *parent = lv_obj_get_parent(obj);      //得到当前页面
    if(code == LV_EVENT_PRESSED)    //检测到是按钮按下
    {
if(obj == objects.btn_save_shift_setting || (obj == objects.btn_start_all && shift_setting_flag == false))      
        {
            // 1. 读取参数 (保持不变)
            input_start_time_hour = get_var_input_start_time_hour();
            input_start_time_min = get_var_input_start_time_min();

            shift_duration_hour_1 = get_var_shift_duration_hour_1();    shift_duration_min_1 = get_var_shift_duration_min_1();
            shift_duration_hour_2 = get_var_shift_duration_hour_2();    shift_duration_min_2 = get_var_shift_duration_min_2();
            shift_duration_hour_3 = get_var_shift_duration_hour_3();    shift_duration_min_3 = get_var_shift_duration_min_3();
            
            sample_times_1 = get_var_sample_times_1();
            sample_times_2 = get_var_sample_times_2();
            sample_times_3 = get_var_sample_times_3();
            
            sample_motor_ccw_seconds_1 = get_var_sample_motor_ccw_seconds_1();
            sample_motor_stop_seconds_1 = get_var_sample_motor_stop_seconds_1();
            sample_motor_cw_seconds_1  = get_var_sample_motor_cw_seconds_1();
            
            strcpy(unit_motor_ccw_seconds_1, get_var_unit_motor_ccw_seconds_1());
            strcpy(unit_motor_stop_seconds_1, get_var_unit_motor_stop_seconds_1());
            strcpy(unit_motor_cw_seconds_1, get_var_unit_motor_cw_seconds_1());

            // --------------------------------------------------------
            // 校验一：基础格式 (0-23, 0-59)
            // --------------------------------------------------------
            bool format_err = false;
            
            // 检查开始时间
            if (input_start_time_hour < 0 || input_start_time_hour > 23 || 
                input_start_time_min < 0 || input_start_time_min > 59) format_err = true;

            // 检查时长 (时长可以很大，但分钟不能超59，且不能全是0)
            if (shift_duration_min_1 > 59 || shift_duration_min_2 > 59 || shift_duration_min_3 > 59) format_err = true;
            
            // 检查是否有班次时长为0 (至少1分钟)
            if ((shift_duration_hour_1 == 0 && shift_duration_min_1 == 0) ||
                (shift_duration_hour_2 == 0 && shift_duration_min_2 == 0) ||
                (shift_duration_hour_3 == 0 && shift_duration_min_3 == 0)) format_err = true;

            // 检查次数
            if (sample_times_1 <= 0 || sample_times_2 <= 0 || sample_times_3 <= 0) format_err = true;

            if (format_err) {
                shift_setting_flag = false;
                show_warning_page("警告：参数无效！\n请检查时间格式与取样次数", SOURCE_SHIFT_PAGE);
                return;
            }

            // --------------------------------------------------------
            // 校验二：总时长限制 (不能超过24小时)
            // --------------------------------------------------------
            int total_min_1 = shift_duration_hour_1 * 60 + shift_duration_min_1;
            int total_min_2 = shift_duration_hour_2 * 60 + shift_duration_min_2;
            int total_min_3 = shift_duration_hour_3 * 60 + shift_duration_min_3;
            
            if (total_min_1 + total_min_2 + total_min_3 > 1440) {
                shift_setting_flag = false;
                show_warning_page("警告：总时长超限！\n三班总和不能超过24小时", SOURCE_SHIFT_PAGE);
                return;
            }

            // --------------------------------------------------------
            // 校验三：时间容量 (取样能不能做完)
            // --------------------------------------------------------
            bool time_not_enough = false;
            
            // 计算单次完整动作耗时(秒)
            int u_ccw  = get_seconds_from_str(unit_motor_ccw_seconds_1);
            int u_stop = get_seconds_from_str(unit_motor_stop_seconds_1);
            int u_cw   = get_seconds_from_str(unit_motor_cw_seconds_1);
            uint32_t one_loop_sec = (sample_motor_ccw_seconds_1 * u_ccw) + 
                                    (sample_motor_stop_seconds_1 * u_stop) + 
                                    (sample_motor_cw_seconds_1  * u_cw);

            // 分别检查三个班次
            if ((uint64_t)one_loop_sec * sample_times_1 > (uint64_t)total_min_1 * 60) time_not_enough = true;
            if ((uint64_t)one_loop_sec * sample_times_2 > (uint64_t)total_min_2 * 60) time_not_enough = true;
            if ((uint64_t)one_loop_sec * sample_times_3 > (uint64_t)total_min_3 * 60) time_not_enough = true;

            if (time_not_enough) {
                shift_setting_flag = false;
                show_warning_page("警告：运行时间不足！\n取样总耗时超出班次时长", SOURCE_SHIFT_PAGE);
                return;
            }

            // --------------------------------------------------------
            // 保存
            // --------------------------------------------------------
            shift_setting_flag = true;
            save_shift_data(
                input_start_time_hour, input_start_time_min,
                shift_duration_hour_1, shift_duration_min_1,
                shift_duration_hour_2, shift_duration_min_2,
                shift_duration_hour_3, shift_duration_min_3,
                sample_times_1, sample_times_2, sample_times_3,
                sample_motor_cw_seconds_1, sample_motor_ccw_seconds_1, 
                unit_motor_cw_seconds_1, unit_motor_ccw_seconds_1,
                sample_motor_stop_seconds_1, unit_motor_stop_seconds_1
            );
            lv_screen_load(objects.shift_sampling_page);
        }
        else if(obj == objects.btn_save_communicate_setting)        //communicate_setting_page页面保存（不需要修改）
        {
            strcpy(address, get_var_address());
            strcpy(dns, get_var_dns());
            strcpy(gateway, get_var_gateway());
            strcpy(phonenum, get_var_phonenum());
            warning_tem = get_var_warning_tem();

            if(warning_tem != 0)    warning_tem_status = true;

            save_communicate_data(address,gateway,dns,phonenum,warning_tem);
        }

        if(obj == objects.btn_start_all && shift_setting_flag == true)  // shift_sampling_page页面开始取样按键，不做修改
        {
            // 启动周期取样线程
            int unit_sec_ccw = get_seconds_from_str(unit_motor_ccw_seconds_1);
            int unit_sec_cw  = get_seconds_from_str(unit_motor_cw_seconds_1);
            int unit_sec_stop = get_seconds_from_str(unit_motor_stop_seconds_1);
            int total_work = (sample_motor_ccw_seconds_1 * unit_sec_ccw)
                        + (sample_motor_stop_seconds_1 * unit_sec_stop)
                        + (sample_motor_cw_seconds_1  * unit_sec_cw);
               
            if(sample_motor_flag == 0 && rotate_motor_flag == 0)    //两个电机均空闲时可进入
            {
                // 1. 开始按钮：变绿 (0x4CAF50) + 不可点击
                lv_obj_set_style_bg_color(objects.btn_start_all, lv_color_hex(0x4CAF50), LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_clear_flag(objects.btn_start_all, LV_OBJ_FLAG_CLICKABLE);
                lv_obj_add_state(objects.btn_auto_start, LV_STATE_DISABLED);

                // 2. 取桶按钮：全部禁用 (变灰)
                lv_obj_add_state(objects.btn_takebucket_1, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_takebucket_2, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_takebucket_3, LV_STATE_DISABLED);

                // 3. 手动页面:全部禁用
                lv_obj_add_state(objects.btn_bucket_1, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_bucket_2, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_bucket_3, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_sample_motor_stop, LV_STATE_DISABLED);

                motor_thread_stop_flag = false;
                pthread_t motor_schedule_thread;
                int ret = pthread_create(&motor_schedule_thread, NULL, motor_schedule_thread_func, NULL);
                if (ret != 0) {
                    printf("❌ 创建周期取样线程失败！错误码：%d\n", ret);
                    ui_reset_shift_buttons_callback(NULL);
                } else {
                    printf("✅ 成功创建周期取样线程\n");
                }
            }
        }

        if(obj == objects.btn_stop_all)     // shift_sampling_page页面停止取样按键，不做修改
        {
            motor_thread_stop_flag = true;
            sample_motor_flag = 0;
            rotate_motor_flag = 0;
            sample_motor_stop();        //关闭取样电机
            // motor_pause();              //停止旋转电机
            ui_reset_shift_buttons_callback(NULL);
        }
    }
}

// 线程 1: 取特定桶的线程
void *take_bucket_thread_func(void *arg)
{
    // 1. 获取目标桶号 (从全局变量读取)
    int target = target_manual_bucket;
    
    printf(">> [换桶线程] 启动，目标: %d 号桶\n", target);

    // 2. 安全检查：停止采样电机，确保转盘电机空闲
    sample_motor_stop(); 
    
    // 如果转盘正在运行，先让它停下来
    motor_get_status(&status);
    if (status.work_status != 0x20) // 0x20 为停止/就绪状态
    {
        motor_pause(); 
        // 等待停稳
        for(int i=0; i<50; i++) { // 最多等5秒
            motor_get_status(&status);
            if (status.work_status == 0x20) break;
            usleep(100000);
        }
    }

    // 3. 【核心动作】机械回零

    motor_go_home(15000, MOTOR_HOME_FORWARD); 
    usleep(200000); // 等待指令发送

    // 轮询等待回零完成
    while(1)
    {
        motor_get_status(&status);
        if (status.work_status == 0x20) break; // 回零完成
        // if (motor_thread_stop_flag) pthread_exit(NULL); // 如果需要支持中途停止
        usleep(100000); 
    }

    // 4. 【核心动作】根据桶号旋转
    // 逻辑：1号桶=0度，2号桶=120度，3号桶=240度
    int angle = 0;
    if (target == 2) angle = 120;
    if (target == 3) angle = 240;

    if (angle > 0) 
    {
        motor_move_incremental(15000, angle);
        usleep(200000);

        // 等待旋转完成
        while(1) 
        {
            motor_get_status(&status);
            if (status.work_status == 0x20) break;
            usleep(100000);
        }
    } 
    else 
    {
        // 目标是1号桶，回零后就是1号桶，不需要额外旋转
        // printf(">> 已位于 1 号桶 (零位)\n");
    }

    // 5. 结束
    char log_buf[128];
    snprintf(log_buf, 128, "[手动] 已旋转至 %d 号桶", target);
    add_log_to_container(objects.manual_sampling_container, log_buf);

    lv_async_call(ui_enable_buttons_callback, NULL);
    
    pthread_exit(NULL);
}

// 线程 2: 复位/停止线程 
void *reset_bucket_thread_func(void *arg)
{
    // 1. 设置标志位，停止自动取样逻辑
    motor_thread_stop_flag = true;
    // 停止取样电机 (防止正在取样时旋转)
    sample_motor_stop(); 
    
    // 检查转盘电机状态
    if(rotate_motor_flag == 1) {
        motor_get_status(&status);
        if (status.work_status != 0x20) // 如果转盘正在旋转
        {
            motor_pause(); // 发送停止/暂停指令
            while(1)
            {
                motor_get_status(&status);
                if (status.work_status == 0x20) break;
                usleep(200000); // 等待一小会儿让它停稳
            }
            
        }
    }
    rotate_motor_flag = 0;

    // 2. 发送回零指令
    motor_go_home(10000, MOTOR_HOME_FORWARD);
    
    usleep(50000); // 等待指令发出

    // 3. 轮询等待回零完成
    while (1)
    {
        motor_get_status(&status);
        if (status.work_status == 0x20) break; // 0x20: 电机停止/就绪
        usleep(100000); // 100ms 查询一次
    }

    // 4. 完成提示

    char log_buf[128];
    snprintf(log_buf, 128, "[手动] 取桶完成");
    add_log_to_container(objects.manual_sampling_container, log_buf);

    lv_async_call(ui_restore_take_buttons_callback, NULL);

    pthread_exit(NULL);
}

// 桶1/桶2/桶3选择切换按钮
void action_change_bucket(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);

    if(code == LV_EVENT_PRESSED)
    {
        lv_color_t color_red = lv_color_hex(0xFFA500);  // 橙色
        lv_color_t color_blue = lv_color_hex(0x2196f3); // 蓝色

        // 锁定按钮
        lv_obj_add_state(objects.btn_takebucket_1, LV_STATE_DISABLED);
        lv_obj_add_state(objects.btn_takebucket_2, LV_STATE_DISABLED);
        lv_obj_add_state(objects.btn_takebucket_3, LV_STATE_DISABLED);

        lv_obj_add_state(objects.btn_start_all, LV_STATE_DISABLED);
        lv_obj_add_state(objects.btn_auto_start, LV_STATE_DISABLED);

        lv_obj_add_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);
        lv_obj_add_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);
        lv_obj_add_state(objects.btn_sample_motor_stop, LV_STATE_DISABLED);

        // 1. 找出谁被按下了
        if (obj == objects.btn_bucket_1) {
            target_manual_bucket = 1;
            
            // 桶1：变红 + 不可点击 (但不变灰)
            lv_obj_set_style_bg_color(objects.btn_bucket_1, color_red, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_clear_flag(objects.btn_bucket_1, LV_OBJ_FLAG_CLICKABLE); 
            
            // 其他：设为 Disabled (自动变灰 + 不可点击)
            lv_obj_set_style_bg_color(objects.btn_bucket_2, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_state(objects.btn_bucket_2, LV_STATE_DISABLED);
            lv_obj_set_style_bg_color(objects.btn_bucket_3, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_state(objects.btn_bucket_3, LV_STATE_DISABLED);
        } 
        else if (obj == objects.btn_bucket_2) {
            target_manual_bucket = 2;
            
            // 桶2：变红 + 不可点击
            lv_obj_set_style_bg_color(objects.btn_bucket_2, color_red, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_clear_flag(objects.btn_bucket_2, LV_OBJ_FLAG_CLICKABLE);
            
            // 其他：变灰
            lv_obj_set_style_bg_color(objects.btn_bucket_1, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_state(objects.btn_bucket_1, LV_STATE_DISABLED);
            lv_obj_set_style_bg_color(objects.btn_bucket_3, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_state(objects.btn_bucket_3, LV_STATE_DISABLED);
        } 
        else if (obj == objects.btn_bucket_3) {
            target_manual_bucket = 3;
            
            // 桶3：变红 + 不可点击
            lv_obj_set_style_bg_color(objects.btn_bucket_3, color_red, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_clear_flag(objects.btn_bucket_3, LV_OBJ_FLAG_CLICKABLE);
            
            // 其他：变灰
            lv_obj_set_style_bg_color(objects.btn_bucket_1, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_state(objects.btn_bucket_1, LV_STATE_DISABLED);
            lv_obj_set_style_bg_color(objects.btn_bucket_2, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_state(objects.btn_bucket_2, LV_STATE_DISABLED);
        }

        // 2. 启动线程
        pthread_t thread_id;
        int ret = pthread_create(&thread_id, NULL, take_bucket_thread_func, NULL);
        if (ret == 0) {
            pthread_detach(thread_id); 
        } else {
            printf("错误: 创建换桶线程失败\n");
            ui_enable_buttons_callback(NULL); // 失败立即恢复
        }
    }
}


// ==========================================
// 按钮回调函数 (保持不变，只负责创建线程)
// ==========================================
void action_take_bucket(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_PRESSED)
    {
        // 1. 定义颜色
        lv_color_t color_red = lv_color_hex(0xef5350);

        // --- A. 锁定当前页面的“取桶”按钮 (变红 + 不可点) ---
        lv_obj_set_style_bg_color(objects.btn_takebucket_1, color_red, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(objects.btn_takebucket_2, color_red, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(objects.btn_takebucket_3, color_red, LV_PART_MAIN | LV_STATE_DEFAULT);

        lv_obj_clear_flag(objects.btn_takebucket_1, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_clear_flag(objects.btn_takebucket_2, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_clear_flag(objects.btn_takebucket_3, LV_OBJ_FLAG_CLICKABLE);

        // --- B. 锁定“班次取样”页面 (变灰 Disabled) ---
        lv_obj_add_state(objects.btn_start_all, LV_STATE_DISABLED);
        lv_obj_add_state(objects.btn_stop_all, LV_STATE_DISABLED);

        // --- C. 锁定“单桶取样”页面 (变灰 Disabled) ---
        lv_obj_add_state(objects.btn_auto_start, LV_STATE_DISABLED);
        lv_obj_add_state(objects.btn_auto_stop, LV_STATE_DISABLED);

        // --- D. 锁定“手动页面”的桶选择 (变灰 Disabled) ---
        lv_obj_add_state(objects.btn_bucket_1, LV_STATE_DISABLED);
        lv_obj_add_state(objects.btn_bucket_2, LV_STATE_DISABLED);
        lv_obj_add_state(objects.btn_bucket_3, LV_STATE_DISABLED);

        // --- E. 锁定“手动页面”的电机操作 (变灰 Disabled) ---
        lv_obj_add_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);
        lv_obj_add_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);
        lv_obj_add_state(objects.btn_sample_motor_stop, LV_STATE_DISABLED);

        // 4. 创建复位/取桶线程
        pthread_t thread_reset;
        int ret = pthread_create(&thread_reset, NULL, reset_bucket_thread_func, NULL);
        if (ret == 0) {
            pthread_detach(thread_reset);
        } else {
            printf("错误：无法创建复位线程\n");
            // 失败时立即恢复，防止死锁
            lv_async_call(ui_restore_take_buttons_callback, NULL);
        }
    }
}

// 关机和重启（已修改）
void action_user_shutdown_reboot(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);
    if(code == LV_EVENT_PRESSED)
    {
        if(obj == objects.btn_user_reboot || obj == objects.btn_user_reboot_1 || obj == objects.btn_user_reboot_2 || obj == objects.btn_user_reboot_3 || obj == objects.btn_user_reboot_4)
        {
            // save_logs_to_json();
            system("reboot");
        }
        else if(obj == objects.btn_user_shutdown || obj == objects.btn_user_shutdown_1 || obj == objects.btn_user_shutdown_2 || obj == objects.btn_user_shutdown_3 || obj == objects.btn_user_shutdown_4)
        {
            // save_logs_to_json();
            system("shutdown -h now");
        }
    }
}

void action_btn_factory_reset(lv_event_t * e)   //恢复出厂设置(已修改)
{
    (void)e;
    //初始化shift页面数据
    save_shift_data(
        2, 0,
        4, 0,
        4, 0,
        4, 0,
        10, 10, 10, 
        3, 7, "m", "m", 10, "s"
    );
    set_var_input_start_time_hour(2);   set_var_input_start_time_min(0);
    set_var_shift_duration_hour_1(4);   set_var_shift_duration_min_1(0);
    set_var_shift_duration_hour_1(4);   set_var_shift_duration_min_1(0);
    set_var_shift_duration_hour_1(4);   set_var_shift_duration_min_1(0);
    set_var_sample_times_1(4);
    set_var_sample_times_2(4);
    set_var_sample_times_3(4);
    set_var_sample_motor_ccw_seconds_1(3);
    set_var_sample_motor_stop_seconds_1(10);
    set_var_sample_motor_cw_seconds_1(7);
    set_var_unit_motor_ccw_seconds_1("m");
    set_var_unit_motor_stop_seconds_1("s");
    set_var_unit_motor_cw_seconds_1("m");
    //初始化sample页面数据
    save_sample_data(
        1,
        12, 0,
        4, 0,
        10,
        3, 7, "m", "m", 10, "s"
    );
    set_var_unit_bucket_number(1);
    set_var_auto_start_hour(12);                           set_var_auto_start_min(0);
    set_var_auto_shift_duration_hour(4);         set_var_auto_shift_duration_min(0);
    set_var_auto_sample_time(10);
    set_var_sample_motor_ccw_seconds_2(3);
    set_var_sample_motor_stop_seconds_2(10);
    set_var_sample_motor_cw_seconds_2(7);
    set_var_unit_motor_ccw_seconds_2("m");
    set_var_unit_motor_stop_seconds_2("s");
    set_var_unit_motor_cw_seconds_2("m");
    //初始化communicate页面数据
    save_communicate_data("","","","",50);
    set_var_address("");
    set_var_dns("");
    set_var_gateway("");
    set_var_phonenum("");
    set_var_warning_tem(50);
}

//  手动取样页面取样三个按钮按键功能（已修改）
void action_btn_sample_motor(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);

    if(code == LV_EVENT_PRESSED)
    {
        // 定义颜色变量
        lv_color_t color_red = lv_color_hex(0x4CAF50);
        lv_color_t color_blue = lv_color_hex(0x2196f3);

        // ------------------ 手动取灰 (正转) 开始 ------------------
        if(obj == objects.btn_sample_motor_cw && sample_motor_flag == 0)
        {
            sample_motor_flag = 1;
            manual_op_type = 1; // 标记为取灰
            gettimeofday(&manual_start_tv, NULL); 
            
            // 1. 锁定正反转按钮 (移除点击标志，不可点击但不变灰)
            lv_obj_clear_flag(objects.btn_sample_motor_cw, LV_OBJ_FLAG_CLICKABLE);
            // lv_obj_clear_flag(objects.btn_sample_motor_ccw, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);

            // 2. 设置颜色：当前按钮变红，另一个保持蓝
            lv_obj_set_style_bg_color(objects.btn_sample_motor_cw, color_red, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(objects.btn_sample_motor_ccw, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);

            lv_obj_add_state(objects.btn_bucket_1, LV_STATE_DISABLED);
            lv_obj_add_state(objects.btn_bucket_2, LV_STATE_DISABLED);
            lv_obj_add_state(objects.btn_bucket_3, LV_STATE_DISABLED);

            lv_obj_add_state(objects.btn_takebucket_1, LV_STATE_DISABLED);
            lv_obj_add_state(objects.btn_takebucket_2, LV_STATE_DISABLED);
            lv_obj_add_state(objects.btn_takebucket_3, LV_STATE_DISABLED);

            lv_obj_add_state(objects.btn_start_all, LV_STATE_DISABLED);
            lv_obj_add_state(objects.btn_auto_start, LV_STATE_DISABLED);
            
            sample_motor_cw();
        }
        // ------------------ 手动清灰 (反转) 开始 ------------------
        else if(obj == objects.btn_sample_motor_ccw && sample_motor_flag == 0)   
        {
            sample_motor_flag = 1;
            manual_op_type = 2; // 标记为清灰
            gettimeofday(&manual_start_tv, NULL); 
            
            // 1. 锁定正反转按钮
            // lv_obj_clear_flag(objects.btn_sample_motor_cw, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);
            lv_obj_clear_flag(objects.btn_sample_motor_ccw, LV_OBJ_FLAG_CLICKABLE);

            // 2. 设置颜色：当前按钮变红，另一个保持蓝
            lv_obj_set_style_bg_color(objects.btn_sample_motor_cw, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(objects.btn_sample_motor_ccw, color_red, LV_PART_MAIN | LV_STATE_DEFAULT);

            lv_obj_add_state(objects.btn_bucket_1, LV_STATE_DISABLED);
            lv_obj_add_state(objects.btn_bucket_2, LV_STATE_DISABLED);
            lv_obj_add_state(objects.btn_bucket_3, LV_STATE_DISABLED);

            lv_obj_add_state(objects.btn_takebucket_1, LV_STATE_DISABLED);
            lv_obj_add_state(objects.btn_takebucket_2, LV_STATE_DISABLED);
            lv_obj_add_state(objects.btn_takebucket_3, LV_STATE_DISABLED);

            lv_obj_add_state(objects.btn_start_all, LV_STATE_DISABLED);
            lv_obj_add_state(objects.btn_auto_start, LV_STATE_DISABLED);

            sample_motor_ccw();     
        }
        // ------------------ 停止 (恢复所有状态) ------------------
        else if(obj == objects.btn_sample_motor_stop && sample_motor_flag == 1)       
        {
            sample_motor_flag = 0;
            
            // 1. 计算时长
            struct timeval end_tv;
            gettimeofday(&end_tv, NULL);
            double d = (end_tv.tv_sec - manual_start_tv.tv_sec) + 
                       (end_tv.tv_usec - manual_start_tv.tv_usec) / 1000000.0;
            
            // 转换成整数秒
            int total_sec = (int)d;
            char dur_str[64]; // 用于存放格式化后的时间字符串

            // 2. 格式化时间字符串
            if (total_sec >= 3600) {
                // 大于1小时：显示 X小时X分X秒
                snprintf(dur_str, sizeof(dur_str), "%d时%d分%d秒", 
                         total_sec / 3600, (total_sec % 3600) / 60, total_sec % 60);
            } 
            else if (total_sec >= 60) {
                // 大于1分钟：显示 X分X秒
                snprintf(dur_str, sizeof(dur_str), "%d分%d秒", 
                         total_sec / 60, total_sec % 60);
            } 
            else {
                // 小于1分钟：显示 X秒
                snprintf(dur_str, sizeof(dur_str), "%d秒", total_sec);
            }

            // 3. 生成日志
            char log_buf[128];
            char *op_name = (manual_op_type == 1) ? "手动取灰" : ((manual_op_type == 2) ? "手动清灰" : "未知操作");
            
            // 这里把 dur_str 填进去
            snprintf(log_buf, sizeof(log_buf), "[%s] 完成 | 耗时: %s", op_name, dur_str);
            add_log_to_container(objects.manual_sampling_container, log_buf);

            // 4. 复位逻辑 (保持不变)
            manual_op_type = 0;
            motor_thread_stop_flag = true;

            // 恢复所有按钮颜色为蓝色 #2196f3
            lv_obj_set_style_bg_color(objects.btn_sample_motor_cw, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(objects.btn_sample_motor_ccw, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(objects.btn_sample_motor_stop, color_blue, LV_PART_MAIN | LV_STATE_DEFAULT);

            // 恢复正反转按钮的可点击状态
            lv_obj_add_flag(objects.btn_sample_motor_cw, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_flag(objects.btn_sample_motor_ccw, LV_OBJ_FLAG_CLICKABLE);

            lv_obj_clear_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);
            lv_obj_clear_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);

            // 恢复其他按钮
            lv_obj_clear_state(objects.btn_bucket_1, LV_STATE_DISABLED);
            lv_obj_clear_state(objects.btn_bucket_2, LV_STATE_DISABLED);
            lv_obj_clear_state(objects.btn_bucket_3, LV_STATE_DISABLED);
            lv_obj_clear_state(objects.btn_takebucket_1, LV_STATE_DISABLED);
            lv_obj_clear_state(objects.btn_takebucket_2, LV_STATE_DISABLED);
            lv_obj_clear_state(objects.btn_takebucket_3, LV_STATE_DISABLED);
            lv_obj_clear_state(objects.btn_start_all, LV_STATE_DISABLED);
            lv_obj_clear_state(objects.btn_auto_start, LV_STATE_DISABLED);

            sample_motor_stop();        
        }
    }
}

void action_btn_auto_take_cw(lv_event_t * e)        //自动取样按钮
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);
    if(code == LV_EVENT_PRESSED)
    {
        if(obj == objects.btn_auto_start)
        {
            // ==========================================================
            // 1. 读取参数
            // ==========================================================
            unit_bucket_number = get_var_unit_bucket_number();
            
            auto_start_hour = get_var_auto_start_hour();
            auto_start_min  = get_var_auto_start_min();
            
            auto_shift_duration_hour  = get_var_auto_shift_duration_hour();
            auto_shift_duration_min   = get_var_auto_shift_duration_min();
            
            auto_sample_time = get_var_auto_sample_time();
            
            sample_motor_ccw_seconds_2 = get_var_sample_motor_ccw_seconds_2();
            sample_motor_stop_seconds_2 = get_var_sample_motor_stop_seconds_2();
            sample_motor_cw_seconds_2 = get_var_sample_motor_cw_seconds_2();
            
            strcpy(unit_motor_ccw_seconds_2, get_var_unit_motor_ccw_seconds_2());
            strcpy(unit_motor_stop_seconds_2, get_var_unit_motor_stop_seconds_2());
            strcpy(unit_motor_cw_seconds_2, get_var_unit_motor_cw_seconds_2());

            // ==========================================================
            // 2. 校验第一关：基础格式
            //    检查：范围(0-23/0-59)、时长非0、次数非0
            // ==========================================================
            bool format_err = false;
            
            // 检查开始时间 (0-23, 0-59)
            if (auto_start_hour > 23 || auto_start_min > 59 || auto_start_hour < 0 || auto_start_min < 0) {
                format_err = true;
            }
            
            // 检查时长 (分钟不能超59，且总时长不能为0)
            if (auto_shift_duration_min > 59 || auto_shift_duration_min < 0 || auto_shift_duration_hour < 0) {
                format_err = true;
            }
            if (auto_shift_duration_hour == 0 && auto_shift_duration_min == 0) {
                format_err = true; // 时长至少1分钟
            }

            // 检查次数 (必须 > 0)
            if (auto_sample_time <= 0) {
                format_err = true;
            }

            if (format_err) {
                // 统一报错，简洁明了
                show_warning_page("警告：参数无效！\n请检查时间格式与取样次数", SOURCE_BUCKET_PAGE);
                return;
            }

            // ==========================================================
            // ★★★ 新增校验：单桶时长限制 (不能大于10小时) ★★★
            // ==========================================================
            // 逻辑：如果小时数 > 10，或者 (小时数等于10 且 分钟数 > 0)，则视为超时
            if (auto_shift_duration_hour > 10 || (auto_shift_duration_hour == 10 && auto_shift_duration_min > 0)) {
                show_warning_page("警告：参数无效！\n单桶取样时长需小于10小时", SOURCE_BUCKET_PAGE);
                return;
            }

            // ==========================================================
            // 3. 校验第二关：时间容量 (够不够跑)
            // ==========================================================
            
            // 3.1 计算【可用总时长】(分钟)
            // 因为输入就是时长，所以不需要做跨日计算，直接换算即可
            int available_minutes = auto_shift_duration_hour * 60 + auto_shift_duration_min;

            // 3.2 计算【电机单次动作耗时】(秒)
            int u_ccw  = get_seconds_from_str(unit_motor_ccw_seconds_2);
            int u_stop = get_seconds_from_str(unit_motor_stop_seconds_2);
            int u_cw   = get_seconds_from_str(unit_motor_cw_seconds_2);

            uint32_t one_loop_sec = (sample_motor_ccw_seconds_2 * u_ccw) + 
                                    (sample_motor_stop_seconds_2 * u_stop) +
                                    (sample_motor_cw_seconds_2  * u_cw);
            
            // 3.3 对比：需要的总秒数 vs 可用的总秒数
            // (使用 uint64_t 防止溢出)
            if ((uint64_t)one_loop_sec * auto_sample_time > (uint64_t)available_minutes * 60) {
                show_warning_page("警告：运行时间不足！\n取样总耗时超出班次时长", SOURCE_BUCKET_PAGE);
                return;
            }

            // ==========================================================
            // 4. 保存数据
            // ==========================================================
            save_sample_data(
                unit_bucket_number,
                auto_start_hour, auto_start_min,
                auto_shift_duration_hour, auto_shift_duration_min,
                auto_sample_time,
                sample_motor_cw_seconds_2, sample_motor_ccw_seconds_2,
                unit_motor_cw_seconds_2, unit_motor_ccw_seconds_2,
                sample_motor_stop_seconds_2, unit_motor_stop_seconds_2
            );

            if(sample_motor_flag == 0 && rotate_motor_flag == 0)    //两个电机均空闲时可进入
            {
                // 1. 开始按钮：变绿 (0x4CAF50) + 不可点击
                lv_obj_set_style_bg_color(objects.btn_auto_start, lv_color_hex(0x4CAF50), LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_clear_flag(objects.btn_auto_start, LV_OBJ_FLAG_CLICKABLE);
                lv_obj_add_state(objects.btn_start_all, LV_STATE_DISABLED);

                // 2. 取桶按钮：全部禁用 (变灰)
                lv_obj_add_state(objects.btn_takebucket_1, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_takebucket_2, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_takebucket_3, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_start_all, LV_STATE_DISABLED);

                // 3. 手动页面:全部禁用
                lv_obj_add_state(objects.btn_bucket_1, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_bucket_2, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_bucket_3, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);
                lv_obj_add_state(objects.btn_sample_motor_stop, LV_STATE_DISABLED);

                motor_thread_stop_flag = false;
                pthread_t motor_thread;
                if (pthread_create(&motor_thread, NULL, motor_thread_func, NULL) != 0) 
                {
                    perror("pthread_create failed");
                } else {
                    pthread_detach(motor_thread); // 不阻塞主线程
                }
            }
        }
        else if(obj == objects.btn_auto_stop)
        {
            motor_thread_stop_flag = true;
            sample_motor_flag = 0;
            rotate_motor_flag = 0;
            sample_motor_stop();        //关闭取样电机
            // motor_pause();              //停止旋转电机
            ui_reset_auto_buttons_callback(NULL);
        }
    }
}

void *motor_thread_func(void *arg)  // 单桶取样线程
{
    // =========================================================
    // 1. 参数快照读取 (改为 Duration 模式)
    // =========================================================
    int32_t local_bucket_num   = get_var_unit_bucket_number();      
    
    // 读取开始时间 (基准)
    int32_t local_start_hour   = get_var_auto_start_hour();         
    int32_t local_start_min    = get_var_auto_start_min();          
    
    // 读取取样时长
    int32_t local_dur_hour     = get_var_auto_shift_duration_hour();
    int32_t local_dur_min      = get_var_auto_shift_duration_min();
    
    int32_t local_sample_times = get_var_auto_sample_time();        
    
    // 动作参数
    int32_t local_ccw_sec  = get_var_sample_motor_ccw_seconds_2();  
    int32_t local_stop_sec = get_var_sample_motor_stop_seconds_2(); 
    int32_t local_cw_sec   = get_var_sample_motor_cw_seconds_2();   
    
    char local_unit_ccw[10]; strcpy(local_unit_ccw,  get_var_unit_motor_ccw_seconds_2());
    char local_unit_stop[10]; strcpy(local_unit_stop, get_var_unit_motor_stop_seconds_2());
    char local_unit_cw[10]; strcpy(local_unit_cw,   get_var_unit_motor_cw_seconds_2());

    int step_time = 100000; 
    int unit_sec_ccw = get_seconds_from_str(local_unit_ccw);
    int unit_sec_stop = get_seconds_from_str(local_unit_stop);
    int unit_sec_cw = get_seconds_from_str(local_unit_cw);

    int steps_ccw  = (int)((long long)local_ccw_sec * unit_sec_ccw * 1000000 / step_time);
    int steps_stop = (int)((long long)local_stop_sec * unit_sec_stop * 1000000 / step_time);
    int steps_cw   = (int)((long long)local_cw_sec * unit_sec_cw * 1000000 / step_time);

    sample_motor_flag = 1;
    rotate_motor_flag = 1;

    // 计算总时长 (分钟)
    int duration_mins = local_dur_hour * 60 + local_dur_min;
    if (duration_mins < 1) duration_mins = 60; // 最小保护

    // 计算基准开始分钟数 (0-1439)
    int base_start_min = local_start_hour * 60 + local_start_min;

    // =========================================================
    // 2. 硬件初始化 (回零 + 定位)
    // =========================================================
    char *label_home = malloc(128); snprintf(label_home, 128, "桶回零中...");
    lv_async_call(ui_set_main_label, label_home);
    
    //  回零 ---
    motor_go_home(10000, MOTOR_HOME_FORWARD);
    usleep(50000);
    while (1) 
    { 
        motor_get_status(&status); 
        if (status.work_status == 0x20) break; 
        if (motor_thread_stop_flag) goto thread_exit; 
        usleep(100000); 
    }

    // 根据选定的桶号旋转
    int rotate_angle = 0;
    if (local_bucket_num == 2) rotate_angle = 120;
    if (local_bucket_num == 3) rotate_angle = 240;

    if (rotate_angle > 0) {
        char *label_rot = malloc(128); snprintf(label_rot, 128, "正在旋转至 %d 号桶...", local_bucket_num);
        lv_async_call(ui_set_main_label, label_rot);

        motor_move_incremental(15000, rotate_angle);
        while (1)
        { 
            motor_get_status(&status); 
            if (status.work_status == 0x20) break; 
            if (motor_thread_stop_flag) goto thread_exit; 
            usleep(100000); 
        }
    }

    // 3. 智能定位与跳过逻辑
    time_t now = time(NULL);
    struct tm tm_now = *localtime(&now);
    int current_abs_min = tm_now.tm_hour * 60 + tm_now.tm_min;

    // 计算当前偏移量 (Offset)
    int current_offset = current_abs_min - base_start_min;
    if (current_offset < 0) current_offset += 1440; // 跨日处理


    if (current_offset >= duration_mins) {
        
        while (!motor_thread_stop_flag)
        {
            now = time(NULL); tm_now = *localtime(&now);
            int curr = tm_now.tm_hour * 60 + tm_now.tm_min;
            if (curr == base_start_min) break; // 时间到了

            static int last_m = -1;
            if (curr != last_m) {
                last_m = curr;
                char *l_wait = malloc(128);
                snprintf(l_wait, 128, "等待取样开始\n取样时间: %02d:%02d", local_start_hour, local_start_min);
                lv_async_call(ui_set_main_label, l_wait);
            }
            sleep(1);
        }
        if(motor_thread_stop_flag) goto thread_exit;
        
        // 等待结束，重置偏移量为0，准备开始
        current_offset = 0; 
    }

    // 4. 动态计算采样点 (Interval)
    int interval = 0;
    if (local_sample_times > 0) {
        interval = duration_mins / local_sample_times;
    }
    if (interval < 1) interval = 1;

    // 5. 执行循环
    for (int i = 0; i < local_sample_times; i++)
    {
        if (motor_thread_stop_flag) goto thread_exit;

        // 计算该次采样的【目标相对偏移量】
        int target_offset = i * interval;

        // 重新获取当前时间，更新偏移量
        now = time(NULL); tm_now = *localtime(&now);
        current_abs_min = tm_now.tm_hour * 60 + tm_now.tm_min;
        current_offset = current_abs_min - base_start_min;
        if (current_offset < 0) current_offset += 1440;

        // ★★★ 核心判断：跳过还是等待 ★★★
        bool need_wait = false;

        // 如果偏移量突然变大超过 duration (比如跨越了结束点)，说明任务结束了
        if (current_offset >= duration_mins) {
            break; 
        }

        if (current_offset > target_offset) {
            continue; // 直接下一轮
        } 
        else {
            need_wait = true;
        }

        if (need_wait) {
            // 计算实际目标绝对时间 (用于显示)
            int target_abs = (base_start_min + target_offset) % 1440;
            int t_h = target_abs / 60;
            int t_m = target_abs % 60;

            while (!motor_thread_stop_flag)
            {
                now = time(NULL); tm_now = *localtime(&now);
                int curr = tm_now.tm_hour * 60 + tm_now.tm_min;
                
                if (curr == target_abs) break; // 时间到了

                static int last_m_ui = -1;
                if (curr != last_m_ui) {
                    last_m_ui = curr;
                    char *l_wait = malloc(128);
                    snprintf(l_wait, 128, "单桶取样 等待中 (%d/%d)\n取样时间: %02d:%02d", i+1, local_sample_times, t_h, t_m);
                    lv_async_call(ui_set_main_label, l_wait);
                }
                sleep(1);
            }

            if(motor_thread_stop_flag) goto thread_exit;

            // --- 执行动作 ---
            char t_s[16], t_e[16]; 
            struct timeval tv1, tv2; 
            double d; 
            char log[256];
            char dur_str[64]; // 用于存放格式化后的时间字符串

            // 1. 反转 (清灰)
            get_current_time_str(t_s, 16); gettimeofday(&tv1, NULL);
            char *lbl1 = malloc(128); snprintf(lbl1, 128, "第 %d/%d 次: 清灰中...", i+1, local_sample_times);
            lv_async_call(ui_set_main_label, lbl1);
            
            sample_motor_ccw();            
            for(int j=0; j<steps_ccw; j++) { if(motor_thread_stop_flag) goto thread_exit; usleep(step_time); }
            
            get_current_time_str(t_e, 16); gettimeofday(&tv2, NULL);
            d = (tv2.tv_sec - tv1.tv_sec) + (tv2.tv_usec - tv1.tv_usec) / 1e6;
            int total_s = (int)d;
            
            // --- 格式化清灰时间 ---
            if (total_s >= 3600) snprintf(dur_str, 64, "%d时%d分%d秒", total_s/3600, (total_s%3600)/60, total_s%60);
            else if (total_s >= 60) snprintf(dur_str, 64, "%d分%d秒", total_s/60, total_s%60);
            else snprintf(dur_str, 64, "%d秒", total_s);
            
            snprintf(log, 256, "[单桶] 清灰|桶:%d|次:%d| 时长:%s", local_bucket_num, i+1, dur_str);
            add_log_to_container(objects.bucket_sampling_container, log);

            // 2. 停止
            char *lbl2 = malloc(128); snprintf(lbl2, 128, "第 %d/%d 次: 停止中...", i+1, local_sample_times);
            lv_async_call(ui_set_main_label, lbl2);
            sample_motor_stop();            
            for(int j=0; j<steps_stop; j++) { if(motor_thread_stop_flag) goto thread_exit; usleep(step_time); }

            // 3. 正转 (取灰)
            get_current_time_str(t_s, 16); gettimeofday(&tv1, NULL);
            char *lbl3 = malloc(128); snprintf(lbl3, 128, "第 %d/%d 次: 取灰中...", i+1, local_sample_times);
            lv_async_call(ui_set_main_label, lbl3);
            sample_motor_cw();              
            for(int j=0; j<steps_cw; j++) { if(motor_thread_stop_flag) goto thread_exit; usleep(step_time); }
            
            get_current_time_str(t_e, 16); gettimeofday(&tv2, NULL);
            d = (tv2.tv_sec - tv1.tv_sec) + (tv2.tv_usec - tv1.tv_usec) / 1e6;
            total_s = (int)d;
            
            // --- 格式化取灰时间 ---
            if (total_s >= 3600) snprintf(dur_str, 64, "%d时%d分%d秒", total_s/3600, (total_s%3600)/60, total_s%60);
            else if (total_s >= 60) snprintf(dur_str, 64, "%d分%d秒", total_s/60, total_s%60);
            else snprintf(dur_str, 64, "%d秒", total_s);

            snprintf(log, 256, "[单桶] 取灰|桶:%d|次:%d| 时长:%s", local_bucket_num, i+1, dur_str);
            add_log_to_container(objects.bucket_sampling_container, log);

            // 4. 结束单次
            sample_motor_stop();
            sleep(1);
        }
    }

thread_exit:
    sample_motor_stop(); 
    char *final_label = malloc(64);
    snprintf(final_label, 64, motor_thread_stop_flag ? "用户停止取样" : "单桶取样完成");
    lv_async_call(ui_set_main_label, final_label);
    sample_motor_flag = 0; rotate_motor_flag = 0;

    lv_async_call(ui_reset_auto_buttons_callback, NULL);
    pthread_exit(NULL);
}


// 三班班次取样线程
void *motor_schedule_thread_func(void *arg)
{
    // 1. 读取参数 & 基础计算
    int32_t base_h = get_var_input_start_time_hour();
    int32_t base_m = get_var_input_start_time_min();
    
    int32_t dur_h[3], dur_m[3];
    dur_h[0] = get_var_shift_duration_hour_1(); dur_m[0] = get_var_shift_duration_min_1();
    dur_h[1] = get_var_shift_duration_hour_2(); dur_m[1] = get_var_shift_duration_min_2();
    dur_h[2] = get_var_shift_duration_hour_3(); dur_m[2] = get_var_shift_duration_min_3();

    int duration_mins[3];
    for(int i=0; i<3; i++) {
        duration_mins[i] = dur_h[i] * 60 + dur_m[i];
        if (duration_mins[i] <= 0) duration_mins[i] = 60; 
    }

    int samples_plan[3] = { get_var_sample_times_1(), get_var_sample_times_2(), get_var_sample_times_3() };

    int32_t ccw_sec = get_var_sample_motor_ccw_seconds_1();
    int32_t stop_sec = get_var_sample_motor_stop_seconds_1();
    int32_t cw_sec = get_var_sample_motor_cw_seconds_1();
    
    char unit_ccw[10]; strcpy(unit_ccw, get_var_unit_motor_ccw_seconds_1());
    char unit_stop[10]; strcpy(unit_stop, get_var_unit_motor_stop_seconds_1());
    char unit_cw[10]; strcpy(unit_cw, get_var_unit_motor_cw_seconds_1());

    int step_time = 100000; 
    int unit_s_ccw = get_seconds_from_str(unit_ccw);
    int unit_s_stop = get_seconds_from_str(unit_stop);
    int unit_s_cw = get_seconds_from_str(unit_cw);

    int steps_ccw = (int)((long long)ccw_sec * unit_s_ccw * 1000000 / step_time);
    int steps_stop = (int)((long long)stop_sec * unit_s_stop * 1000000 / step_time);
    int steps_cw = (int)((long long)cw_sec * unit_s_cw * 1000000 / step_time);

    // 2. 硬件初始化 (回零)
    sample_motor_flag = 1; rotate_motor_flag = 1;
    for (int i = 1; i <= 3; i++) lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)((i << 16) | BARREL_STATUS_IDLE));

    int current_logical_bucket = 1;
    char *label_home = malloc(128); 
    snprintf(label_home, 128, "桶回零中...");
    lv_async_call(ui_set_main_label_state, label_home);

    motor_go_home(10000, MOTOR_HOME_FORWARD);
    usleep(50000); 
    while (1) { 
        motor_get_status(&status); 
        if (status.work_status == 0x20) break; 
        if(motor_thread_stop_flag) goto thread_exit; 
        usleep(100000); 
    }

    // 3. 计算相对偏移量
    int base_start_min = base_h * 60 + base_m; 
    int shift_start_offset[3];
    int shift_end_offset[3];
    shift_start_offset[0] = 0;
    shift_end_offset[0]   = duration_mins[0];
    shift_start_offset[1] = shift_end_offset[0];
    shift_end_offset[1]   = shift_start_offset[1] + duration_mins[1];
    shift_start_offset[2] = shift_end_offset[1];
    shift_end_offset[2]   = shift_start_offset[2] + duration_mins[2];
    int total_cycle_duration = shift_end_offset[2]; 

    // 4. Step A: 启动计算
    int executed_counts[3] = {0, 0, 0};
    time_t now = time(NULL);
    struct tm tm_now = *localtime(&now);
    int current_abs_min = tm_now.tm_hour * 60 + tm_now.tm_min;
    
    int current_offset = current_abs_min - base_start_min;
    if (current_offset < 0) current_offset += 1440; 
    int current_cycle_offset = current_offset % total_cycle_duration; 
    
    int total_samples = samples_plan[0] + samples_plan[1] + samples_plan[2];
    int I_start = -1; 
    int current_global_index = 0;

    for (int s = 0; s < 3; s++) {
        int interval_s = (samples_plan[s] > 0) ? (duration_mins[s] / samples_plan[s]) : 1;
        if (interval_s < 1) interval_s = 1;

        for (int k = 0; k < samples_plan[s]; k++) {
            int sample_offset = shift_start_offset[s] + k * interval_s;
            if (sample_offset >= current_cycle_offset) {
                I_start = current_global_index;
                goto found_start; 
            }
            current_global_index++;
        }
    }
found_start:
    if (I_start == -1) I_start = 0;
    
    int start_section = -1;
    int idx_accum = 0;
    for (int s = 0; s < 3; s++) {
        idx_accum += samples_plan[s];
        if (I_start < idx_accum) {
            start_section = s;
            break;
        }
    }
    
    int needed_bucket_at_start = start_section + 1;
    if (needed_bucket_at_start != current_logical_bucket) {
        int diff = needed_bucket_at_start - current_logical_bucket;
        int angle = (diff > 0) ? (diff * 120) : ((3 + diff) * 120);
        
        char *l_rot = malloc(128); 
        snprintf(l_rot, 128, "正在旋转至 %d 号桶...", needed_bucket_at_start); 
        lv_async_call(ui_set_main_label_state, l_rot);
        
        motor_move_incremental(15000, angle);
        while(1) { 
            motor_get_status(&status); 
            if(status.work_status==0x20) break; 
            if(motor_thread_stop_flag) goto thread_exit; 
            usleep(100000); 
        }
        current_logical_bucket = needed_bucket_at_start;
    }
    if (start_section != -1) {
        lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)((current_logical_bucket << 16) | 1));
    }

    // 5. Step B: 主循环
    for (int count = 0; count < total_samples; count++)
    {
        if (motor_thread_stop_flag) goto thread_exit;
        
        int i_global = (I_start + count) % total_samples;
        int section, k;
        
        if (i_global < samples_plan[0]) {
            section = 0; k = i_global;
        } else if (i_global < samples_plan[0] + samples_plan[1]) {
            section = 1; k = i_global - samples_plan[0];
        } else {
            section = 2; k = i_global - (samples_plan[0] + samples_plan[1]);
        }
        
        int interval = (samples_plan[section] > 0) ? (duration_mins[section] / samples_plan[section]) : 1;
        if (interval < 1) interval = 1;
        
        int target_offset = shift_start_offset[section] + k * interval;
        int target_abs = (base_start_min + target_offset) % 1440;
        int t_h = target_abs / 60;
        int t_m = target_abs % 60;

        while (!motor_thread_stop_flag) {
            now = time(NULL); tm_now = *localtime(&now);
            int curr = tm_now.tm_hour * 60 + tm_now.tm_min;
            int curr_mod = (curr - base_start_min + 1440) % 1440;
            int target_mod = (target_abs - base_start_min + 1440) % 1440;

            if (curr_mod >= target_mod && curr != target_abs) break; 
            if (curr == target_abs) break; 

            static int last_m_ui = -1;
            if (curr != last_m_ui) {
                last_m_ui = curr;
                char *l_wait = malloc(128);
                snprintf(l_wait, 128, "等待第%d班 第%d次取样\n取样时间: %02d:%02d", section+1, k+1, t_h, t_m);
                lv_async_call(ui_set_main_label_state, l_wait);
            }
            sleep(1);
        }
        if (motor_thread_stop_flag) goto thread_exit;

        int needed_bucket = section + 1;
        if (current_logical_bucket != needed_bucket) 
        {
            int prev_section = current_logical_bucket - 1;
            if (executed_counts[prev_section] >= samples_plan[prev_section]) {
                lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)((current_logical_bucket << 16) | 2));
            }

            char *l_rot = malloc(128); 
            snprintf(l_rot, 128, "正在旋转至 %d 号桶...", needed_bucket);
            lv_async_call(ui_set_main_label_state, l_rot);
            
            int diff = needed_bucket - current_logical_bucket;
            int angle = (diff > 0) ? (diff * 120) : ((3 + diff) * 120);
            
            motor_move_incremental(15000, angle);
            while(1) { 
                motor_get_status(&status);
                if(status.work_status==0x20) break;
                if(motor_thread_stop_flag) goto thread_exit;
                usleep(100000);
            }
            current_logical_bucket = needed_bucket;
        }

        lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)((current_logical_bucket << 16) | 1));

        // --- 6. 执行取样与日志记录 ---
        struct timeval tv1, tv2; 
        double d; 
        char *log_msg = NULL;
        char *l_act = NULL;
        char dur_str[64]; // 用于存放格式化后的时间

        // === 清灰 ===
        l_act = malloc(128); snprintf(l_act, 128, "第 %d 班 第 %d 次 清灰中...", section+1, k+1);
        lv_async_call(ui_set_main_label_state, l_act);
        
        gettimeofday(&tv1, NULL); // 计时开始
        sample_motor_ccw();            
        for(int j=0; j<steps_ccw; j++) { if(motor_thread_stop_flag) goto thread_exit; usleep(step_time); }
        gettimeofday(&tv2, NULL); // 计时结束
        
        // 计算时长并格式化
        d = (tv2.tv_sec - tv1.tv_sec) + (tv2.tv_usec - tv1.tv_usec) / 1e6;
        int total_sec = (int)d;
        if (total_sec >= 3600) snprintf(dur_str, 64, "%d时%d分%d秒", total_sec/3600, (total_sec%3600)/60, total_sec%60);
        else if (total_sec >= 60) snprintf(dur_str, 64, "%d分%d秒", total_sec/60, total_sec%60);
        else snprintf(dur_str, 64, "%d秒", total_sec);
        
        // 记录日志 (使用 dur_str)
        log_msg = malloc(256); 
        snprintf(log_msg, 256, "[班次] 清灰|桶:%d|次:%d| 时长:%s", section+1, k+1, dur_str);
        add_log_to_container(objects.shift_sampling_container, log_msg);


        // === 停止 ===
        l_act = malloc(128); snprintf(l_act, 128, "第 %d 班 第 %d 次 停止中...", section+1, k+1);
        lv_async_call(ui_set_main_label_state, l_act);
        sample_motor_stop();            
        for(int j=0; j<steps_stop; j++) { if(motor_thread_stop_flag) goto thread_exit; usleep(step_time); }


        // === 取灰 ===
        l_act = malloc(128); snprintf(l_act, 128, "第 %d 班 第 %d 次 取灰中...", section+1, k+1);
        lv_async_call(ui_set_main_label_state, l_act);
        
        gettimeofday(&tv1, NULL); // 计时开始
        sample_motor_cw();              
        for(int j=0; j<steps_cw; j++) { if(motor_thread_stop_flag) goto thread_exit; usleep(step_time); }
        gettimeofday(&tv2, NULL); // 计时结束
        
        // 计算时长并格式化
        d = (tv2.tv_sec - tv1.tv_sec) + (tv2.tv_usec - tv1.tv_usec) / 1e6;
        total_sec = (int)d;
        if (total_sec >= 3600) snprintf(dur_str, 64, "%d时%d分%d秒", total_sec/3600, (total_sec%3600)/60, total_sec%60);
        else if (total_sec >= 60) snprintf(dur_str, 64, "%d分%d秒", total_sec/60, total_sec%60);
        else snprintf(dur_str, 64, "%d秒", total_sec);

        // 记录日志 (使用 dur_str)
        log_msg = malloc(256); 
        snprintf(log_msg, 256, "[班次] 取灰|桶:%d|次:%d| 时长:%s", section+1, k+1, dur_str);
        add_log_to_container(objects.shift_sampling_container, log_msg);


        // === 结束本轮 ===
        l_act = malloc(128); snprintf(l_act, 128, "第 %d 班 第 %d 次 完成", section+1, k+1);
        lv_async_call(ui_set_main_label_state, l_act);
        sample_motor_stop();
        
        executed_counts[section]++;
        sleep(1);
    }

thread_exit_success:
    lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)((current_logical_bucket << 16) | 2));

thread_exit:
    sample_motor_stop();
    char *final_label = malloc(64);
    snprintf(final_label, 64, motor_thread_stop_flag ? "用户停止取样" : "班次取样完成");
    lv_async_call(ui_set_main_label_state, final_label);
    
    sample_motor_flag = 0; rotate_motor_flag = 0;
    lv_async_call(ui_reset_shift_buttons_callback, NULL);
    pthread_exit(NULL);
}

// 短信发送功能（不需要修改）
void action_msg_send(lv_event_t * e)
{
    lv_obj_t *obj = lv_event_get_target(e);
    if(obj == objects.phonenum_test)        //发送测试短信
    {
        const char* phone_in = get_var_phonenum();
        const char* text  = "测试短信";

        /*     发送测试短信         */
        int ret = send_sms_async(phone_in, text);
        if (ret != 0)   printf("短信发送失败，错误码：%d\n", ret);
    }
    
    else if(obj == objects.tem_msg_test)    //发送温度信息
    {
        const char* phone_in = get_var_phonenum();

        if (g_temp_valid && g_temperature > 0)  //温度有效就发送
        {
            char buffer[64];
            snprintf(buffer, sizeof(buffer), "温度测试信息，当前温度为 %.2f ℃", g_temperature);
            const char* text = buffer;
            int ret = send_sms_async(phone_in, text);
            if (ret != 0)   printf("短信发送失败，错误码：%d\n", ret);
        }
    }
}

