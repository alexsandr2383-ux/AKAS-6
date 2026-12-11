# Документация

Дизайн: [ТЗ на логотип и ярлык](design/logo-brief.md).

Обратная связь: **alexsandr23.83@mail.ru**.

Проект некоммерческий: PolyForm Noncommercial 1.0.0, авторы — Кошевой А. Н. (UB6A)
и Скляров А. М. (UD6ANF); подробности — [../AUTHORSHIP.md](../AUTHORSHIP.md).

Незакрытые вопросы и чек-листы испытаний — [../TODO.md](../TODO.md) и GitHub Issues.

| Файл | Что внутри |
|---|---|
| [manuals/manual_AKAS-6_AVR_v1.3.docx](manuals/manual_AKAS-6_AVR_v1.3.docx) / [pdf](manuals/manual_AKAS-6_AVR_v1.3.pdf) | руководство пользователя варианта на Arduino: распиновка, режимы, калибровка, GS-232A, диагностика |
| [manuals/manual_AKAS-6_ESP_v1.1.docx](manuals/manual_AKAS-6_ESP_v1.1.docx) / [pdf](manuals/manual_AKAS-6_ESP_v1.1.pdf) | руководство варианта на ESP32: Wi-Fi, BLE, прошивка образом, калибровка командами |
| [schematic/schematic_AKAS-6_AVR.html](schematic/schematic_AKAS-6_AVR.html) | электрическая схема платы 6.3 (интерактивная, печать в PDF) |
| [schematic/schematic_AKAS-6_ESP.html](schematic/schematic_AKAS-6_ESP.html) | электрическая схема ESP32-варианта |
| [schematic/schematic_AKAS-6_AVR.png](schematic/schematic_AKAS-6_AVR.png), [schematic_AKAS-6_ESP.png](schematic/schematic_AKAS-6_ESP.png) | те же схемы картинками для вставки в документы |
| [history_2018_2019.md](history_2018_2019.md) | как проект развивался на FlProg: 20 версий, распиновки, найденные «костыли» |
| [tech_description.md](tech_description.md) | техописание из исходного проекта: распиновка, режимы, протокол, карта EEPROM |
| [audit/Audit_antenna_controller.pdf](audit/Audit_antenna_controller.pdf) | аудит кода и документации (ноябрь 2026): 16 расхождений инструкции, два дефекта прошивки |

## Чем руководства отличаются от старых инструкций

`archive/docs/manual_2019.txt` и `archive/docs/manual_2026_legacy.pdf` оставлены для истории.
Они описывают предыдущее поколение устройства и содержат ошибки (5-разрядный дисплей, кнопка
джойстика, «±0,5°», невозможная процедура калибровки). Актуальные документы — в этой папке.

## Пересборка документов

Руководства, схемы и `page.h` генерируются скриптами в `tools/` — правьте генератор, а не
собранный файл:

```bash
pip install -r tools/requirements.txt
python tools/gen_manual_avr.py      # docs/manuals/manual_AKAS-6_AVR_v1.3.docx
python tools/gen_manual_esp32.py    # docs/manuals/manual_AKAS-6_ESP_v1.1.docx
python tools/gen_schematic_AKAS-6_AVR.py   # docs/schematic/schematic_AKAS-6_AVR.html
python tools/gen_schematic_AKAS-6_ESP.py # docs/schematic/schematic_AKAS-6_ESP.html
python tools/gen_page.py            # firmware/esp32/page.h
```

PDF-версии руководств делаются из docx (Word, LibreOffice или `office_convert`).
PNG-версии схем — рендером `build/*_clean.html` в браузере (Chrome/Edge, `--screenshot`).
