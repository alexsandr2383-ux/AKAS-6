# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (c) 2026 Кошевой А. Н. (UB6A) — идея, конструкция; Скляров А. М. (UD6ANF) — разработка
# Коммерческое использование запрещено без письменного разрешения авторов.

"""Собирает firmware/esp32/page.h из software/web/rotator_ws.html.

Запуск из корня репозитория:  python tools/gen_page.py
Нужен только Python 3 (стандартная библиотека).
"""
import io
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "software", "web", "rotator_ws.html")
DST = os.path.join(ROOT, "firmware", "esp32", "page.h")

if not os.path.exists(SRC):
    sys.exit("не найден исходник страницы: " + SRC)

html = io.open(SRC, encoding="utf-8").read()
if ')HTML"' in html:
    sys.exit('в странице встречается разделитель )HTML" — замените его в скрипте')

with io.open(DST, "w", encoding="utf-8", newline="\n") as f:
    f.write("// Встроенная веб-страница пульта. Сгенерировано из software/web/rotator_ws.html\n")
    f.write("// Не редактировать вручную: правьте страницу и запускайте python tools/gen_page.py.\n")
    f.write("#pragma once\n#include <Arduino.h>\n\n")
    f.write('const char INDEX_HTML[] PROGMEM = R"HTML(')
    f.write(html)
    f.write(')HTML";\n\n')
    f.write("const unsigned int INDEX_HTML_LEN = sizeof(INDEX_HTML) - 1;\n")

print("page.h:", os.path.getsize(DST), "байт")
