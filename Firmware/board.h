#ifndef __BOARD_H__
#define __BOARD_H__

/* ============================================================
   STC8G1K17-38I-DIP16 8 位计算器（色环电阻计算器改 RPN）
   —— 板级定义

   同时支持两种编译器，靠 __SDCC 宏自动切换：
     SDCC 4.x  （免费、命令行，默认路线）
     Keil C51  （评估版有 2KB 代码限制）

   编译器差异只在下面这一小段里消化，其余源码两边通用。
   ============================================================ */
#if defined(__SDCC)
  #include <mcs51/8051.h>          /* 标准 8051 SFR + 位定义（P3_6 之类） */
  __sfr __at (0x8E) AUXR;          /* STC 扩展：定时器 1T 模式 */
  __sfr __at (0xB1) P3M1;          /* STC 扩展：P3 口模式寄存器 */
  __sfr __at (0xB2) P3M0;
  __sfr __at (0xC2) IAP_DATA;      /* EEPROM/IAP 寄存器 */
  __sfr __at (0xC3) IAP_ADDRH;
  __sfr __at (0xC4) IAP_ADDRL;
  __sfr __at (0xC5) IAP_CMD;
  __sfr __at (0xC6) IAP_TRIG;
  __sfr __at (0xC7) IAP_CONTR;
  __sfr __at (0xF5) IAP_TPS;        /* STC8G/8H 独立出来的等待时间寄存器，12MHz 要写 12 */
  #define NOP()       __asm nop __endasm
  #define CODE        const __code
  #define ISR(n)      __interrupt (n)
#else
  #include "STC8G.H"               /* STC-ISP「Keil 仿真设置」生成的头文件 */
  #include <intrins.h>
  #define NOP()       _nop_()
  #define CODE        code
  #define ISR(n)      interrupt n
#endif

typedef unsigned char  u8;
typedef unsigned int   u16;
typedef unsigned long  u32;
typedef signed char    s8;
typedef signed int     s16;

/* ============================================================
   引脚（依据原理图 U2，DIP16 封装）
   ------------------------------------------------------------
    9  P3.0/RXD  : ISP 下载用，板上悬空
   10  P3.1/TXD  : ISP 下载用，板上悬空
   12  P3.3      : 蜂鸣器（PNP 8550，低电平响）
   13  P3.4      : TM1638 DIO（双向）
   14  P3.5      : TM1638 CLK
   15  P3.6      : TM1638 STB
   16  P3.7      : 电源自锁，输出高 = 保持供电
   11  P3.2      : 接 D1/D2 检测网络，保持高阻输入，绝不驱动
   ============================================================ */
#if defined(__SDCC)
  #define P_DIO   P3_4
  #define P_CLK   P3_5
  #define P_STB   P3_6
  #define P_HOLD  P3_7
  #define P_HOLD2 P3_2
  #define P_BUZ   P3_3
#else
  sbit P_STB   = P3 ^ 6;
  sbit P_CLK   = P3 ^ 5;
  sbit P_DIO   = P3 ^ 4;
  sbit P_BUZ   = P3 ^ 3;
  sbit P_HOLD  = P3 ^ 7;
  sbit P_HOLD2 = P3 ^ 2;
#endif

/* 端口模式（STC8：M1M0 / 00=准双向 01=推挽 10=高阻 11=开漏）
   0xE8 = P3.7/6/5/3 推挽；P3.4 准双向（要读 DIO）；
   P3.2 准双向（弱上拉），既做 ON 键输入，也可输出低 */
#define PORT_INIT()     do { P3M0 = 0xE8; P3M1 = 0x00; } while (0)

/* ON/AC 键：S4 经 D1 接到 P3.2，按下时 P3.2 被拉低 */
#define KEY_ON          P3_2

/* 蜂鸣器驱动管为 PNP(8550)：低电平导通。若实测相反改 1 / 0 互换 */
#define BUZ_ON()        (P_BUZ = 0)
#define BUZ_OFF()       (P_BUZ = 1)

/* 蜂鸣器代码总开关：0 = 整个发声代码都不编进去，1 = 编进去（运行时可再关） */
#define BEEP_ENABLE     1

/* ============================================================
   电源自锁
   ------------------------------------------------------------
   P3.7(SW) 高 → R6 → Q3(9013) 导通 → 拉低 Q2 基极，维持供电。
   实测这条 Q3 通路可靠（2026-12-04 只靠它也能持续工作），
   所以 P3.2 不再需要输出低来维持电源，可以腾出来读 ON 键。
   HOLD_OFF 时把 P3.2 强推挽拉高，确保 Q2 关断。
   ============================================================ */
#define HOLD_ON()       do { P_HOLD = 1; P_HOLD2 = 1; } while (0)
#define HOLD_OFF()      do { P_HOLD = 0; P_HOLD2 = 1; } while (0)

#endif
