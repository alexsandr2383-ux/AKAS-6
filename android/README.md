# Приложение Android (React Native)

Автор программной части: А. М. Скляров (UD6ANF). Конструкция устройства: А. Н. Кошевой (UB6A).

Обратная связь: **alexsandr23.83@mail.ru**.

Пульт для телефона: те же функции, что у веб-страницы — углы, задание цели, кнопки направления,
стоп, спутники и небесные тела.

> **Статус: сборка рабочая, BLE-режим не готов.** APK в релизе (`AKAS-6.apk`) собран из этого
> кода: метка «АКАС-6», карточка «Обратная связь» с почтой. Ограничения ниже. В `android/app/src/main/AndroidManifest.xml`
> объявлен только `INTERNET`: нет `BLUETOOTH_SCAN`, `BLUETOOTH_CONNECT` (Android 12+) и
> `ACCESS_FINE_LOCATION` (Android 11 и ниже). Без них сканирование Bluetooth не запускается.
> Wi-Fi-режим рабочий: приложение подключается к ESP32 (`ws://192.168.4.1:3000/ws`) или к
> Node-серверу (`ws://<ПК>:3000/ws`).

## Сборка

```bash
npm install
npx react-native run-android        # отладочная сборка на устройстве
cd android && ./gradlew assembleRelease   # APK (нужен wrapper: он в архиве исходников)
```

Готовый APK публикуется в GitHub Releases: в репозитории его нет из-за размера (~50 МБ).
Текущий собранный файл — `release/AKAS-6.apk` (в git не входит, см. `.gitignore`).

Сборка (проверено 2026-12-11):

```bash
cd android
npm ci
cd android && gradlew.bat assembleRelease
# APK: app/build/outputs/apk/release/app-release.apk
```

Важно: путь к проекту не должен содержать кириллицы, и `GRADLE_USER_HOME` тоже — иначе
падает `ClassNotFoundException: GradleWorkerMain`.

## Что нужно поправить

1. Права Bluetooth в манифесте и запрос разрешений в рантайме.
2. Ключ Google Maps в манифесте (`com.google.android.geo.API_KEY`) — иначе экран карты пустой.
3. Release-подпись: сейчас APK подписан debug-ключом (`signingConfig signingConfigs.debug`).
4. Имя пакета: `com.rotatornerotemp` — при желании сменить на `ru.ub6a.akas6` (потребует переустановки).
5. Подпись: APK подписан debug-ключом; для публикации нужен свой keystore.

## Структура

```
src/
  screens/    Home, Map, Satellite, Celestial, Settings
  services/   RotatorProtocol (интерфейс), WifiService (WebSocket), BleService (Nordic UART)
  components/ AngleInput, Compass, ControlPad, ConnectionStatus
  store/      zustand-состояние
  i18n/       переводы (ru/en)
```
