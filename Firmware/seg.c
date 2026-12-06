#include "board.h"
#include "seg.h"

/* ============================================================
   键值表（2026-12-03 实物逐键实测）
     字节号 × 8 + 位 = 原始编号，这里直接映射成逻辑键号
   ============================================================ */
u8 CODE KEY_MAP[4][8] = {
    /* byte0 */ { K_0,   K_4,   K_MODE, K_NONE, K_DOT, K_5,   K_SQRT, K_NONE },
    /* byte1 */ { K_EQ,  K_6,   K_BS,   K_NONE, K_ADD, K_MUL, K_NONE, K_NONE },
    /* byte2 */ { K_NONE, K_1,  K_7,    K_NONE, K_NONE, K_2,  K_8,    K_NONE },
    /* byte3 */ { K_NONE, K_3,  K_9,    K_NONE, K_NONE, K_SUB, K_DIV, K_NONE }
};

u8 seg_code(u8 ch)
{
    switch (ch) {
    case '0': return SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F;
    case '1': return SEG_B | SEG_C;
    case '2': return SEG_A | SEG_B | SEG_D | SEG_E | SEG_G;
    case '3': return SEG_A | SEG_B | SEG_C | SEG_D | SEG_G;
    case '4': return SEG_B | SEG_C | SEG_F | SEG_G;
    case '5': return SEG_A | SEG_C | SEG_D | SEG_F | SEG_G;
    case '6': return SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G;
    case '7': return SEG_A | SEG_B | SEG_C;
    case '8': return SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G;
    case '9': return SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G;
    case '-': return SEG_G;
    case '.': return SEG_DP;
    case '_': return SEG_D;
    case 'A': return SEG_A | SEG_B | SEG_C | SEG_E | SEG_F | SEG_G;
    case 'b': return SEG_C | SEG_D | SEG_E | SEG_F | SEG_G;
    case 'C': return SEG_A | SEG_D | SEG_E | SEG_F;
    case 'd': return SEG_B | SEG_C | SEG_D | SEG_E | SEG_G;
    case 'E': return SEG_A | SEG_D | SEG_E | SEG_F | SEG_G;
    case 'F': return SEG_A | SEG_E | SEG_F | SEG_G;
    case 'H': return SEG_B | SEG_C | SEG_E | SEG_F | SEG_G;
    case 'L': return SEG_D | SEG_E | SEG_F;
    case 'n': return SEG_C | SEG_E | SEG_G;
    case 'o': return SEG_C | SEG_D | SEG_E | SEG_G;
    case 'P': return SEG_A | SEG_B | SEG_E | SEG_F | SEG_G;
    case 'r': return SEG_E | SEG_G;
    case 'S': return SEG_A | SEG_C | SEG_D | SEG_F | SEG_G;
    case 't': return SEG_D | SEG_E | SEG_F | SEG_G;
    case 'u': return SEG_C | SEG_D | SEG_E;
    case 'y': return SEG_B | SEG_C | SEG_D | SEG_F | SEG_G;
    case 'X': return SEG_B | SEG_C | SEG_E | SEG_F | SEG_G;              /* 显示成 H */
    case 'Y': return SEG_B | SEG_C | SEG_D | SEG_F | SEG_G;              /* 4 + 下横 */
    case 'Z': return SEG_A | SEG_B | SEG_D | SEG_E;                      /* 上横 上右竖 下左竖 下横 */
    case 'T': return SEG_D | SEG_E | SEG_F | SEG_G;                      /* 上竖 下竖 中横 下横 */
    default:  return 0x00;
    }
}
