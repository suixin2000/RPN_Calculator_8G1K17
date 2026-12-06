/* ============================================================
   全键验证版（临时）
   ------------------------------------------------------------
   按任意键，右边两位显示：
     0..19  = 该键的逻辑键号（说明表里对上了）
     40..71 = 未映射，数字 = 40 + 原始编号（字节×8 + 位）
   松开后保持，直到按下一个键。

   扫描 10ms，去抖 2 次（约 20ms）。
   ============================================================ */
#include "board.h"
#include "util.h"
#include "seg.h"
#include "display.h"
#include "keys.h"
#include "selftest.h"

void selftest_run(void)
{
    u8 idx, last_idx = 0xFF, shown = 0xFF;
    u8 cnt = 0;
    u8 k, v;

    display_init();

    for (;;) {
        idx = keys_raw_index();

        if (idx == last_idx) {
            if (cnt < 2) cnt++;
        } else {
            last_idx = idx;
            cnt = 0;
        }
        if (cnt >= 2 && idx != 0xFF) shown = idx;

        display_clear();
        if (shown == 0xFF) {
            display_put(6, '-');
            display_put(7, '-');
        } else {
            k = KEY_MAP[shown >> 3][shown & 7];
            v = (k != K_NONE) ? k : (u8)(40 + shown);
            display_num2(6, v);
        }

        display_force_refresh();
        display_refresh();
        delay_ms(10);
    }
}
