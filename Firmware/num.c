#include "board.h"
#include "num.h"

/* ------------------------------------------------------------
   内部工具
   ------------------------------------------------------------ */
/* 大块临时缓冲放 xdata（1KB），不占内部 RAM / 栈 */
static __xdata u8  g_ta[10];
static __xdata u8  g_tb[10];
static __xdata u16 g_acc[16];

/* 运算用的临时 num（放 xdata 且是静态，避免 --stack-auto 下大量压栈代码） */
num_t __xdata num_a, num_b, num_r;    /* 运算寄存器 */

static num_t __xdata g_t1;
static num_t __xdata g_t2;
static num_t __xdata g_t3;
static num_t __xdata g_t4;
static num_t __xdata g_s1;
static num_t __xdata g_s2;
/* num_nroot 专用，不能和 num_pow 的 g_t1..g_t3 重叠 */
static num_t __xdata g_n1;
static num_t __xdata g_n2;
static num_t __xdata g_n3;
static num_t __xdata g_n4;

static void nnorm(num_t *a)
{
    u8 i;

    if (num_is_zero(a)) { a->sign = 0; a->exp = 0; return; }

    while (a->d[0] == 0) {
        for (i = 0; i < 7; i++) a->d[i] = a->d[i + 1];
        a->d[7] = 0;
        a->exp--;
    }
}

/* 尾数 +1（带进位，溢出则指数 +1） */
static void inc_mant(num_t *a)
{
    s8 i;

    for (i = 7; i >= 0; i--) {
        if (a->d[i] < 9) { a->d[i]++; return; }
        a->d[i] = 0;
    }
    a->d[0] = 1;
    a->exp++;
}

/* 只保留前 keep 位，并按第 keep+1 位四舍五入。
   调用方传入 xdata 静态副本，避免 generic pointer 寻址开销。 */
static void nround(num_t __xdata *a, u8 keep)
{
    u8 i;
    u8 __xdata *d = (u8 __xdata *)a->d;

    if (keep >= 8 || keep == 0) return;

    if (d[keep] >= 5) {
        for (i = keep; i < 8; i++) d[i] = 0;
        i = keep;
        while (i > 0) {
            i--;
            if (d[i] < 9) { d[i]++; return; }
            d[i] = 0;
        }
        /* 999.. + 1 */
        for (i = 7; i > 0; i--) d[i] = d[i - 1];
        d[0] = 1;
        a->exp++;
        return;
    }
    for (i = keep; i < 8; i++) d[i] = 0;
}

/* 指数合法范围：-98..100（100 用于精确表示 1e99） */
static u8 exp_bad(s16 e)
{
    return (u8)(e > 100 || e < -98);
}

/* 把 n 的数字按指数 e 对齐到 10 位缓冲：t[0] 是 10^(e-1) 那一位 */
static void align10(const num_t *n, s8 e, u8 __xdata *t)
{
    u8 i;
    s8 k = (s8)(e - n->exp);

    for (i = 0; i < 10; i++) t[i] = 0;
    if (k < 0 || k > 9) return;
    for (i = 0; i < 8 && (s8)(k + i) < 10; i++) t[k + i] = n->d[i];
}

/* 从 10 位缓冲还原成 num（含舍入） */
static void from_buf(num_t *r, const u8 __xdata *t, s8 e)
{
    u8 i, k = 0;

    while (k < 10 && t[k] == 0) k++;
    if (k == 10) { num_zero(r); return; }

    r->exp = (s8)(e - k);
    for (i = 0; i < 8; i++) r->d[i] = (u8)((k + i < 10) ? t[k + i] : 0);
    if (k + 8 < 10 && t[k + 8] >= 5) inc_mant(r);
}

static s8 mag_cmp(const num_t *a, const num_t *b)
{
    u8 i;

    if (a->exp != b->exp) return (a->exp > b->exp) ? 1 : -1;
    for (i = 0; i < 8; i++) {
        if (a->d[i] != b->d[i]) return (a->d[i] > b->d[i]) ? 1 : -1;
    }
    return 0;
}

/* ------------------------------------------------------------
   基本操作
   ------------------------------------------------------------ */
void num_zero(num_t *a)
{
    u8 i;
    a->sign = 0;
    a->exp  = 0;
    for (i = 0; i < 8; i++) a->d[i] = 0;
}

void num_norm(num_t *a)
{
    nnorm(a);
}

u8 num_is_zero(const num_t *a)
{
    u8 i;
    for (i = 0; i < 8; i++) if (a->d[i]) return 0;
    return 1;
}

void num_from_u16(num_t *a, u16 v)
{
    u8 i = 8;

    num_zero(a);
    while (v && i) {
        a->d[--i] = (u8)(v % 10);
        v /= 10;
    }
    a->exp = 8;          /* 数字右对齐填，先按满 8 位算，归一化会自动修正 */
    nnorm(a);
}

u8 num_add(void)
{
    num_t __xdata *r = &num_r;
    const num_t *a = &num_a;
    const num_t *b = &num_b;

    u8 __xdata *ta = g_ta;
    u8 __xdata *tb = g_tb;
    u8 i, carry;
    s8 e, c;

    if (num_is_zero(a)) { *r = *b; return NUM_OK; }
    if (num_is_zero(b)) { *r = *a; return NUM_OK; }

    e = (a->exp > b->exp) ? a->exp : b->exp;

    if (a->sign == b->sign) {
        align10(a, e, ta);
        align10(b, e, tb);
        carry = 0;
        for (i = 10; i-- > 0;) {
            u8 s = (u8)(ta[i] + tb[i] + carry);
            carry = (s >= 10) ? 1 : 0;
            if (carry) s = (u8)(s - 10);
            ta[i] = s;
        }
        if (carry) {                        /* 进位到 10 位之外 */
            for (i = 9; i > 0; i--) ta[i] = ta[i - 1];
            ta[0] = 1;
            e++;
        }
        from_buf(r, ta, e);
        r->sign = a->sign;
        if (exp_bad(r->exp)) return NUM_OVF;
        return NUM_OK;
    }

    c = mag_cmp(a, b);
    if (c == 0) { num_zero(r); return NUM_OK; }

    if (c > 0) {
        align10(a, e, ta);
        align10(b, e, tb);
        r->sign = a->sign;
    } else {
        align10(b, e, ta);
        align10(a, e, tb);
        r->sign = b->sign;
    }

    carry = 0;
    for (i = 10; i-- > 0;) {
        s8 s = (s8)ta[i] - (s8)tb[i] - (s8)carry;
        carry = 0;
        if (s < 0) { s = (s8)(s + 10); carry = 1; }
        ta[i] = (u8)s;
    }
    from_buf(r, ta, e);
    if (exp_bad(r->exp)) return NUM_OVF;
    return NUM_OK;
}

u8 num_sub(void)
{
    num_b.sign = (u8)(num_b.sign ? 0 : 1);
    if (num_is_zero(&num_b)) num_b.sign = 0;
    return num_add();
}


u8 num_mul(void)
{
    num_t __xdata *r = &num_r;
    const num_t *a = &num_a;
    const num_t *b = &num_b;

    u16 __xdata *acc = g_acc;
    u8 i, j, k;
    s16 ee;

    if (num_is_zero(a) || num_is_zero(b)) { num_zero(r); return NUM_OK; }

    for (i = 0; i < 16; i++) acc[i] = 0;
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            acc[i + j + 1] += (u16)a->d[i] * b->d[j];
        }
    }
    for (i = 15; i > 0; i--) {
        acc[i - 1] += (u16)(acc[i] / 10);
        acc[i] = (u16)(acc[i] % 10);
    }

    k = 0;
    while (k < 15 && acc[k] == 0) k++;

    ee = (s16)((s16)a->exp + (s16)b->exp - (s8)k);
    if (exp_bad(ee)) return NUM_OVF;

    r->sign = (u8)(a->sign ^ b->sign);
    r->exp  = (s8)ee;
    for (i = 0; i < 8; i++) r->d[i] = (u8)((k + i < 16) ? acc[k + i] : 0);
    if (k + 8 < 16 && acc[k + 8] >= 5) {
        inc_mant(r);
        if (exp_bad(r->exp)) return NUM_OVF;
    }
    return NUM_OK;
}

u8 num_div(void)
{
    num_t __xdata *r = &num_r;
    const num_t *a = &num_a;
    const num_t *b = &num_b;

    u32 A = 0, B = 0, rem;
    u8 q[8];
    u8 i, k;
    s16 ee;

    if (num_is_zero(b)) return NUM_DIV0;
    if (num_is_zero(a)) { num_zero(r); return NUM_OK; }

    for (i = 0; i < 8; i++) {
        A = A * 10u + a->d[i];
        B = B * 10u + b->d[i];
    }

    if (A >= B) {
        q[0] = (u8)(A / B);
        rem  = A % B;
        k    = 1;
        ee   = (s16)((s16)a->exp - (s16)b->exp + 1);
    } else {
        rem = A;
        k   = 0;
        ee   = (s16)((s16)a->exp - (s16)b->exp);
    }
    if (exp_bad(ee)) return NUM_OVF;
    r->exp = (s8)ee;

    for (i = k; i < 8; i++) {
        rem *= 10u;
        q[i] = (u8)(rem / B);
        rem  = rem % B;
    }

    for (i = 0; i < 8; i++) r->d[i] = q[i];
    r->sign = (u8)(a->sign ^ b->sign);
    if (rem * 2u >= B) inc_mant(r);
    nnorm(r);
    if (exp_bad(r->exp)) return NUM_OVF;
    return NUM_OK;
}

u8 num_sqrt(void)
{
    num_t __xdata *r = &num_r;
    const num_t *a = &num_a;

    num_t t = *a;
    u32 rem = 0, root = 0, v, r8;
    u8 i, x, hi, lo, lost;

    if (a->sign) return NUM_NEG;
    if (num_is_zero(a)) { num_zero(r); return NUM_OK; }

    if (t.exp & 1) {                    /* 奇数指数：尾数右移一位并四舍五入 */
        lost = t.d[7];
        for (i = 7; i > 0; i--) t.d[i] = t.d[i - 1];
        t.d[0] = 0;
        t.exp++;
        if (lost >= 5) inc_mant(&t);
    }

    /* 被开方数：t.d[0..7] 后接 8 个 0，共 8 对 */
    for (i = 0; i < 8; i++) {
        hi = (u8)((i < 4) ? t.d[2 * i]     : 0);
        lo = (u8)((i < 4) ? t.d[2 * i + 1] : 0);

        rem = rem * 100u + (u32)((u16)hi * 10u + lo);

        x = 9;
        while (x > 0) {
            v = ((u32)20u * root + x) * x;
            if (v <= rem) break;
            x--;
        }
        rem -= ((u32)20u * root + x) * x;
        root = root * 10u + x;
    }

    r8 = root;                         /* 先存下 8 位根，后面除完会变 0 */
    for (i = 8; i-- > 0;) {
        r->d[i] = (u8)(root % 10u);
        root /= 10u;
    }
    r->exp  = (s8)(t.exp / 2);
    r->sign = 0;
    nnorm(r);
    /* 第 9 位 >=5 等价于余下余数 > 8 位根 */
    if (rem > r8) inc_mant(r);
    return NUM_OK;
}

/* ------------------------------------------------------------
   显示格式化
   ------------------------------------------------------------ */
/* 科学计数法：尾数 + 3 位指数（符号 + 两位），指数为正时符号位留空。
   小数点不占格位，挂在前导数字上（返回该位置）。 */
static u8 fmt_sci(const num_t *ap, u8 out[8])
{
    static num_t __xdata t;             /* xdata 静态副本，供 nround 专用指针使用 */
    u8 i, p, frac, ed;
    s8 ds;

    t = *ap;

    p = t.sign ? 1 : 0;
    if (p) out[0] = '-';

    frac = (u8)(8 - p - 3 - 1);         /* 1 位整数 + frac 位小数 */

    if (t.exp < 100) nround(&t, (u8)(1 + frac));  /* 最大指数截断，避免进位到 1e100 */

    ds = (s8)(t.exp - 1);               /* d.ddd 形式，指数减 1 */
    if (ds > 99 || ds < -99) { out[7] = 'E'; return 0xFF; }

    out[p] = (u8)('0' + t.d[0]);
    for (i = 0; i < frac; i++) {
        out[p + 1 + i] = (u8)('0' + t.d[1 + i]);
    }

    if (ds < 0) { out[5] = '-'; ed = (u8)(-ds); }
    else        { out[5] = ' '; ed = (u8)ds; }
    out[6] = (u8)('0' + ed / 10);
    out[7] = (u8)('0' + ed % 10);

    return p;
}

u8 num_format(const num_t *a, u8 out[8])
{
    static num_t __xdata t;
    u8 i, p, avail, nd, z, dot;

    t = *a;

    for (i = 0; i < 8; i++) out[i] = ' ';

    if (num_is_zero(&t)) { out[7] = '0'; return 0xFF; }

    p = t.sign ? 1 : 0;
    avail = (u8)(8 - p);

    if (t.exp > 0) {
        if ((u8)t.exp > avail) return fmt_sci(&t, out);       /* 太大 */
        nd = avail;
    } else {
        z = (u8)(-t.exp);
        if ((u8)(1 + z) >= avail) return fmt_sci(&t, out);    /* 太小 */
        nd = (u8)(avail - 1 - z);
    }
    if (nd > 8) nd = 8;
    nround(&t, nd);
    if (t.exp > 0 && (u8)t.exp > avail) return fmt_sci(&t, out);

    if (t.sign) { p = 1; out[0] = '-'; }
    dot = 0xFF;

    if (t.exp > 0) {
        /* 整数部分 exp 位，小数点挂在最后一个整数位上 */
        for (i = 0; i < (u8)t.exp && (u8)(p + i) < 8; i++) {
            out[p + i] = (u8)('0' + t.d[i]);
        }
        dot = (u8)(p + (u8)t.exp - 1);
        for (i = 0; i < 8; i++) {
            u8 pos = (u8)(p + (u8)t.exp + i);
            u8 di  = (u8)((u8)t.exp + i);
            if (pos >= 8 || di >= 8) break;
            out[pos] = (u8)('0' + t.d[di]);
        }
    } else {
        /* 0.000ddd：小数点挂在最前面那个 0 上 */
        z = (u8)(-t.exp);
        out[p] = '0';
        dot = p;
        for (i = 0; i < z; i++) {
            if ((u8)(p + 1 + i) >= 8) break;
            out[p + 1 + i] = '0';
        }
        for (i = 0; i < 8; i++) {
            u8 pos = (u8)(p + 1 + z + i);
            if (pos >= 8) break;
            out[pos] = (u8)('0' + t.d[i]);
        }
    }

    /* 去掉小数末尾多余的 0；小数位全空时不显示小数点 */
    if (dot != 0xFF) {
        for (i = 7; i > dot; i--) {
            if (out[i] == '0') out[i] = ' ';
            else break;
        }
        if (i == dot) dot = 0xFF;
    }
    return dot;
}

/* ------------------------------------------------------------
   整数幂 / 整数次根
   ------------------------------------------------------------ */
u8 num_to_int(const num_t *a, s16 *v)
{
    s16 r = 0;
    u8 i;

    if (num_is_zero(a)) { *v = 0; return 1; }
    if (a->exp < 0 || a->exp > 2) return 0;      /* 有小数或超出 0..99 */
    for (i = (u8)a->exp; i < 8; i++) {
        if (a->d[i]) return 0;                   /* 小数部分不为 0 */
    }
    for (i = 0; i < (u8)a->exp; i++) {
        r = (s16)(r * 10 + a->d[i]);
    }
    if (a->sign) r = (s16)(-r);
    *v = r;
    return 1;
}

/* x 的 n 次方（n 为整数，负数表示取倒数） */
u8 num_pow(s16 n)
{
    u8 neg = 0;

    if (n == 0) { num_from_u16(&num_r, 1); return NUM_OK; }
    if (n < 0) { n = (s16)(-n); neg = 1; }
    if (n > 99) return NUM_OVF;

    g_t1 = num_a;                        /* 底数 */
    num_from_u16(&g_t2, 1);              /* 累加器 */

    while (n) {
        if (n & 1) {
            num_a = g_t2;
            num_b = g_t1;
            if (num_mul()) return NUM_OVF;
            g_t2 = num_r;
            if (g_t2.exp > 100 || g_t2.exp < -98) return NUM_OVF;
        }
        n >>= 1;
        if (n) {
            num_a = g_t1;
            num_b = g_t1;
            if (num_mul()) return NUM_OVF;
            g_t1 = num_r;
            if (g_t1.exp > 100 || g_t1.exp < -98) return NUM_OVF;
        }
    }

    if (neg) {
        if (num_is_zero(&g_t2)) return NUM_DIV0;
        num_from_u16(&g_t3, 1);
        num_a = g_t3;
        num_b = g_t2;
        return num_div();
    }
    num_r = g_t2;
    return NUM_OK;
}

/* y 的 n 次根：牛顿迭代 x = ((n-1)x + y/x^(n-1)) / n
   初值按 10^(exp/n) 量级给，避免大/小操作数 30 次迭代不收敛。 */
u8 num_nroot(s16 n)
{
    num_t __xdata *x  = &g_n1;
    num_t __xdata *t  = &g_n2;
    num_t __xdata *p  = &g_n3;
    num_t __xdata *ay = &g_n4;
    num_t __xdata *nn = &g_s1;
    num_t __xdata *nm1 = &g_s2;
    u8 i, j, neg = 0, same, e = NUM_OK;

    if (n == 1) { num_r = num_a; return NUM_OK; }
    if (n < 2 || n > 99) return NUM_OVF;
    if (num_is_zero(&num_a)) { num_zero(&num_r); return NUM_OK; }

    *ay = num_a;
    if (ay->sign) {
        if (n & 1) neg = 1;
        else return NUM_NEG;
        ay->sign = 0;
    }

    num_from_u16(nn, (u16)n);
    num_from_u16(nm1, (u16)(n - 1));
    num_from_u16(x, 1);
    x->exp = (s8)(((s16)ay->exp + n - 1) / n);

    for (i = 0; i < 30; i++) {
        num_a = *x;
        if (num_pow((s16)(n - 1))) { e = NUM_OVF; break; }
        *p = num_r;

        num_a = *ay;
        num_b = *p;
        if (num_div()) { e = NUM_OVF; break; }
        *t = num_r;                       /* t = y / x^(n-1) */

        num_a = *nm1;
        num_b = *x;
        if (num_mul()) { e = NUM_OVF; break; }
        *p = num_r;                       /* p = (n-1)x */

        num_a = *p;
        num_b = *t;
        if (num_add()) { e = NUM_OVF; break; }
        *t = num_r;

        num_a = *t;
        num_b = *nn;
        if (num_div()) { e = NUM_OVF; break; }
        *p = num_r;                       /* 新值 */

        same = (p->exp == x->exp && p->sign == x->sign) ? 1 : 0;
        if (same) {
            for (j = 0; j < 8; j++) {
                if (p->d[j] != x->d[j]) { same = 0; break; }
            }
        }
        *x = *p;
        if (same) break;
    }

    if (e) return e;
    if (i == 30) return NUM_OVF;         /* 没收敛就报错，不返回近似值 */
    num_r = *x;
    num_r.sign = neg;
    return NUM_OK;
}
