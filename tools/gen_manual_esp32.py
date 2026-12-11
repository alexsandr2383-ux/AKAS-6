# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (c) 2026 Кошевой А. Н. (UB6A) — идея, конструкция; Скляров А. М. (UD6ANF) — разработка
# Коммерческое использование запрещено без письменного разрешения авторов.

# -*- coding: utf-8 -*-
"""Руководство пользователя АКАС-6 ESP (прошивка v1.1) -> DOCX."""
import os
from docx import Document
from docx.shared import Pt, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "manuals", "manual_AKAS-6_ESP_v1.1.docx")
IMG = os.path.join(ROOT, "docs", "schematic", "schematic_AKAS-6_ESP.png")

doc = Document()
sec = doc.sections[0]
sec.page_width, sec.page_height = Cm(21.0), Cm(29.7)
sec.left_margin = sec.right_margin = Cm(2.0)
sec.top_margin = Cm(1.8)
sec.bottom_margin = Cm(1.8)

st = doc.styles["Normal"]
st.font.name = "Calibri"
st.font.size = Pt(10.5)
st.element.rPr.rFonts.set(qn("w:eastAsia"), "Calibri")
st.paragraph_format.space_after = Pt(4)
st.paragraph_format.line_spacing = 1.12

for name, size, color in (("Heading 1", 16, "1F5F3B"), ("Heading 2", 12.5, "2A7A4C")):
    s = doc.styles[name]
    s.font.name = "Calibri"
    s.font.size = Pt(size)
    s.font.color.rgb = RGBColor.from_string(color)
    s.paragraph_format.space_before = Pt(14 if name == "Heading 1" else 10)
    s.paragraph_format.space_after = Pt(6)
    s.paragraph_format.keep_with_next = True


def p(text="", bold=False, italic=False, size=None, align=None, space_after=None):
    par = doc.add_paragraph()
    run = par.add_run(text)
    run.bold, run.italic = bold, italic
    if size:
        run.font.size = Pt(size)
    if align:
        par.alignment = align
    if space_after is not None:
        par.paragraph_format.space_after = Pt(space_after)
    return par


def bullet(text):
    par = doc.add_paragraph(text, style="List Bullet")
    par.paragraph_format.space_after = Pt(2)


_num = {"n": 0}


def numbered_reset():
    _num["n"] = 0


def numbered(text, n=None):
    if n is None:
        _num["n"] += 1
        n = _num["n"]
    else:
        _num["n"] = n
    par = doc.add_paragraph()
    par.paragraph_format.left_indent = Cm(0.75)
    par.paragraph_format.first_line_indent = Cm(-0.75)
    par.paragraph_format.space_after = Pt(2)
    par.add_run(f"{n}.  {text}")


def caption(text):
    par = doc.add_paragraph()
    run = par.add_run(text)
    run.italic = True
    run.font.size = Pt(9)
    run.font.color.rgb = RGBColor.from_string("5A6B7A")
    par.paragraph_format.space_before = Pt(2)
    par.paragraph_format.space_after = Pt(10)


def table(rows, widths=None, header=True, font=9.5):
    t = doc.add_table(rows=0, cols=len(rows[0]))
    t.style = "Table Grid"
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    for ri, row in enumerate(rows):
        cells = t.add_row().cells
        for ci, val in enumerate(row):
            cell = cells[ci]
            cell.text = ""
            par = cell.paragraphs[0]
            par.paragraph_format.space_after = Pt(1)
            run = par.add_run(str(val))
            run.font.size = Pt(font)
            if header and ri == 0:
                run.bold = True
                shd = OxmlElement("w:shd")
                shd.set(qn("w:fill"), "E9F5EE")
                cell._tc.get_or_add_tcPr().append(shd)
    if widths:
        t.autofit = False
        layout = OxmlElement("w:tblLayout")
        layout.set(qn("w:type"), "fixed")
        t._tbl.tblPr.append(layout)
        for ci, w in enumerate(widths):
            t.columns[ci].width = Cm(w)
            for cell in t.columns[ci].cells:
                cell.width = Cm(w)
    if len(rows) <= 11:
        for row in t.rows[:-1]:
            for cell in row.cells:
                for par in cell.paragraphs:
                    par.paragraph_format.keep_with_next = True
    if header:
        trPr = t.rows[0]._tr.get_or_add_trPr()
        th = OxmlElement("w:tblHeader")
        th.set(qn("w:val"), "true")
        trPr.append(th)
    doc.add_paragraph().paragraph_format.space_after = Pt(2)
    return t


def footer_pagenum():
    par = doc.sections[0].footer.paragraphs[0]
    par.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = par.add_run("АКАС-6 ESP · руководство · стр. ")
    run.font.size = Pt(8)
    run.font.color.rgb = RGBColor.from_string("7A8A99")
    fld = OxmlElement("w:fldSimple")
    fld.set(qn("w:instr"), "PAGE")
    par._p.append(fld)


# ── титул ─────────────────────────────────────────────────────────────────
p("КОНТРОЛЛЕР АНТЕННОГО РОТАТОРА", bold=True, size=12, align=WD_ALIGN_PARAGRAPH.CENTER, space_after=2)
p("Руководство пользователя", bold=True, size=26, align=WD_ALIGN_PARAGRAPH.CENTER, space_after=2)
p("АКАС-6 ESP · платформа ESP32 · азимут и элевация · GS-232A", size=12, align=WD_ALIGN_PARAGRAPH.CENTER, space_after=2)
p("АКАС-6 ESP · прошивка v1.1 · беспроводное управление: Wi-Fi и BLE", size=10,
  italic=True, align=WD_ALIGN_PARAGRAPH.CENTER, space_after=18)
table([
    ["Изделие", "АКАС-6 ESP — контроллер антенного ротатора на ESP32"],
    ["Платформа", "ESP32 DevKit (WROOM-32), 240 МГц, Wi-Fi 2,4 ГГц + Bluetooth"],
    ["Прошивка", "AKAS6_ESP_v1.1.ino (esp32-1.1), готовый образ firmware/AKAS-6_ESP_v1.1_full.bin"],
    ["Каналы управления", "Wi-Fi (веб-пульт, WebSocket), BLE Nordic UART, USB-порт"],
    ["Интерфейс с ПК", "USB 115200 либо сеть; протокол Yaesu GS-232A"],
    ["Совместимость", "PstRotator, hamlib (rotctld -m 601), веб-пульт, приложение Android"],
    ["Авторы", "А. Н. Кошевой (UB6A) — конструкция, пайка, испытания на железе; "
               "А. М. Скляров (UD6ANF) — программное обеспечение"],
    ["Лицензия", "PolyForm Noncommercial 1.0.0 — коммерческое использование "
                 "запрещено без письменного разрешения авторов"],
    ["Обратная связь", "alexsandr23.83@mail.ru"],
    ["Редакция документа", "декабрь 2026, для прошивки esp32-1.1"],
], widths=[4.3, 12.2], header=False, font=10)
doc.add_page_break()

# ── 1 ─────────────────────────────────────────────────────────────────────
doc.add_heading("1. Назначение и роли", level=1)
p("ESP32-версия — это тот же контроллер ротатора, но без Arduino: плата сама управляет реле "
  "и читает потенциометры, а управление идёт по Wi-Fi, Bluetooth или USB. Устройство "
  "собирается либо на Arduino (см. отдельное руководство), либо на ESP32 — прошивки "
  "независимы.")
p("Одна прошивка содержит две роли, выбор — строка ROLE_CONTROLLER в начале скетча:")
table([
    ["Значение", "Роль", "Что делает", "Нужен ли Arduino"],
    ["1 (по умолчанию)", "контроллер",
     "сам управляет четырьмя реле и читает датчики; Wi-Fi, BLE и USB работают одновременно", "нет"],
    ["0", "мост",
     "принимает команды по сети/BLE/USB и передаёт их Arduino по UART2, ответы возвращает клиентам",
     "да"],
], widths=[2.8, 3.0, 8.6, 2.1])
caption("Таблица 1 — Роли прошивки")
p("Веб-пульт вшит в прошивку: специальный сервер на компьютере не нужен. Это главное отличие "
  "от варианта на Arduino, где для управления с телефона требуется ПК с Node-сервером.")

# ── 2 ─────────────────────────────────────────────────────────────────────
doc.add_heading("2. Состав и характеристики", level=1)
table([
    ["Модуль", "Назначение"],
    ["ESP32 DevKit (WROOM-32)", "контроллер: реле, датчики, Wi-Fi/BLE, USB"],
    ["Модуль реле 4 канала (оптопары, активный LOW)", "коммутация приводов азимута и элевации"],
    ["DC-DC 12→5 В", "питание катушек реле (не от ESP32)"],
    ["Блок питания 12 В", "питание приводов"],
    ["Два потенциометра (линейные, 470 Ом…2,2 кОм)", "датчики азимута и элевации"],
    ["Кабель USB", "питание логики, прошивка, резервный канал управления"],
], widths=[7.0, 9.5])
caption("Таблица 2 — Состав")

table([
    ["Параметр", "Значение"],
    ["Микроконтроллер", "ESP32 (WROOM-32), 240 МГц, 520 КБ ОЗУ"],
    ["Логические уровни", "3,3 В (не 5 В!)"],
    ["АЦП", "12 бит, 0…4095; при ослаблении 11 дБ вход 0…3,1 В"],
    ["Wi-Fi", "точка доступа «Rotator», пароль rotator123, адрес 192.168.4.1"],
    ["WebSocket", "порт 81 (веб-пульт) и порт 3000 (приложение)"],
    ["BLE", "Nordic UART Service, имя устройства «Rotator»"],
    ["USB", "115200 бод, команды GS-232A текстом"],
    ["Азимут", "0…359°, шаг 1°"],
    ["Элевация", "0…45° (предел цели задаётся EL_LIMIT_DEG10)"],
    ["Гистерезис", "0,5…3,0°, по умолчанию 1,0°"],
    ["Прошивка занимает", "≈1,6 МБ приложения, схема разделов huge_app (4 МБ flash)"],
], widths=[4.6, 11.9])
caption("Таблица 3 — Технические характеристики")

# ── 3 ─────────────────────────────────────────────────────────────────────
doc.add_heading("3. Распиновка", level=1)
table([
    ["Вывод ESP32", "Назначение", "Примечание"],
    ["GPIO25", "реле AZ CW", "активный низкий уровень"],
    ["GPIO26", "реле AZ CCW", "активный низкий уровень"],
    ["GPIO27", "реле EL вверх", "активный низкий уровень"],
    ["GPIO14", "реле EL вниз", "активный низкий уровень"],
    ["GPIO34", "потенциометр азимута", "только вход, подтяжки нет"],
    ["GPIO35", "потенциометр элевации", "только вход, подтяжки нет"],
    ["3V3", "питание потенциометров", "не 5 В — иначе срежется верх шкалы"],
    ["GND", "общая земля", "обязательна с DC-DC и блоком 12 В"],
    ["GPIO16 / GPIO17", "UART2 (роль моста)", "RX/TX к Arduino, 9600 бод, через делитель"],
], widths=[3.4, 5.6, 7.5])
caption("Таблица 4 — Распиновка")
doc.add_picture(IMG, width=Cm(17.0))
doc.paragraphs[-1].alignment = WD_ALIGN_PARAGRAPH.CENTER
doc.paragraphs[-1].paragraph_format.keep_with_next = True
caption("Рисунок 1 — Схема подключения (docs/schematic/schematic_AKAS-6_ESP.html)")

# ── 4 ─────────────────────────────────────────────────────────────────────
doc.add_heading("4. Монтаж: что важно не перепутать", level=1)
bullet("Потенциометры питаются от 3,3 В. При 5 В верх шкалы (≈1,9…3,1 В на входе) уходит за "
       "предел и угол «залипает» на максимуме.")
bullet("GPIO34 и GPIO35 — входы без внутренних подтяжек: обрыв провода датчика неотличим от "
       "крайнего положения, поэтому после монтажа проверьте оба края шкалы.")
bullet("Катушки реле питаются от DC-DC 12→5 В, а не от ESP32: четыре катушки по ~70 мА "
       "перегружают стабилизатор платы.")
bullet("Выходы ESP32 — 3,3 В. Модуль реле должен быть с оптопарой; если конкретный экземпляр "
       "не срабатывает, поставьте преобразователь уровней на четыре линии.")
bullet("Общая земля ESP32, DC-DC и блока 12 В обязательна — иначе реле «дребезжат» от помех.")
bullet("Роль моста: линия TX Arduino → GPIO16 идёт через делитель 1 кОм / 2 кОм (Arduino "
       "выдаёт 5 В, ESP32 терпит 3,3 В).")
bullet("На обмотки двигателей желательны RC-снабберы или варисторы: дуга на контактах реле "
       "сокращает ресурс и создаёт помехи приёму.")

# ── 5 ─────────────────────────────────────────────────────────────────────
doc.add_heading("5. Прошивка", level=1)
p("Готовый образ: release/AKAS-6_ESP_v1.1_full.bin (≈1,68 МБ). Прошивается на адрес 0x0:")
p("esptool.py --chip esp32 -p COM4 -b 460800 write_flash 0x0 AKAS-6_ESP_v1.1_full.bin", size=9.5)
p("Поштучно, если нужно: bootloader.bin → 0x1000, partitions.bin → 0x8000, firmware.bin → 0x10000.")
p("Сборка из исходника:", bold=True)
bullet("Arduino IDE: открыть AKAS6_ESP_v1.1.ino, плата *ESP32 Dev Module*, Partition Scheme — "
       "Huge APP (3MB No OTA/1MB SPIFFS), скорость 115200.")
bullet("PlatformIO: pio run -e esp32dev -t upload (из папки firmware/esp32).")
p("Внешние библиотеки не нужны: используются только входящие в ядро ESP32.")

# ── 6 ─────────────────────────────────────────────────────────────────────
doc.add_heading("6. Первое включение", level=1)
p("Внимание! Первое включение — с механически отключёнными приводами: сразу после старта "
  "контроллер начнёт вести антенну к сохранённой цели.", bold=True)
numbered_reset()
numbered("Подключите ESP32 по USB к компьютеру, откройте монитор порта на 115200.")
numbered("В логе должны появиться строки: «=== Rotator ESP32 ===», версия прошивки, "
         "«[WiFi] AP: Rotator  http://192.168.4.1», «[WS] WebSocket на порту 81», "
         "«[BLE] Nordic UART запущен», «[OK] готов».")
numbered("Отправьте в монитор V — придёт «FW esp32-1.1». Затем C2 — придёт «AZ=… EL=…».")
numbered("Подключите телефон или ноутбук к сети «Rotator» (пароль rotator123) и откройте "
         "http://192.168.4.1 — должен открыться веб-пульт.")
numbered("Выполните калибровку (раздел 8), и только потом подключайте приводы.")

# ── 7 ─────────────────────────────────────────────────────────────────────
doc.add_heading("7. Управление по сети и Bluetooth", level=1)
table([
    ["Канал", "Как подключиться", "Что работает"],
    ["Wi-Fi, веб-пульт", "сеть «Rotator» (rotator123), адрес http://192.168.4.1",
     "углы, задание цели, кнопки направления, стоп, журнал команд"],
    ["WebSocket 81", "их страницы пульта: ws://192.168.4.1:81/ws",
     "то же, что веб-пульт (протокол как у Node-сервера)"],
    ["WebSocket 3000", "приложение Android: ws://192.168.4.1:3000/ws",
     "порт по умолчанию в приложении — менять настройки не нужно"],
    ["BLE", "приложение, поиск устройства «Rotator»",
     "Nordic UART: строки GS-232A как в COM-порту"],
    ["USB", "COM-порт, 115200", "любая программа: PstRotator, hamlib, монитор порта"],
], widths=[3.4, 6.4, 6.7])
caption("Таблица 5 — Каналы управления")
p("Все каналы работают одновременно и равноправны: команда с телефона, с ПК и по BLE "
  "попадает в один и тот же обработчик.")
p("Приложение Android: release/RotatorNero.apk. Для Wi-Fi-режима достаточно указать адрес "
  "192.168.4.1 и порт 3000. BLE-режим в текущей сборке APK не работает — в манифесте нет "
  "прав Bluetooth, требуется пересборка приложения.")

# ── 8 ─────────────────────────────────────────────────────────────────────
doc.add_heading("8. Калибровка", level=1)
p("Крайние точки датчиков записываются командами. Их можно отправить из монитора порта, из "
  "веб-пульта, через строку браузера (http://192.168.4.1/cmd?c=X1) или по BLE.")
table([
    ["Команда", "Действие"],
    ["X1", "текущее положение = минимум азимута (0°)"],
    ["X2", "текущее положение = максимум азимута (359°)"],
    ["X3", "минимум элевации (0°)"],
    ["X4", "максимум элевации (45°)"],
    ["X5", "сброс калибровки к 0…4095"],
], widths=[3.0, 13.5])
caption("Таблица 6 — Команды калибровки")
p("Порядок:", bold=True)
numbered_reset()
numbered("Отключите приводы. Включите питание, дождитесь «[OK] готов».")
numbered("Вручную (или джойстиком привода, если он есть в системе) выставьте азимут 0°. "
         "Отправьте X1 — придёт «OK CAL 1» с текущими значениями диапазонов.")
numbered("Выставьте 359°, отправьте X2.")
numbered("Выставьте элевацию 0°, отправьте X3.")
numbered("Выставьте элевацию 45°, отправьте X4.")
numbered("Проверьте: C2 должен показывать углы, совпадающие с реальным положением.")
p("Значения хранятся в энергонезависимой памяти (Preferences) и переживают перезагрузку. "
  "Команда X5 сбрасывает калибровку — после неё приводы работать не будут, пока точки не "
  "записаны заново.")

# ── 9 ─────────────────────────────────────────────────────────────────────
doc.add_heading("9. Команды GS-232A", level=1)
p("Один и тот же набор на всех каналах: USB, Wi-Fi (WebSocket, тип raw) и BLE.")
table([
    ["Команда", "Ответ / действие"],
    ["C", "+0xxx — текущий азимут"],
    ["C2", "AZ=xxx EL=yyy"],
    ["Mxxx", "цель по азимуту (000…359)"],
    ["Wxxx yyy", "цель по азимуту и элевации"],
    ["S / SA / SE", "стоп обеих осей / азимута / элевации"],
    ["R / L / U / D", "вращение до S, M или W (без повторов останавливается через 3 с)"],
    ["V", "версия прошивки"],
    ["неизвестное", "?>"],
], widths=[3.2, 13.3])
caption("Таблица 7 — Команды протокола")
p("Пример: W090 045 — азимут 90°, элевация 45°. Формат W без пробела (W180045) тоже "
  "принимается.")

# ── 10 ────────────────────────────────────────────────────────────────────
doc.add_heading("10. Защита и ограничения", level=1)
bullet("Dead-man 3 с: команды R/L/U/D действуют, пока приходят; без новой команды привод "
       "останавливается через 3 секунды.")
bullet("Обрыв связи — стоп: закрытие вкладки, потеря Wi-Fi или отключение BLE немедленно "
       "снимают реле.")
bullet("Контроль заклинивания: реле включено, а угол не меняется 4 с — вращение снимается, "
       "в лог пишется «[SAFE] … не движется → стоп».")
bullet("Пауза на реверс: переключение не чаще 400 мс, сначала оба реле выключаются.")
bullet("Ограничение шкалы азимута: у краёв 0°/359° движение наружу запрещено (AZ_LIMIT_STOP).")
bullet("Предел цели по элевации — 45° (EL_LIMIT_DEG10 = 450). Для ротатора с ходом 90° "
       "поставить 900.")
bullet("Концевиков нет: программная защита срабатывает после удара в упор.")

# ── 11 ────────────────────────────────────────────────────────────────────
doc.add_heading("11. Энергонезависимая память", level=1)
table([
    ["Что", "Когда пишется"],
    ["Цель при командах M и W", "через 30 с стабильной цели (защита флеша при трекинге)"],
    ["Цель при стопе (S, SA, SE)", "через 30 с после последней команды"],
    ["Точки калибровки (X1…X5)", "сразу"],
    ["Гистерезис — задаётся в прошивке", "константой HYST_DEFAULT"],
], widths=[7.5, 9.0])
caption("Таблица 8 — Запись в память")
p("Задержка 30 с сделана специально: при автотрекинге команды W идут каждые 1–2 секунды, и "
  "мгновенная запись выжгла бы флеш за двое-трое суток непрерывной работы.")

# ── 12 ────────────────────────────────────────────────────────────────────
doc.add_heading("12. Диагностика по журналу", level=1)
table([
    ["Строка в мониторе порта", "Что означает", "Что делать"],
    ["[WiFi] AP: Rotator", "точка доступа поднята", "проверить подключение телефона"],
    ["[WS] клиент N подключился", "открыт веб-пульт или приложение", "—"],
    ["[WS] клиент N отключился", "связь потеряна, приводы остановлены", "переподключиться"],
    ["[BLE] клиент подключён", "работает Bluetooth-канал", "—"],
    ["[SAFE] нет команд 3 с → стоп", "сработал dead-man", "команда повторилась слишком поздно"],
    ["[SAFE] азимут не движется → стоп", "упор, обрыв датчика, отказ реле", "осмотреть механику"],
    ["?>", "команда не разобрана", "проверить формат: M### / W### ###"],
    ["нет реакции на C2", "нет питания датчиков или прошивка не запущена", "проверить 3V3 и лог старта"],
], widths=[5.2, 5.8, 5.5])
caption("Таблица 9 — Диагностика")

# ── 13 ────────────────────────────────────────────────────────────────────
doc.add_heading("13. Отличия от варианта на Arduino", level=1)
table([
    ["Свойство", "Arduino (v1.3)", "ESP32 (esp32-1.1)"],
    ["Встроенные кнопки, джойстик, дисплей", "есть", "нет — управление только с телефона, ПК или USB"],
    ["Сеть", "нет, нужен ПК с Node-сервером", "Wi-Fi точка доступа и BLE встроены"],
    ["Веб-пульт", "внешний файл или сервер", "вшит в прошивку, отдаётся с платы"],
    ["Калибровка", "кнопками в режиме CALIBRATION", "командами X1…X4 (нужен телефон или ПК)"],
    ["Датчики", "5 В, A4/A5", "3,3 В, GPIO34/35"],
    ["Память настроек", "EEPROM 15 байт", "Preferences (NVS)"],
    ["Питание катушек реле", "отдельные 5 В", "от DC-DC 12→5 В"],
], widths=[5.4, 5.6, 5.5])
caption("Таблица 10 — Различия платформ")

# ── 14 ────────────────────────────────────────────────────────────────────
doc.add_heading("14. Меры безопасности", level=1)
bullet("Первое включение — с отключёнными приводами, до калибровки.")
bullet("Держите руку на выключателе питания при первых проверках направления вращения.")
bullet("Не оставляйте антенну в движении без присмотра при настройке.")
bullet("Заземление, грозозащита, отключение привода при обслуживании — общие правила "
       "антенного хозяйства.")
bullet("Питание катушек реле — отдельное, общая земля обязательна; на обмотки двигателей "
       "желательны снабберы.")

# ── приложение ────────────────────────────────────────────────────────────
doc.add_heading("Приложение. Параметры прошивки", level=1)
table([
    ["Константа", "Значение", "Назначение"],
    ["ROLE_CONTROLLER", "1", "1 — ESP32 сам управляет реле; 0 — мост к Arduino"],
    ["USE_BLE", "1", "включить Bluetooth (Nordic UART)"],
    ["AZ_SHORT_PATH", "1", "короткий путь по азимуту через север"],
    ["AZ_LIMIT_STOP", "1", "запрет движения наружу у 0°/359°"],
    ["EL_LIMIT_DEG10", "450", "предел цели по элевации (45,0°)"],
    ["AP_SSID / AP_PASS", "Rotator / rotator123", "точка доступа Wi-Fi"],
    ["HTTP_PORT / WS_PORT", "80 / 81", "веб-пульт и его WebSocket"],
    ["WS_PORT_APP", "3000", "порт для приложения Android"],
    ["RELAY_MIN_GAP", "400 мс", "минимальный интервал переключения реле"],
    ["DEADMAN_MS", "3000 мс", "стоп без новых команд"],
    ["PERSIST_DELAY_MS", "30000 мс", "задержка записи цели"],
    ["STALL_CHECK_MS", "4000 мс", "контроль заклинивания"],
    ["HYST_DEFAULT", "10", "гистерезис по умолчанию (1,0°)"],
], widths=[4.7, 3.4, 8.4])
caption("Таблица 11 — Настраиваемые параметры")
p("Что ещё не проверено: прошивка собрана и вычитана, но на реальной плате не запускалась. "
  "Первое включение проводите с отключёнными приводами и смотрите журнал старта — он "
  "показывает, поднялись ли Wi-Fi, WebSocket и BLE.")

footer_pagenum()
doc.save(OUT)
print("saved", OUT)

d = Document(OUT)
heads = [par.text for par in d.paragraphs if par.style.name.startswith("Heading")]
print("заголовков:", len(heads), "| таблиц:", len(d.tables), "| картинок:", len(d.inline_shapes))
