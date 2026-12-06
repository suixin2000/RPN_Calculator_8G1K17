#ifndef __DISPLAY_H__
#define __DISPLAY_H__

#include "board.h"

/* 8 位显示缓冲：位置 0 = 最左，7 = 最右 */
void display_init(void);
void display_clear(void);

/* 按字符写一位（字库见 seg.c） */
void display_put(u8 pos, u8 ch);

/* 直接写逻辑段码（自检用） */
void display_put_raw(u8 pos, u8 logical);

/* 写一个字符，dot=1 时把小数点（dp 段）一起点亮 */
void display_put_dp(u8 pos, u8 ch, u8 dot);

/* 把 0..99 的数值以两位十进制写到 pos、pos+1（十位为 0 时留空） */
void display_num2(u8 pos, u8 val);

/* 内容有变化才真正写 TM1638 */
void display_refresh(void);

/* 让下一次 display_refresh 无条件重写显存（防单次写失败后画面卡住） */
void display_force_refresh(void);

#endif
