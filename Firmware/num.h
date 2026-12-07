#ifndef __NUM_H__
#define __NUM_H__

#include "board.h"

/* ============================================================
   8 位十进制浮点：值 = ±0.d0 d1 ... d7 × 10^exp
   最大 8 位有效数字，内部指数 -98..100（显示指数 -99..99，内部 100 表示 1e99）
   ============================================================ */
typedef struct {
    u8  sign;       /* 0 = 正, 1 = 负 */
    s8  exp;        /* 十进制指数；全零时为 0 */
    u8  d[8];       /* BCD 数字，d[0] 最高位 */
} num_t;

/* 返回码 */
#define NUM_OK      0
#define NUM_OVF     1
#define NUM_DIV0    2
#define NUM_NEG     3       /* 负数开方 */

void num_zero(num_t *a);
u8 num_is_zero(const num_t *a);
void num_from_u16(num_t *a, u16 v);
void num_norm(num_t *a);

/* 运算寄存器：先把操作数放进 num_a / num_b，调用后结果在 num_r */
extern num_t __xdata num_a, num_b, num_r;

u8 num_add(void);
u8 num_sub(void);
u8 num_mul(void);
u8 num_div(void);
u8 num_sqrt(void);

/* 整数幂与整数次根：n 为整数（-99..99 / 1..99），操作数用 num_a */
u8 num_pow(s16 n);
u8 num_nroot(s16 n);

/* 取整数值：成功返回 1（要求是整数且 |v| <= 99） */
u8 num_to_int(const num_t *a, s16 *v);

/* 转成 8 个字符（' ' 为空白），不够显示时写 'E'
   返回值 = 小数点挂在哪一位（0..7），0xFF 表示不显示小数点 */
u8 num_format(const num_t *a, u8 out[8]);

#endif
