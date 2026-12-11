# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (c) 2026 Кошевой А. Н. (UB6A) — идея, конструкция; Скляров А. М. (UD6ANF) — разработка
# Коммерческое использование запрещено без письменного разрешения авторов.

# -*- coding: utf-8 -*-
"""Схема подключения ротатора (плата 6.3) -> HTML + SVG. v2"""
import io, os

W, H = 1500, 1020
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "schematic", "schematic_AKAS-6_AVR.html")

blocks = {}


def block(name, x, y, w, h, title, left=(), right=(), top=(), bottom=(),
          fill="#ffffff", note="", title_dy=24):
    blocks[name] = dict(x=x, y=y, w=w, h=h, title=title, left=list(left),
                        right=list(right), top=list(top), bottom=list(bottom),
                        fill=fill, note=note, title_dy=title_dy)


def pin(name, p):
    b = blocks[name]
    for side, lst in (("left", b["left"]), ("right", b["right"]),
                      ("top", b["top"]), ("bottom", b["bottom"])):
        if p in lst:
            i, n = lst.index(p), len(lst)
            if side == "left":
                return (b["x"], b["y"] + b["h"] * (i + 1) / (n + 1)), side
            if side == "right":
                return (b["x"] + b["w"], b["y"] + b["h"] * (i + 1) / (n + 1)), side
            if side == "top":
                return (b["x"] + b["w"] * (i + 1) / (n + 1), b["y"]), side
            return (b["x"] + b["w"] * (i + 1) / (n + 1), b["y"] + b["h"]), side
    raise KeyError(f"{name}.{p}")


# ── блоки ─────────────────────────────────────────────────────────────────
block("nano", 620, 300, 280, 400, "Arduino Nano\n(ATmega328P)",
      left=["D2", "D3", "D4", "D5", "D6", "D7", "D8", "D13"],
      right=["A0", "A1", "A2", "A4", "A5"],
      top=["5V", "GND"], bottom=["D9", "D10", "D11", "D12"],
      fill="#eaf2fb", title_dy=168)

block("tm", 120, 140, 250, 130, "TM1637, 6 разрядов",
      right=["VCC", "GND", "DIO", "CLK"], fill="#f1f8ec")

btns_left = [("b_set", "кнопка SET", "D4"), ("b_eldn", "кнопка EL−", "D5"),
             ("b_elup", "кнопка EL+", "D6"), ("b_azccw", "кнопка AZ−", "D7"),
             ("b_azcw", "кнопка AZ+", "D8")]
for i, (nm, title, p) in enumerate(btns_left):
    block(nm, 120, 300 + i * 76, 190, 52, title, left=["GND"], right=["SIG"],
          fill="#fff8e9")

block("b_dim", 1120, 300, 190, 52, "кнопка DIM", right=["GND"], left=["SIG"],
      fill="#fff8e9")
block("joy", 1120, 380, 240, 150, "Джойстик (модуль)", right=["VCC", "GND", "VRx", "VRy"],
      fill="#f6f0fd")
block("pot_az", 1120, 560, 240, 110, "Потенциометр AZ  0…359°",
      left=["WIPER"], right=["VCC", "GND"], fill="#eaf2fb")
block("pot_el", 1120, 700, 240, 110, "Потенциометр EL  0…45°",
      left=["WIPER"], right=["VCC", "GND"], fill="#eaf2fb")

block("relay", 560, 800, 420, 140, "Модуль реле 4 канала (активный LOW)",
      top=["IN1", "IN2", "IN3", "IN4", "VCC", "GND"], fill="#fdeeee",
      note="катушки — от отдельного 5 В", title_dy=56)

block("psu", 120, 800, 210, 120, "Блок 12 В\n(приводы)", right=["+12", "GND"],
      fill="#f1f1f1")
block("axis", 1100, 800, 260, 140, "Силовая часть оси\n(вторая — так же)",
      left=["+12", "GND"], fill="#f7f7f7",
      note="COM→+12 В, NO→мотор, NC→GND")

# ── отрисовка ─────────────────────────────────────────────────────────────
svg = []


def esc(s):
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def text(x, y, s, cls="lbl", anchor="start"):
    svg.append(f'<text x="{x:.1f}" y="{y:.1f}" class="{cls}" text-anchor="{anchor}">{esc(s)}</text>')


def draw_block(b):
    svg.append(f'<rect x="{b["x"]}" y="{b["y"]}" width="{b["w"]}" height="{b["h"]}" '
               f'rx="6" class="blk" fill="{b["fill"]}"/>')
    ty = b["y"] + b["title_dy"]
    for t in b["title"].split("\n"):
        text(b["x"] + b["w"] / 2, ty, t, "ttl", "middle")
        ty += 17
    if b["note"]:
        text(b["x"] + b["w"] / 2, b["y"] + b["h"] - 9, b["note"], "note", "middle")


def draw_pin(name, p):
    (x, y), side = pin(name, p)
    d = {"left": (-16, 0), "right": (16, 0), "top": (0, -16), "bottom": (0, 16)}[side]
    svg.append(f'<line x1="{x}" y1="{y}" x2="{x+d[0]}" y2="{y+d[1]}" class="pin"/>')
    svg.append(f'<circle cx="{x+d[0]}" cy="{y+d[1]}" r="2.6" class="node"/>')
    b = blocks[name]
    if side == "right":
        text(b["x"] + b["w"] - 6, y + 4, p, "pinlbl", "end")
    elif side == "left":
        text(b["x"] + 6, y + 4, p, "pinlbl", "start")
    elif side == "top":
        text(x, b["y"] + 15, p, "pinlbl", "middle")
    else:
        text(x, b["y"] + b["h"] - 7, p, "pinlbl", "middle")
    return (x + d[0], y + d[1]), side


def connect(a, pa, b, pb, label="", mid=None):
    (x1, y1), s1 = pin(a, pa)
    (x2, y2), s2 = pin(b, pb)
    p1 = {"left": (x1 - 16, y1), "right": (x1 + 16, y1),
          "top": (x1, y1 - 16), "bottom": (x1, y1 + 16)}[s1]
    p2 = {"left": (x2 - 16, y2), "right": (x2 + 16, y2),
          "top": (x2, y2 - 16), "bottom": (x2, y2 + 16)}[s2]
    if s1 in ("left", "right") and s2 in ("left", "right"):
        mx = mid if mid is not None else (p1[0] + p2[0]) / 2
        pts = [p1, (mx, p1[1]), (mx, p2[1]), p2]
    elif s1 in ("top", "bottom") and s2 in ("top", "bottom"):
        my = mid if mid is not None else (p1[1] + p2[1]) / 2
        pts = [p1, (p1[0], my), (p2[0], my), p2]
    elif s1 in ("left", "right"):
        mx = mid if mid is not None else (p1[0] + p2[0]) / 2
        pts = [p1, (mx, p1[1]), (mx, p2[1]), p2]
    else:
        my = mid if mid is not None else (p1[1] + p2[1]) / 2
        pts = [p1, (p1[0], my), (p2[0], my), p2]
    d = " ".join(f"{x:.1f},{y:.1f}" for x, y in pts)
    svg.append(f'<polyline points="{d}" class="wire"/>')
    for (x, y) in (p1, p2):
        svg.append(f'<circle cx="{x}" cy="{y}" r="2.6" class="node"/>')
    if label:
        i = len(pts) // 2
        lx, ly = pts[i]
        svg.append(f'<rect x="{lx-24}" y="{ly-9}" width="48" height="14" class="lbg"/>')
        text(lx, ly + 3, label, "netlbl", "middle")


def pwr(x, y, kind="5v"):
    if kind == "5v":
        svg.append(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y-4}" class="pin"/>')
        svg.append(f'<path d="M{x-6},{y-4} L{x+6},{y-4} L{x},{y-15} Z" class="pwr"/>')
        text(x, y - 19, "+5 В", "pnet", "middle")
    else:
        svg.append(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y+3}" class="pin"/>')
        for i, wdt in enumerate((13, 9, 5)):
            svg.append(f'<line x1="{x-wdt/2}" y1="{y+3+i*4}" x2="{x+wdt/2}" y2="{y+3+i*4}" class="pwr"/>')


svg.append(f'<rect x="0" y="0" width="{W}" height="{H}" class="bg"/>')
for b in blocks.values():
    draw_block(b)
for name, b in blocks.items():
    for p in b["left"] + b["right"] + b["top"] + b["bottom"]:
        draw_pin(name, p)

# ── сигнальные цепи ───────────────────────────────────────────────────────
connect("nano", "D2", "tm", "DIO", "DIO", mid=520)
connect("nano", "D3", "tm", "CLK", "CLK", mid=470)
for nm, _, p in btns_left:
    connect("nano", p, nm, "SIG", mid=470)
connect("nano", "A2", "b_dim", "SIG", mid=955)
connect("nano", "A0", "joy", "VRx", "VRx", mid=990)
connect("nano", "A1", "joy", "VRy", "VRy", mid=1030)
connect("nano", "A4", "pot_az", "WIPER", "AZ", mid=1050)
connect("nano", "A5", "pot_el", "WIPER", "EL", mid=1075)
for i, p in enumerate(("D9", "D10", "D11", "D12")):
    connect("nano", p, "relay", f"IN{i+1}", mid=760 + i * 12)
def route(pts, label=""):
    d = " ".join(f"{x:.1f},{y:.1f}" for x, y in pts)
    svg.append(f'<polyline points="{d}" class="wire"/>')
    for (x, y) in (pts[0], pts[-1]):
        svg.append(f'<circle cx="{x}" cy="{y}" r="2.6" class="node"/>')
    if label:
        mx, my = pts[1]
        svg.append(f'<rect x="{mx-24}" y="{my-9}" width="48" height="14" class="lbg"/>')
        text(mx, my + 3, label, "netlbl", "middle")


# 12 В и общая земля идут обходом под модулем реле, чтобы не пересекать его
(p1x, p1y), _ = pin("psu", "+12")
(p2x, p2y), _ = pin("axis", "+12")
route([(p1x + 16, p1y), (p1x + 46, p1y), (p1x + 46, 972),
       (p2x - 34, 972), (p2x - 34, p2y), (p2x - 16, p2y)], "+12 В")
(g1x, g1y), _ = pin("psu", "GND")
(g2x, g2y), _ = pin("axis", "GND")
route([(g1x + 16, g1y), (g1x + 66, g1y), (g1x + 66, 992),
       (g2x - 52, 992), (g2x - 52, g2y), (g2x - 16, g2y)], "GND")

# ── питание ───────────────────────────────────────────────────────────────
pwr(*pin("nano", "5V")[0], kind="5v")
pwr(*pin("nano", "GND")[0], kind="gnd")
for nm, p, kind in (("tm", "VCC", "5v"), ("tm", "GND", "gnd"),
                    ("joy", "VCC", "5v"), ("joy", "GND", "gnd"),
                    ("pot_az", "VCC", "5v"), ("pot_az", "GND", "gnd"),
                    ("pot_el", "VCC", "5v"), ("pot_el", "GND", "gnd"),
                    ("relay", "VCC", "5v"), ("relay", "GND", "gnd")):
    x, y = pin(nm, p)[0]
    pwr(x, y, kind)
for nm, _, _ in btns_left:
    pwr(*pin(nm, "GND")[0], kind="gnd")
pwr(*pin("b_dim", "GND")[0], kind="gnd")

# ── легенда ───────────────────────────────────────────────────────────────
lx, ly = 1060, 96
svg.append(f'<rect x="{lx-20}" y="{ly-46}" width="420" height="118" rx="6" class="blk" fill="#ffffff"/>')
text(lx, ly - 24, "Обозначения", "ttl")
svg.append(f'<line x1="{lx}" y1="{ly-6}" x2="{lx+26}" y2="{ly-6}" class="wire"/>')
text(lx + 34, ly - 2, "провод (сигнал)", "lbl")
svg.append(f'<line x1="{lx}" y1="{ly+20}" x2="{lx+26}" y2="{ly+20}" class="pwr"/>')
text(lx + 34, ly + 24, "земля (GND)", "lbl")
svg.append(f'<path d="M{lx+7},{ly+48} L{lx+19},{ly+48} L{lx+13},{ly+38} Z" class="pwr"/>')
text(lx + 34, ly + 52, "+5 В", "lbl")
text(lx, ly + 68, "Рамка реле — модуль с оптронами, питание катушек отдельное.", "note")

# ── таблица ───────────────────────────────────────────────────────────────
rows = [
    ("TM1637: VCC / GND", "+5 В / GND (отдельная земля к Nano)"),
    ("TM1637: DIO / CLK", "D2 / D3"),
    ("Кнопки SET, EL−, EL+, AZ−, AZ+", "D4, D5, D6, D7, D8 → второй вывод на GND"),
    ("Кнопка DIM", "A2 → второй вывод на GND"),
    ("Джойстик: VRx / VRy", "A0 / A1"),
    ("Джойстик: VCC / GND", "+5 В / GND"),
    ("Потенциометр AZ (0…359°)", "средний → A4, крайние → +5 В и GND"),
    ("Потенциометр EL (0…45°)", "средний → A5, крайние → +5 В и GND"),
    ("Реле IN1 / IN2 / IN3 / IN4", "D9 (EL↓) / D10 (EL↑) / D11 (AZ CCW) / D12 (AZ CW)"),
    ("Реле VCC / GND", "отдельные 5 В и GND (не от Nano)"),
    ("Светодиод «эхо USB»", "D13 — светодиод на плате Nano, внешний не нужен"),
    ("Силовая часть", "COM → +12 В, NO → мотор, NC → GND; земля 12 В общая с Nano"),
]
trs = "".join(f"<tr><td>{esc(a)}</td><td>{esc(b)}</td></tr>" for a, b in rows)

html = f"""<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="utf-8">
<title>АКАС-6 AVR — схема подключения (плата 6.3)</title>
<style>
  :root {{ --ink:#16222e; --paper:#ffffff; --grid:#dce6ef; --accent:#0b6ea8; --muted:#5a6b7a; }}
  body.dark {{ --ink:#cfe6ff; --paper:#0b1220; --grid:#182a3d; --accent:#00d4ff; --muted:#7fa3c0; }}
  * {{ box-sizing:border-box; }}
  body {{ margin:0; padding:22px; background:var(--paper); color:var(--ink);
         font-family:"Segoe UI",Roboto,Arial,sans-serif; }}
  h1 {{ font-size:19px; margin:0; }}
  .sub {{ color:var(--muted); font-size:12.5px; margin:6px 0 14px; }}
  .bar {{ display:flex; gap:10px; align-items:center; margin-bottom:6px; flex-wrap:wrap; }}
  button {{ font:inherit; font-size:12px; padding:6px 12px; border-radius:6px; cursor:pointer;
            border:1px solid var(--accent); background:transparent; color:var(--accent); }}
  button:hover {{ background:var(--accent); color:#fff; }}
  svg {{ width:100%; height:auto; max-width:1500px; display:block; margin:14px 0 20px;
         border:1px solid var(--grid); border-radius:8px; }}
  .bg {{ fill:var(--paper); }}
  .grid {{ stroke:var(--grid); stroke-width:.6; fill:none; }}
  .blk {{ stroke:var(--ink); stroke-width:1.3; }}
  .wire {{ fill:none; stroke:var(--accent); stroke-width:1.7; stroke-linejoin:round; }}
  .pin {{ stroke:var(--ink); stroke-width:1.3; }}
  .pwr {{ stroke:var(--ink); stroke-width:1.3; fill:none; }}
  .node {{ fill:var(--accent); }}
  .ttl {{ font:600 13.5px "Segoe UI",Arial,sans-serif; fill:var(--ink); }}
  .lbl {{ font:12px "Segoe UI",Arial,sans-serif; fill:var(--ink); }}
  .pinlbl {{ font:10.5px Consolas,monospace; fill:var(--muted); }}
  .netlbl {{ font:10px Consolas,monospace; fill:var(--accent); }}
  .note {{ font:9.5px "Segoe UI",Arial,sans-serif; fill:var(--muted); }}
  .pnet {{ font:9.5px "Segoe UI",Arial,sans-serif; fill:var(--muted); }}
  .lbg {{ fill:var(--paper); }}
  table {{ border-collapse:collapse; font-size:13px; max-width:980px; }}
  th,td {{ text-align:left; padding:6px 12px; border-bottom:1px solid var(--grid); vertical-align:top; }}
  th {{ color:var(--muted); font-size:11.5px; text-transform:uppercase; letter-spacing:.06em; }}
  .warn {{ margin-top:16px; padding:12px 14px; border-left:3px solid var(--accent);
           max-width:980px; font-size:12.5px; color:var(--muted); line-height:1.55; }}
  @media print {{ body {{ padding:0; }} button {{ display:none; }} svg {{ border:none; }} }}
</style>
</head>
<body>
<div class="bar">
  <h1>АКАС-6 AVR — схема подключения</h1>
  <button onclick="document.body.classList.toggle('dark')">Тёмная / светлая</button>
  <button onclick="window.print()">Печать / PDF</button>
</div>
<div class="sub">Плата времён FlProg 6.3 · прошивка pr2_clean v1.3 (<code>BOARD_63 1</code>) ·
датчики A4 (AZ) / A5 (EL), джойстик A0/A1, дисплей D2/D3, реле D9–D12<br>
Авторы: А. Н. Кошевой (UB6A) — конструкция и испытания · А. М. Скляров (UD6ANF) — программное обеспечение<br>
Лицензия PolyForm Noncommercial 1.0.0 · коммерческое использование запрещено<br>
Обратная связь: alexsandr23.83@mail.ru</div>

<svg viewBox="0 0 {W} {H}" xmlns="http://www.w3.org/2000/svg">
{chr(10).join(svg)}
</svg>

<table>
<tr><th>Цепь</th><th>Куда</th></tr>
{trs}
</table>

<div class="warn">
<b>Перед первым включением:</b> приводы отключены, калибровка выполнена, при первом пуске — рука на выключателе питания.
Реле активны низким уровнем: если при подаче питания щёлкают оба реле одной оси — модуль активный высокий,
в прошивке поставить <code>RELAY_ACTIVE_LOW 0</code>.
Питание катушек реле — от отдельного 5 В: четыре катушки по ~70 мА выходят за возможности USB-порта.
Общая земля логики и 12 В приводов обязательна; на обмотки двигателей желательны RC-снабберы или варисторы.
</div>
</body>
</html>
"""

io.open(OUT, "w", encoding="utf-8", newline="\n").write(html)

# ── версия только с рисунком (для вставки в документ) ─────────────────────
CLEAN_CSS = (
    "body{margin:0;background:#fff;font-family:'Segoe UI',Arial,sans-serif}"
    ".bg{fill:#fff}"
    ".grid{stroke:#dce6ef;stroke-width:.6;fill:none}"
    ".blk{stroke:#16222e;stroke-width:1.3}"
    ".wire{fill:none;stroke:#0b6ea8;stroke-width:1.7;stroke-linejoin:round}"
    ".pin{stroke:#16222e;stroke-width:1.3}"
    ".pwr{stroke:#16222e;stroke-width:1.3;fill:none}"
    ".node{fill:#0b6ea8}"
    ".ttl{font:600 13.5px 'Segoe UI',Arial,sans-serif;fill:#16222e}"
    ".lbl{font:12px 'Segoe UI',Arial,sans-serif;fill:#16222e}"
    ".pinlbl{font:10.5px Consolas,monospace;fill:#5a6b7a}"
    ".netlbl{font:10px Consolas,monospace;fill:#0b6ea8}"
    ".note{font:9.5px 'Segoe UI',Arial,sans-serif;fill:#5a6b7a}"
    ".pnet{font:9.5px 'Segoe UI',Arial,sans-serif;fill:#5a6b7a}"
    ".lbg{fill:#fff}"
)

clean_path = os.path.join(ROOT, "build", "schematic_AKAS-6_AVR_clean.html")
with io.open(clean_path, "w", encoding="utf-8", newline="\n") as f:
    f.write('<!DOCTYPE html><html><head><meta charset="utf-8"><style>')
    f.write(CLEAN_CSS)
    f.write('</style></head><body><svg width="%d" height="%d" viewBox="0 0 %d %d" '
            'xmlns="http://www.w3.org/2000/svg">' % (W, H, W, H))
    f.write("\n".join(svg))
    f.write("</svg></body></html>")

print("ok", len(html))
