# -*- coding: utf-8 -*-
"""生成 RPN 计算器的键帽图标与背面标签贴。

输出（相对于本脚本所在 assets 目录）：
  keycaps/key_<id>.png      1cm x 1cm @ 1200 DPI 的单个键帽
  keycaps/key_<id>.svg      同尺寸矢量版（10mm x 10mm）
  keycap_sheet.png          20 个键帽总览（带图例）
  keycap_print_sheet.png    按 1cm 实际尺寸排版的打印页（1200 DPI）
  back_label.png            背面标签贴 @ 600 DPI
  back_label.svg            背面标签贴矢量版（60mm x 40mm）

重新生成：python generate_labels.py
"""
import os
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
KP = os.path.join(HERE, "keycaps")
os.makedirs(KP, exist_ok=True)

WIN = r"C:\Windows\Fonts"
FONT_LAT = os.path.join(WIN, "arialbd.ttf")
FONT_LAT_R = os.path.join(WIN, "arial.ttf")
FONT_CJK = os.path.join(WIN, "msyhbd.ttc")
FONT_CJK_R = os.path.join(WIN, "msyh.ttc")

# ---- HP12C 风格配色 ----
CAP_TOP = (74, 64, 56)        # 键面顶部（暖深棕）
CAP_BOT = (32, 28, 25)        # 键面底部
CAP_EDGE = (14, 12, 11)       # 外缘暗边
CAP_HI = (116, 104, 92)       # 顶部高光
LEGEND = (244, 240, 232)      # 主键名：米白
SECOND = (240, 166, 58)       # 2nd 功能：橙金
HOLD = (138, 185, 214)        # 长按功能：淡蓝
LABEL_BG = (38, 32, 28)       # 标签贴底色
LABEL_GOLD = (232, 170, 74)
LABEL_WHITE = (240, 236, 228)
LABEL_DIM = (170, 158, 146)

# id, 主键名, 2nd 功能, 长按功能, 主键名字号系数
KEYS = [
    ("0",     "0",    "MC",    "",     1.00),
    ("1",     "1",    "1/X",   "",     1.00),
    ("2",     "2",    "PI",    "",     1.00),
    ("3",     "3",    "e",     "",     1.00),
    ("4",     "4",    "INT",   "",     1.00),
    ("5",     "5",    "FRAC",  "",     1.00),
    ("6",     "6",    "",      "",     1.00),
    ("7",     "7",    "%",     "",     1.00),
    ("8",     "8",    "X!",    "",     1.00),
    ("9",     "9",    "",      "",     1.00),
    ("dot",   ".",    "SCI",   "CHS",  1.10),
    ("add",   "+",    "M+",    "",     1.00),
    ("sub",   "-",    "M-",    "",     1.00),
    ("mul",   "x",    "Y^X",   "",     1.00),
    ("div",   "/",    "ROOT",  "",     1.00),
    ("eq",    "=",    "LASTX", "SWAP", 1.00),
    ("sqrt",  "R",    "X^2",   "",     0.90),
    ("mode",  "MODE", "VIEW",  "BZ 2s", 0.62),
    ("bs",    "<",    "MR",    "AC",   1.00),
    ("onac",  "ON",   "",      "",     0.82),
]

# 主键名显示替换：让符号更像 HP 的印刷体
PRIMARY_DISPLAY = {
    "x": "×", "/": "÷", "R": "√", "<": "<-",
}


def font(path, px):
    return ImageFont.truetype(path, max(1, int(px)))


def rounded(draw, box, radius, fill=None, outline=None, width=1):
    draw.rounded_rectangle(box, radius=radius, fill=fill, outline=outline, width=width)


def fit_font(path, text, max_px, max_w, start):
    """按宽度收缩字号"""
    size = start
    while size > 8:
        f = font(path, size)
        bbox = f.getbbox(text)
        if (bbox[2] - bbox[0]) <= max_w:
            return f
        size -= 2
    return font(path, size)


def draw_key(size=472):
    """返回一张空白键帽底图（渐变 + 斜面）"""
    img = Image.new("RGB", (size, size), CAP_EDGE)
    d = ImageDraw.Draw(img)
    r = int(size * 0.085)
    m = max(2, int(size * 0.012))
    box = (m, m, size - 1 - m, size - 1 - m)

    # 垂直渐变
    grad = Image.new("RGB", (1, size))
    gp = grad.load()
    for y in range(size):
        t = y / (size - 1)
        gp[0, y] = tuple(int(CAP_TOP[i] * (1 - t) + CAP_BOT[i] * t) for i in range(3))
    grad = grad.resize((size, size))
    mask = Image.new("L", (size, size), 0)
    ImageDraw.Draw(mask).rounded_rectangle(box, radius=r, fill=255)
    img.paste(grad, (0, 0), mask)

    d = ImageDraw.Draw(img)
    # 外缘
    rounded(d, box, r, outline=CAP_EDGE, width=max(2, int(size * 0.008)))
    # 顶部高光弧
    d.arc((box[0] + r // 2, box[1] + r // 2, box[2] - r // 2, box[3] - r // 2),
          start=195, end=345, fill=CAP_HI, width=max(1, int(size * 0.006)))
    # 内侧细线（HP 键帽的压边）
    inset = int(size * 0.055)
    rounded(d, (box[0] + inset, box[1] + inset, box[2] - inset, box[3] - inset),
            max(2, r - inset), outline=(20, 18, 16), width=max(1, int(size * 0.004)))
    return img


def draw_legends(img, primary, second, hold, pscale):
    size = img.width
    d = ImageDraw.Draw(img)
    primary = PRIMARY_DISPLAY.get(primary, primary)

    has_sec = bool(second)
    has_hold = bool(hold)

    if has_sec or has_hold:
        # 2nd 功能（顶部，橙金）
        if has_sec:
            f = fit_font(FONT_LAT, second, size * 0.125, size * 0.76, int(size * 0.125))
            d.text((size / 2, size * 0.165), second, font=f, fill=SECOND, anchor="mm")
        # 主键名（中部）
        cy = size * (0.505 if has_hold else 0.55)
        f = fit_font(FONT_LAT, primary, size * 0.34 * pscale, size * 0.70, int(size * 0.34 * pscale))
        d.text((size / 2, cy), primary, font=f, fill=LEGEND, anchor="mm")
        # 长按功能（底部，淡蓝）
        if has_hold:
            f = fit_font(FONT_LAT, hold, size * 0.105, size * 0.72, int(size * 0.105))
            d.text((size / 2, size * 0.855), hold, font=f, fill=HOLD, anchor="mm")
            # 长按指示小横杠
            d.rounded_rectangle((size * 0.40, size * 0.925, size * 0.60, size * 0.945),
                                radius=int(size * 0.008), fill=HOLD)
    else:
        f = fit_font(FONT_LAT, primary, size * 0.44 * pscale, size * 0.72, int(size * 0.44 * pscale))
        d.text((size / 2, size * 0.50), primary, font=f, fill=LEGEND, anchor="mm")
    return img


def key_svg(primary, second, hold, pscale):
    primary = PRIMARY_DISPLAY.get(primary, primary)
    def esc(s):
        return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
    sec = ""
    hld = ""
    cy = 55
    if second or hold:
        if second:
            fs = round(12.5 * min(1.0, 6.0 / max(1, len(second)) * 1.6), 1)
            sec = (f'<text x="50" y="18" font-size="{fs}" fill="#F0A63A" '
                   f'text-anchor="middle" font-family="Arial,Helvetica,sans-serif" '
                   f'font-weight="bold">{esc(second)}</text>')
        cy = 50.5 if hold else 55
        h_fs = 10.5 * min(1.0, 3.0 / max(1, len(hold))) if hold else 0
        hold_fs = 34 * pscale * min(1.0, 4.0 / max(1, len(primary)))
        hld = (f'<text x="50" y="{cy}" font-size="{hold_fs:.1f}" fill="#F4F0E8" '
               f'text-anchor="middle" font-family="Arial,Helvetica,sans-serif" '
               f'font-weight="bold">{esc(primary)}</text>')
        if hold:
            hld += (f'<text x="50" y="85.5" font-size="{h_fs:.1f}" fill="#8AB9D6" '
                    f'text-anchor="middle" font-family="Arial,Helvetica,sans-serif" '
                    f'font-weight="bold">{esc(hold)}</text>'
                    '<rect x="40" y="92.5" width="20" height="2" rx="1" fill="#8AB9D6"/>')
    else:
        fs = 44 * pscale * min(1.0, 4.0 / max(1, len(primary)))
        hld = (f'<text x="50" y="55" font-size="{fs:.1f}" fill="#F4F0E8" '
               f'text-anchor="middle" font-family="Arial,Helvetica,sans-serif" '
               f'font-weight="bold">{esc(primary)}</text>')
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="10mm" height="10mm" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="g" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0" stop-color="#4A4038"/><stop offset="1" stop-color="#201C19"/>
    </linearGradient>
  </defs>
  <rect x="0.5" y="0.5" width="99" height="99" rx="8.5" fill="#0E0C0B" stroke="#0E0C0B" stroke-width="1.5"/>
  <rect x="2" y="2" width="96" height="96" rx="7" fill="url(#g)"/>
  <rect x="7" y="7" width="86" height="86" rx="4" fill="none" stroke="#141210" stroke-width="0.5"/>
  <path d="M 12 12 Q 50 5 88 12" fill="none" stroke="#74685C" stroke-width="1" stroke-linecap="round"/>
  {sec}
  {hld}
</svg>
'''


def generate_keys():
    for kid, prim, sec, hold, pscale in KEYS:
        img = draw_legends(draw_key(), prim, sec, hold, pscale)
        img.save(os.path.join(KP, f"key_{kid}.png"), optimize=True)
        with open(os.path.join(KP, f"key_{kid}.svg"), "w", encoding="utf-8") as f:
            f.write(key_svg(prim, sec, hold, pscale))
    print("keycaps:", len(KEYS))


def generate_sheet():
    """总览图：5 列 x 4 行，带图例"""
    cell, pad, top = 250, 26, 150
    W = 5 * cell + 6 * pad
    H = top + 4 * cell + 5 * pad + 130
    img = Image.new("RGB", (W, H), (246, 243, 237))
    d = ImageDraw.Draw(img)
    f_title = font(FONT_CJK, 46)
    f_sub = font(FONT_CJK_R, 25)
    f_leg = font(FONT_CJK_R, 23)
    d.text((pad, 24), "STC8G RPN 计算器 · 键帽功能图", font=f_title, fill=(40, 34, 28))
    d.text((pad, 82), "键面 10mm x 10mm ｜ 白=主键名 ｜ 橙=2nd（先按 MODE） ｜ 蓝+横杠=长按", font=f_sub, fill=(120, 106, 92))
    for i, (kid, prim, sec, hold, ps) in enumerate(KEYS):
        row, col = divmod(i, 5)
        x = pad + col * (cell + pad)
        y = top + row * (cell + pad)
        cap = draw_legends(draw_key(cell), prim, sec, hold, ps)
        img.paste(cap, (x, y))
    ly = top + 4 * cell + 5 * pad + 8
    d.text((pad, ly), "短按 MODE = 进入 2nd ｜ MODE MODE = 看栈 X/Y/Z/T ｜ 长按 MODE 2s = 蜂鸣器开/关", font=f_leg, fill=(60, 52, 44))
    d.text((pad, ly + 38), "长按 . = +/- ｜ 长按 = = 交换 X/Y ｜ 长按 < = AC ｜ ON 为电源键（不进键盘矩阵）", font=f_leg, fill=(60, 52, 44))
    img.save(os.path.join(HERE, "keycap_sheet.png"), optimize=True)


def generate_print_sheet():
    """按 1cm 实际尺寸排版，1200 DPI"""
    dpi = 1200
    cm = int(dpi / 2.54)            # 1cm 对应像素
    gap = int(2 / 10 * cm)          # 2mm 间隙
    margin = int(8 / 10 * cm)       # 8mm 页边距
    cols, rows = 5, 4
    W = margin * 2 + cols * cm + (cols - 1) * gap
    H = margin * 2 + rows * cm + (rows - 1) * gap
    img = Image.new("RGB", (W, H), "white")
    for i, (kid, prim, sec, hold, ps) in enumerate(KEYS):
        r, c = divmod(i, cols)
        x = margin + c * (cm + gap)
        y = margin + r * (cm + gap)
        cap = draw_legends(draw_key(cm), prim, sec, hold, ps)
        img.paste(cap, (x, y))
    img.save(os.path.join(HERE, "keycap_print_sheet.png"), optimize=True)
    print("print sheet: 1cm =", cm, "px @", dpi, "DPI")


def generate_back_label():
    """背面标签贴：60mm x 40mm。SVG 用同一像素坐标系，保证与 PNG 一致。"""
    dpi = 600
    W = int(60 / 25.4 * dpi)
    H = int(40 / 25.4 * dpi)
    img = Image.new("RGB", (W, H), LABEL_BG)
    d = ImageDraw.Draw(img)
    M = 58

    d.rounded_rectangle((8, 8, W - 9, H - 9), radius=42, outline=LABEL_GOLD, width=5)
    d.rounded_rectangle((18, 18, W - 19, H - 19), radius=32, outline=(92, 80, 68), width=2)

    f_title = font(FONT_CJK, 50)
    f_h = font(FONT_CJK, 31)
    f_b = font(FONT_CJK_R, 25)
    f_s = font(FONT_CJK_R, 20)
    f_q = font(FONT_CJK_R, 22)

    d.text((M, 26), "STC8G 8-DIGIT RPN", font=f_title, fill=LABEL_GOLD)
    d.text((W - M, 34), "v1.0", font=f_s, fill=LABEL_DIM, anchor="ra")
    d.line((M, 92, W - M, 92), fill=LABEL_GOLD, width=3)

    # 左栏：RPN 快速上手
    d.text((M, 112), "RPN 快速上手", font=f_h, fill=LABEL_WHITE)
    for i, t in enumerate([
        "先输数字，后按运算键，无需等号",
        "2 [=] 3 [+]  ->  5",
        "[=] 是 ENTER：把 X 压入 Y",
        "运算顺序永远是  Y op X",
    ]):
        d.text((M, 156 + i * 38), t, font=f_b, fill=(214, 206, 196))

    # 右栏：MODE / 长按（每项两行，间距 66）
    rx = 760
    d.text((rx, 112), "MODE / 长按", font=f_h, fill=LABEL_GOLD)
    pairs = [
        ("短按 MODE",   "2nd 功能（橙色键位）"),
        ("MODE MODE",   "看栈 X/Y/Z/T"),
        ("长按 MODE 2s", "蜂鸣器 开/关"),
        ("长按 . / = / <", "+/- / 交换 / AC"),
    ]
    for i, (a, b) in enumerate(pairs):
        y = 156 + i * 66
        d.text((rx, y), a, font=f_b, fill=LABEL_WHITE)
        d.text((rx, y + 26), b, font=f_s, fill=LABEL_DIM)

    d.line((M, 420, W - M, 420), fill=(92, 80, 68), width=2)

    # 底部：2nd 速查
    d.text((M, 442), "2nd 速查", font=f_h, fill=LABEL_GOLD)
    for i, t in enumerate([
        "0 MC   1 1/X   2 PI   3 e",
        "4 INT  5 FRAC  7 %    8 X!",
        "+ M+   - M-    x Y^X  / ROOT",
        "= LASTX  R X^2  . SCI  < MR",
    ]):
        d.text((M, 490 + i * 36), t, font=f_q, fill=(200, 192, 182))

    d.text((W - M, H - 42), "60s 自动关机 · 详见 MANUAL.md",
           font=f_s, fill=LABEL_DIM, anchor="ra")
    img.save(os.path.join(HERE, "back_label.png"), optimize=True)

    def t(x, y, s, size, fill, weight="normal", anchor="start", family="Arial,Microsoft YaHei,sans-serif"):
        esc = s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
        a = ' text-anchor="end"' if anchor == "end" else ""
        w = ' font-weight="bold"' if weight == "bold" else ""
        return (f'<text x="{x}" y="{y}" font-size="{size}" fill="{fill}"{w}{a} '
                f'font-family="{family}">{esc}</text>')

    svg_parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="60mm" height="40mm" viewBox="0 0 {W} {H}">',
        f'<rect width="{W}" height="{H}" fill="#26201C"/>',
        f'<rect x="8" y="8" width="{W-17}" height="{H-17}" rx="42" fill="none" stroke="#E8AA4A" stroke-width="5"/>',
        f'<rect x="18" y="18" width="{W-37}" height="{H-37}" rx="32" fill="none" stroke="#5C5044" stroke-width="2"/>',
        t(M, 70, "STC8G 8-DIGIT RPN", 50, "#E8AA4A", "bold"),
        t(W - M, 70, "v1.0", 20, "#AA9E92", anchor="end", family="Arial,sans-serif"),
        f'<line x1="{M}" y1="92" x2="{W-M}" y2="92" stroke="#E8AA4A" stroke-width="3"/>',
        t(M, 148, "RPN 快速上手", 31, "#F0ECE4", "bold"),
    ]
    for i, s in enumerate([
        "先输数字，后按运算键，无需等号", "2 [=] 3 [+]  ->  5",
        "[=] 是 ENTER：把 X 压入 Y", "运算顺序永远是  Y op X",
    ]):
        svg_parts.append(t(M, 192 + i * 38, s, 25, "#D6CEC4", family="Arial,Microsoft YaHei,sans-serif"))
    svg_parts.append(t(rx, 148, "MODE / 长按", 31, "#E8AA4A", "bold"))
    for i, (a, b) in enumerate(pairs):
        y = 192 + i * 66
        svg_parts.append(t(rx, y, a, 25, "#F0ECE4", family="Microsoft YaHei,Arial,sans-serif"))
        svg_parts.append(t(rx, y + 26, b, 20, "#AA9E92", family="Microsoft YaHei,Arial,sans-serif"))
    svg_parts += [
        f'<line x1="{M}" y1="420" x2="{W-M}" y2="420" stroke="#5C5044" stroke-width="2"/>',
        t(M, 478, "2nd 速查", 31, "#E8AA4A", "bold"),
    ]
    for i, s in enumerate([
        "0 MC   1 1/X   2 PI   3 e", "4 INT  5 FRAC  7 %    8 X!",
        "+ M+   - M-    x Y^X  / ROOT", "= LASTX  R X^2  . SCI  < MR",
    ]):
        svg_parts.append(t(M, 526 + i * 36, s, 22, "#C8C0B6", family="Arial,sans-serif"))
    svg_parts.append(t(W - M, H - 42, "60s 自动关机 · 详见 MANUAL.md", 20, "#AA9E92",
                       anchor="end", family="Microsoft YaHei,Arial,sans-serif"))
    svg_parts.append("</svg>")
    with open(os.path.join(HERE, "back_label.svg"), "w", encoding="utf-8") as f:
        f.write("\n".join(svg_parts))


if __name__ == "__main__":
    generate_keys()
    generate_sheet()
    generate_print_sheet()
    generate_back_label()
    print("done ->", HERE)
