# Общие команды проекта. Windows: make из Git Bash или choco install make.
PY ?= python

.PHONY: help test build-avr build-esp32 build docs page schematic clean

help:
	@echo "make test        — тесты согласованности (python tests/run_tests.py)"
	@echo "make build-avr   — прошивка AVR (PlatformIO, env nano)"
	@echo "make build-esp32 — прошивка ESP32 (PlatformIO, env esp32dev)"
	@echo "make page        — пересобрать firmware/esp32/page.h из страницы"
	@echo "make schematic   — пересобрать схемы (HTML)"
	@echo "make docs        — пересобрать руководства (docx)"
	@echo "make clean       — убрать артефакты сборки"

test:
	$(PY) tests/run_tests.py

build-avr:
	pio run -d firmware/avr -e nano

build-esp32:
	pio run -d firmware/esp32 -e esp32dev

build: build-avr build-esp32

page:
	$(PY) tools/gen_page.py

schematic:
	$(PY) tools/gen_schematic_avr.py
	$(PY) tools/gen_schematic_esp32.py

docs:
	$(PY) tools/gen_manual_avr.py
	$(PY) tools/gen_manual_esp32.py

clean:
	rm -rf build firmware/avr/.pio firmware/esp32/.pio
