#ifndef __UTIL_H__
#define __UTIL_H__

#include "board.h"

/* 粗略毫秒延时（按 12MHz 1T 校准，误差 ±20%，只用于上电等待/按键音） */
void delay_ms(u16 ms);

/* 系统节拍：Timer0 1ms 中断累加 */
void util_init(void);
u16  tick_now(void);            /* 读当前节拍（ms），对中断安全 */
u8   tick_elapsed(u16 *last, u16 ms);  /* 距 *last 已过 ms 毫秒？是则更新 *last */

/* 蜂鸣器 */
void beep(u16 ms);
void beep_set(u8 on);       /* 运行开关：0 = 静音 */
u8   beep_get(void);

#endif
