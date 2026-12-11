# АКАС-6 — контроллер антенного ротатора AZ/EL (GS-232A)

Контроллер поворотного устройства для КВ/УКВ антенн: две оси (азимут 0…359°, элевация), ручное
управление с панели, задание цели с автоматическим доведением и управление от компьютера или
телефона по протоколу **Yaesu GS-232A**. Две платформы: **АКАС-6 AVR** (Arduino Nano/Uno) и
**АКАС-6 ESP** (ESP32).

> **АКАС-6** — А. Н. Кошевой (UB6A) и А. М. Скляров (UD6ANF); «6» — номер радиолюбительского
> района, в котором работают оба автора.

[![CI](https://github.com/alexsandr2383-ux/AKAS-6/actions/workflows/ci.yml/badge.svg)](https://github.com/alexsandr2383-ux/AKAS-6/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/alexsandr2383-ux/AKAS-6?label=release)](https://github.com/alexsandr2383-ux/AKAS-6/releases)
![License](https://img.shields.io/badge/license-PolyForm%20Noncommercial%201.0.0-orange.svg)
![Platforms](https://img.shields.io/badge/platforms-Arduino%20%7C%20ESP32-green.svg)
![Protocol](https://img.shields.io/badge/protocol-GS--232A-informational)

**Авторство:** идея и конструкция — **Кошевой Александр Николаевич (UB6A)**; разработка программного обеспечения — **Скляров Александр Михайлович (UD6ANF)**.

**Коммерческое использование запрещено** без письменного разрешения авторов — лицензия [PolyForm Noncommercial 1.0.0](LICENSE), условия в [AUTHORSHIP.md](AUTHORSHIP.md).

> **English:** Antenna rotator controller for azimuth/elevation. Two hardware variants
> (Arduino Nano/Uno and ESP32), Yaesu GS-232A protocol, web UI and Android app.
> **Status: working prototype — bench-verified only partially, not field-tested.**
> **Authorship:** idea and hardware — Alexander N. Koshevoy (UB6A); software — Alexander M. Sklyarov (UD6ANF). **Commercial use is prohibited** without written permission.
> Готовые прошивки и APK: [Releases](https://github.com/alexsandr2383-ux/AKAS-6/releases).

---

## Статус: что проверено, а что нет

Проект вырос из устройства на FlProg (2018–2019, версия 6.3). Эта версия **отлажена и работала
на реальных устройствах** — её поведение (распиновка, калибровка, гистерезис, логика реле)
является эталоном для этого кода. Сгенерированный FlProg код полон артефактов и почти
не сопровождаем, но это претензия к читаемости, а не к работоспособности: новая прошивка —
реинжиниринг с сохранением поведения, а не «исправление сломанного».

Честно о готовности:

| Часть | Проверено | Не проверено |
|---|---|---|
| АКАС-6 AVR (v1.3) | компиляция, сверка распиновки с рабочим проектом 6.3 | на железе не запускалась |
| АКАС-6 ESP (v1.1) | компиляция (esp32dev, esp32-s3), обе роли | на железе не запускалась ни разу |
| Веб-интерфейс и Node-сервер | запуск, HTTP, WebSocket, рендер страниц | работа с реальным прибором |
| Приложение Android | APK собран, протокол совпадает | BLE-режим не работает (нет прав в манифесте) |

**Перед первым включением:** приводы механически отключены, калибровка выполнена, рука на
выключателе питания. Подробнее — в руководствах.

## Состояние проекта на сегодня

| | |
|---|---|
| Прошивки | АКАС-6 AVR `v1.3` · АКАС-6 ESP `v1.1` |
| Релиз | [`v1.0.0`](https://github.com/alexsandr2383-ux/AKAS-6/releases/tag/v1.0.0) — hex, полный образ ESP32, APK |
| Проверки | 50 тестов согласованности (`make test`), CI собирает обе прошивки на чистом раннере |
| Железо | **не проверялось**: следующий шаг — стенд (issues [#1](https://github.com/alexsandr2383-ux/AKAS-6/issues/1), [#2](https://github.com/alexsandr2383-ux/AKAS-6/issues/2)) |
| Напоминания | [TODO.md](TODO.md) в репозитории и [issues #1…#12](https://github.com/alexsandr2383-ux/AKAS-6/issues) с метками P0/P1/P2 |
| Не в git | сборки `firmware/*/.pio/`, временные файлы `build/`, APK в `release/` (всё в `.gitignore`) |

### Порядок работ после стендовой проверки

1. Открыть чек-лист в issue [#1](https://github.com/alexsandr2383-ux/AKAS-6/issues/1)
   (AVR) или [#2](https://github.com/alexsandr2383-ux/AKAS-6/issues/2) (ESP32)
   и отмечать пункты по мере проверки.
2. Найденные отклонения — в issue [#3](https://github.com/alexsandr2383-ux/AKAS-6/issues/3)
   (концевики), [#4](https://github.com/alexsandr2383-ux/AKAS-6/issues/4) (точность),
   [#5](https://github.com/alexsandr2383-ux/AKAS-6/issues/5) (питание и помехи).
3. Правки в прошивке → `make build` (обе платформы) → `make test` → обновить `release/`
   и `release/SHA256SUMS.txt` → новый тег и релиз:

   ```bash
   git tag -a v1.1.0 -m "..." && git push origin v1.1.0
   gh release create v1.1.0 release/AKAS-6_ESP_v1.1_full.bin release/AKAS-6_AVR_v1.3.hex \
      release/RotatorNero.apk --notes-file CHANGELOG.md
   ```

4. Документацию править только в генераторах `tools/` и пересобирать docx/pdf —
   собранные файлы перезаписываются.

## Возможности

- ручное подруливание кнопками и джойстиком в обеих осях (вариант AVR);
- автоматическое доведение до цели с зоной гистерезиса 0,5…3,0°;
- независимая калибровка осей по крайним точкам датчиков;
- энергонезависимое хранение цели, калибровки, яркости и гистерезиса;
- протокол GS-232A: `C`, `C2`, `M`, `W`, `S`, `SA`, `SE`, `R`, `L`, `U`, `D`;
- веб-пульт (Web Serial для провода, WebSocket для сети), мобильное приложение;
- защита: сторожевой таймер, контроль заклинивания, автостоп вращения, пауза на реверс;
- две независимые платформы: Arduino (проверенное железо) и ESP32 (Wi-Fi + BLE).

## Структура репозитория

```
firmware/
  avr/            AKAS6_AVR_v1.3.ino + библиотека дисплея + platformio.ini
  esp32/          AKAS6_ESP_v1.1.ino, ws.h (WebSocket), page.h (вшитый веб-пульт)
software/
  server/         Node.js-мост: HTTP + WebSocket + COM-порт
  web/            rotator_map_control.html (Web Serial), rotator_ws.html (WebSocket), index.html
android/          приложение React Native (исходники)
docs/
  manuals/        руководства пользователя (docx + pdf)
  schematic/      электрические схемы (HTML + PNG)
  audit/          аудит кода и документации
  history_2018_2019.md   как проект развивался на FlProg
  tech_description.md     техописание (распиновка, режимы, EEPROM)
tools/            генераторы: page.h, схемы, руководства, тесты
tests/            проверки согласованности и синтаксиса
release/          собранные прошивки и SHA256SUMS (APK — в GitHub Releases)
archive/          предыдущие версии прошивок (v1.0…v1.2) и старые документы
```

## Аппаратные варианты

### АКАС-6 AVR — Arduino Nano / Uno (плата 6.3)

| Пин | Назначение | Пин | Назначение |
|---|---|---|---|
| D2 | TM1637 DIO | D9 | реле EL вниз |
| D3 | TM1637 CLK | D10 | реле EL вверх |
| D4 | кнопка SET | D11 | реле AZ CCW |
| D5 | кнопка EL− | D12 | реле AZ CW |
| D6 | кнопка EL+ | D13 | светодиод UART |
| D7 | кнопка AZ− | A0/A1 | джойстик X/Y |
| D8 | кнопка AZ+ | A2 | кнопка DIM |
| A4 | потенциометр азимута | A5 | потенциометр элевации |

Схема: [docs/schematic/schematic_AKAS-6_AVR.html](docs/schematic/schematic_AKAS-6_AVR.html) · руководство:
[docs/manuals/manual_AKAS-6_AVR_v1.3.pdf](docs/manuals/manual_AKAS-6_AVR_v1.3.pdf)

### АКАС-6 ESP — вместо Arduino, без панели

| Вывод | Назначение | Вывод | Назначение |
|---|---|---|---|
| GPIO25 | реле AZ CW | GPIO34 | потенциометр азимута |
| GPIO26 | реле AZ CCW | GPIO35 | потенциометр элевации |
| GPIO27 | реле EL вверх | 3V3 | питание датчиков |
| GPIO14 | реле EL вниз | GND | общая земля |
| GPIO16/17 | UART2 к Arduino (роль моста) | USB | 115200, питание |

Схема: [docs/schematic/schematic_AKAS-6_ESP.html](docs/schematic/schematic_AKAS-6_ESP.html) · руководство:
[docs/manuals/manual_AKAS-6_ESP_v1.1.pdf](docs/manuals/manual_AKAS-6_ESP_v1.1.pdf)

## Быстрый старт

**AVR (готовый hex):**

```bash
avrdude -c arduino -p m328p -P COM3 -b 57600 -U flash:w:release/AKAS-6_AVR_v1.3.hex:i
```

После прошивки обязательна калибровка (карта EEPROM отличается от версии 6.3).

**ESP32 (готовый образ):**

```bash
esptool.py --chip esp32 -p COM4 -b 460800 write_flash 0x0 release/AKAS-6_ESP_v1.1_full.bin
```

Дальше: подключиться к сети `Rotator` (пароль `rotator123`), открыть `http://192.168.4.1`,
откалибровать командами `X1`…`X4`.

**Веб через ПК:**

```bash
cd software/server
npm install
node server.js COM3 9600 3000
# http://localhost:3000
```

**Проводом без сервера:** открыть `software/web/rotator_map_control.html` в Chrome/Edge,
нажать «Подключить» и выбрать COM-порт.

## Протокол GS-232A

| Команда | Ответ / действие |
|---|---|
| `C` | `+0xxx` — текущий азимут |
| `C2` | `AZ=xxx EL=yyy` |
| `Mxxx` | цель по азимуту |
| `Wxxx yyy` | цель по азимуту и элевации |
| `S`, `SA`, `SE` | стоп обеих осей / азимута / элевации |
| `R`, `L`, `U`, `D` | вращение до стопа или новой цели |
| неизвестное | `?>` |

Совместимо с PstRotator и hamlib (`rotctld -m 601 -r COM3 -s 9600`).

## Сборка из исходников

```bash
pip install -r tools/requirements.txt      # python-docx для руководств
pio run -d firmware/avr   -e nano          # прошивка AVR
pio run -d firmware/esp32 -e esp32dev      # прошивка ESP32
python tools/gen_page.py                   # пересобрать page.h из web/rotator_ws.html
```

Arduino IDE: открыть `firmware/avr/AKAS6_AVR_v1.3.ino` (плата Arduino Nano, ATmega328P) или
`firmware/esp32/AKAS6_ESP_v1.1.ino` (ESP32 Dev Module, Partition Scheme — Huge APP).

## Тесты и CI

```bash
python tests/run_tests.py
```

Проверяется: `page.h` соответствует странице, синтаксис JS-страниц, компилируемость скриптов,
наличие ключевых констант в прошивках. GitHub Actions собирает обе прошивки и гоняет эти тесты
([.github/workflows/ci.yml](.github/workflows/ci.yml)).

## Известные ограничения

- **Концевиков нет** — защита от упора программная, срабатывает после удара в упор.
- Точность наведения ±2…5°: 10-битный АЦП (0,35°/отсчёт), потенциометры класса A, реле без
  торможения. Заявленные когда-то «±0,5°» недостижимы.
- Веб-сервер и WebSocket **без авторизации** — не выставляйте в интернет.
- Приложение: BLE-режим не работает (в манифесте нет прав Bluetooth), карта требует ключа
  Google Maps.
- ESP32-прошивка содержит собственный WebSocket-сервер (RFC 6455) и ни разу не запускалась
  на железе.
- Готовый APK лежит в GitHub Releases, в репозитории только исходники.

## Дорожная карта и напоминания

Полный список незакрытых задач с чек-листами — [TODO.md](TODO.md) и
[GitHub Issues](https://github.com/alexsandr2383-ux/AKAS-6/issues) (то же самое,
с метками P0/P1/P2 и обсуждением).

1. Стендовые испытания AVR v1.3 и ESP32 (калибровка, направления, `StALL`, сторож).
2. Авторизация веб/WS, привязка к localhost по умолчанию.
3. Концевые выключатели: схема + прошивка.
4. Пересборка APK: права Bluetooth, release-подпись, ключ карт.
5. Полевые испытания: сутки трекинга, температура, влага, помехи приёму.
6. Тесты протокола и парсера с записью реальных сессий.

## Приложение

<img src="docs/app/icon.png" width="96" align="right" alt="АКАС-6">

APK: [`AKAS-6.apk`](https://github.com/alexsandr2383-ux/AKAS-6/releases/download/v1.3.1/AKAS-6.apk) (≈50 МБ, Android 7.0+).

- метка в лончере — **АКАС-6**, иконка — компас с антенной Яги;
- Wi-Fi-режим: `192.168.4.1:3000` (ESP32) или адрес Node-сервера;
- BLE пока не работает: нет прав Bluetooth (issue #9);
- подпись debug, имя пакета `com.rotatornerotemp`.

| Главная | Настройки |
|---|---|
| ![](docs/app/screen-main.png) | ![](docs/app/screen-settings.png) |

## Связь

- Почта для вопросов, замечаний и запросов коммерческой лицензии: **alexsandr23.83@mail.ru**
- Ошибки и предложения: [Issues](https://github.com/alexsandr2383-ux/AKAS-6/issues)
- Автор идеи и конструкции — Кошевой А. Н. (UB6A), автор разработки — Скляров А. М. (UD6ANF)

## Авторы и лицензия

Проект совместный, и роли разделены:

| | |
|---|---|
| **Автор идеи — Кошевой Александр Николаевич (UB6A)** | схемотехника, разводка и пайка плат, сборка устройств, полтора года отладки на реальном железе |
| **Автор разработки — Скляров Александр Михайлович (UD6ANF)** | программное обеспечение: прошивки AVR и ESP32, веб-интерфейс, сервер, приложение Android — код написан с нуля |

Историческая часть: устройство выросло из проекта на FlProg (2018–2019, версия 6.3),
который отлажен и работал на реальных устройствах; его поведение — эталон для текущего кода
(см. [docs/history_2018_2019.md](docs/history_2018_2019.md)).

Проект распространяется по лицензии **PolyForm Noncommercial 1.0.0** — см. [LICENSE](LICENSE),
[NOTICE](NOTICE) и [AUTHORSHIP.md](AUTHORSHIP.md).

- **Разрешено:** личное и любительское использование, обучение, исследования, некоммерческие
  организации и учебные заведения, доработка с сохранением имён авторов.
- **Запрещено без письменного разрешения:** любое коммерческое использование — продажа
  устройств, плат, прошивок и документации, изготовление на заказ, коммерческая поддержка,
  использование в коммерческих продуктах и сервисах.

Обязательные меры безопасности — [DISCLAIMER.md](DISCLAIMER.md). Библиотека дисплея
[TM1637TinyDisplay](https://github.com/jasonacox/TM1637TinyDisplay) (Jason Cox, MIT) лежит
в `firmware/avr/lib`.

**Внимание:** работа с поворотным устройством травмоопасна. Всегда проверяйте направление
вращения при первом пуске с отключёнными приводами и держите под рукой выключатель питания.
