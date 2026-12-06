#include "board.h"
#include "tm1638.h"

/* ------------------------------------------------------------
   TM1638 三线时序（LSB 先行，CLK 上升沿锁存，下降沿时读 DIO）

   12MHz 1T 下 8 个 nop + 循环开销 ≈ 0.9us/半周期，约 500kHz，
   比 TM1638 上限低一截，读键时更容易一次读对。
   ------------------------------------------------------------ */
#define TM_DLY()    do { NOP(); NOP(); NOP(); NOP(); NOP(); NOP(); NOP(); NOP(); } while (0)

static void tm_write_byte(u8 dat)
{
    u8 i;
    for (i = 0; i < 8; i++) {
        P_CLK = 0;
        TM_DLY();
        if (dat & 0x01) P_DIO = 1; else P_DIO = 0;
        dat >>= 1;
        TM_DLY();
        P_CLK = 1;
        TM_DLY();
    }
}

static u8 tm_read_byte(void)
{
    u8 i, dat = 0;
    P_DIO = 1;                 /* 释放数据线，准双向口此时可作输入 */
    for (i = 0; i < 8; i++) {
        dat >>= 1;
        P_CLK = 0;
        TM_DLY();
        if (P_DIO) dat |= 0x80;
        TM_DLY();
        P_CLK = 1;
        TM_DLY();
    }
    return dat;
}

static void tm_cmd(u8 cmd)
{
    P_STB = 0;
    tm_write_byte(cmd);
    P_STB = 1;
}

void tm1638_init(void)
{
    P_STB = 1;
    P_CLK = 1;
    P_DIO = 1;
    tm_cmd(0x88 | (TM_BRIGHT_DEFAULT & 0x07));   /* 开显示 + 亮度 */
    tm1638_clear();
}

void tm1638_brightness(u8 level)
{
    tm_cmd(0x88 | (level & 0x07));
}

void tm1638_display_on(u8 on)
{
    if (on) tm1638_brightness(TM_BRIGHT_DEFAULT);
    else    tm_cmd(0x80);                        /* 关显示 */
}

void tm1638_write_seg(const u8 *seg, u8 n)
{
    u8 i;

    P_STB = 0;
    tm_write_byte(0x40);                         /* 写显存，地址自动加 1 */
    P_STB = 1;

    P_STB = 0;
    tm_write_byte(0xC0);                         /* 起始地址 0x00 */
    for (i = 0; i < n; i++) {
        tm_write_byte(seg[i]);                   /* 段码：地址 2i */
        tm_write_byte(0x00);                     /* LED：地址 2i+1，本板未用 */
    }
    P_STB = 1;
}

void tm1638_clear(void)
{
    u8 zero[8];
    u8 i;
    for (i = 0; i < 8; i++) zero[i] = 0x00;
    tm1638_write_seg(zero, 8);
}

u8 tm1638_read_keys(u8 k[4])
{
    u8 i;

    P_STB = 0;
    tm_write_byte(0x42);                         /* 读键扫描数据 */
    for (i = 0; i < 24; i++) NOP();              /* 等键扫描数据稳定（约 2us） */
    for (i = 0; i < 4; i++) k[i] = tm_read_byte();
    P_STB = 1;

    return (k[0] | k[1] | k[2]) ? 1 : 0;
}
