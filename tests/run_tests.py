# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (c) 2026 Кошевой А. Н. (UB6A) — идея, конструкция; Скляров А. М. (UD6ANF) — разработка
# Коммерческое использование запрещено без письменного разрешения авторов.

#!/usr/bin/env python3
"""Проверки согласованности проекта. Запуск: python tests/run_tests.py

Проверяется без внешних зависимостей:
 1. firmware/esp32/page.h соответствует software/web/rotator_ws.html
 2. Синтаксис встроенных скриптов страниц (через node --check, если node доступен)
 3. Синтаксис python-скриптов в tools/ и tests/
 4. Ключевые константы и защитные механизмы в прошивках
 5. Наличие и целостность артефактов release/ (если они на месте)
 6. Наличие и непустота схем и руководств
"""
import hashlib
import io
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FAILED = []
PASSED = 0


def ok(name):
    global PASSED
    PASSED += 1
    print("  ok    " + name)


def fail(name, why=""):
    FAILED.append((name, why))
    print("  FAIL  " + name + (": " + why if why else ""))


def read(path):
    return io.open(path, encoding="utf-8", errors="replace").read()


# ── 1. page.h синхронен странице ──────────────────────────────────────────
def test_page_h():
    src = os.path.join(ROOT, "software", "web", "rotator_ws.html")
    dst = os.path.join(ROOT, "firmware", "esp32", "page.h")
    if not os.path.exists(dst):
        return fail("page.h существует", dst)
    html = read(src)
    page = read(dst)
    body = page.split('R"HTML(', 1)[-1].rsplit(')HTML"', 1)[0]
    if body == html:
        ok("page.h совпадает с software/web/rotator_ws.html")
    else:
        # различия допустимы только в переводе строк
        if body.replace("\r\n", "\n") == html.replace("\r\n", "\n"):
            ok("page.h совпадает (различаются только переводы строк)")
        else:
            fail("page.h совпадает с rotator_ws.html",
                 "пересоберите: python tools/gen_page.py")


# ── 2. синтаксис JS в страницах ───────────────────────────────────────────
def node_check(script_text, label):
    exe = None
    for cand in ("node", "node.exe"):
        try:
            subprocess.run([cand, "--version"], capture_output=True, check=True)
            exe = cand
            break
        except Exception:
            continue
    if exe is None:
        print("  skip  " + label + " (node не найден)")
        return
    fd, path = tempfile.mkstemp(suffix=".js")
    os.close(fd)
    with io.open(path, "w", encoding="utf-8") as f:
        f.write(script_text)
    try:
        r = subprocess.run([exe, "--check", path], capture_output=True, text=True)
        if r.returncode == 0:
            ok("js: " + label)
        else:
            fail("js: " + label, r.stderr.strip().splitlines()[-1] if r.stderr else "")
    finally:
        os.unlink(path)


def test_pages_js():
    for rel in ("software/web/rotator_ws.html", "software/web/rotator_map_control.html"):
        path = os.path.join(ROOT, rel)
        if not os.path.exists(path):
            fail("страница существует", rel)
            continue
        html = read(path)
        blocks = re.findall(r"<script>(.*?)</script>", html, re.S)
        if not blocks:
            fail("встроенный скрипт найден", rel)
            continue
        node_check("\n".join(blocks), rel)


# ── 3. синтаксис python ───────────────────────────────────────────────────
def test_python():
    for folder in ("tools", "tests"):
        d = os.path.join(ROOT, folder)
        for name in sorted(os.listdir(d)):
            if not name.endswith(".py"):
                continue
            path = os.path.join(d, name)
            try:
                compile(read(path), path, "exec")
                ok("py: " + folder + "/" + name)
            except SyntaxError as e:
                fail("py: " + folder + "/" + name, str(e))


# ── 4. прошивки: константы и защита ───────────────────────────────────────
def test_avr_firmware():
    path = os.path.join(ROOT, "firmware", "avr", "AKAS6_AVR_v1.3.ino")
    src = read(path)
    checks = [
        ("BOARD_63 определён", "#define BOARD_63"),
        ("распиновка 6.3: датчик азимута A4", "PIN_SENSOR_AZ  = A4"),
        ("распиновка 6.3: датчик элевации A5", "PIN_SENSOR_EL  = A5"),
        ("сторожевой таймер включён", "wdt_enable(WDTO_2S)"),
        ("сторож сбрасывается в цикле", "wdt_reset()"),
        ("контроль заклинивания", "STALL_CHECK_MS"),
        ("автостоп вращения", "ROTATE_MAX_MS"),
        ("отложенная запись EEPROM", "EEPROM_SAVE_DELAY_MS"),
        ("предел элевации", "EL_LIMIT_DEG10"),
        ("пауза на реверс", "REVERSE_PAUSE_MS"),
        ("короткий путь по азимуту", "AZ_SHORT_PATH"),
        ("перестановка кнопок AZ", "AZ_BTN_SWAP"),
        ("формат ответа C2", "C2_SPACE"),
        ("калибровка с джойстиком", "Mode::CALIBRATION"),
    ]
    for name, needle in checks:
        if needle in src:
            ok("avr: " + name)
        else:
            fail("avr: " + name, "не найдено: " + needle)
    if re.search(r"elDeg10\s*=\s*el45\s*\*\s*2", src):
        fail("avr: нет удвоения элевации", "найдено старое выражение el45 * 2")
    else:
        ok("avr: нет удвоения элевации")
    if "map((long)elFiltered, (long)elCalMin, (long)elCalMax, 0L, 450L)" in src:
        ok("avr: элевация 0…45°")
    else:
        fail("avr: элевация 0…45°", "не найдено map(..., 0L, 450L)")


def test_esp32_firmware():
    path = os.path.join(ROOT, "firmware", "esp32", "AKAS6_ESP_v1.1.ino")
    src = read(path)
    checks = [
        ("роль контроллера по умолчанию", "#define ROLE_CONTROLLER 1"),
        ("BLE включён", "#define USE_BLE 1"),
        ("предел элевации 45°", "#define EL_LIMIT_DEG10 450"),
        ("dead-man", "DEADMAN_MS"),
        ("контроль заклинивания", "STALL_CHECK_MS"),
        ("запись цели отложена", "PERSIST_DELAY_MS"),
        ("WebSocket на 81", "WS_PORT"),
        ("порт приложения 3000", "WS_PORT_APP"),
        ("веб-пульт вшит", "INDEX_HTML"),
        ("UART2 для роли моста", "UART2_RX"),
    ]
    for name, needle in checks:
        if needle in src:
            ok("esp32: " + name)
        else:
            fail("esp32: " + name, "не найдено: " + needle)
    if "AKAS-6 ESP v1.1" in src and "AP_SSID = \"AKAS-6\"" in src:
        ok("esp32: имя AKAS-6 в баннере и точке доступа")
    else:
        fail("esp32: имя AKAS-6", "нет баннера или SSID")

    ws = os.path.join(ROOT, "firmware", "esp32", "ws.h")
    if os.path.exists(ws) and "Sec-WebSocket-Accept" in read(ws):
        ok("esp32: собственный WebSocket-сервер на месте")
    else:
        fail("esp32: ws.h", "нет рукопожатия")


# ── 5. артефакты release ──────────────────────────────────────────────────
def test_release():
    rel = os.path.join(ROOT, "release")
    sums = os.path.join(rel, "SHA256SUMS.txt")
    if not os.path.exists(sums):
        return fail("release/SHA256SUMS.txt", "файл отсутствует")
    ok("release/SHA256SUMS.txt на месте")
    missing = 0
    for line in read(sums).splitlines():
        if not line.strip():
            continue
        digest, name = line.split(None, 1)
        path = os.path.join(rel, name.strip())
        if not os.path.exists(path):
            missing += 1
            print("  skip  " + name.strip() + " (нет в рабочей копии)")
            continue
        h = hashlib.sha256()
        with open(path, "rb") as f:
            for chunk in iter(lambda: f.read(1 << 20), b""):
                h.update(chunk)
        if h.hexdigest() == digest.lower():
            ok("sha256: " + name.strip())
        else:
            fail("sha256: " + name.strip(), "не совпадает")
    if missing and missing == len([l for l in read(sums).splitlines() if l.strip()]):
        fail("артефакты release", "ни одного файла нет")


# ── 6. документация и схемы ───────────────────────────────────────────────
def test_name():
    """Имя изделия присутствует в ключевых местах."""
    avr = read(os.path.join(ROOT, "firmware", "avr", "AKAS6_AVR_v1.3.ino"))
    if "АКАС-6 AVR" in avr:
        ok("avr: имя АКАС-6 AVR в шапке")
    else:
        fail("avr: имя АКАС-6 AVR", "нет в шапке файла")
    for rel, needle in (("README.md", "АКАС-6"),
                        ("docs/history_2018_2019.md", "6.3"),
                        ("software/web/rotator_ws.html", "AKAS-6")):
        text = read(os.path.join(ROOT, rel))
        if needle in text:
            ok("имя: " + rel)
        else:
            fail("имя: " + rel, "нет «" + needle + "»")



def test_license():
    """Некоммерческая лицензия и явное авторство."""
    lic = read(os.path.join(ROOT, "LICENSE"))
    notice = read(os.path.join(ROOT, "NOTICE"))
    for needle, where, label in (
        ("PolyForm Noncommercial License 1.0.0", lic, "лицензия PolyForm Noncommercial"),
        ("Noncommercial Purposes", lic, "раздел о некоммерческих целях"),
        ("Кошевой Александр Николаевич", notice, "автор идеи"),
        ("Скляров Александр Михайлович", notice, "автор разработки"),
        ("Required Notice", notice, "строка Required Notice"),
        ("Коммерческое использование", notice, "запрет коммерческого использования"),
    ):
        if needle in where:
            ok("license: " + label)
        else:
            fail("license: " + label, "не найдено")
    ap = os.path.join(ROOT, "AUTHORSHIP.md")
    if os.path.exists(ap):
        text = read(ap)
        if "Кошевой Александр Николаевич" in text and "Скляров Александр Михайлович" in text:
            ok("authorship: оба автора указаны")
        else:
            fail("authorship: имена", "нет одного из авторов")
    else:
        fail("authorship: AUTHORSHIP.md", "файл отсутствует")
    for rel in ("firmware/avr/AKAS6_AVR_v1.3.ino", "software/server/server.js",
                "software/web/rotator_ws.html"):
        if "PolyForm-Noncommercial-1.0.0" in read(os.path.join(ROOT, rel)):
            ok("SPDX в " + rel)
        else:
            fail("SPDX в " + rel, "нет заголовка")



def test_contact():
    """Почта для обратной связи присутствует в документах и на странице пульта."""
    mail = "alexsandr23.83@mail.ru"
    for rel in ("README.md", "AUTHORSHIP.md", "NOTICE", "docs/manuals/manual_AKAS-6_AVR_v1.3.docx"):
        path = os.path.join(ROOT, rel)
        if not os.path.exists(path):
            fail("contact: " + rel, "нет файла")
            continue
        if rel.endswith(".docx"):
            import zipfile
            with zipfile.ZipFile(path) as z:
                text = "".join(z.read(n).decode("utf-8", "replace") for n in z.namelist() if n.endswith(".xml"))
        else:
            text = read(path)
        if mail in text:
            ok("contact: " + rel)
        else:
            fail("contact: " + rel, "нет адреса")
    page = read(os.path.join(ROOT, "software", "web", "rotator_ws.html"))
    if mail in page:
        ok("contact: страница пульта")
    else:
        fail("contact: страница пульта", "нет адреса")


def test_docs():
    for rel, must in (
        ("docs/schematic/schematic_AKAS-6_AVR.html", "ATmega328P"),
        ("docs/schematic/schematic_AKAS-6_ESP.html", "ESP32"),
        ("docs/manuals/manual_AKAS-6_AVR_v1.3.docx", None),
        ("docs/manuals/manual_AKAS-6_ESP_v1.1.docx", None),
        ("docs/manuals/manual_AKAS-6_AVR_v1.3.pdf", None),
        ("docs/manuals/manual_AKAS-6_ESP_v1.1.pdf", None),
        ("docs/history_2018_2019.md", "Victory" if False else "FlProg"),
    ):
        path = os.path.join(ROOT, rel)
        if not os.path.exists(path) or os.path.getsize(path) == 0:
            fail("файл на месте: " + rel)
            continue
        if must:
            text = read(path)[:200000]
            if must not in text:
                fail("содержимое: " + rel, "нет «" + must + "»")
                continue
        ok("файл на месте: " + rel)


def main():
    print("Проверка проекта\n" + "=" * 60)
    for t in (test_page_h, test_pages_js, test_python,
              test_avr_firmware, test_esp32_firmware, test_name, test_license, test_contact, test_release, test_docs):
        print("\n[" + t.__name__ + "]")
        t()
    print("\n" + "=" * 60)
    print("пройдено: %d, провалено: %d" % (PASSED, len(FAILED)))
    for name, why in FAILED:
        print("  - " + name + ((" — " + why) if why else ""))
    return 1 if FAILED else 0


if __name__ == "__main__":
    sys.exit(main())
