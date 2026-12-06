#ifndef __SEG_H__
#define __SEG_H__

#include "board.h"

/* ------------------------------------------------------------
   段定义（逻辑位，与字库一一对应）
   ------------------------------------------------------------
   实测这块板的接法是"横过来"的：
     GR1..GR8   -> 段 a,b,c,d,e,f,g,dp（正序，所以这里就是 1:1）
     SEG8..SEG1 -> 第 1..8 位的位选（SEG8 是最左位）
   转置在 display_refresh() 里做，这里只按逻辑段写。
   ------------------------------------------------------------ */
#define SEG_A   0x01
#define SEG_B   0x02
#define SEG_C   0x04
#define SEG_D   0x08
#define SEG_E   0x10
#define SEG_F   0x20
#define SEG_G   0x40
#define SEG_DP  0x80

/* 字符 → 段码（不认识的字符显示空白） */
u8 seg_code(u8 ch);

/* ------------------------------------------------------------
   逻辑键号（0..19）
   ------------------------------------------------------------ */
#define K_NONE  0xFF
#define K_0     0
#define K_1     1
#define K_2     2
#define K_3     3
#define K_4     4
#define K_5     5
#define K_6     6
#define K_7     7
#define K_8     8
#define K_9     9
#define K_DOT   10
#define K_ADD   11
#define K_SUB   12
#define K_MUL   13
#define K_DIV   14
#define K_EQ    15
#define K_SQRT  16
#define K_MODE  17
#define K_BS    18
#define K_AC    19
#define K_COUNT 20

/* ------------------------------------------------------------
   实测键值表：KEY_MAP[字节号 0..3][位 0..7] = 逻辑键号
   （2026-12-03 在实物上逐键测出，键号 = 字节 × 8 + 位）
     byte0: 0 4 MODE . 5 √
     byte1: = 6 + × 退格
     byte2: 1 7 2 8
     byte3: 3 9 - ÷
   ON/AC 是电源开关 S4，不走这个矩阵，所以不在这里。
   ------------------------------------------------------------ */
extern u8 CODE KEY_MAP[4][8];

#endif
