#include "main.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

#define I2C_ADDR 0x44  // SHT31的I2C地址（左移1位）

bool i2c_ok = false;

// I2C总线设备文件
static int i2c_fd = -1;

// I2C初始化函数
void I2C_Init(void)
{
    const char *device = "/dev/i2c-5";
    i2c_fd = open(device, O_RDWR);
    if (i2c_fd < 0) {
        perror("Unable to open I2C device");
        i2c_ok = false;
        return;
    }

    if (ioctl(i2c_fd, I2C_SLAVE, I2C_ADDR) < 0) {
        perror("Unable to set I2C address");
        close(i2c_fd);
        i2c_ok = false;
        return;
    }

    i2c_ok = true;
}

int I2C_Read_Temperature(float *temperature)
{
    if (!i2c_ok) return -1;

    uint8_t data[6]; 
    uint16_t raw_temp;
    
    // 0x2400: 高重复性测量
    uint8_t cmd[2] = {0x24, 0x00};

    // 1. 发送命令
    if (write(i2c_fd, cmd, 2) != 2) return -1;

    // 2. 等待测量 (50ms 足够了)
    usleep(50000); 

    // 3. 读取数据
    // 虽然只要温度，但建议还是读完整的6字节，确保I2C时序完整
    if (read(i2c_fd, data, 6) != 6) return -1;

    // 4. 只解析前两个字节 (温度)
    raw_temp = (data[0] << 8) | data[1];
    
    // 公式: T = -45 + 175 * raw / 65535
    *temperature = -45.0f + 175.0f * ((float)raw_temp / 65535.0f);

    return 0;
}

// 读取湿度
int I2C_Read_Humidity(float *humidity)
{
    uint8_t data[6];
    uint16_t raw_humidity;

    // 发送读取温湿度的命令
    uint8_t cmd[2] = {0x24, 0x00};  // SHT31命令：启动测量
    if (write(i2c_fd, cmd, 2) != 2) {
        perror("Failed to send command");
        return -1;
    }

    // 延时100ms等待传感器测量
    usleep(100000);  // 100ms

    // 读取数据
    if (read(i2c_fd, data, 6) != 6) {
        perror("Failed to read data");
        return -1;
    }

    // 解析湿度数据
    raw_humidity = (data[3] << 8) | data[4];
    *humidity = 100.0 * raw_humidity / 65535.0;

    return 0;
}

// I2C资源释放
void I2C_Close(void)
{
    if (i2c_fd >= 0) {
        close(i2c_fd);
    }
}
