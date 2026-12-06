/* ============================================================
   STC8G 的 IAP / EEPROM 底层操作

   12MHz 主频：IAP_TPS(0xF5) 必须写 12；IAP_CONTR 只置 IAPEN=1 (0x80)，
   按 STC15 习惯写 0x87 在 8G 上是错的。触发前后关总中断，避免
   Timer0 打断 5A/A5 触发序列。
   ============================================================ */
#include "board.h"
#include "eeprom.h"

/* cmd: 1=读, 2=字节编程, 3=扇区擦除。addr 是 EEPROM 区内相对地址。 */
static u8 iap_cmd(u8 cmd, u8 addr, u8 val)
{
    u8 v;

    IAP_CONTR = 0x80;           /* IAPEN = 1 */
    IAP_TPS   = 12;             /* 12MHz */
    IAP_CMD   = cmd;
    IAP_ADDRH = 0;              /* 本固件只用 IAP 0x0000..0x00FE */
    IAP_ADDRL = addr;
    if (cmd == 0x02) IAP_DATA = val;

    EA = 0;
    IAP_TRIG = 0x5A;
    IAP_TRIG = 0xA5;
    NOP();
    EA = 1;
    v = IAP_DATA;

    IAP_CMD   = 0;              /* 命令清零，防止误触发 */
    IAP_CONTR = 0;              /* 关闭 IAP */
    return v;
}

u8 ee_read(u8 addr)
{
    return iap_cmd(0x01, addr, 0);
}

void ee_program(u8 addr, u8 val)
{
    (void)iap_cmd(0x02, addr, val);
}

void ee_erase(void)
{
    (void)iap_cmd(0x03, 0x00, 0);   /* 扇区内任意地址都行，擦 IAP 第 0 扇区 */
}
