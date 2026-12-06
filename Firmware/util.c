#include "board.h"
#include "util.h"

volatile u16 g_tick = 0;

void timer0_isr(void) ISR(1)
{
    g_tick++;
}

void util_init(void)
{
    AUXR |= 0x80;        /* Timer0 工作在 1T 模式（不分频） */
    TMOD &= 0xF0;        /* T0：16 位自动重装 */
    TL0 = 0x20;          /* 12MHz / 12000 = 1ms  65536-12000 = 0xD120 */
    TH0 = 0xD1;
    TR0 = 1;
    ET0 = 1;
    EA  = 1;
}

u16 tick_now(void)
{
    u16 t;
    ET0 = 0;
    t = g_tick;
    ET0 = 1;
    return t;
}

u8 tick_elapsed(u16 *last, u16 ms)
{
    u16 now = tick_now();
    if ((u16)(now - *last) >= ms) {
        *last = now;
        return 1;
    }
    return 0;
}

void delay_ms(u16 ms)
{
    u16 i;
    while (ms--) {
        for (i = 0; i < 1200; i++) {
            NOP();
            NOP();
            NOP();
            NOP();
        }
    }
}

/* 蜂鸣器：这类小计算器多用无源蜂鸣器，只给直流电平是不会响的，
   必须给 2~4kHz 方波；有源蜂鸣器给方波也同样响，所以统一按方波驱动。
   半周期约 195us（12MHz 1T），即 2.5kHz 左右。 */
#if BEEP_ENABLE
static void tone_half(void)
{
    u16 i;
    for (i = 0; i < 280; i++) NOP();
}
#endif

static u8 g_beep_on = 1;

void beep_set(u8 on)
{
    g_beep_on = on;
    if (!on) BUZ_OFF();
}

u8 beep_get(void)
{
    return g_beep_on;
}

void beep(u16 ms)
{
#if !BEEP_ENABLE
    (void)ms;               /* 静音模式：直接返回，夜里调试不扰民 */
    BUZ_OFF();
#else
    if (!g_beep_on) { BUZ_OFF(); return; }
    u16 n;

    if (ms == 0) return;

    n = ms;                 /* 每 ms 约 2.5 个周期 */
    n = n + (n << 1);       /* n*3 略快一点，听感更清脆 */
    while (n--) {
        P_BUZ = 0;
        tone_half();
        P_BUZ = 1;
        tone_half();
    }
#endif
}
