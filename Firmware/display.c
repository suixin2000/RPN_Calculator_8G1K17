#include "board.h"
#include "seg.h"
#include "tm1638.h"
#include "display.h"

static u8 __xdata g_buf[8];        /* 每位的段码缓冲，0 = 最左，7 = 最右 */
static u8 __xdata g_shadow[8];     /* 上一次真正写进 TM1638 的内容（按段组织） */
static u8 g_valid = 0;

void display_init(void)
{
    u8 i;

    for (i = 0; i < 8; i++) g_buf[i] = 0x00;
    g_valid = 0;
    tm1638_init();
}

void display_clear(void)
{
    u8 i;

    for (i = 0; i < 8; i++) g_buf[i] = 0x00;
}

void display_put(u8 pos, u8 ch)
{
    if (pos < 8) g_buf[pos] = seg_code(ch);
}

void display_put_raw(u8 pos, u8 logical)
{
    if (pos < 8) g_buf[pos] = logical;
}

void display_put_dp(u8 pos, u8 ch, u8 dot)
{
    if (pos >= 8) return;
    g_buf[pos] = (u8)(seg_code(ch) | (dot ? SEG_DP : 0));
}

void display_num2(u8 pos, u8 val)
{
    if (val >= 10) {
        display_put(pos, (u8)('0' + (val / 10)));
    } else {
        display_put(pos, ' ');
    }
    display_put(pos + 1, (u8)('0' + (val % 10)));
}

void display_force_refresh(void)
{
    g_valid = 0;
}

/* ------------------------------------------------------------
   这块板把 TM1638 的接线"横过来了"：
     SEG1..SEG8 -> 数码管的位选（公共端），SEG8 是最左位、SEG1 最右位
     GR1..GR8   -> 数码管的段 a..dp
   所以显存里地址 2s 那一字节不是"第 s 位的段码"，而是
   "第 s 段：哪几位要亮"。这里做一次转置：
     g_buf[位] 的段掩码  ->  out[段] 的位掩码
   ------------------------------------------------------------ */
void display_refresh(void)
{
    u8 out[8];
    u8 s, d, b, changed = 0;

    for (s = 0; s < 8; s++) {
        b = 0;
        for (d = 0; d < 8; d++) {
            if (g_buf[d] & (u8)(1u << s)) b |= (u8)(0x80 >> d);
        }
        out[s] = b;
    }

    for (s = 0; s < 8; s++) {
        if (!g_valid || out[s] != g_shadow[s]) { changed = 1; break; }
    }
    if (!changed) return;

    tm1638_write_seg(out, 8);
    for (s = 0; s < 8; s++) g_shadow[s] = out[s];
    g_valid = 1;
}
