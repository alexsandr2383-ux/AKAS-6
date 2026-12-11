# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (c) 2026 Кошевой А. Н. (UB6A) — идея, конструкция; Скляров А. М. (UD6ANF) — разработка
# Коммерческое использование запрещено без письменного разрешения авторов.

# -*- coding: utf-8 -*-
"""Схема подключения ротатора на ESP32 -> HTML + SVG + чистый рисунок (v2)."""
import io, os

W, H = 1500, 1000
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "schematic", "schematic_AKAS-6_ESP.html")
CLEAN = os.path.join(ROOT, "build", "schematic_AKAS-6_ESP_clean.html")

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
block("esp", 600, 300, 290, 380, "ESP32 DevKit\n(WROOM-32, 38 выводов)",
      left=["GPIO25", "GPIO26", "GPIO27", "GPIO14", "GPIO16", "GPIO17"],
      right=["GPIO34", "GPIO35", "3V3", "GND"],
      top=["USB"], fill="#eef7f0", title_dy=46, note="логика 3,3 В")

block("relay", 560, 790, 400, 140, "Модуль реле 4 канала\n(входы активны низким уровнем)",
      left=["VCC", "GND"], top=["IN1", "IN2", "IN3", "IN4"], fill="#fdeeee",
      note="катушки 5 В — от DC-DC", title_dy=44)

block("pot_az", 1130, 400, 250, 110, "Потенциометр AZ  0…359°",
      left=["WIPER"], right=["3V3", "GND"], fill="#eaf2fb")
block("pot_el", 1130, 570, 250, 110, "Потенциометр EL  0…45°",
      left=["WIPER"], right=["3V3", "GND"], fill="#eaf2fb")

block("psu", 110, 620, 200, 110, "Блок 12 В\n(приводы)", right=["+12", "GND"],
      fill="#f1f1f1")
block("dcdc", 110, 790, 200, 120, "DC-DC 12→5 В\n(катушки реле)", right=["+5", "GND"],
      fill="#f1f1f1")
block("axis", 1090, 790, 290, 140, "Силовая часть оси\n(вторая — так же)",
      left=["+12", "GND"], fill="#f7f7f7",
      note="COM→+12 В, NO→мотор, NC→GND")

block("pc", 620, 90, 250, 120, "Телефон / ПК", fill="#fdf7ea",
      note="браузер · приложение · PstRotator")
block("net", 1120, 110, 300, 130, "Wi-Fi / BLE", fill="#f4f0fb",
      note="AP «Rotator», 192.168.4.1")
block("ard", 150, 300, 260, 150, "Arduino Nano/Uno", right=["TX", "RX"],
      fill="#f2f2f2", note="только роль моста, UART2 9600")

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
    b = blocks[name]
    d = {"left": (-16, 0), "right": (16, 0), "top": (0, -16), "bottom": (0, 16)}[side]
    svg.append(f'<line x1="{x}" y1="{y}" x2="{x+d[0]}" y2="{y+d[1]}" class="pin"/>')
    svg.append(f'<circle cx="{x+d[0]}" cy="{y+d[1]}" r="2.6" class="node"/>')
    if side == "right":
        text(b["x"] + b["w"] - 6, y + 4, p, "pinlbl", "end")
    elif side == "left":
        text(b["x"] + 6, y + 4, p, "pinlbl", "start")
    elif side == "top":
        text(x, b["y"] + 15, p, "pinlbl", "middle")
    else:
        text(x, b["y"] + b["h"] - 7, p, "pinlbl", "middle")


def route(pts, label="", cls="wire"):
    d = " ".join(f"{x:.1f},{y:.1f}" for x, y in pts)
    svg.append(f'<polyline points="{d}" class="{cls}"/>')
    for (x, y) in (pts[0], pts[-1]):
        svg.append(f'<circle cx="{x}" cy="{y}" r="2.6" class="node"/>')
    if label:
        mx, my = pts[1]
        svg.append(f'<rect x="{mx-26}" y="{my-9}" width="52" height="14" class="lbg"/>')
        text(mx, my + 3, label, "netlbl", "middle")


def connect(a, pa, b, pb, label="", mid=None, cls="wire"):
    (x1, y1), s1 = pin(a, pa)
    (x2, y2), s2 = pin(b, pb)
    p1 = {"left": (x1 - 16, y1), "right": (x1 + 16, y1),
          "top": (x1, y1 - 16), "bottom": (x1, y1 + 16)}[s1]
    p2 = {"left": (x2 - 16, y2), "right": (x2 + 16, y2),
          "top": (x2, y2 - 16), "bottom": (x2, y2 + 16)}[s2]
    if s1 in ("left", "right") and s2 in ("left", "right"):
        mx = mid if mid is not None else (p1[0] + p2[0]) / 2
        pts = [p1, (mx, p1[1]), (mx, p2[1]), p2]
    elif s2 in ("top", "bottom"):
        mx = mid if mid is not None else (p1[0] + p2[0]) / 2
        pts = [p1, (mx, p1[1]), (mx, p2[1]), p2]
    else:
        my = mid if mid is not None else (p1[1] + p2[1]) / 2
        pts = [p1, (p1[0], my), (p2[0], my), p2]
    route(pts, label, cls)


def pwr(x, y, kind="3v3"):
    if kind in ("3v3", "5v"):
        svg.append(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y-4}" class="pin"/>')
        svg.append(f'<path d="M{x-6},{y-4} L{x+6},{y-4} L{x},{y-15} Z" class="pwr"/>')
        text(x, y - 19, "+3,3 В" if kind == "3v3" else "+5 В", "pnet", "middle")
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

# реле: четыре линии от ESP32
for gp, inp, lbl, m in (("GPIO25", "IN1", "AZ CW", 520), ("GPIO26", "IN2", "AZ CCW", 475),
                        ("GPIO27", "IN3", "EL ↑", 545), ("GPIO14", "IN4", "EL ↓", 570)):
    connect("esp", gp, "relay", inp, lbl, mid=m)

# датчики
connect("esp", "GPIO34", "pot_az", "WIPER", "AZ", mid=1020)
connect("esp", "GPIO35", "pot_el", "WIPER", "EL", mid=1065)

# питание
for nm in ("pot_az", "pot_el"):
    pwr(*pin(nm, "3V3")[0], kind="3v3")
    pwr(*pin(nm, "GND")[0], kind="gnd")
pwr(*pin("esp", "3V3")[0], kind="3v3")
pwr(*pin("esp", "GND")[0], kind="gnd")
pwr(*pin("relay", "GND")[0], kind="gnd")

# DC-DC -> реле (5 В)
(d1x, d1y), _ = pin("dcdc", "+5")
(rx, ry), _ = pin("relay", "VCC")
route([(d1x + 16, d1y), (d1x + 40, d1y), (d1x + 40, ry), (rx - 16, ry)], "+5 В")

# 12 В -> силовая часть, обходом снизу
(p1x, p1y), _ = pin("psu", "+12")
(p2x, p2y), _ = pin("axis", "+12")
route([(p1x + 16, p1y), (p1x + 42, p1y), (p1x + 42, 966),
       (p2x - 34, 966), (p2x - 34, p2y), (p2x - 16, p2y)], "+12 В")
(g1x, g1y), _ = pin("psu", "GND")
(g2x, g2y), _ = pin("axis", "GND")
route([(g1x + 16, g1y), (g1x + 66, g1y), (g1x + 66, 988),
       (g2x - 56, 988), (g2x - 56, g2y), (g2x - 16, g2y)], "GND")

# опциональные связи
route([(745, 210), (745, 284)], "", "wire dash")
route([(1120, 175), (990, 175), (990, 300), (890, 300)], "Wi-Fi / BLE", "wire dash")
connect("esp", "GPIO16", "ard", "TX", "", mid=505, cls="wire dash")
connect("esp", "GPIO17", "ard", "RX", "", mid=455, cls="wire dash")

# легенда
lx, ly = 120, 150
svg.append(f'<rect x="{lx-20}" y="{ly-56}" width="300" height="156" rx="6" class="blk" fill="#ffffff"/>')
text(lx, ly - 30, "Обозначения", "ttl")
svg.append(f'<line x1="{lx}" y1="{ly-12}" x2="{lx+26}" y2="{ly-12}" class="wire"/>')
text(lx + 34, ly - 8, "сигнал", "lbl")
svg.append(f'<line x1="{lx}" y1="{ly+12}" x2="{lx+26}" y2="{ly+12}" class="wire dash"/>')
text(lx + 34, ly + 16, "опционально", "lbl")
svg.append(f'<path d="M{lx+7},{ly+46} L{lx+19},{ly+46} L{lx+13},{ly+36} Z" class="pwr"/>')
text(lx + 34, ly + 46, "+3,3 В / +5 В", "lbl")
svg.append(f'<line x1="{lx}" y1="{ly+66}" x2="{lx+26}" y2="{ly+66}" class="pwr"/>')
text(lx + 34, ly + 70, "земля", "lbl")

html = f"""<!DOCTYPE html><html lang="ru"><head><meta charset="utf-8">
<title>АКАС-6 ESP — схема подключения</title>
<style>
  :root {{ --ink:#16222e; --paper:#fff; --grid:#dce6ef; --accent:#0b6ea8; --muted:#5a6b7a; }}
  body.dark {{ --ink:#cfe6ff; --paper:#0b1220; --grid:#182a3d; --accent:#00d4ff; --muted:#7fa3c0; }}
  body {{ margin:0; padding:22px; background:var(--paper); color:var(--ink);
         font-family:"Segoe UI",Arial,sans-serif; }}
  h1 {{ font-size:19px; margin:0; }}
  .sub {{ color:var(--muted); font-size:12.5px; margin:6px 0 12px; }}
  .bar {{ display:flex; gap:10px; align-items:center; margin-bottom:6px; flex-wrap:wrap; }}
  button {{ font:inherit; font-size:12px; padding:6px 12px; border-radius:6px; cursor:pointer;
            border:1px solid var(--accent); background:transparent; color:var(--accent); }}
  button:hover {{ background:var(--accent); color:#fff; }}
  svg {{ width:100%; height:auto; max-width:1500px; display:block; margin:12px 0 18px;
         border:1px solid var(--grid); border-radius:8px; }}
  .bg {{ fill:var(--paper); }}
  .blk {{ stroke:var(--ink); stroke-width:1.3; }}
  .wire {{ fill:none; stroke:var(--accent); stroke-width:1.7; stroke-linejoin:round; }}
  .dash {{ stroke-dasharray:7 5; opacity:.85; }}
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
</style></head><body>
<div class="bar"><h1>АКАС-6 ESP — схема подключения</h1>
<button onclick="document.body.classList.toggle('dark')">Тёмная / светлая</button>
<button onclick="window.print()">Печать / PDF</button></div>
<div class="sub">Прошивка rotator_esp32 (версия esp32-1.1), роль контроллера · реле GPIO25/26/27/14,
датчики GPIO34/35 · Wi-Fi AP и BLE Nordic UART · USB 115200<br>
Авторы: А. Н. Кошевой (UB6A) — конструкция и испытания · А. М. Скляров (UD6ANF) — программное обеспечение<br>
Лицензия PolyForm Noncommercial 1.0.0 · коммерческое использование запрещено<br>
Обратная связь: alexsandr23.83@mail.ru</div>
<svg viewBox="0 0 {W} {H}" xmlns="http://www.w3.org/2000/svg">
{chr(10).join(svg)}
</svg>
<table>
<tr><th>Цепь</th><th>Куда</th></tr>
<tr><td>Реле IN1 / IN2</td><td>GPIO25 (AZ CW) / GPIO26 (AZ CCW)</td></tr>
<tr><td>Реле IN3 / IN4</td><td>GPIO27 (EL вверх) / GPIO14 (EL вниз)</td></tr>
<tr><td>Реле VCC / GND</td><td>+5 В от DC-DC 12→5 В; земля общая</td></tr>
<tr><td>Потенциометр AZ</td><td>средний вывод → GPIO34, крайние → 3V3 и GND</td></tr>
<tr><td>Потенциометр EL</td><td>средний вывод → GPIO35, крайние → 3V3 и GND</td></tr>
<tr><td>Питание ESP32</td><td>USB 5 В; логика 3,3 В</td></tr>
<tr><td>UART2 (роль моста)</td><td>GPIO16 ← TX Arduino, GPIO17 → RX Arduino, 9600 бод</td></tr>
<tr><td>Делитель на GPIO16</td><td>1 кОм / 2 кОм: Arduino выдаёт 5 В, ESP32 терпит 3,3 В</td></tr>
</table>
<div class="warn"><b>Важно:</b> GPIO34 и GPIO35 — только вход, внутренних подтяжек нет.
Потенциометры питать от 3,3 В: вход АЦП при ослаблении 11 дБ рассчитан на 0…3,1 В.
Выходы ESP32 — 3,3 В: модуль реле должен быть с оптопарой и питанием катушек 5 В от DC-DC;
если конкретный модуль не срабатывает от 3,3 В, поставить преобразователь уровней на четыре линии.
Общая земля ESP32, DC-DC и блока 12 В обязательна.</div>
</body></html>
"""
io.open(OUT, "w", encoding="utf-8", newline="\n").write(html)

CLEAN_CSS = (
    "body{margin:0;background:#fff;font-family:'Segoe UI',Arial,sans-serif}"
    ".bg{fill:#fff}.blk{stroke:#16222e;stroke-width:1.3}"
    ".wire{fill:none;stroke:#0b6ea8;stroke-width:1.7;stroke-linejoin:round}"
    ".dash{stroke-dasharray:7 5;opacity:.85}"
    ".pin{stroke:#16222e;stroke-width:1.3}.pwr{stroke:#16222e;stroke-width:1.3;fill:none}"
    ".node{fill:#0b6ea8}"
    ".ttl{font:600 13.5px 'Segoe UI',Arial,sans-serif;fill:#16222e}"
    ".lbl{font:12px 'Segoe UI',Arial,sans-serif;fill:#16222e}"
    ".pinlbl{font:10.5px Consolas,monospace;fill:#5a6b7a}"
    ".netlbl{font:10px Consolas,monospace;fill:#0b6ea8}"
    ".note{font:9.5px 'Segoe UI',Arial,sans-serif;fill:#5a6b7a}"
    ".pnet{font:9.5px 'Segoe UI',Arial,sans-serif;fill:#5a6b7a}"
    ".lbg{fill:#fff}"
)
with io.open(CLEAN, "w", encoding="utf-8", newline="\n") as f:
    f.write('<!DOCTYPE html><html><head><meta charset="utf-8"><style>')
    f.write(CLEAN_CSS)
    f.write('</style></head><body><svg width="%d" height="%d" viewBox="0 0 %d %d" '
            'xmlns="http://www.w3.org/2000/svg">' % (W, H, W, H))
    f.write("\n".join(svg))
    f.write("</svg></body></html>")

print("ok", len(html))
