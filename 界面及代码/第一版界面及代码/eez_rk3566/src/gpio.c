#include "gpio.h"
#include <gpiod.h>
#include <stdio.h>
#include <stdlib.h>

struct gpio_handle dir_gpio = {0};   // GPIO1_B0 => 8
struct gpio_handle en_gpio  = {0};   // GPIO1_A4 => 4

#define SAFE_DELAY_US 150000    //150毫秒
#define MOTOR_OP_SAFE_DELAY_BEFORE 100000   // 操作前延时 100ms
#define MOTOR_OP_SAFE_DELAY_AFTER  50000    // 操作后延时 50ms

int gpio_init(struct gpio_handle *handle, const char *chipname, unsigned int line_num) {
    handle->chip = gpiod_chip_open_by_name(chipname);
    if (!handle->chip) {
        perror("Open chip failed");
        return -1;
    }

    handle->line = gpiod_chip_get_line(handle->chip, line_num);
    if (!handle->line) {
        perror("获取引脚失败");
        gpiod_chip_close(handle->chip);
        return -1;
    }

    if (gpiod_line_request_output(handle->line, "gpio_control", 0) < 0) {
        perror("设置引脚为输出失败");
        gpiod_chip_close(handle->chip);
        return -1;
    }

    return 0;
}

int gpio_set_value(struct gpio_handle *handle, int value) {
    if (!handle->line) {
        fprintf(stderr, "引脚未初始化\n");
        return -1;
    }
    return gpiod_line_set_value(handle->line, value);
}

void gpio_release(struct gpio_handle *handle) {
    if (handle->line) {
        gpiod_line_release(handle->line);
        handle->line = NULL;
    }
    if (handle->chip) {
        gpiod_chip_close(handle->chip);
        handle->chip = NULL;
    }
}

void sample_motor_cw(void)    // 电机正转
{
    usleep(MOTOR_OP_SAFE_DELAY_BEFORE);
    gpio_set_value(&en_gpio, 0);    // 先确保停止
    usleep(SAFE_DELAY_US);          // 关键安全延时
    gpio_set_value(&dir_gpio, 0);   // 设置方向为正转
    usleep(20000);                  // 等待方向继电器稳定
    gpio_set_value(&en_gpio, 1);    // 启动电机
    usleep(MOTOR_OP_SAFE_DELAY_AFTER);
}

void sample_motor_ccw(void)    // 电机反转
{
    usleep(MOTOR_OP_SAFE_DELAY_BEFORE);
    gpio_set_value(&en_gpio, 0);    // 先确保停止
    usleep(SAFE_DELAY_US);          // 关键安全延时
    gpio_set_value(&dir_gpio, 1);   // 设置方向为反转
    usleep(20000);                  // 等待方向继电器稳定
    gpio_set_value(&en_gpio, 1);    // 启动电机
    usleep(MOTOR_OP_SAFE_DELAY_AFTER);
}

void sample_motor_stop(void)    //电机停止
{
    usleep(MOTOR_OP_SAFE_DELAY_BEFORE);
    gpio_set_value(&en_gpio, 0);    // 直接断开主电源
    // 注意：停止后保持当前方向状态不变
    usleep(MOTOR_OP_SAFE_DELAY_AFTER);
}
