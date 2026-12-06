#ifndef __EEPROM_H__
#define __EEPROM_H__

#include "board.h"

/* ============================================================
   STC8G1K17 的 EEPROM（IAP 型 Data Flash）
   ------------------------------------------------------------
   烧录用 -o program_eeprom_split=16384，把最后 1024 字节划成 EEPROM：
     IAP 0x0000..0x01FF -> 物理 0x4000..0x41FF  【本固件只用这里】
     IAP 0x0200..0x03FF -> 物理 0x4200..0x43FF  含出厂特殊参数，绝不碰

   扇区擦除以 512 字节为单位：ee_erase() 固定擦 IAP 第 0 扇区，
   也就是物理 0x4000..0x41FF，不会动最后一个扇区里的 ID/IRC/Bandgap。

   IAP 地址是 EEPROM 区内相对地址（从 0x0000 起），不是 Flash 物理地址。
   旧版把 EE_ADDR 写成 0x43FF 属于越界，这就是设置断电即丢的根因之一。
   ============================================================ */
#define EE_MAGIC_ON   0xA5
#define EE_MAGIC_OFF  0x5A

u8   ee_read(u8 addr);           /* IAP 读一个字节 */
void ee_program(u8 addr, u8 val);/* 字节编程（目标必须是 0xFF） */
void ee_erase(void);             /* 擦 IAP 第 0 扇区（物理 0x4000..0x41FF） */

#endif
