#include <linux/module.h>
#include <linux/init.h>
#include <linux/gpio.h>
#include <linux/delay.h>
#include <linux/kobject.h>
#include <linux/string.h>
#include <linux/interrupt.h>

// ================= 你的配置 =================
// GPIO3_B3 = 107
static int gpio_pin = 107; 
module_param(gpio_pin, int, 0644);
// ===========================================

#define DRIVER_NAME "ds18b20_driver"

static inline void pin_low(void) {
    gpio_direction_output(gpio_pin, 0);
}

static inline void pin_release(void) {
    gpio_direction_input(gpio_pin); 
}

static inline int pin_read(void) {
    return gpio_get_value(gpio_pin);
}

static int ds18b20_reset(void) {
    int presence;
    unsigned long flags;

    local_irq_save(flags);

    pin_low();
    udelay(750); 
    
    pin_release();
    udelay(70);  
    
    presence = pin_read();
    
    udelay(410); 
    
    local_irq_restore(flags);

    return presence; 
}

static void ds18b20_write_byte(u8 byte) {
    int i;
    unsigned long flags;

    for (i = 0; i < 8; i++) {
        local_irq_save(flags);
        
        pin_low();
        if (byte & 0x01) {
            udelay(2);      
            pin_release();
            udelay(60);     
        } else {
            udelay(60);     
            pin_release();
            udelay(2);      
        }
        
        local_irq_restore(flags);
        byte >>= 1;
    }
}

static u8 ds18b20_read_byte(void) {
    int i;
    u8 byte = 0;
    unsigned long flags;

    for (i = 0; i < 8; i++) {
        local_irq_save(flags);
        
        pin_low();
        udelay(2);      
        pin_release();
        udelay(8);      
        
        if (pin_read()) {
            byte |= (1 << i);
        }
        
        udelay(50);     
        local_irq_restore(flags);
    }
    return byte;
}

// 核心读取函数
static int read_temp_raw(void) {
    // 【修复1】变量声明全部移到函数最开头
    u8 lsb, msb;
    int16_t temp;
    
    // 1. 复位
    if (ds18b20_reset()) return -1; 
    
    // 2. 启动转换
    ds18b20_write_byte(0xCC); 
    ds18b20_write_byte(0x44); 
    
    // 3. 等待转换
    msleep(750); 
    
    // 4. 再次复位
    if (ds18b20_reset()) return -1;
    
    // 5. 读取数据
    ds18b20_write_byte(0xCC);
    ds18b20_write_byte(0xBE); 
    
    lsb = ds18b20_read_byte();
    msb = ds18b20_read_byte();
    
    temp = (msb << 8) | lsb;
    return temp;
}

static ssize_t temp_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf) {
    // 【修复1】变量声明全部移到开头
    int raw_temp;
    int temp_int, temp_frac;
    int sign = 1;

    raw_temp = read_temp_raw();
    
    if (raw_temp == -1) {
        return sprintf(buf, "Error: Device not found or timeout\n");
    }

    // 【修复2】移除所有浮点运算，改用纯整数计算
    // 处理负数
    if (raw_temp < 0) {
        sign = -1;
        raw_temp = -raw_temp; // 转为正数方便计算
    }

    // 整数部分：除以16 (右移4位)
    temp_int = raw_temp >> 4;
    
    // 小数部分：取低4位，乘以625 (1/16 = 0.0625)
    // 例如：0x1 表示 0.0625 => 1 * 625 = 625
    temp_frac = (raw_temp & 0x0F) * 625;

    if (sign == -1)
        return sprintf(buf, "-%d.%04d\n", temp_int, temp_frac);
    else
        return sprintf(buf, "%d.%04d\n", temp_int, temp_frac);
}

static struct kobj_attribute temp_attribute = __ATTR(ds18b20_temp, 0444, temp_show, NULL);

static int __init my_driver_init(void) {
    int ret;
    printk(KERN_INFO "DS18B20: Loading driver on GPIO %d...\n", gpio_pin);

    if (!gpio_is_valid(gpio_pin)) {
        printk(KERN_ERR "DS18B20: Invalid GPIO %d\n", gpio_pin);
        return -ENODEV;
    }
    
    ret = gpio_request(gpio_pin, DRIVER_NAME);
    if (ret) {
        printk(KERN_ERR "DS18B20: Failed to request GPIO %d (Error: %d)\n", gpio_pin, ret);
        return ret;
    }

    ret = sysfs_create_file(kernel_kobj, &temp_attribute.attr);
    if (ret) {
        gpio_free(gpio_pin);
        printk(KERN_ERR "DS18B20: Failed to create sysfs file\n");
        return ret;
    }

    printk(KERN_INFO "DS18B20: Success! Read temperature from /sys/kernel/ds18b20_temp\n");
    return 0;
}

static void __exit my_driver_exit(void) {
    sysfs_remove_file(kernel_kobj, &temp_attribute.attr);
    gpio_free(gpio_pin);
    printk(KERN_INFO "DS18B20: Unloaded\n");
}

module_init(my_driver_init);
module_exit(my_driver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("LubanCat");
