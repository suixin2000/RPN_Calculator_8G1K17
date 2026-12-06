#ifndef __TM1638_H__
#define __TM1638_H__

#include "board.h"

/* 显示亮度 0..7（0 最暗） */
#define TM_BRIGHT_DEFAULT   4

void tm1638_init(void);
void tm1638_brightness(u8 level);
void tm1638_display_on(u8 on);

/* 写段码：seg[0..n-1] 依次写入第 0..n-1 位，LED 字节一律写 0 */
void tm1638_write_seg(const u8 *seg, u8 n);
void tm1638_clear(void);

/* 读键：k[0]=K1 行，k[1]=K2 行，k[2]=K3 行，k[3] 无效
   返回 1 表示至少有一个键按下 */
u8 tm1638_read_keys(u8 k[4]);

#endif
