#include "board.h"
#include "seg.h"
#include "tm1638.h"
#include "keys.h"

#define KEY_DEBOUNCE    2       /* 连续 2 次采样一致才认（约 20ms） */

static u8 g_last   = K_NONE;
static u8 g_stable = K_NONE;
static u8 g_cnt    = 0;

/* 读原始 4 字节，返回"第一个被按下的原始编号"(0..31)，无键返回 0xFF */
u8 keys_raw_index(void)
{
    u8 k[4];
    u8 b, bit;

    tm1638_read_keys(k);

    for (b = 0; b < 4; b++) {
        if (k[b] == 0) continue;
        for (bit = 0; bit < 8; bit++) {
            if (k[b] & (u8)(1u << bit)) return (u8)((b << 3) | bit);
        }
    }
    return 0xFF;
}

/* 按实测表翻成逻辑键号 */
u8 keys_raw(void)
{
    u8 idx = keys_raw_index();

    if (idx == 0xFF) return K_NONE;
    return KEY_MAP[idx >> 3][idx & 7];
}

u8 keys_poll(void)
{
    u8 r = keys_raw();

    if (r == g_last) {
        if (g_cnt < KEY_DEBOUNCE) g_cnt++;
    } else {
        g_last = r;
        g_cnt  = 0;
    }

    if (g_cnt >= KEY_DEBOUNCE) g_stable = r;
    return g_stable;
}
