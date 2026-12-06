/* ============================================================
   STC8G1K17 计算器 —— RPN 固件入口
   ============================================================ */
#include "board.h"
#include "util.h"
#include "tm1638.h"
#include "display.h"
#include "keys.h"
#include "rpn.h"

void main(void)
{
    P2 = 0;             /* medium 模型的 pdata 页寄存器；STC8G 复位后 P2=0xFF */
    PORT_INIT();        /* P3.2 弱上拉输入读 ON 键；P3.3/5/6/7 推挽 */
    HOLD_ON();          /* 上电第一件事：锁住电源，否则松手就断电 */
    BUZ_OFF();

    P_STB = 1;
    P_CLK = 1;
    P_DIO = 1;

    util_init();        /* Timer0 1ms 节拍 */
    delay_ms(2);        /* 等 TM1638 上电稳定 */

    display_init();

    rpn_run();          /* 不返回 */
}
