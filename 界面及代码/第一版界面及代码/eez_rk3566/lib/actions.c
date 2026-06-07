#include "actions.h"
#include "main.h"

volatile bool motor_thread_stop_flag = true;   //线程标志
bool shift_setting_flag = false;
bool sample_setting_flag = false;
int32_t sample_motor_flag = 0; // 0电机空闲中 ， 1电机运行中
int32_t rotate_motor_flag =0; // 0电机空闲中 ， 1电机运行中
enum ScreensEnum current_page = 0;

motor_status_t status;  // 用来接收电机状态的结构体

void *motor_thread_func(void *arg); // 声明电机线程函数
extern void *motor_schedule_thread_func(void *arg);  // 声明线程函数
void *motor_sample_thread_func(void *arg);

// 定时器处理函数声明
static uint32_t manual_time_cw = 0;
static uint32_t manual_time_ccw = 0;
static lv_timer_t *manual_timer_cw = NULL;
static lv_timer_t *manual_timer_ccw = NULL;

#define MAX_SAMPLES 20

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
    if (count > 100) {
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
    if (count > 100) {
        lv_obj_t *last = lv_obj_get_child(container, count - 1);
        lv_obj_del(last);
    }

    lv_obj_scroll_to_y(container, 0, LV_ANIM_OFF);
}


// 手动清灰和取灰的定时器计数
static void manual_cw_timer_cb(lv_timer_t * timer)
{
    manual_time_cw++;
    int hours = manual_time_cw / 3600;
    int minutes = (manual_time_cw % 3600) / 60;
    int seconds = manual_time_cw % 60;

    static int last_seconds = -1;
    if(seconds == last_seconds) return;  
    last_seconds = seconds;

    char buf[128];
    if (hours > 0)
        snprintf(buf, sizeof(buf), "手动取灰已执行%d小时%d分%d秒\n推荐时间为30秒", hours, minutes, seconds);
    else if (minutes > 0)
        snprintf(buf, sizeof(buf), "手动取灰已执行%d分%d秒\n推荐时间为30秒", minutes, seconds);
    else
        snprintf(buf, sizeof(buf), "手动取灰已执行%d秒\n推荐时间为30秒", seconds);

    lv_label_set_text(objects.tips_sample, buf);
}

static void manual_ccw_timer_cb(lv_timer_t * timer)
{
    manual_time_ccw++;
    int hours = manual_time_ccw / 3600;
    int minutes = (manual_time_ccw % 3600) / 60;
    int seconds = manual_time_ccw % 60;

    static int last_seconds = -1;
    if(seconds == last_seconds) return;  
    last_seconds = seconds;

    char buf[128];
    if (hours > 0)
        snprintf(buf, sizeof(buf), "手动清灰已执行%d小时%d分%d秒\n推荐时间为30秒", hours, minutes, seconds);
    else if (minutes > 0)
        snprintf(buf, sizeof(buf), "手动清灰已执行%d分%d秒\n推荐时间为30秒", minutes, seconds);
    else
        snprintf(buf, sizeof(buf), "手动清灰已执行%d秒\n推荐时间为30秒", seconds);

    lv_label_set_text(objects.tips_sample, buf);
}
/////////////////////////////////////////////////////////////////////////////////////////////////////////

// 初始化定时器（paused）
void manual_timer_init(void)
{
    manual_timer_cw = lv_timer_create(manual_cw_timer_cb, 1000, NULL);
    lv_timer_pause(manual_timer_cw);

    manual_timer_ccw = lv_timer_create(manual_ccw_timer_cb, 1000, NULL);
    lv_timer_pause(manual_timer_ccw);
}

//用于判断跳转前是在哪个页面
enum ScreensEnum judge_page(lv_obj_t *parent)
{
    while (parent != NULL) {
        if (parent == objects.main_page) {
            return SCREEN_ID_MAIN_PAGE;
        } else if (parent == objects.shift_setting_page) {
            return SCREEN_ID_SHIFT_SETTING_PAGE;
        } else if (parent == objects.sample_setting_page) {
            return SCREEN_ID_SAMPLE_SETTING_PAGE;
        } else if (parent == objects.communicate_setting_page) {
            return SCREEN_ID_COMMUNICATE_SETTING_PAGE;
        } else if (parent == objects.motor_test_setting_page) {
            return SCREEN_ID_MOTOR_TEST_SETTING_PAGE;
        }
        parent = lv_obj_get_parent(parent);
    }
    return 0;  // 未匹配任何页面
}

//跳转到警告页面
void show_warning_page(const char *msg, lv_obj_t *parent) 
{
    current_page = judge_page(parent);
    lv_label_set_text(objects.warning_l, msg);
    lv_scr_load(objects.warning_page);
}

/*        读取dropdown里的s m h以后转换为s          */
int get_unit_seconds(lv_obj_t * dropdown)
{
    uint32_t idx = lv_dropdown_get_selected(dropdown);
    switch (idx) {
        case 0: return 1;      // s
        case 1: return 60;     // m
        case 2: return 3600;   // h
        default: return 1;
    }
}

// 检查某班时间是否有效，不满足就弹警告，返回1表示有警告，需要停止后续判断
int check_shift_time(int start_time, int stop_time, int shift_index, lv_obj_t *parent) 
{
    // 班次 1 可以 start_time=0
    if (shift_index != 1 && start_time == 0) {
        char buf[64];
        snprintf(buf, sizeof(buf), "警告:请设置第%d班开始时间！", shift_index);
        show_warning_page(buf, parent);
        shift_setting_flag = false;
        return 1;
    }

    // 班次 3 可以 stop_time=1440 (24:00)，其他必须非 0
    if (shift_index != 3 && stop_time == 0) {
        char buf[64];
        snprintf(buf, sizeof(buf), "警告:请设置第%d班结束时间！", shift_index);
        show_warning_page(buf, parent);
        shift_setting_flag = false;
        return 1;
    }

    // 结束时间必须大于开始时间（第3班 stop_time=1440 是合法的）
    if (stop_time <= start_time) {
        show_warning_page("警告:结束时间必须晚于\n开始时间！", parent);
        shift_setting_flag = false;
        return 1;
    }

    return 0;
}

/*        跳转页面函数 用于进入警告页面后返回原页面              */
void action_back_page(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_PRESSED)
    {
        switch(current_page)
        {
            case SCREEN_ID_MAIN_PAGE:
                lv_scr_load(objects.main_page);
                break;
            case SCREEN_ID_SHIFT_SETTING_PAGE:
                lv_scr_load(objects.shift_setting_page);
                break;
            case SCREEN_ID_SAMPLE_SETTING_PAGE:
                lv_scr_load(objects.sample_setting_page);
                break;
            case SCREEN_ID_COMMUNICATE_SETTING_PAGE:
                lv_scr_load(objects.communicate_setting_page);
                break;
            case SCREEN_ID_MOTOR_TEST_SETTING_PAGE:
                lv_scr_load(objects.motor_test_setting_page);
                break;
            case SCREEN_ID_HISTORICAL_RECORD_PAGE:
                lv_scr_load(objects.historical_record_page);
                break;
            default:
                // 默认跳转，比如跳到主页面
                lv_scr_load(objects.main_page);
                break;
        }
        current_page = 0;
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
        if(obj == objects.btn_save_shift_setting || (obj == objects.btn_start_all && shift_setting_flag == false))    //shift_setting页面保存触发
        {
            /*                           读取参数                                                 */
            start_time_1 = get_var_start_time_1();
            start_time_2 = get_var_start_time_2();
            start_time_3 = get_var_start_time_3();
            stop_time_1 = get_var_stop_time_1();
            stop_time_2 = get_var_stop_time_2();
            stop_time_3 = get_var_stop_time_3();
            sample_times_1 = get_var_sample_times_1();
            sample_times_2 = get_var_sample_times_2();
            sample_times_3 = get_var_sample_times_3();
            sample_motor_ccw_seconds_1 = get_var_sample_motor_ccw_seconds_1();
            sample_motor_cw_seconds_1 = get_var_sample_motor_cw_seconds_1();
            sample_motor_stop_seconds_1 = get_var_sample_motor_stop_seconds_1();
            get_var_unit_motor_ccw_seconds_1();
            get_var_unit_motor_cw_seconds_1();
            get_var_unit_motor_stop_seconds_1();
            ////////////////////////////////////////////////////////////////////////////////////////

            /*         参数合理性判断                 */
            // 全部均不为0 第一班开始时间可以为0
            if (stop_time_1 == 0 || sample_times_1 == 0 ||
                start_time_2 == 0 || stop_time_2 == 0 || sample_times_2 == 0 ||
                start_time_3 == 0 || stop_time_3 == 0 || sample_times_3 == 0)
            {
                shift_setting_flag = false;
                show_warning_page("警告:请填写所有班的时\n间设置！", parent);
                return;
            }

            // 检查每一班的时间是否合法 除了第一班的开始时间其余时间是否填写 后一班的开始时间大于前一班的结束时间
            if ((start_time_1 != 0 || stop_time_1 != 0) && check_shift_time(start_time_1, stop_time_1, 1, parent)) return;
            if ((start_time_2 != 0 || stop_time_2 != 0) && check_shift_time(start_time_2, stop_time_2, 2, parent)) return;
            if ((start_time_3 != 0 || stop_time_3 != 0) && check_shift_time(start_time_3, stop_time_3, 3, parent)) return;

            // 开始时间和结束时间填写后，取样次数的检查
            for (int i = 1; i <= 3; i++) 
            {
                int start_time = (i == 1) ? start_time_1 : (i == 2) ? start_time_2 : start_time_3;
                int stop_time  = (i == 1) ? stop_time_1  : (i == 2) ? stop_time_2  : stop_time_3;
                int sample     = (i == 1) ? sample_times_1 : (i == 2) ? sample_times_2 : sample_times_3;

                if ((start_time != 0 || stop_time != 0) && sample == 0) {
                    char buf[64];
                    snprintf(buf, sizeof(buf), "警告:请填写第%d班取样\n次数！", i);
                    show_warning_page(buf, parent);
                    shift_setting_flag = false;
                    return;
                }
            }

            // 班次之间的检查 
            if ((stop_time_1 != 0 && start_time_2 != 0) && (stop_time_1 > start_time_2)) 
            {
                show_warning_page("警告:结束时间必须早于\n下一班开始时间！", parent);
                shift_setting_flag = false;
                return;
            }
            if ((stop_time_2 != 0 && start_time_3 != 0) && (stop_time_2 > start_time_3)) 
            {
                show_warning_page("警告:结束时间必须早于\n下一班开始时间！", parent);
                shift_setting_flag = false;
                return;
            }

            shift_setting_flag = true;
            //检查通过，执行保存
            save_shift_data(start_time_1,start_time_2,start_time_3,stop_time_1,stop_time_2,stop_time_3,sample_times_1,sample_times_2,sample_times_3,
            sample_motor_ccw_seconds_1,sample_motor_cw_seconds_1,sample_motor_stop_seconds_1,unit_motor_cw_seconds_1,unit_motor_ccw_seconds_1,unit_motor_stop_seconds_1); //保存shift页面的数据
        }
        else if(obj == objects.btn_save_communicate_setting)        //communicate_setting页面保存触发
        {
            strcpy(address, get_var_address());
            strcpy(dns, get_var_dns());
            strcpy(gateway, get_var_gateway());
            strcpy(phonenum, get_var_phonenum());
            warning_tem = get_var_warning_tem();

            if(warning_tem != 0)    warning_tem_status = true;

            save_communicate_data(address,gateway,dns,phonenum,warning_tem);
        }
        else if(obj == objects.btn_save_motor_test_setting)         //motor_test_setting页面保存触发
        {
            rotational_speed = get_var_rotational_speed();
            rotational_radius = get_var_rotational_radius();

            if(rotational_speed > 40000 || rotational_speed < 0)
            {
                set_var_rotational_radius(0);
                show_warning_page("警告:旋转速度请控制在\n0-40000范围以内！",parent);
            }    
            
            save_test_data(rotational_speed,rotational_radius);   //保存test页面内容
        }

        if(obj == objects.btn_save_sample_setting)     //sample_setting页面保存触发
        {
            sample_motor_ccw_seconds = get_var_sample_motor_ccw_seconds();
            sample_motor_cw_seconds = get_var_sample_motor_cw_seconds();
            sample_motor_stop_seconds = get_var_sample_motor_stop_seconds();
            get_var_unit_motor_ccw_seconds();
            get_var_unit_motor_cw_seconds();
            get_var_unit_motor_stop_seconds();
            
            sample_setting_flag = true;
            save_sample_data(sample_motor_stop_seconds,sample_motor_cw_seconds,sample_motor_ccw_seconds,unit_motor_cw_seconds,unit_motor_ccw_seconds,unit_motor_stop_seconds);   //保存sample页面内容
        }

        if(obj == objects.btn_start_all && shift_setting_flag == true)  // 开始执行班次工作
        {
            // 启动周期采样线程
            int total_work = sample_motor_ccw_seconds_1 * get_unit_seconds(objects.unit_motor_ccw_seconds_1)
               + sample_motor_cw_seconds_1  * get_unit_seconds(objects.unit_motor_cw_seconds_1)
               + sample_motor_stop_seconds_1 * get_unit_seconds(objects.unit_motor_stop_seconds_1);
               
            if(((stop_time_1 * 3600) - (start_time_1 * 3600)) < (total_work * sample_times_1)
            || ((stop_time_2 * 3600) - (start_time_2 * 3600)) < (total_work * sample_times_2)
            || ((stop_time_3 * 3600) - (start_time_3 * 3600)) < (total_work * sample_times_3))
            {
                show_warning_page("警告:自动取样时间请控\n制在班次范围以内！",objects.shift_setting_page);
            }
            else
            {
                if(sample_motor_flag == 0 && rotate_motor_flag == 0)    //两个电机均空闲时可进入
                {
                    motor_thread_stop_flag = false;
                    pthread_t motor_schedule_thread;
                    int ret = pthread_create(&motor_schedule_thread, NULL, motor_schedule_thread_func, NULL);
                    if (ret != 0) {
                        printf("❌ 创建周期采样线程失败！错误码：%d\n", ret);
                    } else {
                        printf("✅ 成功创建周期采样线程\n");
                    }
                }
            }
        }

        if(obj == objects.btn_stop_all)
        {
            motor_thread_stop_flag = true;
            sample_motor_flag = 0;
            rotate_motor_flag = 0;
            sample_motor_stop();        //关闭采样电机
            motor_pause();              //停止旋转电机
        }
    }
}

void action_user_shutdown_reboot(lv_event_t * e)       //关机和重启
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);
    if(code == LV_EVENT_PRESSED)
    {
        if(obj == objects.btn_user_reboot)
        {
            // save_logs_to_json();
            system("reboot");
        }
        else if(obj == objects.btn_user_shutdown)
        {
            // save_logs_to_json();
            system("shutdown -h now");
        }
    }
}

void action_btn_factory_reset(lv_event_t * e)   //恢复出场设置
{
    (void)e;
    //初始化shift页面数据
    save_shift_data(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,"s","s","s");
    set_var_start_time_1(0);
    set_var_start_time_2(0);
    set_var_start_time_3(0);
    set_var_stop_time_1(0);
    set_var_stop_time_2(0);
    set_var_stop_time_3(0);
    set_var_sample_times_1(0);
    set_var_sample_times_2(0);
    set_var_sample_times_3(0);
    set_var_sample_motor_ccw_seconds_1(0);
    set_var_sample_motor_cw_seconds_1(0);
    set_var_sample_motor_stop_seconds_1(0);
    set_var_unit_motor_ccw_seconds_1("s");
    set_var_unit_motor_cw_seconds_1("s");
    set_var_unit_motor_stop_seconds_1("s");
    //初始化sample页面数据
    save_sample_data(0,0,0,"s","s","s");
    set_var_sample_motor_ccw_seconds(0);
    set_var_sample_motor_cw_seconds(0);
    set_var_sample_motor_stop_seconds(0);
    set_var_unit_motor_ccw_seconds("s");
    set_var_unit_motor_cw_seconds("s");
    set_var_unit_motor_stop_seconds("s");
    //初始化communicate页面数据
    save_communicate_data("","","","",0);
    set_var_address("");
    set_var_dns("");
    set_var_gateway("");
    set_var_phonenum("");
    set_var_warning_tem(0);
    //初始化test页面数据
    save_test_data(0,0);
    set_var_rotational_speed(0);
}

void action_btn_sample_motor(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);
    if(code == LV_EVENT_PRESSED)
    {
        if(obj == objects.btn_sample_motor_cw && sample_motor_flag == 0)   //进行电机正转操作
        {
            sample_motor_flag = 1;
            add_log_to_container(objects.sampling_frequency_container,"执行了采样电机正转");
            lv_obj_add_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);   //将反转按钮设为disabled
            sample_motor_cw();      //电机正转
        }
        else if(obj == objects.btn_sample_motor_ccw && sample_motor_flag == 0)   //进行电机反转操作
        {
            sample_motor_flag = 1;
            add_log_to_container(objects.sampling_frequency_container,"执行了采样电机反转");
            lv_obj_add_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);   //将手动取灰按钮设为disabled
            sample_motor_ccw();     //电机反转
        }
        else if(obj == objects.btn_manual_take_cw && sample_motor_flag == 0)
        {
            sample_motor_flag = 1;
            manual_time_cw = 0;                   // 每次启动从0计数
            lv_timer_resume(manual_timer_cw);
            lv_timer_pause(manual_timer_ccw);

            lv_obj_clear_flag(objects.tips_sample, LV_OBJ_FLAG_HIDDEN); // 显示提示
            lv_obj_add_state(objects.btn_manual_take_ccw, LV_STATE_DISABLED);   //将手动清灰按钮设为disabled
            lv_label_set_text(objects.tips_sample, "手动取灰已执行0秒\n推荐时间为30秒");

            sample_motor_cw();      //电机正转
        }

        else if(obj == objects.btn_manual_take_ccw && sample_motor_flag == 0)
        {
            sample_motor_flag = 1;
            manual_time_ccw = 0;                  // 每次启动从0计数
            lv_timer_resume(manual_timer_ccw);
            lv_timer_pause(manual_timer_cw);

            lv_obj_clear_flag(objects.tips_sample, LV_OBJ_FLAG_HIDDEN); // 显示提示
            lv_obj_add_state(objects.btn_manual_take_cw, LV_STATE_DISABLED);   //将手动取灰按钮设为disabled
            lv_label_set_text(objects.tips_sample, "手动清灰已执行0秒\n推荐时间为30秒");

            sample_motor_ccw();     //电机反转
        }
        else if((obj == objects.btn_sample_stop && sample_motor_flag == 1) || (obj == objects.btn_sample_motor_stop && sample_motor_flag == 1))       //采样电机停止操作
        {
            sample_motor_flag = 0;
            lv_timer_pause(manual_timer_cw);
            lv_timer_pause(manual_timer_ccw);

            if(manual_time_cw > 0) {
                char log_buf[64];
                snprintf(log_buf, sizeof(log_buf), "执行了%d秒手动取灰", manual_time_cw);
                add_log_to_container(objects.sampling_frequency_container, log_buf);
            }

            if(manual_time_ccw > 0) {
                char log_buf[64];
                snprintf(log_buf, sizeof(log_buf), "执行了%d秒手动清灰", manual_time_ccw);
                add_log_to_container(objects.sampling_frequency_container, log_buf);
            }

            manual_time_cw = 0;
            manual_time_ccw = 0;

            lv_obj_add_flag(objects.tips_sample, LV_OBJ_FLAG_HIDDEN);

            add_log_to_container(objects.sampling_frequency_container,"执行了电机停止");
            motor_thread_stop_flag = true;
            lv_obj_clear_state(objects.btn_manual_take_cw, LV_STATE_DISABLED);
            lv_obj_clear_state(objects.btn_manual_take_ccw, LV_STATE_DISABLED);
            lv_obj_clear_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);
            lv_obj_clear_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);
            lv_obj_clear_state(objects.btn_auto_take_cw, LV_STATE_DISABLED);
            sample_motor_stop();        //停止电机
        }
    }
}

void action_btn_auto_take_cw(lv_event_t * e)        //自动取样按钮
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);
    if(code == LV_EVENT_PRESSED)
    {
        if(obj == objects.btn_auto_take_cw)
        {
            sample_motor_ccw_seconds = get_var_sample_motor_ccw_seconds();
            sample_motor_cw_seconds = get_var_sample_motor_cw_seconds();
            sample_motor_stop_seconds = get_var_sample_motor_stop_seconds();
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
}

void *motor_thread_func(void *arg)  //自动取灰线程
{
    printf(">> 电机自动取灰启动\n");

    // 根据 dropdown 选择 s/m/h，转换成秒倍率
    int ccw_unit  = get_unit_seconds(objects.unit_motor_ccw_seconds);
    int cw_unit   = get_unit_seconds(objects.unit_motor_cw_seconds);
    int stop_unit = get_unit_seconds(objects.unit_motor_stop_seconds);

    // === 【按单位换算成秒】===
    int ccw_time  = sample_motor_ccw_seconds * ccw_unit;
    int cw_time   = sample_motor_cw_seconds  * cw_unit;
    int stop_time = sample_motor_stop_seconds * stop_unit;

    lv_obj_add_state(objects.btn_manual_take_cw, LV_STATE_DISABLED);   //将手动取灰按钮设为disabled
    lv_obj_add_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);   //将手动取灰按钮设为disabled
    lv_obj_add_state(objects.btn_manual_take_ccw, LV_STATE_DISABLED);   //将手动取灰按钮设为disabled
    lv_obj_add_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);   //将手动取灰按钮设为disabled
    lv_obj_add_state(objects.btn_auto_take_cw, LV_STATE_DISABLED);   //将自动取灰按钮设为disabled

    sample_motor_flag = 1;
    time_t start_time = time(NULL);  // 获取当前时间，作为第一个阶段计时起点
    time_t now;
    int elapsed = 0;    //已经经过的秒数

    // 电机控制状态机四个阶段：
    enum { PHASE_CCW, PHASE_STOP, PHASE_CW, PHASE_DONE } phase = PHASE_CCW;
    bool ccw_started = false, stop_started = false, cw_started = false;
    while (phase != PHASE_DONE && !motor_thread_stop_flag)
    {
        now = time(NULL);
        elapsed = now - start_time;

        if (motor_thread_stop_flag == true)     //检测是否按下停止按钮
        {
            sample_motor_stop();    //电机停止
            // printf(">> 电机自动取灰线程收到停止请求，立即退出\n");
            break;
        }

        switch (phase)
        {
            case PHASE_CCW:
                if (!ccw_started) {
                    sample_motor_ccw();     //电机反转
                    // printf(">> 阶段 1：逆时针启动 (%d 秒)\n", sample_motor_ccw_seconds);
                    ccw_started = true;
                }
                if (elapsed >= ccw_time) {
                    sample_motor_stop();    //电机停止
                    phase = PHASE_STOP;
                    start_time = time(NULL); // 重置起点时间
                }
                break;

            case PHASE_STOP:
                if (!stop_started) {
                    sample_motor_stop();    //电机停止
                    // printf(">> 阶段 2：停止 (%d 秒)\n", sample_motor_stop_seconds);
                    stop_started = true;
                }
                if (elapsed >= stop_time) {
                    phase = PHASE_CW;
                    start_time = time(NULL);
                }
                break;

            case PHASE_CW:
                if (!cw_started) {
                    sample_motor_cw();     //电机正转
                    // printf(">> 阶段 3：顺时针启动 (%d 秒)\n", sample_motor_cw_seconds);
                    cw_started = true;
                }
                if (elapsed >= cw_time) {
                    sample_motor_stop();    //电机停止
                    phase = PHASE_DONE;
                }
                break;

            default:
                break;
        }

        usleep(100 * 1000); // 每 100ms 检查一次，降低CPU占用
    }

    motor_thread_stop_flag = false;
    sample_motor_flag = 0;
    char auto_log[128];
    snprintf(auto_log, sizeof(auto_log),
            "执行了一次自动采样 正转时间为%ds，反转时间为%ds，停止时间为%ds",
            sample_motor_cw_seconds, sample_motor_ccw_seconds, sample_motor_stop_seconds);
    add_log_to_container(objects.sampling_frequency_container,auto_log);
    lv_obj_clear_state(objects.btn_manual_take_cw, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_manual_take_ccw, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_sample_motor_cw, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_sample_motor_ccw, LV_STATE_DISABLED);
    lv_obj_clear_state(objects.btn_auto_take_cw, LV_STATE_DISABLED);   //将自动取灰按钮设为disabled
    printf(">> 电机自动取灰完成\n");
    pthread_exit(NULL);
}

/**
 * @brief 自动周期采样主线程
 * @desc 负责管理全天的自动采样任务调度。包含启动时的智能状态恢复、
 * 过时班次的自动跳过、以及基于时间的周期性采样触发。
 */
void *motor_schedule_thread_func(void *arg)
{
    // === 1. 状态初始化 ===
    int target_positions[] = {60000, 120000, 180000}; // 三个桶的电机目标位置
    sample_motor_flag = 1;
    rotate_motor_flag = 1;

    // 班次状态标记
    bool section_handled[3] = {false, false, false}; // 标记班次是否已彻底完成（或跳过）
    bool stop_handled[3]    = {false, false, false}; // 标记班次结束动作是否已执行

    for (int i = 1; i <= 3; i++)
    {
        // param高16位为桶编号(1~3)，低16位为状态(0:空闲)
        int param = (i << 16) | 0;
        lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param);
    }

    /*                      桶回零区域                          */
    // 发送回零指令
    // motor_go_home(10000, MOTOR_HOME_FORWARD);

    // char *label_home = malloc(128);
    // snprintf(label_home, 128, "桶回零中");
    // lv_async_call(ui_set_main_label_state, label_home);

    // usleep(50000); // 确保UI刷新

    // // 等待机械回零完成
    // while (1)
    // {
    //     motor_get_status(&status);
    //     if (status.work_status == 0x20) break; // 0x20: 电机就绪/停止状态
    //     if (motor_thread_stop_flag) goto thread_exit; // 允许用户中断
    //     usleep(100000); // 100ms 轮询间隔
    // }

    /*                                                              */

    // === 2. 计算全天采样时间点 ===
    int executed_minutes[3][24*60] = {0}; // 记录每个采样点是否已执行，防止重复触发
    // 将小时转换为分钟 (0~1439)
    int starts[] = {start_time_1*60, start_time_2*60, start_time_3*60};
    int stops[]  = {stop_time_1*60, stop_time_2*60, stop_time_3*60};
    // 边界检查：确保结束时间不超过23:59
    for(int i=0;i<3;i++) if(stops[i]>=24*60) stops[i]=24*60-1;
    int samples[] = {sample_times_1, sample_times_2, sample_times_3};

    int sample_points[3][MAX_SAMPLES]; // 存储每个班次的具体采样分钟数
    for(int section=0; section<3; section++)
    {
        int total_duration = stops[section] - starts[section];
        int times = samples[section];
        if(times <= 0) continue;
        // 计算采样间隔（均匀分布）
        int interval = total_duration / times;
        if(interval == 0) interval = 1;
        for(int i=0; i<times; i++)
        {
            int t = starts[section] + i*interval;
            // 确保采样点不会超出班次结束时间
            if(t >= stops[section]) t = stops[section]-1;
            sample_points[section][i] = t;
        }
    }

    // === 3. 启动时智能预处理 ===
    // 获取启动时的当前时间，用于判断哪些班次需要跳过或恢复
    time_t now_init = time(NULL);
    struct tm tm_init = *localtime(&now_init);
    int curr_min_init = tm_init.tm_hour*60 + tm_init.tm_min;

    int first_active_section = -1; // 用于记录当天第一个尚未结束的班次索引

    for(int section=0; section<3; section++)
    {
        // 如果班次有效（结束时间大于开始时间）
        if (stops[section] > starts[section])
        {
            // 情况A：当前时间已超过该班次结束时间 -> 视为“已过时”，需要跳过
            if (curr_min_init >= stops[section])
            {
                stop_handled[section] = true;
                section_handled[section] = true;

                // 更新UI提示
                char *label_skip = malloc(128);
                snprintf(label_skip, 128, "切换桶中");
                lv_async_call(ui_set_main_label_state, label_skip);

                // 执行转盘动作，移走该班次对应的桶
                motor_move_incremental(15000, 120);
                while (1) 
                {
                    motor_get_status(&status);
                    int current_position = status.position;

                    if(motor_thread_stop_flag) goto thread_exit;

                    int reached = 0;
                    for (int i = 0; i < 3; i++) {
                        if (current_position == target_positions[i]) {
                            reached = 1;
                            break;
                        }
                    }
                    if (reached) break;
                    usleep(100000);
                }
                usleep(1000000);

                // 将该桶图标设为[完成]状态(2)
                int param = ((section + 1) << 16) | 2;
                lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param);
            }
            // 情况B：该班次尚未结束（未来或正在进行中），且是当天的第一个此类班次
            else if (first_active_section == -1)
            {
                first_active_section = section;
            }
        }
    }

    // === 4. 设置初始UI状态 ===
    if (first_active_section != -1)
    {
        // 如果当前时间早于第一个有效班次的开始时间
        if (curr_min_init < starts[first_active_section])
        {
            // 显示“等待第N班”
            char *label_wait = malloc(128);
            snprintf(label_wait, 128, "等待第 %d 班采样中", first_active_section + 1);
            lv_async_call(ui_set_main_label_state, label_wait);
        }
        // 如果当前时间处于某个班次进行中
        else
        {
            // 立即将当前班次的桶图标设为[进行中]状态(1)
            int param_curr = ((first_active_section + 1) << 16) | 1;
            lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param_curr);

            // 查找下一个尚未执行的采样点
            int next_sample_idx = -1;
            for (int i = 0; i < samples[first_active_section]; i++)
            {
                if (sample_points[first_active_section][i] >= curr_min_init)
                {
                    next_sample_idx = i;
                    break;
                }
            }

            char *label_progress = malloc(128);
            if (next_sample_idx != -1)
            {
                // 找到了下一个采样点，显示等待该次采样
                snprintf(label_progress, 128, "等待第 %d 班 第 %d 次采样中", 
                         first_active_section + 1, next_sample_idx + 1);
            }
            else
            {
                // 当前班次的所有采样点时间已过（处于班次末尾的空闲期）
                if (first_active_section < 2)
                {
                    // 如果还有下一班，显示等待下一班
                    snprintf(label_progress, 128, "等待第 %d 班采样中", first_active_section + 2);
                }
                else
                {
                    // 如果是最后一班，显示今日完成
                    snprintf(label_progress, 128, "采样完成");
                }
            }
            lv_async_call(ui_set_main_label_state, label_progress);
        }
    }
    else
    {
        // 所有班次均已过时
        char *label_done = malloc(128);
        snprintf(label_done, 128, "采样完成");
        lv_async_call(ui_set_main_label_state, label_done);
    }

    // === 5. 主任务循环 ===
    // 每秒检查一次时间，触发相应的采样或切换动作
    while(!motor_thread_stop_flag && !(section_handled[0] && section_handled[1] && section_handled[2]))
    {
        time_t now = time(NULL);
        struct tm *timeinfo = localtime(&now);
        int curr_min = timeinfo->tm_hour*60 + timeinfo->tm_min;

        for(int section=0; section<3; section++)
        {
            // 跳过已处理完毕的班次
            if(section_handled[section] && stop_handled[section]) continue;

            // --- 场景1：班次间的等待期 ---
            // 如果处于上一个班次结束和当前班次开始之间
            if(section > 0 && curr_min >= stops[section-1] && curr_min < starts[section])
            {
                // 确保只设置一次标签
                if (!section_handled[section]) 
                {
                    char *label_wait = malloc(128);
                    snprintf(label_wait, 128, "等待第 %d 班采样中", section+1);
                    lv_async_call(ui_set_main_label_state, label_wait);
                }
            }

            // --- 场景2：班次进行中，检查采样触发点 ---
            if(curr_min >= starts[section] && curr_min < stops[section])
            {
                for(int i=0; i<samples[section]; i++)
                {
                    int point = sample_points[section][i];
                    // 到达采样时间点，且该点尚未执行过
                    if(curr_min == point && executed_minutes[section][point] == 0)
                    {
                        executed_minutes[section][point] = 1; // 标记为已执行

                        // 如果是本班次第1次采样，更新桶图标状态
                        if(i == 0)
                        {
                            if (section > 0) {
                                // 上一个桶 -> [完成]
                                int param_prev = (section << 16) | 2;
                                lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param_prev);
                            }
                            // 当前桶 -> [进行中]
                            int param_curr = ((section + 1) << 16) | 1;
                            lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param_curr);
                        }

                        // 预计算各动作步数
                        int ccw_unit  = get_unit_seconds(objects.unit_motor_ccw_seconds_1);
                        int cw_unit   = get_unit_seconds(objects.unit_motor_cw_seconds_1);
                        int stop_unit = get_unit_seconds(objects.unit_motor_stop_seconds_1);
                        int step_time = 100000; // 单步延时 100ms
                        int steps_ccw  = (sample_motor_ccw_seconds_1 * ccw_unit * 1000000) / step_time;
                        int steps_cw   = (sample_motor_cw_seconds_1 * cw_unit * 1000000) / step_time;

                        // -- 动作1：排灰 (反转) --
                        char *lbl1 = malloc(128);
                        snprintf(lbl1, 128, "第 %d 班 第 %d 次 排灰中", section+1, i+1);
                        lv_async_call(ui_set_main_label_state, lbl1);
                        sample_motor_ccw();            // 执行采样电机反转
                        for(int j=0; j<steps_ccw; j++) {
                            if(motor_thread_stop_flag) goto thread_exit;
                            usleep(step_time);
                        }

                        // -- 动作2：空闲等待 --
                        char *lbl2 = malloc(128);
                        snprintf(lbl2, 128, "第 %d 班 第 %d 次 空闲中", section+1, i+1);
                        lv_async_call(ui_set_main_label_state, lbl2);
                        sample_motor_stop();            // 执行采样电机停止
                        usleep(500000); 
                        if(motor_thread_stop_flag) goto thread_exit;

                        // -- 动作3：取灰 (正转) --
                        char *lbl3 = malloc(128);
                        snprintf(lbl3, 128, "第 %d 班 第 %d 次 取灰中", section+1, i+1);
                        lv_async_call(ui_set_main_label_state, lbl3);
                        sample_motor_cw();              // 执行采样电机正转
                        for(int j=0; j<steps_cw; j++) {
                            if(motor_thread_stop_flag) goto thread_exit;
                            usleep(step_time);
                        }

                        // -- 动作4：采样结束，回到空闲 --
                        char *lbl4 = malloc(128);
                        snprintf(lbl4, 128, "第 %d 班 第 %d 次 空闲中", section+1, i+1);
                        lv_async_call(ui_set_main_label_state, lbl4);
                        sample_motor_stop();            // 执行采样电机停止
                    }
                }
            }

            // --- 场景3：班次结束 ---
            // 到达结束时间，且尚未执行结束动作
            if(curr_min >= stops[section] && !stop_handled[section] && stops[section] > starts[section])
            {
                stop_handled[section] = true;
                section_handled[section] = true;

                printf(">> [%ld] 第%d班结束，切换转盘\n", time(NULL), section+1);

                char *label_end = malloc(128);
                snprintf(label_end, 128, "第 %d 班采样完成，切换桶中", section+1);
                lv_async_call(ui_set_main_label_state, label_end);

                // 执行转盘动作
                motor_move_incremental(15000, 120);
                while (1) 
                {
                    motor_get_status(&status);
                    int current_position = status.position;

                    if(motor_thread_stop_flag) goto thread_exit;

                    int reached = 0;
                    for (int i = 0; i < 3; i++) {
                        if (current_position == target_positions[i]) {
                            reached = 1;
                            break;
                        }
                    }
                    if (reached) break;
                    usleep(100000);
                }
                usleep(1000000);
                

                // 将当前桶图标设为[完成]状态(2)
                int param = ((section+1) << 16) | 2;
                lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param);
            }
        }
        sleep(1); // 1秒检查周期
    }

thread_exit:
    ;
    // === 6. 线程退出处理 ===
    char *final_label = malloc(64);
    snprintf(final_label, 64, motor_thread_stop_flag ? "用户停止采样" : "采样完成");
    lv_async_call(ui_set_main_label_state, final_label);

    sample_motor_flag = 0;
    rotate_motor_flag = 0;
    printf(">> [%ld] 自动周期采样线程退出\n", time(NULL));
    pthread_exit(NULL);
}

void action_btn_rotate_motor(lv_event_t * e)    //旋转电机测试按钮
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);
    if(code == LV_EVENT_PRESSED)
    {
        if(obj == objects.btn_rotate_motor_cw && rotate_motor_flag == 0)      //执行旋转电机正转操作
        {
            rotate_motor_flag = 1;
            lv_obj_add_state(objects.btn_rotate_motor_ccw, LV_STATE_DISABLED);   //将反转按钮设为disabled
            rotational_speed = get_var_rotational_speed();
            motor_forward(rotational_speed);        //发送旋转电机正转指令
            add_log_to_container(objects.sampling_frequency_container, "执行了旋转电机正转");
        }
        else if(obj == objects.btn_rotate_motor_ccw && rotate_motor_flag == 0)        //执行旋转电机反转操作
        {
            rotate_motor_flag = 1;
            lv_obj_add_state(objects.btn_rotate_motor_cw, LV_STATE_DISABLED);   //将正转按钮设为disabled
            rotational_speed = get_var_rotational_speed();
            motor_reverse(rotational_speed);
            add_log_to_container(objects.sampling_frequency_container, "执行了旋转电机反转");
        }
        else if(obj == objects.btn_rotate_motor_stop && rotate_motor_flag == 1)       //执行旋转电机停止操作
        {
            rotate_motor_flag = 0;
            lv_obj_clear_state(objects.btn_rotate_motor_cw, LV_STATE_DISABLED);   //将正转按钮设为abled
            lv_obj_clear_state(objects.btn_rotate_motor_ccw, LV_STATE_DISABLED);   //将反转按钮设为abled
            motor_pause();
            add_log_to_container(objects.sampling_frequency_container, "执行了旋转电机停止");
        }
        else if(obj == objects.btn_rotate_motor_absolute_motion)    //旋转电机绝对运动
        {
            rotational_speed = get_var_rotational_speed();
            rotational_radius = get_var_rotational_radius();
            motor_move_absolute(rotational_speed,rotational_radius);
            add_log_to_container(objects.sampling_frequency_container, "执行了旋转电机绝对运动");
        }
        else if(obj == objects.btn_rotate_motor_incremental_motion)     //旋转电机增量运动
        {
            rotational_speed = get_var_rotational_speed();
            rotational_radius = get_var_rotational_radius();
            motor_move_incremental(rotational_speed,rotational_radius);
            add_log_to_container(objects.sampling_frequency_container, "执行了旋转电机增量运动");
        }
        else if(obj == objects.btn_rotate_motor_return_program0)    //旋转电机回程序零
        {
            rotational_speed = get_var_rotational_speed();
            motor_return_home(rotational_speed);
            add_log_to_container(objects.sampling_frequency_container, "执行了旋转电机回程序零");
        }
        else if(obj == objects.btn_rotate_motor_return_mechanical0)     //旋转电机回机械零
        {
            rotational_speed = get_var_rotational_speed();
            motor_go_home(rotational_speed,MOTOR_HOME_FORWARD);
            add_log_to_container(objects.sampling_frequency_container, "执行了旋转电机回机械零");
        }
    }
}

/*                      测试页面线程                              */
void *motor_sample_thread_func(void *arg)
{
    int target_positions[] = {60000, 120000, 180000};   // 定义目标位置
    struct timeval start, now;
    gettimeofday(&start, NULL);

    for (int i = 4; i <= 6; i++)    //恢复成空桶
    {
        int param = (i << 16) | 0;  // 0 表示 empty
        lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param);
    }

    printf(">> 自动采样线程启动\n");
    motor_thread_stop_flag = false;  // 线程运行时清除停止标志

    // 回机械零位
    // motor_go_home(10000, MOTOR_HOME_FORWARD);
    // char *label7 = malloc(64);
    // snprintf(label7, 64, "桶回零中");
    // lv_async_call(ui_set_main_label, label7);
    // usleep(50000);
    // while(1) 
    // {
    //     motor_get_status(&status);
    //     if(status.work_status == 0x20) break; // 回零完成
    //     if (motor_thread_stop_flag) break;
    //     gettimeofday(&now, NULL);
    //     double elapsed = (now.tv_sec - start.tv_sec) + (now.tv_usec - start.tv_usec) / 1e6;
    //     if (elapsed > 30.0) {   // 超过 30 秒
    //         printf("回零超时，退出等待\n");
    //         motor_thread_stop_flag = true;
    //         break;
    //     }
    //     usleep(50000);
    // }

    // 获取配置数值
    int test_ccw_time  = get_var_test_ccw_time();
    int test_wait_time_1 = get_var_test_wait_time_1();
    int test_cw_time    = get_var_test_cw_time();
    int test_wait_time_2 = get_var_test_wait_time_2();
    int test_sample_time = get_var_test_sample_time();
    
    save_test_params(test_ccw_time,test_wait_time_1,test_cw_time,test_wait_time_2,test_sample_time);

    sample_motor_flag = 1;

    // 执行三班采样
    for (int batch = 0; batch < 3 && !motor_thread_stop_flag; batch++)
    {
        // ===================== 桶状态更新 =====================
        if (batch == 0) {
            // 第一班开始 → 桶4显示 ing
            int param = (4 << 16) | 1;
            lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param);
        }
        else if (batch == 1) {
            // 第二班开始前 → 桶4 full，桶5 ing
            int param1 = (4 << 16) | 2;
            int param2 = (5 << 16) | 1;
            lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param1);
            lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param2);
        }
        else if (batch == 2) {
            // 第三班开始前 → 桶5 full，桶6 ing
            int param1 = (5 << 16) | 2;
            int param2 = (6 << 16) | 1;
            lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param1);
            lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param2);
        }


        // 每班次的采样
        for (int i = 0; i < test_sample_time && !motor_thread_stop_flag; i++)
        {
            if(motor_thread_stop_flag) break;

            char *label1 = malloc(64);
            snprintf(label1, 64, "第 %d 班 第 %d 次 排灰中", batch + 1, i + 1);
            lv_async_call(ui_set_main_label, label1);
            sample_motor_ccw();
            for(int t = 0; t < test_ccw_time*10 && !motor_thread_stop_flag; t++) usleep(100000);

            if(motor_thread_stop_flag) break;
            sample_motor_stop();
            char *label2 = malloc(64);
            snprintf(label2, 64, "第 %d 班 第 %d 次 停止中", batch + 1, i + 1);
            lv_async_call(ui_set_main_label, label2);
            for(int t = 0; t < test_wait_time_1*10 && !motor_thread_stop_flag; t++) usleep(100000);

            if (motor_thread_stop_flag) break;
            char *label3 = malloc(64);
            snprintf(label3, 64, "第 %d 班 第 %d 次 取灰中", batch + 1, i + 1);
            lv_async_call(ui_set_main_label, label3);
            sample_motor_cw();
            for (int t = 0; t < test_cw_time * 10 && !motor_thread_stop_flag; t++) usleep(100000);

            if (motor_thread_stop_flag) break;
            sample_motor_stop();
            char *label4 = malloc(64);
            snprintf(label4, 64, "第 %d 班 第 %d 次 空闲中", batch + 1, i + 1);
            lv_async_call(ui_set_main_label, label4);
            for (int t = 0; t < test_wait_time_2 * 10 && !motor_thread_stop_flag; t++) usleep(100000);
        }

        if (motor_thread_stop_flag) break;

        // 完成一班后换桶
        motor_move_incremental(15000, 120);
        char *label5 = malloc(64);
        snprintf(label5, 64, "第 %d 班 采样完成 正在切换桶中", batch + 1);
        lv_async_call(ui_set_main_label, label5);

        while (1) 
        {
            motor_get_status(&status);
            int current_position = status.position;

            int reached = 0;
            for (int i = 0; i < 3; i++) {
                if (current_position == target_positions[i]) {
                    reached = 1;
                    break;
                }
            }
            if (reached) break;
            usleep(100000);
        }
        usleep(1000000);
    }

    char log_buf[256];
    snprintf(log_buf, sizeof(log_buf),
             "采样测试结束，反转时间=%d, 等待时间=%d, 正转时间=%d, 空闲时间=%d, 每班采样次数=%d",
             test_ccw_time, test_wait_time_1, test_cw_time, test_wait_time_2, test_sample_time);
    add_log_to_container(objects.sampling_frequency_container, log_buf);

    sample_motor_flag = 0;
    rotate_motor_flag = 0;

    char *final_label = malloc(64);
    if (motor_thread_stop_flag) {
        snprintf(final_label, 64, "用户停止采样");
        lv_async_call(ui_set_main_label, final_label);
        add_log_to_container(objects.sampling_frequency_container, "用户停止采样");
    } else {
        int param = (6 << 16) | 2; // 桶3 full
        lv_async_call(switch_barrel_icon_async, (void*)(intptr_t)param);
        snprintf(final_label, 64, "采样完成");
        lv_async_call(ui_set_main_label, final_label);
        add_log_to_container(objects.sampling_frequency_container, "采样完成");
    }

    printf(">> 自动采样线程完成\n");
    pthread_exit(NULL);
}

void action_test_start(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);
    if(code == LV_EVENT_PRESSED)
    {
        if(obj == objects.test_start_all && sample_motor_flag == 0)
        {
            // 这里启动线程
            pthread_t sample_thread;

            // 创建线程，线程入口函数是 motor_sample_thread_func
            int ret = pthread_create(&sample_thread, NULL, motor_sample_thread_func, NULL);
            if (ret != 0) {
                printf("线程创建失败: %d\n", ret);
            } else {
                printf("线程创建成功，自动采样开始\n");
            }
        }
        else if(obj == objects.test_stop_all)
        {
            motor_thread_stop_flag = true;  // 设置停止标志
            sample_motor_stop();    //电机停止
        }
    }
}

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