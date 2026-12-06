/* ============================================================
   RPN 计算器内核
   ------------------------------------------------------------
   栈：X Y Z T 四层（st[0] = X）

   普通键：
     0..9 .     输入数字 / 小数点
     + - × ÷    二元运算（Y op X）
     =          ENTER：把 X 复制进 Y，X 保留
     √          对 X 开方
     退格       短按删一位；长按 0.8 秒 = 清空 X/Y/Z/T 和 R1..R9
     ON/AC      短按 = CLx，只清 X（S4 经 D1 接到 P3.2，低有效）
     MODE       短按 = 2nd（闪屏提示）
                2nd + MODE = 看栈 X→Y→Z→T
                长按 2 秒 = 蜂鸣器开/关（存 EEPROM）

   2nd 功能（先按 MODE，屏幕闪烁，再按下面的键）：
     2nd + ×    Y^X（X 必须是整数，|X|<=99）
     2nd + ÷    Y^(1/X)（X 为 1..99 的整数）
     2nd + √    X²
     2nd + .    科学计数法输入（2nd + 0 改指数符号）
     2nd + 0    正负号 CHS
     2nd + 9    SWAP：交换 X 和 Y
     2nd + 6    R↓：X←Y←Z←T←X
     2nd + +    STO：闪 Sto，接着按 1..9 存入 Rn
     2nd + -    RCL：闪 rCL，接着按 1..9 取回，原 X 进 LASTX
     2nd + 退格 CLALL：闪 CLALLSt，清空 R1..R9
     2nd + =    LASTX
     2nd + 1    1/X      2nd + 4  INT    2nd + 5  FRAC
     2nd + 7    %        2nd + 8  X!     2nd + 2  π   2nd + 3  e

   60 秒无按键自动关机；关机前把 X/Y/Z/T、LASTX、R1..R9 写进 EEPROM，
   下次按 ON 恢复一次。
   ============================================================ */
#include "board.h"
#include "num.h"
#include "rpn.h"
#include "seg.h"
#include "display.h"
#include "keys.h"
#include "util.h"
#include "eeprom.h"

#define ENT_MAX         8
#define LONG_CLR_MS     800
#define LONG_BEEP_MS    2000
#define SECOND_MS       6000
#define AUTO_OFF_MS     60000UL

static num_t __xdata st[4];     /* 栈放 xdata，省内部 RAM */
static num_t __xdata lastx;     /* 上一个 X（LASTX） */
static num_t __xdata sreg[9];    /* STO 1..9 */
static u8 reg_mode;             /* 0=空闲 1=STO 2=RCL */

/* 短提示（StO / rCL / CLALLSt），显示 25 个主循环周期 */
static const char __code *msg_ptr;
static u8 msg_ticks;

/* 常数（code 空间，10 字节） */
static const num_t __code CONST_PI = { 0, 1, {3,1,4,1,5,9,2,7} };
static const num_t __code CONST_E  = { 0, 1, {2,7,1,8,2,8,1,8} };

static u8 entry;                /* 1 = 正在输入 */
static u8 __xdata ent[ENT_MAX];
static u8 ent_len;
static u8 ent_dot;
static u8 ent_neg;
static u8 exp_on;               /* 科学计数法输入：指数模式 */
static u8 exp_val;
static u8 exp_neg;
static u8 exp_len;
static u8 err;
static __xdata u8 view;         /* 0=X 1=Y 2=Z 3=T */
static __xdata u8 view_flash;   /* >0 时先闪一下层号 */
static __xdata u8 second;       /* 2nd 已按下 */
static __xdata u8 blink_phase;  /* 2nd 闪烁相位 */
static u8 lift_pending;         /* 1 = 下次开始输入新数字时先升栈（HP RPN 规则） */

/* ------------------------------------------------------------
   EEPROM 快照（休眠/恢复）
   ------------------------------------------------------------
   只用 EEPROM 第 0 扇区的 0x00..0x8E，物理 0x4000..0x408E：
     0x00  0xA5 = 有待恢复快照，0x00 = 无
     0x01  蜂鸣器：0xA5=响，0x5A=静音
     0x02  校验和 = 0x03..0x8E 逐字节相加
     0x03..0x2A  X/Y/Z/T (40B)
     0x2B..0x34  LASTX (10B)
     0x35..0x8E  R1..R9 (90B)
   断电前写 pending=1；开机若校验通过就恢复并把 0xA5 改成 0x00，
   只做 1->0 编程、不必再擦扇区，下次开机即干净启动。
   ------------------------------------------------------------ */
static void ee_put_num(u8 addr, num_t __xdata *p)
{
    u8 i;
    for (i = 0; i < 10; i++)
        ee_program(addr + i, *((u8 __xdata *)p + i));
}

static void ee_get_num(u8 addr, num_t __xdata *p)
{
    u8 i;
    for (i = 0; i < 10; i++)
        *((u8 __xdata *)p + i) = ee_read(addr + i);
}

static u8 ee_sum(void)
{
    u8 i, s = 0;
    for (i = 0x03; i <= 0x8E; i++) s += ee_read(i);
    return s;
}

/* pending=1：连现场一起写（自动关机前）；pending=0：只保存蜂鸣器设置 */
static void ee_commit(u8 pending, u8 buz_on)
{
    u8 i;

    ee_erase();
    ee_program(0x00, (u8)(pending ? EE_MAGIC_ON : 0x00));
    ee_program(0x01, (u8)(buz_on ? EE_MAGIC_ON : EE_MAGIC_OFF));
    ee_put_num(0x03, &st[0]);
    ee_put_num(0x0D, &st[1]);
    ee_put_num(0x17, &st[2]);
    ee_put_num(0x21, &st[3]);
    ee_put_num(0x2B, &lastx);
    for (i = 0; i < 90; i++)
        ee_program((u8)(0x35 + i), ((u8 __xdata *)sreg)[i]);
    ee_program(0x02, ee_sum());
}

/* 返回蜂鸣器状态；有有效快照则恢复 X/Y/Z/T、LASTX、R1..R9 并消费标记 */
static u8 ee_restore(void)
{
    u8 buz_on, i, s;

    buz_on = (u8)(ee_read(0x01) != EE_MAGIC_OFF);
    if (ee_read(0x00) != EE_MAGIC_ON) return buz_on;

    s = 0;
    for (i = 0x03; i <= 0x8E; i++) s += ee_read(i);
    if (s == ee_read(0x02)) {
        ee_get_num(0x03, &st[0]);
        ee_get_num(0x0D, &st[1]);
        ee_get_num(0x17, &st[2]);
        ee_get_num(0x21, &st[3]);
        ee_get_num(0x2B, &lastx);
        for (i = 0; i < 90; i++)
            ((u8 __xdata *)sreg)[i] = ee_read((u8)(0x35 + i));
    }
    ee_program(0x00, 0x00);     /* 0xA5 -> 0x00：只做 1->0，不必擦 */
    return buz_on;
}

static void ee_drop_snapshot(void)
{
    if (ee_read(0x00) == EE_MAGIC_ON) ee_program(0x00, 0x00);
}

/* ------------------------------------------------------------
   显示
   ------------------------------------------------------------ */
static void msg_show(const char __code *s)
{
    msg_ptr = s;
    msg_ticks = 0;                 /* 默认常亮，由调用方按需设定时 */
}

static void show(void)
{
    u8 i, n, d, pad, buf[8], dot;

    display_clear();

    if (second && !blink_phase) return;     /* 2nd 提示：闪屏 */

    if (err) {
        display_put(0, 'E');
        display_put(1, 'r');
        display_put(2, 'r');
        return;
    }

    if (msg_ticks || reg_mode) {        /* STO/RCL 常亮；CLALL 定时显示 */
        for (i = 0; i < 8 && msg_ptr[i]; i++) display_put(i, (u8)msg_ptr[i]);
        return;
    }

    if (view_flash) {                   /* 切层时先在最左闪一下层号 */
        display_put(0, (u8)"XYZT"[view & 3]);
        return;
    }

    if (entry) {
        n = 0;
        d = 0xFF;
        for (i = 0; i < ent_len; i++) {
            if (ent[i] == '.') { d = (u8)(n - 1); continue; }
            buf[n++] = ent[i];
        }

        if (exp_on) {
            /* 尾数占 0..4，指数占 5..7 */
            for (i = 0; i < n && i < 5; i++) {
                display_put_dp(i, buf[i], (u8)(i == d));
            }
            if (exp_neg) display_put(5, '-');
            display_put(6, (u8)('0' + exp_val / 10));
            display_put(7, (u8)('0' + exp_val % 10));
            return;
        }

        if (ent_neg && n >= 8) n = 7;  /* 留一格给负号，省略末位 */
        pad = (u8)(8 - n);
        if (ent_neg && pad > 0) display_put((u8)(pad - 1), '-');
        for (i = 0; i < n; i++) {
            display_put_dp((u8)(pad + i), buf[i], (u8)(i == d));
        }
        return;
    }

    dot = num_format(&st[view], buf);
    for (i = 0; i < 8; i++) {
        display_put_dp(i, buf[i], (u8)(i == dot));
    }
}

/* ------------------------------------------------------------
   输入
   ------------------------------------------------------------ */
static void ent_reset(void)
{
    entry   = 0;
    ent_len = 0;
    ent_dot = 0;
    ent_neg = 0;
    exp_on  = 0;
    exp_val = 0;
    exp_neg = 0;
    exp_len = 0;
}

/* HP RPN 升栈：T<-Z<-Y<-X，随后新数字写入 X。
   运算结束后 lift_pending=1，下次开始输入数字时先升栈，
   这样 2 [ENTER] 3 [×] 4 [×] 的第二次乘才是 5×4 而不是残留的 Z×4。 */
static void stack_lift(void)
{
    st[3] = st[2];
    st[2] = st[1];
    st[1] = st[0];
}

/* 开始一次新数字输入：必要时先升栈，再清输入缓冲 */
static void begin_entry(void)
{
    if (lift_pending) {
        stack_lift();
        lift_pending = 0;
    }
    entry   = 1;
    ent_len = 0;
    ent_dot = 0;
    ent_neg = 0;
    err     = 0;
    exp_on  = 0;
    exp_val = 0;
    exp_neg = 0;
    exp_len = 0;
}

static void commit(void)
{
    u8 i, di = 0, e = 0;
    s16 ee;
    num_t t;

    if (!entry) return;

    num_zero(&t);
    for (i = 0; i < ent_len; i++) {
        if (ent[i] == '.') { e = di; continue; }
        if (di < 8) t.d[di++] = (u8)(ent[i] - '0');
    }
    if (!ent_dot) e = di;
    t.exp = (s8)e;
    if (ent_neg) t.sign = 1;

    if (exp_on && exp_val) {
        ee = (s16)(t.exp + (exp_neg ? -(s16)exp_val : (s16)exp_val));
        if (ee > 100) { ent_reset(); err = NUM_OVF; return; }
        if (ee < -99) ee = -99;
        t.exp = (s8)ee;
    }
    num_norm(&t);

    st[0] = t;
    entry = 0;
    exp_on = 0;
}

static void key_digit(u8 c)
{
    if (exp_on) {                       /* 指数输入 */
        if (exp_len < 2) {
            exp_val = (u8)(exp_val * 10 + (c - '0'));
            exp_len++;
        }
        return;
    }

    if (!entry) begin_entry();
    if (ent_len >= ENT_MAX) return;
    ent[ent_len++] = c;
}

static void key_dot(void)
{
    if (exp_on) return;                 /* 指数模式下小数点不参与 */
    if (!entry) {
        begin_entry();
        ent[ent_len++] = '0';
    }
    if (ent_dot || ent_len >= ENT_MAX) return;
    ent[ent_len++] = '.';
    ent_dot = 1;
}

static void key_exp(void)
{
    if (!entry) {
        begin_entry();
        ent[ent_len++] = '0';
    }
    exp_on  = 1;
    exp_val = 0;
    exp_neg = 0;
    exp_len = 0;
}

static void key_bs(void)
{
    if (exp_on) {
        if (exp_len) {
            exp_len--;
            exp_val = (u8)(exp_val / 10);
        } else {
            exp_on = 0;
        }
        return;
    }
    if (!entry || ent_len == 0) return;

    ent_len--;
    if (ent[ent_len] == '.') ent_dot = 0;
    if (ent_len == 0) entry = 0;
}

static void key_ac(void)
{
    ent_reset();
    err  = 0;
    second = 0;
    reg_mode = 0;
    view = 0;
    num_zero(&st[0]);
    lift_pending = 0;
    ee_drop_snapshot();         /* 清掉待恢复的休眠快照 */
}

static void regs_zero(void)
{
    u8 i;
    u8 __xdata *p = (u8 __xdata *)sreg;

    for (i = 0; i < 90; i++) p[i] = 0;
}

/* 长按退格：清空 X/Y/Z/T 和 R1..R9（不动 LASTX） */
static void clear_all(void)
{
    ent_reset();
    err = 0;
    second = 0;
    num_zero(&st[0]);
    num_zero(&st[1]);
    num_zero(&st[2]);
    num_zero(&st[3]);
    regs_zero();
    lift_pending = 0;
    view = 0;
    ee_drop_snapshot();
}

static void key_chs(void)
{
    if (exp_on) {                       /* 指数模式：改指数符号 */
        exp_neg = (u8)(exp_neg ? 0 : 1);
        return;
    }
    if (entry) {
        ent_neg = (u8)(ent_neg ? 0 : 1);
    } else if (!err && !num_is_zero(&st[0])) {
        st[0].sign = (u8)(st[0].sign ? 0 : 1);
        view = 0;
        lift_pending = 1;
    }
}

static void key_swap(void)
{
    if (entry) commit();
    if (err) return;
    num_a = st[0];
    st[0] = st[1];
    st[1] = num_a;
    lift_pending = 1;
}

/* R↓：栈整体下滚，X←Y←Z←T←X */
static void key_rdn(void)
{
    if (entry) commit();
    if (err) return;
    num_a = st[0];
    st[0] = st[1];
    st[1] = st[2];
    st[2] = st[3];
    st[3] = num_a;
    lift_pending = 1;
}

/* 倒数 1/X */
static void key_inv(void)
{
    if (entry) commit();
    if (err) return;
    if (num_is_zero(&st[0])) { err = NUM_DIV0; return; }
    lastx = st[0];
    num_from_u16(&num_a, 1);
    num_b = st[0];
    err = num_div();
    if (err) return;
    st[0] = num_r;
    lift_pending = 1;
}

/* 百分比：Y × (X/100) */
static void key_pct(void)
{
    if (entry) commit();
    if (err) return;
    lastx = st[0];
    num_b = st[0];
    num_b.exp = (s8)(num_b.exp - 2);        /* 副本上 /100，OVF 时 X 不变 */
    num_a = st[1];
    err = num_mul();
    if (err) return;
    st[0] = num_r;
    lift_pending = 1;
}

/* 阶乘 X!（0..69） */
static void key_fact(void)
{
    s16 n, i;

    if (entry) commit();
    if (err) return;
    if (!num_to_int(&st[0], &n) || n < 0) { err = 1; return; }
    if (n > 69) { err = NUM_OVF; return; }
    lastx = st[0];

    num_from_u16(&st[0], 1);
    for (i = 2; i <= n; i++) {
        num_from_u16(&num_b, (u16)i);
        num_a = st[0];
        err = num_mul();
        if (err) return;
        st[0] = num_r;
    }
    lift_pending = 1;
}

/* 取整数部分 */
static void key_int(void)
{
    u8 i;

    if (entry) commit();
    if (err) return;
    if (st[0].exp <= 0) {
        num_zero(&st[0]);
    } else if (st[0].exp < 8) {
        for (i = (u8)st[0].exp; i < 8; i++) st[0].d[i] = 0;
    }
    lift_pending = 1;
}

/* 取小数部分 */
static void key_frac(void)
{
    u8 i;

    if (entry) commit();
    if (err) return;
    if (st[0].exp > 0) {
        if (st[0].exp >= 8) {
            num_zero(&st[0]);
        } else {
            for (i = 0; i < (u8)st[0].exp; i++) st[0].d[i] = 0;
            num_norm(&st[0]);
        }
    }
    lift_pending = 1;
}

/* STO n：把 X 存入 Rn */
static void key_sto(u8 n)
{
    u8 i;
    u8 __xdata *p = (u8 __xdata *)sreg + (u8)((n - 1) * 10);

    if (entry) commit();
    for (i = 0; i < 10; i++) p[i] = ((u8 __xdata *)st)[i];
    lift_pending = 0;
}

/* RCL n：把 Rn 取到 X；原来的 X 存进 LASTX */
static void key_rcl(u8 n)
{
    u8 i;
    u8 __xdata *p = (u8 __xdata *)sreg + (u8)((n - 1) * 10);
    u8 __xdata *x = (u8 __xdata *)st;

    if (entry) commit();
    for (i = 0; i < 10; i++) {
        ((u8 __xdata *)&lastx)[i] = x[i];
        x[i] = p[i];
    }
    err  = 0;
    lift_pending = 1;
}

/* 取回上次运算前的 X */
static void key_lastx(void)
{
    entry = 0;
    exp_on = 0;
    err = 0;
    st[0] = lastx;
    lift_pending = 1;
}

/* 常数：0 = π, 1 = e */
static void key_const(u8 which)
{
    entry = 0;
    exp_on = 0;
    err = 0;
    st[0] = which ? CONST_E : CONST_PI;
    lift_pending = 1;
}

static void key_enter(void)
{
    if (entry) commit();
    if (err) return;

    stack_lift();
    lift_pending = 0;           /* ENTER 已升栈，紧接输入的新数字应覆盖 X */
}

static void key_binop(u8 k)
{
    u8 e;

    if (entry) commit();
    if (err) return;

    lastx = st[0];
    num_a = st[1];
    num_b = st[0];
    switch (k) {
    case K_ADD: e = num_add(); break;
    case K_SUB: e = num_sub(); break;
    case K_MUL: e = num_mul(); break;
    default:    e = num_div(); break;
    }
    if (e) { err = e; return; }

    st[0] = num_r;
    st[1] = st[2];
    st[2] = st[3];
    lift_pending = 1;           /* 下次输入数字前先升栈 */
}

static void key_sqrt(void)
{
    u8 e;

    if (entry) commit();
    if (err) return;

    lastx = st[0];
    num_a = st[0];
    e = num_sqrt();
    if (e) { err = e; return; }

    st[0] = num_r;
    lift_pending = 1;
}

static void key_sqr(void)
{
    if (entry) commit();
    if (err) return;

    lastx = st[0];
    num_a = st[0];
    num_b = st[0];
    err = num_mul();
    if (err) return;
    st[0] = num_r;
    lift_pending = 1;
}

/* 2nd+× ：Y 的 X 次方 */
static void key_pow(void)
{
    s16 n;
    u8 e;

    if (entry) commit();
    if (err) return;

    if (!num_to_int(&st[0], &n)) { err = 1; return; }
    lastx = st[0];
    num_a = st[1];
    e = num_pow(n);
    if (e) { err = e; return; }

    st[0] = num_r;
    st[1] = st[2];
    st[2] = st[3];
    lift_pending = 1;
}

/* 2nd+÷ ：Y 开 X 次方 */
static void key_nroot(void)
{
    s16 n;
    u8 e;

    if (entry) commit();
    if (err) return;

    if (!num_to_int(&st[0], &n) || n < 1) { err = 1; return; }
    lastx = st[0];
    num_a = st[1];
    e = (n == 2) ? num_sqrt() : num_nroot(n);
    if (e) { err = e; return; }

    st[0] = num_r;
    st[1] = st[2];
    st[2] = st[3];
    lift_pending = 1;
}

/* 长按 MODE 2s：切换蜂鸣器，状态写进 EEPROM，断电保持 */
static void beep_toggle(void)
{
    u8 on;

    on = (u8)(beep_get() ? 0 : 1);
    beep_set(1);                        /* 先强制开，保证两个方向都有提示音 */
    beep(40);
    beep_set(on);
    ee_commit(0, on);           /* 只存蜂鸣器，不留下待恢复快照 */
}

static void rpn_key(u8 k)
{
    if (second) {                       /* 2nd 组合键 */
        second = 0;
        if (k != K_MODE) view = 0;      /* 除看栈外，2nd 一律回到 X */
        switch (k) {
        case K_MUL:  key_pow();   break;
        case K_DIV:  key_nroot(); break;
        case K_SQRT: key_sqr();   break;
        case K_DOT:  key_exp();   break;
        case K_0:    key_chs();   break;    /* 2nd+0 = CHS */
        case K_ADD:  reg_mode = 1; msg_show("Sto"); break; /* 2nd++ = STO */
        case K_SUB:  reg_mode = 2; msg_show("rCL"); break; /* 2nd+- = RCL */
        case K_BS:   reg_mode = 0; regs_zero(); msg_show("CLALLSt"); msg_ticks = 70; break; /* 2nd+退格 = 清空 R1..R9 */
        case K_EQ:   key_lastx(); break;    /* 2nd+= = LASTX */
        case K_1:    key_inv();   break;    /* 2nd+1 = 1/x */
        case K_4:    key_int();   break;    /* 2nd+4 = INT */
        case K_5:    key_frac();  break;    /* 2nd+5 = FRAC */
        case K_7:    key_pct();   break;    /* 2nd+7 = % */
        case K_8:    key_fact();  break;    /* 2nd+8 = x! */
        case K_9:    key_swap();  break;    /* 2nd+9 = SWAP */
        case K_6:    key_rdn();   break;    /* 2nd+6 = R down */
        case K_2:    key_const(0); break;   /* 2nd+2 = π */
        case K_3:    key_const(1); break;   /* 2nd+3 = e */
        case K_MODE:
            if (entry) commit();        /* 先提交正在输入的数字再看栈 */
            if (!err) { view = (u8)((view + 1) & 3); view_flash = 40; }
            break;
        default: break;
        }
        return;
    }

    if (k != K_MODE) view = 0;          /* 除 MODE 外，任何键都回到 X */

    if (k <= K_9) {
        if (reg_mode && k >= K_1) {     /* STO/RCL 后面跟 1..9 */
            if (reg_mode == 1) key_sto((u8)(k - K_1 + 1));
            else               key_rcl((u8)(k - K_1 + 1));
            reg_mode = 0;
            return;
        }
        reg_mode = 0;
        key_digit((u8)('0' + k));
        return;
    }
    reg_mode = 0;

    switch (k) {
    case K_DOT:  key_dot();    break;
    case K_ADD:
    case K_SUB:
    case K_MUL:
    case K_DIV:  key_binop(k); break;
    case K_EQ:   key_enter();  break;
    case K_SQRT: key_sqrt();   break;
    case K_BS:   key_bs();     break;
    case K_MODE: second = 1;   break;    /* 短按 MODE = 2nd（连按两下 = 看栈） */
    default: break;
    }
}

/* ------------------------------------------------------------
   上电自检
   ------------------------------------------------------------ */
static u8 self_test(void)
{
    num_from_u16(&num_a, 2);
    num_from_u16(&num_b, 3);
    num_add();
    if (num_r.sign || num_r.exp != 1 || num_r.d[0] != 5 || num_r.d[1] != 0) return 0;

    num_from_u16(&num_a, 2);
    num_from_u16(&num_b, 5);
    num_sub();
    if (!num_r.sign || num_r.exp != 1 || num_r.d[0] != 3) return 0;

    num_from_u16(&num_a, 9);
    num_from_u16(&num_b, 0);
    if (num_div() != NUM_DIV0) return 0;

    return 1;
}

static void power_off(void)
{
    display_clear();
    display_refresh();
    BUZ_OFF();
    ee_commit(1, beep_get());   /* 自动关机前写快照，下次按 ON 恢复 */
    P3M1 &= (u8)~0x04;          /* P3.2 切推挽 */
    P3M0 |= 0x04;
    P_ON = 1;                   /* 强拉高，确保 Q2 关断 */
    HOLD_OFF();
    for (;;) { }
}

void rpn_run(void)
{
    u8 k, prev = K_NONE;
    u8 long_done = 0;
    u8 blink_cnt = 0;
    u8 on_cnt = 0, on_done = 1;   /* 先等一次松开再武装，避免开机按住 ON 误清零 */
    u16 t_press = 0;
    u16 t_redraw = 0;
    u16 t_idle = 0;
    u16 t;

    num_zero(&st[0]);
    num_zero(&st[1]);
    num_zero(&st[2]);
    num_zero(&st[3]);
    regs_zero();
    num_zero(&lastx);
    ent_reset();
    reg_mode = 0;
    msg_ticks = 0;
    lift_pending = 0;
    err     = 0;
    view    = 0;
    view_flash = 0;
    second  = 0;

    /* 恢复蜂鸣器；若有快照则恢复 X/Y/Z/T、LASTX、R1..R9 */
    beep_set(ee_restore());
    beep(120);                                  /* 开机提示音，静音时不响 */

    if (!self_test()) {
        display_clear();
        display_put(0, 'E');
        display_put(1, 'r');
        display_put(2, 'r');
        display_refresh();
        beep(60);
        delay_ms(1500);
    }

    t_press  = tick_now();
    t_redraw = t_press;
    t_idle   = t_press;

    for (;;) {
        /* ON/AC 键（P3.2，经 D1 低有效）：20ms 去抖，短按 = AC 清零 */
        if (KEY_ON == 0) {
            if (on_cnt < 2) on_cnt++;
            if (on_cnt >= 2 && !on_done) {
                on_done   = 1;
                long_done = 1;
                key_ac();
                beep(6);
                t_press = tick_now();
                t_idle  = t_press;
            }
        } else {
            on_cnt  = 0;
            on_done = 0;
        }

        k = keys_poll();

        if (k != prev) {
            if (k != K_NONE) {
                t_press   = tick_now();
                t_idle    = t_press;
                long_done = 0;
                beep(6);
                rpn_key(k);
            }
            prev = k;
        } else if (k != K_NONE && !long_done) {
            t = (u16)(tick_now() - t_press);
            if (k == K_BS && t >= LONG_CLR_MS) {
                long_done = 1;
                reg_mode = 0;
                clear_all();
                beep(6);
                t_idle = tick_now();
            } else if (k == K_MODE && t >= LONG_BEEP_MS) {
                long_done = 1;
                reg_mode = 0;
                second = 0;
                beep_toggle();
            }
        }

        if (view_flash) view_flash--;
        if (msg_ticks)  msg_ticks--;

        if (second) {
            blink_cnt = (u8)((blink_cnt + 1) & 31);
            blink_phase = (u8)((blink_cnt & 0x1F) < 0x10);
            if ((u16)(tick_now() - t_press) >= SECOND_MS) second = 0;
        } else {
            blink_cnt = 0;
            blink_phase = 1;
        }

        show();
        display_refresh();

        t = tick_now();
        if ((u16)(t - t_redraw) >= 1000) {
            t_redraw = t;
            display_force_refresh();
        }

        if ((u16)(tick_now() - t_idle) >= AUTO_OFF_MS) {
            power_off();
        }

        delay_ms(10);
    }
}
