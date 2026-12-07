; ============================================================
;  STC8G1K17 —— 中断向量表（SDCC 专用）
;
;  为什么要手写这张表：
;    SDCC 4.5 的链接器 sdld 默认会在 0x000B 自动插入 Timer0 的中断
;    跳转，但实测发现：只要模块里存在"带初值的全局变量"
;    （例如 util.c 里的 volatile u16 g_tick = 0），这条自动跳转就
;    会丢失，结果是 EA/ET0 都开了、定时器也在跑，但中断永远不进，
;    程序卡在自检第 1 页不换页。
;
;    这里把复位向量和 Timer0 向量写成绝对地址段（CABS），
;    链接器必须按这个地址放，不再依赖它的自动行为。
;
;  以后要用别的中断，按下表在 8*n+3 处加一行 ljmp：
;    0x0003 INT0   0x000B Timer0  0x0013 INT1
;    0x001B Timer1 0x0023 UART1   0x002B ADC
; ============================================================
	.module stc8_vectors
	.optsdcc -mmcs51 --model-medium

	.globl __sdcc_gsinit_startup
	.globl _timer0_isr

	.area CABS (ABS,CODE)

	.org 0x0000
	ljmp	__sdcc_gsinit_startup

	.org 0x000B
	ljmp	_timer0_isr
