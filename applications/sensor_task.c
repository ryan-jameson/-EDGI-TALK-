#include <rtthread.h>
#include <rtdevice.h>
#include <board.h>
/* 全局变量，用于把数据共享给 LCD 界面 */
volatile float g_aht20_temp = 0.0;
volatile float g_aht20_humi = 0.0;
volatile int g_aht20_ready = 0; // 标志位，表示是否已经成功读到了第一笔数据
/* 经过实机测试验证的绝对正确引脚 */
#define SCL_PIN GET_PIN(9, 3)
#define SDA_PIN GET_PIN(9, 2)

#define AHT20_ADDR 0x38

/* 探测成功的专用延时，完美适配 U7 电平转换芯片的弱上拉 */
static void i2c_delay(void)
{
    volatile rt_uint32_t i = 800;
    while(i--);
}

/* 底层引脚控制 */
static void set_sda(int state)
{
    if (state) rt_pin_mode(SDA_PIN, PIN_MODE_INPUT);
    else { rt_pin_mode(SDA_PIN, PIN_MODE_OUTPUT); rt_pin_write(SDA_PIN, PIN_LOW); }
}

static void set_scl(int state)
{
    if (state) rt_pin_mode(SCL_PIN, PIN_MODE_INPUT);
    else { rt_pin_mode(SCL_PIN, PIN_MODE_OUTPUT); rt_pin_write(SCL_PIN, PIN_LOW); }
}

static int get_sda(void)
{
    rt_pin_mode(SDA_PIN, PIN_MODE_INPUT);
    return rt_pin_read(SDA_PIN);
}

/* 裸机 I2C 协议实现 */
static void i2c_start(void)
{
    set_sda(1); set_scl(1); i2c_delay();
    set_sda(0); i2c_delay();
    set_scl(0); i2c_delay();
}

static void i2c_stop(void)
{
    set_sda(0); i2c_delay();
    set_scl(1); i2c_delay();
    set_sda(1); i2c_delay();
}

static int i2c_write_byte(rt_uint8_t data)
{
    int ack;
    for (int i = 0; i < 8; i++) {
        set_sda((data & 0x80) ? 1 : 0); i2c_delay();
        set_scl(1); i2c_delay();
        set_scl(0); i2c_delay();
        data <<= 1;
    }
    set_sda(1); i2c_delay(); /* 释放SDA等待应答 */
    set_scl(1); i2c_delay();
    ack = get_sda();
    set_scl(0); i2c_delay();
    return (ack == 0); /* 0表示成功应答 */
}

static rt_uint8_t i2c_read_byte(int send_ack)
{
    rt_uint8_t data = 0;
    set_sda(1); i2c_delay(); /* 释放SDA准备读取 */
    for (int i = 0; i < 8; i++) {
        data <<= 1;
        set_scl(1); i2c_delay();
        if (get_sda()) data |= 1;
        set_scl(0); i2c_delay();
    }
    /* 发送应答位 (0: ACK, 1: NACK) */
    set_sda(send_ack ? 0 : 1); i2c_delay();
    set_scl(1); i2c_delay();
    set_scl(0); i2c_delay();
    set_sda(1); i2c_delay(); /* 释放SDA */
    return data;
}

/* 传感器主线程 */
void sensor_entry(void *parameter)
{
    rt_kprintf("\n[Sys] Starting Bare-Metal AHT20 Driver...\n");
    rt_thread_mdelay(100); /* 等待上电稳定 */

    /* 发送初始化指令: 0xBE, 0x08, 0x00 */
    i2c_start();
    if (i2c_write_byte((AHT20_ADDR << 1) | 0)) /* 写地址 */
    {
        i2c_write_byte(0xBE);
        i2c_write_byte(0x08);
        i2c_write_byte(0x00);
        rt_kprintf("[Success] AHT20 Initialized.\n");
    }
    else
    {
        rt_kprintf("[Error] Initialization failed. Sensor didn't ACK.\n");
    }
    i2c_stop();
    rt_thread_mdelay(20);

    /* 循环测量 */
    while (1)
    {
        /* 1. 触发测量: 0xAC, 0x33, 0x00 */
        i2c_start();
        if (i2c_write_byte((AHT20_ADDR << 1) | 0))
        {
            i2c_write_byte(0xAC);
            i2c_write_byte(0x33);
            i2c_write_byte(0x00);
        }
        i2c_stop();

        /* 2. 等待 80ms 让硬件完成空气采样 */
        rt_thread_mdelay(80);

        /* 3. 读取 6 字节数据 */
        i2c_start();
        if (i2c_write_byte((AHT20_ADDR << 1) | 1)) /* 读地址 */
        {
            rt_uint8_t buf[6];
            for (int i = 0; i < 6; i++)
            {
                buf[i] = i2c_read_byte(i < 5); /* 前5个字节回复ACK，最后1个回复NACK */
            }
            i2c_stop();

            /* 4. 解析数据 */
            if ((buf[0] & 0x80) == 0) /* 状态位 0 表示空闲/测量完成 */
            {
                rt_uint32_t humi_raw = ((rt_uint32_t)buf[1] << 12) | ((rt_uint32_t)buf[2] << 4) | (buf[3] >> 4);
                float humi = (humi_raw * 100.0) / 1048576.0;

                rt_uint32_t temp_raw = (((rt_uint32_t)(buf[3] & 0x0F)) << 16) | ((rt_uint32_t)buf[4] << 8) | buf[5];
                float temp = (temp_raw * 200.0) / 1048576.0 - 50.0;
                g_aht20_temp = temp;
                g_aht20_humi = humi;
                g_aht20_ready = 1; // 标记数据已准备好
                /* 整数打印防报错 */
                int t_i = (int)temp; int t_f = (int)((temp - t_i) * 10); if(t_f < 0) t_f = -t_f;
                int h_i = (int)humi; int h_f = (int)((humi - h_i) * 10);

                rt_kprintf("[Data] Temp: %d.%d C, Humi: %d.%d %%\n", t_i, t_f, h_i, h_f);
            }
        }
        else
        {
            i2c_stop();
            rt_kprintf("[Error] Failed to read data.\n");
        }

        rt_thread_mdelay(2000);
    }
}

int sensor_task_init(void)
{
    rt_thread_t tid = rt_thread_create("sensor", sensor_entry, RT_NULL, 2048, 20, 10);
    if (tid != RT_NULL) rt_thread_startup(tid);
    return 0;
}
