#ifndef __KEYS_H__
#define __KEYS_H__

#include "board.h"
#include "seg.h"

/* 原始编号 = 字节号(0..3) * 8 + 位(0..7)，范围 0..31；无键返回 0xFF */
u8 keys_raw_index(void);

/* 按表翻成逻辑键号（K_0..K_AC），无键或未映射返回 K_NONE */
u8 keys_raw(void);

/* 去抖后的当前按键（每 10ms 调用一次）；无键返回 K_NONE */
u8 keys_poll(void);

#endif
