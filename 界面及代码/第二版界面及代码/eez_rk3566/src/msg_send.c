#include "main.h"

#include <fcntl.h>
#include <termios.h>
#include <iconv.h>

#define SMSC "0891683110808805F0"  // 固定短信中心号码

typedef struct {
    char phone[32];
    char text[512];
} sms_param_t;

// 手机号奇偶位交换，长度为奇数则末尾加F
static void swap_phone_digits(const char* phone, char* out) 
{
    int len = strlen(phone);
    char tmp[32];
    strcpy(tmp, phone);

    if(len % 2 != 0) {
        tmp[len] = 'F';
        tmp[len+1] = '\0';
        len++;
    }

    for(int i=0; i<len; i+=2) {
        out[i] = tmp[i+1];
        out[i+1] = tmp[i];
    }
    out[len] = '\0';
}

// UTF-8 -> UTF-16BE hex
static char* utf8_to_utf16be_hex(const char* input) 
{
    iconv_t cd = iconv_open("UTF-16BE", "UTF-8");
    if(cd == (iconv_t)-1) { perror("iconv_open"); return NULL; }

    size_t in_bytes = strlen(input);
    size_t out_bytes = in_bytes * 4;
    char* outbuf = malloc(out_bytes);
    if(!outbuf) return NULL;
    memset(outbuf, 0, out_bytes);

    char* inptr = (char*)input;
    char* outptr = outbuf;
    size_t in_left = in_bytes;
    size_t out_left = out_bytes;

    if(iconv(cd, &inptr, &in_left, &outptr, &out_left) == (size_t)-1) {
        perror("iconv failed");
        free(outbuf);
        iconv_close(cd);
        return NULL;
    }

    iconv_close(cd);

    int hex_len = (out_bytes - out_left) * 2 + 1;
    char* hexstr = malloc(hex_len);
    if(!hexstr) { free(outbuf); return NULL; }

    char* p = hexstr;
    for(size_t i=0; i<out_bytes - out_left; i++) {
        sprintf(p, "%02X", (unsigned char)outbuf[i]);
        p += 2;
    }
    *p = '\0';
    free(outbuf);
    return hexstr;
}

// 串口初始化
static int serial_open(const char* path) 
{
    int fd = open(path, O_RDWR | O_NOCTTY | O_SYNC);
    if(fd < 0) { perror("open"); return -1; }

    struct termios tty;
    tcgetattr(fd, &tty);
    cfsetispeed(&tty, B115200);
    cfsetospeed(&tty, B115200);
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~PARENB;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;
    tty.c_lflag = 0;
    tty.c_oflag = 0;
    tty.c_iflag = 0;
    tcflush(fd, TCIFLUSH);
    tcsetattr(fd, TCSANOW, &tty);

    return fd;
}

// 发送 AT 命令（没有返回值）
static void send_at(int fd, const char* cmd) 
{
    write(fd, cmd, strlen(cmd));
    write(fd, "\r", 1);
    usleep(300000); // 等待响应
}

// 发送 AT 命令并读取响应
static int send_at_command(int fd, const char *cmd, char *resp_buf, size_t buf_size)
{
    if (!cmd || !resp_buf) return -1;

    // 清空缓冲区
    memset(resp_buf, 0, buf_size);

    // 发送命令
    write(fd, cmd, strlen(cmd));
    write(fd, "\r", 1);

    // 读取响应
    usleep(200000);  // 给模块一点时间响应
    int n = read(fd, resp_buf, buf_size - 1);
    if (n <= 0) return -1;

    resp_buf[n] = '\0'; // 确保字符串结尾
    return n;
}

// 对外接口函数
int send_sms(const char* phone, const char* text) 
{
    if(!phone || !text) return -1;

    int fd = serial_open("/dev/ttyUSB3");
    if(fd < 0) return -1;

    send_at(fd, "AT");
    send_at(fd, "AT+CMGF=0"); // PDU 模式

    // 手机号处理
    char swapped[32] = {0};
    swap_phone_digits(phone, swapped);

    // 中文 -> UTF16BE Hex
    char* utf16hex = utf8_to_utf16be_hex(text);
    if(!utf16hex) { close(fd); return -1; }

    int text_bytes = strlen(utf16hex)/2;
    char text_len_hex[8];
    sprintf(text_len_hex, "%02X", text_bytes);

    // 构造 TPDU
    char tpdu[4096] = {0};
    snprintf(tpdu, sizeof(tpdu),
            "11000D91%s000800%s%s",
            swapped,
            text_len_hex,
            utf16hex);

    int tpdu_len = strlen(tpdu)/2;

    // 发送 AT+CMGS
    char cmd[64];
    sprintf(cmd, "AT+CMGS=%d", tpdu_len);
    send_at(fd, cmd);
    usleep(100000); // 等待 ">"

    write(fd, tpdu, strlen(tpdu));
    write(fd, "\x1A", 1); // Ctrl+Z

    printf("TPDU Sent: %s\n", tpdu);
    printf("AT+CMGS Length: %d\n", tpdu_len);

    free(utf16hex);
    close(fd);
    return 0;
}

// 检查号码是否合法
bool check_phone_number(const char *phone) 
{
    if (!phone) return false;

    // 去掉前导 +
    if (phone[0] == '+') phone++;

    // 必须是数字
    for (size_t i = 0; i < strlen(phone); i++) {
        if (phone[i] < '0' || phone[i] > '9') return false;
    }

    // 以86开头 → 国内号码（手机或座机）
    if (strncmp(phone, "86", 2) == 0) {
        const char *p = phone + 2;
        size_t len = strlen(p);

        // 手机号：11位
        if (len == 11) return true;

        // 座机：7-12位
        if (len >= 7 && len <= 12) return true;

        return false;
    }

    // 没有86 → 判断是否是国内手机号（11位）
    if (strlen(phone) == 11) return true;

    return false;
}

// 标准化号码：确保传给 send_sms 时一定是 86 开头
void normalize_phone(char *dst, size_t size, const char *src) 
{
    if (!src) {
        dst[0] = '\0';
        return;
    }

    if (src[0] == '+') src++;  // 去掉 +

    if (strncmp(src, "86", 2) == 0) {
        snprintf(dst, size, "%s", src);  // 保持86开头
    } else if (strlen(src) == 11) {
        snprintf(dst, size, "86%s", src);  // 自动补86
    } else {
        snprintf(dst, size, "%s", src);   // 原样复制（保险）
    }
}

// 短信发送线程函数
static void* send_sms_thread(void* arg) 
{
    sms_param_t* param = (sms_param_t*)arg;

    send_sms(param->phone, param->text);

    free(param);
    return NULL;
}

// 短信发送封装函数
int send_sms_async(const char* phone_in, const char* text)
{
    if (!phone_in || !text) return -1;

    // 检查号码是否合法
    if (!check_phone_number(phone_in)) {
        show_phonenum_msg("请注意号码格式", false);
        return -2;
    }

    // 为线程参数申请内存
    sms_param_t* param = malloc(sizeof(sms_param_t));
    if(!param) return -3;

    // 标准化号码
    normalize_phone(param->phone, sizeof(param->phone), phone_in);

    // 拷贝短信内容
    snprintf(param->text, sizeof(param->text), "%s", text);

    // 启动线程发送
    pthread_t tid;
    if (pthread_create(&tid, NULL, send_sms_thread, param) != 0) {
        perror("pthread_create");
        free(param);
        show_phonenum_msg("发送失败", false);
        return -4;
    }

    pthread_detach(tid);
    show_phonenum_msg("发送成功！", true);
    return 0;
}